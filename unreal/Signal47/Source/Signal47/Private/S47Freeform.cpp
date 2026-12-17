#include "S47Freeform.h"
#include "S47CountyMap.h"
#include "Misc/Paths.h"
#include "S47FieldTicker.h"
#include "S47HiveFieldManifest.h"
#include "S47NightTally.h"
#include "S47Crosstalk.h"
#include "S47HiveAuthor.h"
#include "S47HiveMark.h"
#include "S47CaseTokens.h"
#include "S47PointOut.h"
#include "S47Glance.h"
#include "S47TextCritic.h"
#include "S47TextFix.h"
#include "S47PhotoOwn.h"
#include "S47PhotoGaze.h"
#include "S47PhotoLoop.h"
#include "S47CasesWard.h"
#include "S47GearEdge.h"
#include "S47AlienAgenda.h"
#include "S47M1Follow.h"
#include "S47EconFollow.h"
#include "HAL/IConsoleManager.h"
#include "S47ArrayWork.h"
#include "S47IndoorAudio.h"
#include "S47CloseEncounter.h"
#include "S47CameraKit.h"
#include "S47DirectorCam.h"
#include "S47DevWaves.h"
#include "S47SaroWallWatch.h"
#include "S47GoalLine.h"
#include "S47RuleBreak.h"
#include "S47IdleLure.h"
#include "S47Balloon.h"
#include "S47SaroSave.h"
#include "S47Saves.h"
#include "S47SaroNight.h"
#include "S47StationFiles.h"
#include "S47SaroPower.h"
#include "S47RoomLights.h"
#include "S47Image.h"
#include "S47FreeformAudioDesk.h"
#include "S47RoomDecor.h"
#include "S47PropsReuse.h"
#include "S47RoadAnchors.h"
#include "S47LoopDesk.h"
#include "S47FarmSite.h"
#include "S47Taken.h"
#include "S47TakenBill.h"
#include "S47DeputyRound.h"
#include "S47NightLog.h"
#include "S47Tape.h"
#include "S47Handling.h"
#include "S47SaroCot.h"
#include "S47Hide.h"
#include "S47Attention.h"
#include "S47DoorLoop.h"
#include "S47SaroKnows.h"
#include "S47SaroLocks.h"
#include "S47SaroRoomThings.h"
#include "S47OfficePapers.h"
#include "S47PinBoard.h"
#include "S47Enlarger.h"
#include "S47Darkroom.h"
#include "S47WardReport.h"
#include "S47Answer.h"
#include "S47LeftGear.h"
#include "S47LocationCards.h"
#include "S47Openings.h"
#include "S47Outfit.h"
#include "S47Places.h"
#include "S47DreadPrinter.h"
#include "S47LoopLedger.h"
#include "S47LoopWeek1.h" // LOOP-SIMPLE-20261124: the mid-week sheet's switch in the self test
#include "S47Script.h"
#include "S47Witness.h"
#include "S47EventPlaces.h"
#include "S47Predecessor.h"
#include "S47Mail.h"
#include "S47RadioTips.h"
#include "S47TownSites.h"
#include "S47TownMap.h"
#include "S47TownUse.h"
#include "S47Townsfolk.h"
#include "S47Visitors.h"
#include "S47MotelNight.h"
#include "S47FieldLife.h"
#include "S47TrailCamera.h"
#include "S47NightRhythm.h"
#include "S47Rhythm.h"
#include "S47AlienKinds.h"
#include "S47ScriptPlayer.h"
#include "S47Aftermath.h"
#include "S47Dread30.h" // N-91 (the body budget's count in the log)
#include "S47SaroDisturbed.h"
#include "S47NightTally.h"
#include "S47FarmNight.h"
#include "S47IndoorDread.h"
#include "S47SaroMoved.h"
#include "S47FarmHouse.h"
#include "SS47TapeScope.h"
#include "S47FreeformTerminal.h"
#include "SS47Widgets.h"
#include "S47FreeformRecords.h"
#include "S47GameStyle.h"
#include "S47ReceiverReadout.h"
#include "S47ReceiverSound.h"
#include "S47RxSearch.h"
#include "SS47ScreenView.h"
#include "CoreGlobals.h"
#include "UObject/GarbageCollection.h"
#include "S47FreeformDirector.h"
#include "S47MissionAlderete.h"
#include "S47FirstOut.h"
#include "S47FreeformWorld.h"
#include "S47FieldRadio.h"
#include "S47HudGauges.h"
#include "S47MessageQueue.h"
#include "S47TonightNote.h"
#include "S47CaseFieldTests.h"
#include "S47Cairn.h" // SCEN-CAIRN-20261121
#include "S47Main.h"
#include "S47MissionMine.h"
#include "S47HighwayUfo.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "S47Album.h"
#include "S47FieldCamera.h"
#include "S47Story.h"
#include "S47Web.h"
#include "S47UI.h"
#include "S47Kit.h"
#include "S47Docs.h"
#include "S47Audio.h"
#include "S47Walker.h"
#include "S47World.h"
#include "S47Flow.h"
#include "S47Happenings.h"
#include "S47Tension.h"
#include "S47Hive.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47WeekCaseChurch.h"
#include "S47WeekCaseField.h"
#include "S47WeekCurve.h"
#include "S47Fatigue.h"
#include "S47WeatherLive.h"
#include "S47Observing.h"
#include "S47Inter.h"
#include "S47Keys.h"
#include "S47Gamepad.h"
#include "S47RxLook.h"
#include "S47SkyAcquire.h"
#include "SS47RxLook.h"
#include "S47Three.h"
#include "S47Thoughts.h"
#include "S47SmallHints.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Brushes/SlateColorBrush.h"
#include "S47UiSound.h"
#include "S47StrikeField.h"
#include "S47SignalBasis.h"
#include "S47SignalInstrument.h"
#include "S47SignalKept.h"
#include "S47NumbersStation.h"

namespace
{
 const TCHAR* const MotorKey=TEXT("freeform"); // PT-DISHMOTOR-20261117: this session's own request on the shared motor voice
 constexpr double SecondsPerDay=86400., RealDay=1800., RealNight=2700.;
 constexpr double PulsarPeriod=1.1879;
 static_assert(PulsarPeriod==S47SignalBasis::PulsarPeriod,"SIGNAL-EXT-02: the shared basis keeps the pulsar's period");
 // SIGNAL-EXT-02 (S47SignalBasis.h): the card source's own rhythm and extra ticks, played where they were heard before; a take's
 // clarity from its saved quality (a legacy take shows the whole pattern). The listener: what the open monitor last played to, so
 // that its beats (while tuning, before the take) follow the audio clock without a skip. Not saved: it is only where the ear is.
 bool Basis(int32 Source){return S47SignalBasis::On()&&S47SignalBasis::Known(Source);}
 void BasisBeep(US47Audio& A,const S47SignalBasis::FSound& S,double Delay=0){A.Beep(S.Hz,S.Len,S.Gain,float(FMath::Clamp(Delay,0.,.25)),S.Wave);}
 void BasisSounds(US47Audio& A,int32 Source,double From,double To,double Length,float C)
 {S47SignalBasis::Sounds(Source,From,To,Length,C,[&A](const S47SignalBasis::FSound& S){BasisBeep(A,S);});}
 void BasisTick(US47Audio& A,int32 Source,float C){S47SignalBasis::Tick(Source,C,[&A](const S47SignalBasis::FSound& S){BasisBeep(A,S,S.At);});}
 // SIGNAL-EXT-03 (S47SignalInstrument.h): the ear also keeps the dishes' last angles (their speed: the fringes), the source's own share
 // of the array (an off-source control, a source not where the card says) and what the receiver has said of the dials this job.
 struct FBasisEar
 {
  double Was=-1;int32 Source=-1;uint32 Told=0;const void* Session=nullptr;
  S47SignalInstrument::FMotion Motion;double DishAz[32]={},DishEl[32]={};int32 Dishes=0;uint64 MotionFrame=0;double Share=1;
  int32 FaultWas=0;double FaultFor=0;uint32 FaultTold=0;FString FaultJob;
  double AudioWas=-1; // SIGNAL-EXT-05: the monitor's clock a frame ago, for the neighbour station's key
  void Silence(){Was=-1;AudioWas=-1;Dishes=0;MotionFrame=0;Motion=S47SignalInstrument::FMotion();Share=1;FaultWas=0;FaultFor=0;}
 };
 FBasisEar BasisEar;
 // SIGNAL-EXT-03: the card source's beats as the dials shape them (pitch, smear, clipping, level), as far off as they are heard (Far: the
 // TRACKING desk); the extra ticks keep their sound and only come as far. Never a sound added or moved (S47SignalInstrument::Shape).
 void InstrumentSounds(US47Audio& A,int32 Source,double From,double To,double Length,float C,const S47SignalInstrument::FHeard& H,double Far)
 {S47SignalBasis::Sounds(Source,From,To,Length,C,[&A,Source,&H,Far](const S47SignalBasis::FSound& S){S47SignalBasis::FSound X=S;S47SignalInstrument::Shape(X,Source,H);X.Gain*=float(Far);BasisBeep(A,X);});}
 void InstrumentTick(US47Audio& A,int32 Source,float C,double Far)
 {S47SignalBasis::Tick(Source,C,[&A,Far](const S47SignalBasis::FSound& S){S47SignalBasis::FSound X=S;X.Gain*=float(Far);BasisBeep(A,X,X.At);});}
 // The job's card without a copy (FS47FreeformSession::EffectiveProfile's own, by reference: the monitor asks every frame).
 const FS47Profile& CardOf(const FS47FreeformSession::FJob& J){return J.bGenerated?J.Card.Receiver:FS47Observing::Runs()[FMath::Clamp(J.Source,0,3)].P;}
 // SIGNAL-EXT-03: the source's own bearing from where the array is sent for it (TargetAz), degrees: an off-source case test sends the
 // array OffSourceDegrees past the source, and a wrong_source take's source stands half a degree east of the card's bearing (BeamLevel,
 // StartAcquisition). Nothing new is decided: the case test and the take's decided phenomenon say it.
 double TrueOffDeg(const FS47FreeformSession::FJob& J)
 {
  using EStage=FS47FreeformSession::EJobStage;
  double Off=0;
  if(J.CaseTest>=0&&FS47FreeformCases::Def(J.CaseLine).Tests[FMath::Clamp(J.CaseTest,0,FS47FreeformCases::TestCount-1)].Condition==FS47FreeformCases::ECondition::OffSource)Off-=FS47FreeformCases::OffSourceDegrees;
  const FString* Phen=J.Stage>=EStage::Integrating?&J.Phenomenon:J.Stage==EStage::Pointed&&J.TakeDecided>=0?&J.TakePhen:nullptr;
  if(Phen&&*Phen==TEXT("wrong_source"))Off+=.5;
  return Off;
 }
 bool UseCapturedSound(const S47CaptureSound::FTrack* Capture,bool NoSound) { return !NoSound&&Capture&&Capture->Playable(); }
 double SafeNum(const S47J::FObj& O,const TCHAR* K,double D=0) { const double V=S47J::Num(O,K,D);return FMath::IsFinite(V)?V:D; }
 int32 SafeInt(const S47J::FObj& O,const TCHAR* K,int32 D=0) { return int32(FMath::Clamp(SafeNum(O,K,D),-100000000.,100000000.)); }
 const double Ticks[]={9.30,9.48,9.66,9.84,11.40,11.60,11.80,12.00,12.20,12.40,12.60};
 const FVector2D Cross[]={{0,.5},{0,-.5},{.5,0},{-.5,0},{0,0}};
 const double BeamOffsets[]={-.5,.5,0};
 bool Specialized(const FString& Id){return Id==TEXT("wrong_source")||Id==TEXT("time_disagreement")||Id==TEXT("duplicate_print");}
 // the tick window: a mark covers it from at most TicksIn to at least TicksOut (R8C-REEL-20261117: a repeat review hears it, TicksHeard)
 constexpr double TicksIn=9.30,TicksOut=12.60;
 bool MarkCoversTicks(double In,double Out){return In>=0&&In<=TicksIn&&Out>=TicksOut&&Out-In<=6;}
 // D45-20261110 (Tom: compare and retain looked the same every time): one tape's own look on the displays. The same tape keeps its
 // trace; another job, day or tape (original 0, control 1) has another one. Nothing of it is saved: it follows from the job.
 uint32 TakeSeed(const FS47FreeformSession::FJob& J,int32 Tape){return HashCombine(GetTypeHash(J.Id),GetTypeHash(Tape*7919+J.Day));}
 // SIGNAL-EXT-02: how much of its source's pattern a retained take shows, from its saved quality (RecordingQuality); stable across
 // later tuning and Continue. The control tape is the station's own reference: no source on it (-1).
 // SIGNAL-EXT-05 (S47SignalInstrument.h): and as clearly as the array was on the source's own bearing: an off-source control, or a take
 // whose source stood off the card's bearing, keeps little of the source's own pattern (its extra ticks stay as they were). From what the
 // job saved (its case test, its phenomenon), never from today's dials; a legacy take, and the switch off, as before.
 float TakeClarity(const FS47FreeformSession::FJob& J)
 {
  if(S47SignalInstrument::On()&&J.RecordingSoundVersion>=1)if(const double Off=TrueOffDeg(J);Off!=0.)return S47SignalBasis::Clarity(J.RecordingQuality*S47SignalInstrument::TapeShare(Off));
  return S47SignalBasis::TakeClarity(J.RecordingSoundVersion,J.RecordingQuality);
 }
 int32 TapeSource(const FS47FreeformSession::FJob* J,bool bControl){return J&&!bControl&&S47SignalBasis::On()?J->Source:-1;}
 // SIGNAL-EXT-04 (S47SignalKept.h): the original as the receiver heard it while it was written, its own record when it has one and the
 // switch is on (the control tape is the station's own reference: none). nullptr: the take as before (its saved quality, unshaped).
 const S47SignalKept::FTake* KeptOf(const FS47FreeformSession::FJob* J,bool bControl=false)
 {return J&&!bControl&&S47SignalKept::On()&&Basis(J->Source)&&J->AsHeard.Source==J->Source&&J->AsHeard.Kept()?&J->AsHeard:nullptr;}
 void KeptSounds(US47Audio& A,const S47SignalKept::FTake& K,double From,double To,double Length,float Fallback)
 {S47SignalKept::Sounds(K,From,To,Length,Fallback,[&A](const S47SignalBasis::FSound& S){BasisBeep(A,S);});}
 void KeptTick(US47Audio& A,const S47SignalKept::FTake& K,double At,float Fallback)
 {S47SignalKept::Tick(K,At,Fallback,[&A](const S47SignalBasis::FSound& S){BasisBeep(A,S,S.At);});}
 // SIGNAL-EXT-04: the packet's line for the marks the operator kept: what their stretch held as the receiver heard it then (empty: no
 // record, no marks, or the switch off)
 FString MarkedAsHeard(const FS47FreeformSession::FJob& J)
 {
  const S47SignalKept::FTake* Kp=KeptOf(&J);
  if(!Kp||J.MarkStart<0||J.MarkEnd<J.MarkStart)return FString();
  const FString Said=S47SignalKept::Stretch(*Kp,J.MarkStart,J.MarkEnd);
  return Said.IsEmpty()?FString():FString(TEXT("MARKED STRETCH AS HEARD / "))+Said+TEXT("\n");
 }
 // SIGNAL-EXT-04: the deck says it once a job, the first time a kept fault passes the head (not saved: a Continue may say it again)
 struct FKeptEar{const void* Session=nullptr;FString Told;};
 FKeptEar KeptEar;
 double BeamLevel(double ActualAz,double SourceAz)
 {return .08+.92*FMath::Exp(-FMath::Square(FMath::FindDeltaAngleDegrees(ActualAz,SourceAz)/.35));}
 FString InstrumentConclusion(const FString& Id)
 {return Id==TEXT("time_disagreement")?TEXT("timing_path"):Id==TEXT("duplicate_print")?TEXT("duplicate_mismatch"):TEXT("off_source");}

 bool JsonVersion(const S47J::FObj& O)
 {
  const auto V=O?O->TryGetField(TEXT("v")):nullptr;
  return V && V->Type==EJson::Number && V->AsNumber()==1.;
 }
 bool EncoderChanged(const FVector2D& Before,const FVector2D& After)
 {
  return !Before.ContainsNaN()&&!After.ContainsNaN()&&
   (FMath::Abs(FMath::FindDeltaAngleDegrees(Before.X,After.X))>1e-5||FMath::Abs(Before.Y-After.Y)>1e-5);
 }
 using ECaseCondition=FS47FreeformCases::ECondition;
 ECaseCondition CaseCondition(int32 Line,int32 Test){return FS47FreeformCases::Def(Line).Tests[FMath::Clamp(Test,0,FS47FreeformCases::TestCount-1)].Condition;}
 FString CaseTestName(int32 Line,int32 Test){return FS47FreeformCases::Def(Line).Tests[FMath::Clamp(Test,0,FS47FreeformCases::TestCount-1)].Name;}
 // M7's late lines with no control to choose (UnavailableReason): the place still to look at, else the filing. Empty: any other line.
 FString LateStep(int32 Line,const TMap<FString,FString>& Kept)
 {
  if(Line<FS47FreeformCases::LateFirst||FS47FreeformCases::UnavailableReason(Line,0).IsEmpty())return FString();
  if(const auto* Y=FS47FreeformCases::Def(Line).Mystery)for(const auto& Clue:Y->Clues)if(!Kept.Contains(Clue.Finding)){FString Place=Clue.Place;if(Place.Len()>1&&FChar::IsLower(Place[1]))Place[0]=FChar::ToLower(Place[0]);return TEXT("look at ")+Place+TEXT(", or file your assessment");}
  return TEXT("file your assessment");
 }
 // CRIT6-20261109: the pay line's reasons as English has them: "a", "a and b", "a, b and c".
 FString JoinAnd(const TArray<FString>& L)
 {
  if(L.Num()<=1)return L.Num()?L[0]:FString();
  FString Out;for(int32 I=0;I<L.Num();++I)Out+=(I==0?FString():I==L.Num()-1?FString(TEXT(" and ")):FString(TEXT(", ")))+L[I];
  return Out;
 }
 // The desk line after a card (CRIT6-20261109): no minutes when the card's start is not known, none either when it began on an
 // earlier night or ran over four hours; the hours left to 06:00 only while the night lasts.
 FString DeskText(bool bKnown,bool bEarlier,double Minutes,int32 Tonight,double Hour,bool bEyes=true) // bEyes: the third card's words (DAY-WORK-MORE: not a day survey's)
 {
  // PLAYLOG-20261124 (Tom's play, day 1 11:45: "2 cards tonight, the night is over"): the shift turns at 08:00, so from 08:00 to 18:00
  // its cards are the day's ("of the day", "today", the night still to come); "the night is over" only from 06:00 to 08:00.
  const bool bDay=Hour>=8&&Hour<18;
  const TCHAR* Of=bDay?TEXT("the day"):TEXT("the night");
  FString Took;
  if(bKnown&&bEarlier)Took=TEXT(" That card ran on from an earlier night;");
  else if(bKnown&&Minutes>240)Took=FString::Printf(TEXT(" That card took more than four hours of %s;"),Of);
  else if(bKnown){const int32 Min=FMath::Max(0,int32(Minutes));Took=FString::Printf(TEXT(" That card took %d %s of %s;"),Min,Min==1?TEXT("minute"):TEXT("minutes"),Of);}
  const FString Left=Hour>=6&&Hour<8?FString(TEXT("the night is over")):bDay?FString(TEXT("the night still to come")):FString::Printf(TEXT("%.1f hours left to 06:00"),FMath::Max(0.,(Hour>=12?30.:6.)-Hour));
  return Took+FString::Printf(TEXT(" %d %s %s, %s.%s"),Tonight,Tonight==1?TEXT("card"):TEXT("cards"),bDay?TEXT("today"):TEXT("tonight"),*Left,bEyes&&Tonight>=3?TEXT(" A third card at the screens: your eyes feel it."):TEXT(""));
 }
 FString StageText(FS47FreeformSession::EJobStage Stage)
 {
  static const TCHAR* Names[]={TEXT("UNSTARTED"),TEXT("POINTED"),TEXT("ACQUIRING"),TEXT("AT PRINTER"),TEXT("RECORDED"),TEXT("REGISTERED"),TEXT("PACKET COLLECTED"),TEXT("FILED")};
  return Names[FMath::Clamp(int32(Stage),0,7)];
 }
}
double FS47FreeformSession::AdvanceClock(double Clock,double ActiveSeconds)
{
 if(!FMath::IsFinite(Clock)||Clock<0)return 8*3600.;
 if(!FMath::IsFinite(ActiveSeconds)||ActiveSeconds<=0)return Clock;
 // Convert through elapsed active time rather than choosing one rate for the
 // whole frame. This preserves the exact 75-minute cycle across all boundaries.
 constexpr double Dawn=6*3600., Dusk=19*3600.;
 constexpr double NightRate=11*3600./RealNight,DayRate=13*3600./RealDay;
 constexpr double BeforeDawn=Dawn/NightRate;
 const double Days=FMath::FloorToDouble(Clock/SecondsPerDay),Time=Clock-Days*SecondsPerDay;
 const double Phase=Time<Dawn?Time/NightRate:Time<Dusk?BeforeDawn+(Time-Dawn)/DayRate:BeforeDawn+RealDay+(Time-Dusk)/NightRate;
 const double Total=Phase+ActiveSeconds,ExtraDays=FMath::FloorToDouble(Total/(RealDay+RealNight));
 const double P=Total-ExtraDays*(RealDay+RealNight);
 const double NewTime=P<BeforeDawn?P*NightRate:P<BeforeDawn+RealDay?Dawn+(P-BeforeDawn)*DayRate:Dusk+(P-BeforeDawn-RealDay)*NightRate;
 return (Days+ExtraDays)*SecondsPerDay+NewTime;
}
namespace
{
 constexpr TCHAR DayReferenceId[]=TEXT("FF-D0003-REFERENCE-DAYLIGHT");
 constexpr TCHAR NightReferenceId[]=TEXT("FF-D0003-REFERENCE-NIGHT");
 bool DayThreePair(const FS47FreeformSession::FJob& Job)
 {
  return Job.Id==DayReferenceId||Job.Id==NightReferenceId;
 }
 bool ReferenceWindow(double Clock,bool bNight)
 {
  if(FS47FreeformSession::NightOf(Clock)!=3)return false;
  const double Time=Clock-2.*FS47FreeformSession::SecondsInDay;
  if(bNight?(Time<19*3600.||Time>=30*3600.):(Time<8*3600.||Time>=19*3600.))return false;
  return FS47FreeformJobs::SourceUp(0,3,Time);
 }
}
FS47FreeformSession::FS47FreeformSession(US47Main* Main):M(Main) { OfficePapers=MakeShared<FS47OfficePapers>(); } // STORY-OUT-20261123 (slice 5): before any office begins
FS47FreeformSession::~FS47FreeformSession() { Stop(); }

void FS47FreeformSession::Begin(const S47J::FObj& Saved,bool bLethal,bool bOneNight)
{
 Stop();
 if(M)FS47Glance::Of(M).Reset(); // GLANCE-20261130: each game (new or Continue) is taught the glances again
 S47CameraKit::ForgetFirstVoice(); // LOOP-R10A: a first voice held in another game is not this one's
 if(S47Crosstalk::FreshEarOn())S47Crosstalk::ForgetEar(); // N-29 (s47.save.FreshEar): a load in the same session draws tonight's lure again, as a cold Continue
 AgSeenVisits=AgSeenSabs=-1;AgPullNight=0;bAgCue=false;AgTryT=0;AgLastClock=-1;S47AlienAgenda::SetKeptHere(0); // AGENDA-W3W4-20261125: read again from this game
 bOldCalendar=Saved.IsValid()&&!Saved->HasField(TEXT("calendar"));
 bActive=true;bDeadly=bLethal;bDead=bPowerFault=bAnomaly=bTelemetry=bAudioOpen=bAudioPlaying=bRecovering=false;bFirstTurnStripRead=false;
 SkySag=SkyOut=SkyDip=SkyDipAt=SkyDark=SkyFaultUntil=0;bSkyRode=false;SkyTold=0;StationFilesSeen=0;OpsConsoleLines.Reset();OpsCountedRow.Empty();OpsSeenRow.Empty();OpsSeenAcc=0;OpsSeenPaint=-1;OpsTypedRow.Empty();OpsTypeRow.Empty();OpsTypeOpen=-1;OpsTypeEpoch=0;
 ServiceGuide=GuideServiceBaseline=GuideSupplyBaseline=0;bGuideSupply=bGuideFocus=false;
 // A new Freeform game opens with the first-shift tutorial; dev/test runs opt in with -S47FreeformTutorial.
 Tutorial=!Saved&&M&&M->Flow&&(!M->Flow->bDevRun||FParse::Param(FCommandLine::Get(),TEXT("S47FreeformTutorial")))?1:0;
 DriveCheckAt=-1;DriveCheckDay=DriveCheckDish=DriveCheckTone=0;DriveCheckResult.Reset();TutorialJobId.Empty();FieldFocus=-1;bMailboxStart=false;bStationLocked=bDarkTold=false;bFirstShiftInside=false;
 DayNumber=1;WorldClock=8*3600;Cash=StartCash;BillWarnedDay=0;Loan=0;Selected=AudioSourceIndex=SelectedDish=0;WokenNight=RousedNight=FloorWokeNight=0;WakeClock=0;ReviewWeek=Carried=StandbyTotal=0;LastPay=20;SideWeek=SidePaid=Repairs=0;OddDay=OddPaid=0;CloseTail=0;TakenRep=0;TakenRepWhat.Empty();
 Settle=CrossSample=AudioCursor=AutosaveAt=IntegrationPulse=0;CrossPoint=0;bCrossRunning=false;ArrayJob.Empty();
 SkyFix.Reset();SkyFixJob.Empty();SkyTabKey.Empty();SkyHandAt=-1; // RX-ACQUIRE-SKY-20261113: no chart, page or hand-over carried from another game
 if(!Saved&&bOneNight){Tutorial=0;WorldClock=17*3600+20*60;} // Story's one night: day 1, from the drive to SARO at 17:20 (Tom 12 Nov: like the old Story; at SARO about 18:00), nothing to teach
#if WITH_EDITOR
 // D23: one searched fixture, seeded at new game creation, before any job-dependent plan.
 // Continue reads the ordinary save below. Never rewrite that save or its seed.
 bool bTownProbe=false;
 if(M&&M->Freeform.Get()==this&&M->Flow&&M->Flow->bDevRun&&M->Flow->CaseId==0&&!bOneNight
    &&FParse::Param(FCommandLine::Get(),TEXT("S47TownMidnightProbe"))&&FParse::Param(FCommandLine::Get(),TEXT("unattended")))
 {
  TArray<FString> Tokens,Args;FCommandLine::Parse(FCommandLine::Get(),Tokens,Args);
  FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  const FString Base=FPaths::GetPath(User);
  bTownProbe=Args.Contains(TEXT("S47TownSeed=485430"))&&Args.Contains(TEXT("S47AnchorShotsT=only"))&&Args.Contains(TEXT("S47Freeform"))
   &&(Args.Contains(TEXT("S47TownBudget=T1"))||Args.Contains(TEXT("S47TownBudget=T2"))||Args.Contains(TEXT("S47TownBudget=T5")))
   &&FPaths::GetPath(Base)==TEXT("/tmp")&&Base.StartsWith(TEXT("/tmp/s47-budget-"),ESearchCase::CaseSensitive)&&!Base.Contains(TEXT(".."))
   &&User.Equals(Base/TEXT("run"),ESearchCase::CaseSensitive)&&Args.Contains(FString(TEXT("S47AnchorShots="))+(Base/TEXT("shots")));
  const TArray<FString> Only={TEXT("S47TownMidnightProbe"),TEXT("S47Freeform"),TEXT("S47AnchorShotsT=only"),
   TEXT("S47TownSeed=485430"),TEXT("S47TownBudget=T1"),TEXT("S47TownBudget=T2"),TEXT("S47TownBudget=T5"),
   FString(TEXT("S47AnchorShots="))+(Base/TEXT("shots")),TEXT("S47Relaunched"),TEXT("S47NoStartup"),
   FString(TEXT("UserDir="))+User,TEXT("unattended")};
  TSet<FString> ProbeFlags;int32 ProbeCaseCount=0;
  for(const FString& Arg:Args)
  {
   if(Arg.StartsWith(TEXT("S47TownBudget=")))++ProbeCaseCount;
   if(Arg.StartsWith(TEXT("S47"))||Arg.StartsWith(TEXT("UserDir"))||Arg.StartsWith(TEXT("unattended")))
   {
    if(!Only.Contains(Arg)||ProbeFlags.Contains(Arg))bTownProbe=false;
    ProbeFlags.Add(Arg);
   }
   if(Arg.StartsWith(TEXT("ExecCmds"))||Arg.StartsWith(TEXT("ini:")))bTownProbe=false;
  }
  bTownProbe&=ProbeCaseCount==1&&ProbeFlags.Contains(TEXT("S47TownMidnightProbe"))&&ProbeFlags.Contains(TEXT("unattended"))
   &&ProbeFlags.Contains(FString(TEXT("UserDir="))+User)&&Base.Len()==24;
  if(bTownProbe)TestLiveRules();
 }
 if(bTownProbe)
 {
  JobSeed=Saved?S47J::Int(Saved,TEXT("jobSeed"),0):485430;
  if(!Saved)UE_LOG(LogTemp,Display,TEXT("S47: town probe searched new game seed %d before plans, live %d"),JobSeed,int32(RulesLive()));
 }
 else
#endif
 JobSeed=M&&M->Flow&&!M->Flow->bDevRun?int32(FDateTime::UtcNow().GetTicks()^FPlatformTime::Cycles64()):470047;
 S47AlienAgenda::SetTrail(JobSeed,S47AlienAgenda::TrailFor(JobSeed)); // ALIEN-AGENDA-20261124: a new game's place from 1947 (a save's below)
 Journal.Load(S47J::Obj(Saved,TEXT("journal")));
 LoadNotePlan(Saved); // TASKS-TEN-20261113: what Dale asked, the pinned row ("notePlan"; an older save has none)
 Work.Reset();Findings.Reset();FindingDays.Reset();MysterySteps={0,0,0};Upgrades={false,false,false};SavedAngles.Reset();bRestoreAngles=false;Feedback.Empty();PhenomenonId.Empty();
 LoadBinder(Saved); // RECORDS-BINDER: when each packet went in ("binderFiled"); a save from before has none
 LoadStanding(Saved); // STANDING-20261124 (s47.econ.EvidenceStanding): the week's marks with Dr. Ward ("standing"; a save from before: standingOld)
 FieldSources.Begin(S47J::Obj(Saved,TEXT("sources"))); // FIELD-SOURCES-20261114 trinn 1 (optional; an older save: an empty register). Before the happenings, which draw the night's lead
 S47SaroLocks::Load(M,Saved); // TOM-LOCKS-20261117: which of SARO's doors are locked ("doorLocks"; a new game, an older save: none)
 S47LocationCards::Load(this,Saved); // critic 12 Nov: today's location cards ("locationCards"; a save from before has none)
 if(Saved)
 {
  if(!JsonVersion(Saved)) { bActive=false;return; }
  Tutorial=FMath::Clamp(SafeInt(Saved,TEXT("tutorial")),0,6);
  bStationLocked=S47J::Bool(Saved,TEXT("stationLocked"));bDarkTold=!bStationLocked;
  bFirstShiftInside=S47J::Bool(Saved,TEXT("firstShiftInside")); // ENTRANCE-USABLE-20261204 (s47.ff.SlipSteady)
  // T16-20/FIX10-10: both added to the record; a save from before has neither and reads as it did (no hint, no check today)
  bMailboxStart=S47J::Bool(Saved,TEXT("mailboxStart"));
  if(const auto Drive=S47J::Obj(Saved,TEXT("driveCheck"));Drive.IsValid()){DriveCheckDay=FMath::Max(0,SafeInt(Drive,TEXT("day")));DriveCheckTone=FMath::Clamp(SafeInt(Drive,TEXT("tone")),0,2);DriveCheckResult=S47J::Str(Drive,TEXT("result"));}
  TutorialJobId=S47J::Str(Saved,TEXT("tutorialJobId"));
  FieldFocus=FMath::Clamp(SafeInt(Saved,TEXT("fieldFocus"),-1),-1,FS47FreeformCases::CaseCount-1);
  JobSeed=int32(FMath::Clamp(SafeNum(Saved,TEXT("jobSeed"),JobSeed),double(MIN_int32),double(MAX_int32)));
  {S47AlienAgenda::ETrail Trail=S47AlienAgenda::TrailFor(JobSeed);S47AlienAgenda::TrailOfName(S47J::Str(Saved,TEXT("agendaTrail")),Trail);S47AlienAgenda::SetTrail(JobSeed,Trail);} // ALIEN-AGENDA-20261124: an older save has none: the seed's
  WorldClock=FMath::Clamp(SafeNum(Saved,TEXT("clock"),8*3600),0.,3153600000.);
  // Older saves have no review behind them: nothing is charged for weeks already played.
  ReviewWeek=FMath::Max(0,SafeInt(Saved,TEXT("reviewWeek"),-1));Carried=FMath::Clamp(SafeInt(Saved,TEXT("carried")),0,int32(ArrearsCap));StandbyTotal=FMath::Max(0,SafeInt(Saved,TEXT("standbyPaid")));
  SideWeek=FMath::Max(0,SafeInt(Saved,TEXT("sideWeek")));SidePaid=FMath::Clamp(SafeInt(Saved,TEXT("sidePaid")),0,FMath::Max(int32(SideCap),int32(SideCapLead)));OddDay=FMath::Max(0,SafeInt(Saved,TEXT("oddDay")));OddPaid=FMath::Clamp(SafeInt(Saved,TEXT("oddPaid")),0,int32(OddCap));Repairs=FMath::Clamp(SafeInt(Saved,TEXT("repairs")),0,int32(RepairCap));TakenRep=FMath::Clamp(SafeInt(Saved,TEXT("takenRepairs")),0,Repairs);TakenRepWhat=TakenRep>0?S47J::Str(Saved,TEXT("takenRepairWhat")).Left(40):FString(); // T16-POWER-20261124
  WokenNight=FMath::Max(0,SafeInt(Saved,TEXT("wokenNight")));RousedNight=FMath::Max(0,SafeInt(Saved,TEXT("rousedNight")));LampUsedLast=FMath::Max(0,SafeInt(Saved,TEXT("lampUsedNight")));SleepWalkNight=FMath::Max(0,SafeInt(Saved,TEXT("walkNight"))); /* N-86: once per taking across a Continue */ FloorWokeNight=FMath::Max(0,SafeInt(Saved,TEXT("floorWokeNight"))); // FLOOR-SLEEP-20261117 (review): a Continue the same night is not woken for the floor twice
  if(!FMath::IsFinite(WorldClock)) {bActive=false;return;}
  DayNumber=FMath::Max(1,int32(FMath::FloorToDouble((WorldClock-8*3600)/SecondsPerDay))+1);
  if(!Saved->HasField(TEXT("reviewWeek")))ReviewWeek=(DayNumber-1)/7;
  Cash=FMath::Clamp(SafeInt(Saved,TEXT("cash"),120),0,1000080);Loan=FMath::Clamp(SafeInt(Saved,TEXT("loan")),0,1000000);
  ServiceGuide=FMath::Clamp(SafeInt(Saved,TEXT("serviceGuide")),0,2);GuideServiceBaseline=FMath::Max(0,SafeInt(Saved,TEXT("guideServiceBaseline")));GuideSupplyBaseline=FMath::Max(0,SafeInt(Saved,TEXT("guideSupplyBaseline")));bGuideSupply=S47J::Bool(Saved,TEXT("guideSupply"));bGuideFocus=S47J::Bool(Saved,TEXT("guideFocus"),ServiceGuide==1);
  bDeadly=S47J::Bool(Saved,TEXT("lethal"),bLethal);bDead=S47J::Bool(Saved,TEXT("dead"));
  PhenomenonId=S47J::Str(Saved,TEXT("phenomenon"));bPowerFault=S47J::Bool(Saved,TEXT("powerFault"));bAnomaly=S47J::Bool(Saved,TEXT("anomaly"));
  SkyFaultUntil=bPowerFault?FMath::Clamp(SafeNum(Saved,TEXT("skyFaultUntil")),0.,3153600000.):0.;
  // FIX10-10: the station files opened, by key. A save from before has no list: the files released before today count as read
  // (as they did: only the release day was ever marked), so an old game on day 5 is not handed eight marked files at once.
  if(Saved->HasField(TEXT("stationFilesSeen")))
  {
   const TArray<FString> Seen=S47J::Strs(Saved,TEXT("stationFilesSeen"));
   for(int32 I=0;I<S47StationFiles::Count()&&I<32;++I)if(Seen.Contains(S47StationFiles::Get(I).Key))StationFilesSeen|=1u<<I;
  }
  else for(int32 I=0;I<S47StationFiles::Count()&&I<32;++I)if(S47StationFiles::Get(I).Day<DayNumber)StationFilesSeen|=1u<<I;
  OpsConsoleLines=S47FreeformOpsLog::Load(S47J::Strs(Saved,TEXT("opsConsole"))); // OPS-FREEFORM-20261203
  ArrayJob=S47J::Str(Saved,TEXT("arrayJob")).Left(64);Settle=FMath::Clamp(SafeNum(Saved,TEXT("settle")),0.,1.);CrossPoint=FMath::Clamp(SafeInt(Saved,TEXT("cross")),0,4);
  CrossSample=FMath::Clamp(SafeNum(Saved,TEXT("crossSample")),0.,2.);bCrossRunning=S47J::Bool(Saved,TEXT("crossRunning"));
  for(const auto& V:S47J::Arr(Saved,TEXT("jobs")))
  {
   if(!V||V->Type!=EJson::Object)continue;const auto O=V->AsObject();if(!O)continue;FJob J;
   J.Phenomenon=S47J::Str(O,TEXT("phenomenon"));J.Id=S47J::Str(O,TEXT("id"));J.Day=FMath::Max(1,SafeInt(O,TEXT("day"),1));J.Slot=FMath::Clamp(SafeInt(O,TEXT("slot")),0,FS47FreeformJobs::MaxDaily-1);J.Source=FMath::Clamp(SafeInt(O,TEXT("source")),0,3);
   J.Stage=EJobStage(FMath::Clamp(SafeInt(O,TEXT("stage")),0,7));J.Elapsed=FMath::Clamp(SafeNum(O,TEXT("elapsed")),0.,40.);J.Quality=FMath::Clamp(SafeNum(O,TEXT("quality"),1),0.,1.);J.ReceivedLevel=FMath::Clamp(SafeNum(O,TEXT("receivedLevel"),1),0.,1.);
   if(const auto Sound=S47J::Obj(O,TEXT("recordingSound"));Sound&&(SafeInt(Sound,TEXT("v"))==1||SafeInt(Sound,TEXT("v"))==2))
   {
    J.RecordingSoundVersion=SafeInt(Sound,TEXT("v"));J.RecordingGain=FMath::Clamp(SafeNum(Sound,TEXT("gain")),0.,100.);
    J.RecordingBandwidth=FMath::Clamp(SafeNum(Sound,TEXT("bandwidth")),0.,100.);J.RecordingQuality=FMath::Clamp(SafeNum(Sound,TEXT("quality")),0.,1.);
   }
   if(J.Stage>=EJobStage::Integrating)J.AsHeard.Load(S47J::Obj(O,TEXT("asHeard")),J.Source); // SIGNAL-EXT-04 (optional: absent, the take plays as before)
   J.bAnomaly=S47J::Bool(O,TEXT("anomaly"));J.bControl=S47J::Bool(O,TEXT("control"));J.bAudioReviewed=S47J::Bool(O,TEXT("reviewed"));J.bPrinted=S47J::Bool(O,TEXT("printed"));J.bPaid=S47J::Bool(O,TEXT("paid"));
   J.ControlAt=FMath::Clamp(SafeNum(O,TEXT("controlAt")),0.,8.);J.OriginalCovered=FMath::Clamp(SafeNum(O,TEXT("originalCovered")),0.,18.);J.ControlCovered=FMath::Clamp(SafeNum(O,TEXT("controlCovered")),0.,8.);
   J.CaptureOriginal.Load(S47J::Obj(O,TEXT("captureOriginal")));J.CaptureControl.Load(S47J::Obj(O,TEXT("captureControl")));
   {const TArray<double> Hold=S47J::Nums(O,TEXT("deskHold"));if(Hold.Num()==2&&FMath::IsFinite(Hold[0])&&FMath::IsFinite(Hold[1])){J.DeskCounted=FMath::Clamp(Hold[1],0.,60.);J.DeskHeld=FMath::Clamp(Hold[0],0.,J.DeskCounted);}} // LOOP-DESK-20261120 (optional)
   J.TraceTicks=S47J::Nums(O,TEXT("traceTicks"));J.bLegacyTrace=S47J::Bool(O,TEXT("legacyTrace"),!O->HasField(TEXT("traceTicks")));
   if(!O->HasField(TEXT("traceTicks"))&&J.bAnomaly&&!Specialized(J.Phenomenon))for(double At:Ticks)J.TraceTicks.Add(At);
   if(J.CaptureOriginal.Enabled()&&(J.Source!=1||J.CaptureOriginal.Control||J.CaptureOriginal.Ticks!=J.TraceTicks)){J.CaptureOriginal.Complete=false;J.CaptureOriginal.Interrupt(TEXT("Retained capture does not match this original; compatible reference sound retained."));}
   if(J.CaptureControl.Enabled()&&(J.Source!=1||!J.CaptureControl.Control||Specialized(J.Phenomenon))){J.CaptureControl.Complete=false;J.CaptureControl.Interrupt(TEXT("Retained control capture unavailable; compatible reference sound retained."));}
   J.TraceTicks.RemoveAll([](double At){return !FMath::IsFinite(At)||At<=0||At>18;});if(J.TraceTicks.Num()>64)J.TraceTicks.SetNum(64);J.TraceTicks.Sort();
   J.MarkStart=SafeNum(O,TEXT("markStart"),-1);J.MarkEnd=SafeNum(O,TEXT("markEnd"),-1);
   // Critic 12 Nov: the take decided before the save (absent in older saves: decided again when the receiver is next tuned).
   J.bSky=J.Stage==EJobStage::Pointed&&S47J::Bool(O,TEXT("sky")); // RX-ACQUIRE-SKY-20261113 (absent in older saves: found again on the chart)
   if(const auto Take=S47J::Obj(O,TEXT("takeDecided"));Take.IsValid()&&J.Stage==EJobStage::Pointed){J.TakeDecided=FMath::Clamp(SafeInt(Take,TEXT("odd"),-1),-1,1);J.bTakeOut=S47J::Bool(Take,TEXT("out"));J.TakePhen=S47J::Str(Take,TEXT("phen"));}
   J.SkyBy=J.Stage==EJobStage::New?0:FMath::Clamp(SafeInt(O,TEXT("skyBy")),0,2);J.bOwnMarks=S47J::Bool(O,TEXT("ownMarks")); // LOOP-CAREFUL-PAYS-20261113 (absent: not known, no marks of his own)
   if(J.Stage>EJobStage::Pointed)J.bTakeOut=S47J::Bool(O,TEXT("takeOut")); // LOOP-SLIP-IN-PACKET-20261113 (absent: not said to be the same thing)
   J.SourceId=J.Stage==EJobStage::New?FString():S47J::Str(O,TEXT("src")).Left(FS47FieldSources::MaxIdLen); // FIELD-SOURCES-20261114 trinn 1, trinn 2: any pulse's source (absent: none)
   J.Routed=FMath::Clamp(S47J::Int(O,TEXT("routed")),0,2); // CASES-WARD-20261124 (absent: sent up, as before)
   if(J.Routed==2) // AGENDA-W3W4-20261125 (absent: in its sleeve, at the station)
   {J.OutNight=FMath::Clamp(S47J::Int(O,TEXT("outNight")),0,100000);J.GoneNight=FMath::Clamp(S47J::Int(O,TEXT("goneNight")),0,100000);J.bOutSeen=S47J::Bool(O,TEXT("outSeen"));J.bGoneSeen=S47J::Bool(O,TEXT("goneSeen"));
    J.BackNight=J.GoneNight>0?0:FMath::Clamp(S47J::Int(O,TEXT("backNight")),0,100000);J.bBackSeen=J.BackNight>0&&S47J::Bool(O,TEXT("backSeen"));} // ORIGINALS-BACK-20261125 (absent: not back; one gone keeps its goneNight and so the return schedule)
   J.bHeldLate=J.Stage==EJobStage::New&&S47J::Bool(O,TEXT("heldLate")); // trinn 2, LATE-CARD (absent: not held)
   J.DayCards=FMath::Clamp(SafeInt(O,TEXT("dayCards"),FS47FreeformJobs::DailyCount),FS47FreeformJobs::DailyCount,FS47FreeformJobs::MaxDaily); // DAY-WORK-MORE-20261125 (absent: 3)
   if(FS47FreeformJobs::DaySurveySlot(J.Slot))J.DayCards=FMath::Max(J.DayCards,J.Slot+1);
   J.ReferenceEndedAt=SafeNum(O,TEXT("referenceEndedAt"));
   J.ReferenceTunedMHz=SafeNum(O,TEXT("referenceTunedMHz"));
   J.ReceiverClock=SafeNum(O,TEXT("receiverClock"));J.ReferenceClock=SafeNum(O,TEXT("referenceClock"));J.ControlReceiverClock=SafeNum(O,TEXT("controlReceiverClock"));J.ControlReferenceClock=SafeNum(O,TEXT("controlReferenceClock"));J.DuplicateClock=SafeNum(O,TEXT("duplicateClock"));J.DuplicateInterval=SafeNum(O,TEXT("duplicateInterval"));
   J.BeamPoint=FMath::Clamp(SafeInt(O,TEXT("beamPoint")),0,2);J.BeamSettle=FMath::Clamp(SafeNum(O,TEXT("beamSettle")),0.,1.);J.BeamSample=FMath::Clamp(SafeNum(O,TEXT("beamSample")),0.,8./3.);J.BeamAz=S47J::Nums(O,TEXT("beamAz"));J.BeamEl=S47J::Nums(O,TEXT("beamEl"));J.BeamAmplitude=S47J::Nums(O,TEXT("beamAmplitude"));
   J.bBeamVerified=S47J::Bool(O,TEXT("beamVerified"));J.bClockMeasured=S47J::Bool(O,TEXT("clockMeasured"));J.bDuplicateCollected=S47J::Bool(O,TEXT("duplicateCollected"));J.bDuplicateRejected=J.Phenomenon==TEXT("duplicate_print")&&!J.bDuplicateCollected&&S47J::Bool(O,TEXT("duplicateRejected"));J.OriginalPage=S47J::Str(O,TEXT("originalPage"));J.OriginalStamp=S47J::Str(O,TEXT("originalStamp"));J.DuplicatePage=S47J::Str(O,TEXT("duplicatePage"));J.DuplicateStamp=S47J::Str(O,TEXT("duplicateStamp"));
   // Legacy queued work was already immediately collectible; never reprint it.
   const int32 LegacyKind=PendingPrint(J);
   J.ChartFeed=FMath::Clamp(SafeNum(O,TEXT("chartFeed"),LegacyKind==0?PrinterSeconds:0),0.,PrinterSeconds);
   J.PacketFeed=FMath::Clamp(SafeNum(O,TEXT("packetFeed"),LegacyKind==1?PrinterSeconds:0),0.,PrinterSeconds);
   J.DuplicateFeed=FMath::Clamp(SafeNum(O,TEXT("duplicateFeed"),LegacyKind==2?PrinterSeconds:0),0.,PrinterSeconds);
   J.CaseLine=FMath::Clamp(SafeInt(O,TEXT("caseLine"),-1),-1,FS47FreeformCases::CaseCount-1);J.CaseTest=J.CaseLine<0?-1:FMath::Clamp(SafeInt(O,TEXT("caseTest"),-1),-1,FS47FreeformCases::TestCount-1);if(J.CaseTest<0)J.CaseLine=-1;
   J.bDocked=S47J::Bool(O,TEXT("docked"));J.PaidAmount=FMath::Clamp(int32(S47J::Num(O,TEXT("paidAmt"),-1)),-1,10000);J.bCaseValid=S47J::Bool(O,TEXT("caseValid"),true);J.bCaseRecorded=S47J::Bool(O,TEXT("caseRecorded"));if(J.CaseTest>=0){J.bAnomaly=false;J.Phenomenon.Empty();}
   // GAMEPLAY-LOOP-01: an extra-tick take saved at the printer (the old chart step) is on the reel deck now; nothing is lost. Its
   // original page is kept when it is confirmed at OPS (RetainOriginal); a control half done (optional now) runs on to its end.
   if(J.Stage==EJobStage::Chart&&PlainAnomaly(J)){J.Stage=EJobStage::Recorded;J.ChartFeed=PrinterSeconds;}
   const auto ValidSamples=[](const TArray<double>& A){if(A.Num()>3)return false;for(double V:A)if(!FMath::IsFinite(V))return false;return true;};
   if(!ValidSamples(J.BeamAz)||!ValidSamples(J.BeamEl)||!ValidSamples(J.BeamAmplitude)){J.BeamAz.Reset();J.BeamEl.Reset();J.BeamAmplitude.Reset();J.bBeamVerified=false;J.bControl=false;J.ControlAt=0;}
   if(const auto C=S47J::Obj(O,TEXT("card"));C&&S47J::Int(C,TEXT("v"))==1)
   {
    auto Card=FS47FreeformJobs::Make(JobSeed,J.Day,J.Slot,J.Source);auto& P=Card.Receiver;
    P.F=SafeNum(C,TEXT("f"),P.F);P.FTol=SafeNum(C,TEXT("ftol"),P.FTol);
    P.Gain[0]=SafeNum(C,TEXT("g0"),P.Gain[0]);P.Gain[1]=SafeNum(C,TEXT("g1"),P.Gain[1]);P.Bw[0]=SafeNum(C,TEXT("bw0"),P.Bw[0]);P.Bw[1]=SafeNum(C,TEXT("bw1"),P.Bw[1]);P.Az[0]=SafeNum(C,TEXT("az0"),P.Az[0]);P.Az[1]=SafeNum(C,TEXT("az1"),P.Az[1]);P.Card=S47J::Str(C,TEXT("text"),P.Card);P.Card.ReplaceInline(TEXT(" / FLEXIBLE ORDER, NO EXPIRY"),TEXT(" / FULL PAY FOR TWO DAYS"));
    Card.El=SafeNum(C,TEXT("el"),Card.El);Card.Seconds=SafeNum(C,TEXT("seconds"),Card.Seconds);Card.SuggestedClock=SafeNum(C,TEXT("suggested"),Card.SuggestedClock);
    P.Card=FS47FreeformJobs::Restamp(P.Card,J.CaseTest<0?FS47FreeformJobs::ShownSuggested(Card):Card.SuggestedClock); // DAY-WORK-20261124: a saved card shows the hour it opens by (a case test its own)
    if(FS47FreeformJobs::Valid(Card)){J.Card=Card;J.bGenerated=true;}
   }
   if(!J.Id.IsEmpty()&&!Work.ContainsByPredicate([&](const FJob& X){return X.Id==J.Id;}))Work.Add(J);
  }
  Selected=FMath::Clamp(SafeInt(Saved,TEXT("selected")),-1,FMath::Max(-1,Work.Num()-1));AudioSourceIndex=FMath::Clamp(SafeInt(Saved,TEXT("audioSource")),0,1);
  AudioCursor=FMath::Clamp(SafeNum(Saved,TEXT("audioCursor")),0.,AudioSourceIndex==0?18.:8.);
  const auto F=S47J::Obj(Saved,TEXT("findings"));if(F)for(const auto& P:F->Values){FString T;if(P.Value->TryGetString(T))Findings.Add(FString(*P.Key),T);}
  const auto D=S47J::Obj(Saved,TEXT("findingDays"));if(D)for(const auto& P:D->Values){double N;if(P.Value&&P.Value->TryGetNumber(N)&&FMath::IsFinite(N)&&N>=1&&N<=36500&&FMath::FloorToDouble(N)==N)FindingDays.Add(FString(*P.Key),int32(N));}
  const auto U=S47J::Nums(Saved,TEXT("upgrades"));for(int32 I=0;I<FMath::Min(3,U.Num());++I)Upgrades[I]=U[I]>0;
  if(SafeInt(Saved,TEXT("economyRevision"))<2&&Upgrades[1])
  {
   const int32 Paid=FMath::Min(80,Loan);Loan-=Paid;Cash+=80-Paid;Upgrades[1]=false;
   Feedback=TEXT("Reference comparison is included. Its former $80 charge has been credited, against the requisition first.");
  }
  const auto Q=S47J::Nums(Saved,TEXT("mysteries"));for(int32 I=0;I<FMath::Min(3,Q.Num());++I)MysterySteps[I]=FMath::Clamp(int32(Q[I]),0,3);
  SavedAngles=S47J::Nums(Saved,TEXT("angles"));bRestoreAngles=SavedAngles.Num()==108;
  if(bRestoreAngles)for(int32 I=0;I<108;++I)
  {
   const double V=SavedAngles[I];const bool Elevation=I%2==1;
   if(!FMath::IsFinite(V)||V<(Elevation?-5.:-360.)||V>(Elevation?90.:720.)){bRestoreAngles=false;break;}
  }
  if(!SavedAngles.IsEmpty()&&!bRestoreAngles)
  {
   SavedAngles.Reset();Settle=0;bCrossRunning=false;
   if(FJob* Current=Job())
   {
    if(Current->Stage==EJobStage::Pointed||Current->Stage==EJobStage::Integrating){UnfitCaseRelay(*Current);Current->Stage=EJobStage::New;Current->Elapsed=0;}
    if(Current->Phenomenon==TEXT("wrong_source")&&Current->bControl&&Current->ControlAt<8){Current->bControl=false;Current->ControlAt=0;Current->BeamAz.Reset();Current->BeamEl.Reset();Current->BeamAmplitude.Reset();Current->bBeamVerified=false;}
   }
   Feedback=TEXT("Invalid saved encoder data was discarded. Retained papers are safe; command fresh pointing before resuming unfinished measurements.");
  }
 }
 Cases.Load(S47J::Obj(Saved,TEXT("cases")),JobSeed);
 FillOlderPieces(); // CASES-WARD-20261124 (review 24 Nov): an older save's kept traces as pieces, with their lines
 // Tom, 13 November: the repeat test is withdrawn. An older save's repeat job not yet recording goes, as a cancelled plan does
 // (CancelCaseJob) but without a word; one already recorded is ordinary work now, paid as routine. A registered one stays as it was.
 for(int32 I=Work.Num()-1;I>=0;--I)
 {
  FJob& J=Work[I];if(J.CaseTest<0||J.bCaseRecorded||FS47FreeformCases::Offered(J.CaseLine,J.CaseTest))continue;
  if(J.Stage<=EJobStage::Pointed)
  {
   if(Selected==I){Settle=0;bCrossRunning=false;}
   Work.RemoveAt(I);if(Selected>I)--Selected;else if(Selected==I)Selected=Work.IsEmpty()?-1:FMath::Max(0,Work.IndexOfByPredicate([](const FJob& X){return X.Stage!=EJobStage::Filed;}));
   continue;
  }
  J.CaseLine=J.CaseTest=-1;
  FString& Card=J.Card.Receiver.Card;const int32 Body=Card.StartsWith(TEXT("CASE TEST / "))?Card.Find(TEXT("\n\n")):INDEX_NONE;
  if(Body!=INDEX_NONE)Card=Card.Mid(Body+2);
 }
 LapseExpiredReferences();
 // CASES-OPS-20261109: result sheets still on the printer (QueueResultSheet); an older save has none and prints none.
 CaseSheets.Reset();BoardLine=FreshLine=FreshTest=-1;bCaseDetails=false;BoardPick=BoardPickLine=-1;
 for(const auto& V:S47J::Arr(Saved,TEXT("caseSheets")))
 {
  if(!V||V->Type!=EJson::Object)continue;const auto O=V->AsObject();
  FResultSheet Sh;Sh.Line=SafeInt(O,TEXT("line"),-1);Sh.Test=SafeInt(O,TEXT("test"),-1);Sh.Day=FMath::Clamp(SafeInt(O,TEXT("day")),1,36500);
  Sh.Feed=FMath::Clamp(SafeNum(O,TEXT("feed")),0.,PrinterSeconds);Sh.Job=S47J::Str(O,TEXT("job"));Sh.Stamp=S47J::Str(O,TEXT("stamp"));Sh.Page=S47J::Str(O,TEXT("page"));
  const bool bSlip=IsBearingSlip(Sh)&&Sh.Line==-1&&Sh.Test==-1; // LOOP-1-20261109: a bearing slip, of no case
  if((!bSlip&&(Sh.Line<0||Sh.Line>=FS47FreeformCases::CaseCount||Sh.Test<0||Sh.Test>=FS47FreeformCases::TestCount))||Sh.Page.IsEmpty()||Sh.Page.Len()>4000||CaseSheets.Num()>=8)continue;
  CaseSheets.Add(Sh);
 }
 LoadTelex(Saved); // TELEX-20261109: what is on the telex and in the tray
 LoadMinutes(Saved); // LOOP-3-20261109: the array's own log and what has been asked of it
 TakenCount=0;for(const auto& Kept:Findings)TakenCount+=Kept.Key.StartsWith(TEXT("taken-"))?1:0;
 // Older saves: an already retained discrepancy opens its case retroactively. The interval case waits for its registration at OPS
 // while a reviewed comparison is still unregistered (Tom, 9 November: FirstCaseHeld).
 for(const auto& F:Findings){const int32 Line=FS47FreeformCases::LineForFinding(F.Key);if(Line>=0&&!(Line==0&&FirstCaseHeld()))Cases.Open(Line,FMath::Max(1,FindingDays.FindRef(F.Key)),20*3600.);if(F.Key.StartsWith(TEXT("taken-"))||F.Key.StartsWith(TEXT("flood-room-")))Cases.RuleOutWind(Line);
  if(F.Key.StartsWith(TEXT("minute_yes_")))Cases.RuleOutWind(Line); // LOOP-3-20261109: the same minute on the array, out on the land
  // LOOP-WHOLE-20261109: a save from before OUT ON THE LAND: what it kept out there is the land's (leads moved from the visitors keep
  // their place; the trip camera, things moved and the road were never leads before). Once: a newer save has them already.
  if(Line==FS47FreeformCases::LandLine&&Cases.FromBeforeLand())Cases.AddLead(Line,F.Key,FMath::Max(1,FindingDays.FindRef(F.Key)),20*3600.);}
 for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)if(const auto* C=Cases.Get(Line);C&&C->Planned>=0)
 {
  // Field work has its own retained plan ID and deliberately creates no receiver job.
  const bool FieldPlan=C->bOpen&&!C->bConcluded&&!C->Results[C->Planned].bDone&&FS47FreeformCases::FieldCondition(CaseCondition(Line,C->Planned));
  if(!FieldPlan&&!Work.ContainsByPredicate([&](const FJob& J){return J.Id==C->PlannedJob&&J.CaseLine==Line&&J.CaseTest==C->Planned&&!J.bCaseRecorded;}))Cases.CancelPlan(Line);
 }
 if(FieldFocus>=0){const auto* Focus=Cases.Get(FieldFocus);if(!Focus||!Focus->bOpen||Focus->bConcluded)FieldFocus=-1;}
 // CASES-OPS-20261109: an older save's reel-deck case has its window from the review; the first original it came from says the clock
 // (SetReference keeps it only while no test has a result).
 if(const auto* First=Cases.Get(0);First&&First->bOpen&&First->RefDay==First->OpenDay&&First->RefClock==First->OpenClock)
  if(const FJob* Original=Work.FindByPredicate([](const FJob& J){return J.bAnomaly&&J.bAudioReviewed&&J.CaseTest<0&&!Specialized(J.Phenomenon)&&J.ReferenceClock>0;}))
   Cases.SetReference(0,NightOf(Original->ReferenceClock),FMath::Fmod(Original->ReferenceClock,86400.));
 AddDay(DayNumber);
 if(Tutorial>0)
 {
  int32 Index=Work.IndexOfByPredicate([this](const FJob& J){return J.Id==TutorialJobId&&J.CaseTest<0&&!J.bAnomaly;});
  if(Index==INDEX_NONE)Index=Work.IndexOfByPredicate([](const FJob& J){return J.CaseTest<0&&!J.bAnomaly&&J.Stage!=EJobStage::Filed;});
  if(Index==INDEX_NONE){Tutorial=0;TutorialJobId.Empty();}
  else {Selected=Index;TutorialJobId=Work[Index].Id;}
 }
 if(!Director)Director=MakeShared<FS47FreeformDirector>(M);
 if(!Field)Field=MakeShared<FS47FreeformWorld>(M);
 Field->Begin(S47J::Obj(Saved,TEXT("field")));
 if(!CaseField)CaseField=MakeShared<FS47CaseFieldTests>(M);CaseField->Load(S47J::Obj(Saved,TEXT("fieldTests")));
 LastServiceFeedback=Field->ServiceCompletions();CommandClicks=ServiceClicks=0;FeedbackEncoders.Reset();
 if(!AudioDesk)AudioDesk=FS47FreeformAudioDesk::Shared(M);AudioDesk->Begin();
 if(!Decor)Decor=MakeShared<FS47RoomDecor>(M);Decor->Begin(S47J::Obj(Saved,TEXT("decor")));
 if(!Taken)Taken=MakeShared<FS47Taken>(M);
 if(!Aftermath)Aftermath=MakeShared<FS47Aftermath>(M);Aftermath->Begin(S47J::Obj(Saved,TEXT("aftermath")));
 if(!FarmSite)FarmSite=MakeShared<FS47FarmSite>(M);FarmSite->Begin(S47J::Obj(Saved,TEXT("farmSite")));
 if(!Deputy)Deputy=MakeShared<FS47DeputyRound>(M);Deputy->Begin(S47J::Obj(Saved,TEXT("deputy")));
 if(!Gear)Gear=MakeShared<FS47LeftGear>(M);Gear->Begin(S47J::Obj(Saved,TEXT("gear")));
 Kit.Reset();for(const FString& Have:S47J::Strs(Saved,TEXT("kit")))if(FS47Openings::Def(Have))Kit.Add(Have);
 bFlashArmed=S47J::Bool(Saved,TEXT("camFlash"))&&Kit.Contains(TEXT("flash")); // CAMERA-UPGRADES-20261116: optional, absent = off
 if(M&&M->FieldCamera)M->FieldCamera->bFlashOn=bFlashArmed;
 BrokenTubes=TubesFrom(S47J::Nums(Saved,TEXT("brokenTubes"))); // N1110: optional, absent = none
 WornTubes=TubesFrom(S47J::Nums(Saved,TEXT("wornTubes")));WornTubes=WornTubes.Intersect(BrokenTubes); // PLAY-31-34 (14 Nov): optional, absent = none
 TubeWornDay=WornTubes.IsEmpty()?0:FMath::Clamp(S47J::Int(Saved,TEXT("tubeWornDay")),0,1000000);TubeRemarkDay=FMath::Clamp(S47J::Int(Saved,TEXT("tubeRemarkDay")),0,1000000);
 // DISCOVER-20261114: what has said itself once (optional, absent = nothing yet; an unknown key is dropped)
 DiscoveredSaid.Reset();for(const FString& Said:S47J::Strs(Saved,TEXT("discovered")))if(Said==TEXT("jars")||Said==TEXT("geiger")||Said==TEXT("first_voice")||Said==TEXT("flash"))DiscoveredSaid.Add(Said);
 PauseEasedNight=FMath::Clamp(S47J::Int(Saved,TEXT("pauseEased")),0,1000000);DiscoverIn=0;
 AgPullNight=FMath::Clamp(S47J::Int(Saved,TEXT("agendaPullNight")),0,1000000); // REVIEW4-20261125: the night a hand last took an original out (optional, an older save: 0)
 // REVIEW5-20261125: the hive's mind and the agenda's answered nights are process-wide, the one game's: only a real session (a world)
 // begins them; a self-test's throw-away session (FS47FreeformSession(nullptr)) leaves the live game's as they are
 if(M)
 {
  S47Hive::Begin(JobSeed,S47J::Obj(Saved,TEXT("hive"))); // HIVE-20261125: the hive's mind ("hive", optional; a new game, an older save: a fresh one from the seed)
  TArray<int32> Answered;for(const double A:S47J::Nums(Saved,TEXT("agendaAnswered")))if(FMath::IsFinite(A)&&A>=1&&A<=1000000)Answered.Add(int32(A));
  S47AlienAgenda::SetAnswered(Answered); // REVIEW5-20261125: optional, absent (a new game, an older save) = none
 }
 if(!Places)Places=MakeShared<FS47Places>(M);Places->Begin(S47J::Obj(Saved,TEXT("places")));
 if(!EventPlaces)EventPlaces=MakeShared<FS47EventPlaces>(M);EventPlaces->Begin(S47J::Obj(Saved,TEXT("eventPlaces")));
 if(S47StrikeField::On()){if(!StrikeField)StrikeField=MakeShared<FS47StrikeField>(M);StrikeField->Begin(S47J::Obj(Saved,TEXT("strike")));} // STRIKE-FIELD-20261116 (optional, absent = nothing struck yet)
 if(!Balloon)Balloon=MakeShared<FS47Balloon>(M);Balloon->Begin(S47J::Obj(Saved,TEXT("balloon"))); // D48-20261110 (after Places: it stands where the place does)
 {if(!Predecessor)Predecessor=MakeShared<FS47Predecessor>(M);Predecessor->Begin(S47J::Obj(Saved,TEXT("predecessor")),Saved.IsValid(),DayNumber,WorldClock);} // N-29: the clock drops a task past its time
 if(!Tips)Tips=MakeShared<FS47RadioTips>(M);Tips->Begin(S47J::Obj(Saved,TEXT("tips")));
 if(!TownUse)TownUse=MakeShared<FS47TownUse>(M);TownUse->Begin(S47J::Obj(Saved,TEXT("townUse")));
 if(!TownSites)TownSites=MakeShared<FS47TownSites>(M);TownSites->Begin();
 if(M&&M->Web)S47TownMap::BeginAll(M->Web); // PCG-CALICHE-20261123: places from Config/TownMap (s47.townmap.Enable, 0 = the town as before; no existing building changes)
 S47PropsReuse::Begin(M); // PROPS-REUSE-20261113: the lanterns, cups, packs and ashtrays where people live and work (s47.look.PropsReuse)
 if(!Townsfolk)Townsfolk=MakeShared<FS47Townsfolk>(M);Townsfolk->Begin(S47J::Obj(Saved,TEXT("townsfolk")));
 if(!Visitors)Visitors=MakeShared<FS47Visitors>(M);Visitors->Begin(S47J::Obj(Saved,TEXT("visitors")));
 if(!MotelNight)MotelNight=MakeShared<FS47MotelNight>(M);MotelNight->Begin(S47J::Obj(Saved,TEXT("motelNight")));
 if(!TruckLamp)TruckLamp=MakeShared<FS47TruckLamp>(M);
 if(!WorkLights)WorkLights=MakeShared<FS47WorkLights>(M);WorkLights->Begin(); // ECON-FOLLOW-20261122 (the switch starts off)
 if(!Outfit)Outfit=MakeShared<FS47Outfit>(M);Outfit->Begin(S47J::Obj(Saved,TEXT("outfit")));
 if(!YardAlarm)YardAlarm=MakeShared<FS47YardAlarm>(M);YardAlarm->Begin(S47J::Obj(Saved,TEXT("alarm")));
 if(!Care)Care=MakeShared<FS47TruckCare>(M);Care->Begin(S47J::Obj(Saved,TEXT("care")));
 if(!TripCamera)TripCamera=MakeShared<FS47TripCamera>(M);TripCamera->Begin(S47J::Obj(Saved,TEXT("tripCamera")));
 if(!TrailCamera)TrailCamera=MakeShared<FS47TrailCamera>(M);TrailCamera->Begin(S47J::Obj(Saved,TEXT("trailCamera"))); // TRAIL-CAM-20261114 (absent in an older save: none out)
 if(!Round)Round=MakeShared<FS47DayRound>(M);Round->Begin(S47J::Obj(Saved,TEXT("round")));
 if(!RoadCar)RoadCar=MakeShared<FS47RoadsideCar>(M);RoadCar->Begin(S47J::Obj(Saved,TEXT("roadCar")));
 if(!Happenings)Happenings=MakeShared<FS47Happenings>(M);Happenings->Begin(S47J::Obj(Saved,TEXT("happenings")));
 if(!WeekCase)WeekCase=MakeShared<FS47WeekCase>(M);WeekCase->Begin(S47J::Obj(Saved,TEXT("weekCase")));
 if(!WeekPost)WeekPost=MakeShared<FS47WeekCasePost>(M);WeekPost->Begin(S47J::Obj(Saved,TEXT("weekPost")));
 if(!WeekChurch)WeekChurch=MakeShared<FS47WeekCaseChurch>(M);WeekChurch->Begin(S47J::Obj(Saved,TEXT("weekChurch"))); // PLAN-CHECK-3
 if(!WeekField)WeekField=MakeShared<FS47WeekCaseField>(M);WeekField->Begin(S47J::Obj(Saved,TEXT("weekField"))); // WEEK4-CASE-20261202
 if(!Scripts)Scripts=MakeShared<FS47ScriptPlayer>(M);Scripts->Begin(S47J::Obj(Saved,TEXT("scripts")));
 if(!NightLog)NightLog=MakeShared<FS47NightLog>(M);NightLog->Begin(S47J::Obj(Saved,TEXT("nightLog")));
 if(!Tape)Tape=MakeShared<FS47Tape>(M);Tape->Begin(S47J::Obj(Saved,TEXT("tape")));
 if(!PinBoard)PinBoard=MakeShared<FS47PinBoard>(M);PinBoard->Begin(S47J::Obj(Saved,TEXT("pinBoard")));
 if(!Enlarger)Enlarger=MakeShared<FS47Enlarger>(M);
 if(!Darkroom)Darkroom=MakeShared<FS47Darkroom>(M);Darkroom->Begin(S47J::Obj(Saved,TEXT("darkroom"))); // D45-20261110
 if(!WardReport)WardReport=MakeShared<FS47WardReport>(M);WardReport->Begin(S47J::Obj(Saved,TEXT("wardReport")));
 if(!SkyAnswer)SkyAnswer=MakeShared<FS47Answer>(M);SkyAnswer->Begin(S47J::Obj(Saved,TEXT("answer")));
 if(!Weather)Weather=MakeShared<FS47WeatherLive>(M);Weather->Stop();
 if(!Fatigue)Fatigue=MakeShared<FS47Fatigue>(M);Fatigue->Begin(S47J::Obj(Saved,TEXT("fatigue")));
 if(!SaroRoom)SaroRoom=MakeShared<FS47SaroRoomThings>(M); // STORY-OUT-20261123: begun by US47Flow::StartGame with the case's routine
 if(!Handling)Handling=MakeShared<FS47Handling>(M);Handling->Begin(Saved); // VISIBLE-GEAR-20261114: the mug where it was left ("mugAt"), the ashtray
 if(!Cot)Cot=MakeShared<FS47SaroCot>(M);Cot->Begin();
 if(!Hide)Hide=MakeShared<FS47Hide>(M);Hide->Begin(); // N1110
 if(!Attention)Attention=MakeShared<FS47Attention>(M);Attention->Begin(S47J::Obj(Saved,TEXT("attention"))); // N1110
 if(!DoorLoop)DoorLoop=MakeShared<FS47DoorLoop>(M);DoorLoop->Begin(); // N1110 (N1110-6)
 if(!Mail)Mail=MakeShared<FS47Mail>(M);Mail->Begin(S47J::Obj(Saved,TEXT("mail")),Saved.IsValid());
 if(!SaroKnows)SaroKnows=MakeShared<FS47SaroKnows>(M);SaroKnows->Begin(S47J::Obj(Saved,TEXT("saroKnows"))); // SARO-KNOWS-20261114
 if(!FarmNight)FarmNight=MakeShared<FS47FarmNight>(M);
 if(!HouseDoors)HouseDoors=MakeShared<FS47FarmHouseDoors>(M);HouseDoors->Begin(S47J::Obj(Saved,TEXT("houseDoors")));
 if(!IndoorDread)IndoorDread=MakeShared<FS47IndoorDread>(M);IndoorDread->Begin(S47J::Obj(Saved,TEXT("indoorDread")));
 Director->Begin(S47J::Obj(Saved,TEXT("director")));
 FS47FieldTicker::Load(S47J::Obj(Saved,TEXT("fieldTicker")));
 FS47HiveFieldManifest::Load(S47J::Obj(Saved,TEXT("hiveManifest")));
 LoadDossier(Saved); // EVIDENCE-DOSSIER: "dossier"; a save from before is rebuilt from its findings and the Director's photograph claims
 LoadDirection(Saved); // LOOP-DIRECTION-20261120: "floorTraces" (absent: none)
 IngestedObservations=0;IngestObservations();
 if(M&&M->Story){M->Story->SetClock(FMath::Fmod(WorldClock,86400.));M->Story->Rx.bPowered=true;}
 StepTutorial();ClearCompletedSelection();
 UpdateMysteries();
 // SAVE-SAFETY-20261116: what a save at once would not write back is what this build does not know; every Save puts it back
 UnknownSaved.Reset();
 if(Saved.IsValid()){UnknownSaved=S47Saves::UnknownFields(Saved,KnownSaveKeys());if(UnknownSaved.Num())UE_LOG(LogTemp,Display,TEXT("S47: freeform: %d saved fields this build does not know are kept"),UnknownSaved.Num());}
 UE_LOG(LogTemp,Display,TEXT("S47: freeform calendar: day %d is %s (%s)"),DayNumber,*S47Game::DateLine(Date()),bOldCalendar?TEXT("a game begun on 13 April keeps that calendar"):TEXT("began 28 April"));
}
FDateTime FS47FreeformSession::DateOfDay(int32 ShiftDay)const{return S47Game::GameDate(true,ShiftDay,0,bOldCalendar);}
void FS47FreeformSession::Stop()
{
 LiveCapture.Reset();TapeCapture.Reset();CaptureStartStage=0;bAudioPlaying=false;bTransportRun=false;
 if(BasisEar.Session==this)BasisEar=FBasisEar();
 if(KeptEar.Session==this)KeptEar=FKeptEar();
 S47SignalInstrument::Unheard();S47SignalInstrument::TakeMonitor();{double S=1.,N=1.;S47SignalKept::TakeTape(S,N);}
 S47AlienKinds::Hush(TEXT("take"));S47AlienKinds::Hush(TEXT("reel")); // D48-20261110
 StopEquipmentFeedback();StopPrinterFeedback();FeedbackEncoders.Reset();
 if(!IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(M)&&!M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed)&&IsValid(M->Audio)){M->Audio->ReceiverMonitorOff();M->Audio->ReceiverRecordingOff();if(RxSearch)RxSearch->Off(M->Audio);if(NumbersRx){NumbersRx->Off(M->Audio);NumbersRx.Reset();}}
 // UObject purge may destroy the scene before this plain C++ session is released.
 const bool bCanRestore=!IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(M)&&!M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed)&&IsValid(M->Story)&&IsValid(M->Web);
 if(bCanRestore&&bPowerApplied&&!bLastPower)M->Story->ApplyFeederPower(false);
 bPowerApplied=false;bLightsBackOwed=false;
 if(CaseField)CaseField->Stop();
 StopSopCard();StopTelex();
 if(Director)Director->Stop();
 FS47FieldTicker::CancelForTest();
 FS47HiveFieldManifest::CancelForTest();
 if(AudioDesk)AudioDesk->Stop();if(Decor)Decor->Stop();if(IndoorDread)IndoorDread->Stop();if(Taken)Taken->Stop();if(Aftermath)Aftermath->Stop();if(Deputy)Deputy->Stop();if(Gear)Gear->Stop();if(Places)Places->Stop();if(StrikeField)StrikeField->Stop();if(Balloon)Balloon->Stop();if(Predecessor)Predecessor->Stop();if(TruckLamp)TruckLamp->Stop();if(WorkLights)WorkLights->Stop();if(YardAlarm)YardAlarm->Stop();if(TripCamera)TripCamera->Stop();if(TrailCamera)TrailCamera->Stop();if(RoadCar)RoadCar->Stop();if(FarmSite)FarmSite->Stop();if(FarmNight)FarmNight->Stop();if(HouseDoors)HouseDoors->Stop();if(Field)Field->Stop();
 if(Happenings)Happenings->Stop();
 if(bCanRestore)S47RoadAnchors::StopStartMirror(TEXT("Freeform stopped")); // N-42: the pale one behind the truck and its glow put away (WeekCase::Step no longer runs)
 if(WeekCase)WeekCase->Stop();
 if(WeekPost)WeekPost->Stop();
 if(WeekChurch)WeekChurch->Stop();
 if(WeekField)WeekField->Stop();
 if(Scripts&&bCanRestore)Scripts->Stop();
 // CRIT6-20261109: the cab's controller is in the world, which the purge may already have taken.
 if(Outfit&&bCanRestore)Outfit->Stop();
 if(bCanRestore){if(TownUse)TownUse->Stop();if(TownSites)TownSites->Stop();S47PropsReuse::Stop(M);}
 // At exit or in the purge the town's figures may already be gone: only the plain list of who is away is cleared then.
 if(Townsfolk){if(bCanRestore)Townsfolk->Stop();else Townsfolk->ResetAway();}
 if(Visitors&&bCanRestore)Visitors->Stop();
 if(NightLog)NightLog->Stop();
 if(Tape)Tape->Stop();
 if(PinBoard)PinBoard->Stop();
 if(Darkroom)Darkroom->Stop(); // D45-20261110: white light back for Story or the next case (it checks the world itself)
 if(WardReport)WardReport->Stop();
 if(SkyAnswer)SkyAnswer->Stop();
 if(bCanRestore&&Weather)Weather->Stop(true);else S47Weather::Live().bOn=false; // REVIEW5-20261125: (true) the rain's component goes here, with the world, not in the destructor
 if(bCanRestore&&Fatigue)Fatigue->Stop();
 if(bCanRestore&&Handling)Handling->Stop();
 if(bCanRestore&&Cot)Cot->Stop();
 if(Hide)Hide->Stop(); // N1110: out from under the table
 if(Attention)Attention->Stop(); // N1110
 if(DoorLoop&&bCanRestore)DoorLoop->Stop(); // N1110 (N1110-6): the lights and the eye as they were
 if(Mail)Mail->Stop();
 if(SaroKnows)SaroKnows->Stop(); // SARO-KNOWS-20261114
 TerminalView.Reset();ActiveTerminal=-1;
 if(bCanRestore){M->Web->SetWorkMotionPaused(false);if(bActive)M->Web->SetPrinterPaper(-1.f);}
 bActive=bTelemetry=bAudioOpen=bAudioPlaying=bRecovering=false;++RecoveryEpoch;
}
bool FS47FreeformSession::Held() const
{
 // DIRECTOR-MODE-01: the director's free camera holds the night as an open panel does (its clock stands; S47DirectorCam.h).
 // Step 5: and so does a paused director preview (FS47ScriptPlayer::SetPaused; s47.director.Transport 0: never paused).
 return !bActive||bDead||bRecovering||!M||M->Mode!=US47Main::EMode::Play||M->bPausedByMenu||(M->ModalOpen()&&!TerminalOnGlass()&&!bTapePanel)||(M->World&&M->World->bBusy)||S47DirectorCam::On(M)||FS47DevWaves::On(M) // (and the F10 wave shooter, a dev toy: S47DevWaves.h)
  ||FS47ScriptPlayer::PausedIn(M);
}
bool FS47FreeformSession::ArrayMotionHeld() const
{
 return !bActive||bDead||bRecovering||!M||M->bPausedByMenu||(M->World&&M->World->bBusy)||(M->ModalOpen()&&!bTelemetry&&!TerminalOnGlass())||!HasPower();
}
bool FS47FreeformSession::HasPower() const
{
 // Closed: the county line is open at the meter (FS47Predecessor::Close). Only a fuelled generator runs anything.
 if(Predecessor&&Predecessor->StationClosed())return Field&&Field->HasBackupPower();
 return (!bPowerFault&&!SkyMainsOut())||(Field&&Field->HasBackupPower());
}
// FIX-20261110 (Tom, point 2): the mains under a passage. See SkyCutBegin in the header.
void FS47FreeformSession::SkyCutBegin(double Sag,double Out)
{
 if(!bActive||SkyCutLive()||bPowerFault||(Predecessor&&Predecessor->StationClosed()))return;
 SkySag=SkySagAll=FMath::Max(1.,Sag);SkyOut=FMath::Max(1.,Out);SkyDipAt=FMath::Min(2.,SkySag*.2);SkyDip=SkyDark=0;bSkyRode=false;SkyTold=0;
 UE_LOG(LogTemp,Display,TEXT("S47: sky cut: the feeder sags for %.0f s, then the mains are out for %.0f s"),SkySag,SkyOut);
}
float FS47FreeformSession::SkyLevel() const
{
 if(SkySag>0)return float(.18+.42*(1-SkySag/SkySagAll));
 return SkyOut>0?.45f:0.f;
}
void FS47FreeformSession::StepSky(double Dt)
{
 if(!SkyCutLive()||!M)return;
 const bool bAtSaro=M->Web&&M->Web->Area()==TEXT("saro")&&M->World&&M->World->Area==TEXT("saro");
 const bool bIn=bAtSaro&&S47SaroSave::InStation(M);
 const bool Backup=Field&&Field->HasBackupPower();
 auto Tell=[&](const TCHAR* Text,float Seconds){if(bAtSaro&&M->UI)M->UI->Toast(Text,Seconds);};
 // POWER-RESTORE-20261115 (Tom d74: «taklys på SARO ikke på likevel»): a dip that runs out by itself is over too. It used to be
 // left at a quarter with the tubes off (SkyDip already <= 0 when DipOver looked), and the mains' cut kept that as the room's state.
 auto EndDip=[&]{if(M->Web){M->Web->SetLightsScale(1.f,1.f);M->Web->SetTubes(true);}SkyDip=0;};
 auto DipOver=[&]{if(SkyDip>0)EndDip();SkyDip=0;};
 if(bPowerFault){DipOver();SkySag=SkyOut=0;return;} // an ordinary feeder fault on top of it: that one is the operator's to mend
 if(SkySag>0)
 {
  SkySag-=Dt;
  if(SkyDip>0){SkyDip-=Dt;if(SkyDip<=0)EndDip();}
  else if(!Backup&&SkySag>1.2&&(SkyDipAt-=Dt)<=0&&M->Web&&!(M->SaroNight&&M->SaroNight->Power&&M->SaroNight->Power->Out()))
  {
   // The room sags for a moment, as Story's dip after the relay does (AS47Story::LightsDip); the switches' own state is untouched.
   SkyDip=FMath::FRandRange(.16,.5);SkyDipAt=FMath::FRandRange(3.5,8.)*FMath::Clamp(SkySag/SkySagAll+.35,.4,1.);
   M->Web->SetLightsScale(.24f,.35f);M->Web->SetTubes(false);
   if(M->Audio&&bAtSaro){M->Audio->Sfx(TEXT("rack_switch"),FS47Sound{.Gain=bIn?.32f:.1f,.Rate=FMath::FRandRange(.7f,.9f)});M->Audio->Beep(52.f,float(SkyDip)+.25f,bIn?.05f:.02f,0.f,TEXT("sine"));}
   if(SkyTold==0){SkyTold=1;Tell(bIn?TEXT("The lamps dip and come back. On the rack the line-voltage needle is sagging, and there is not a cloud out there."):TEXT("The station's lamps dip and come back. Not a cloud in the sky."),6);}
   else if(SkyTold==1&&SkySag<SkySagAll*.55)
   {
    SkyTold=2;
    Tell(HasKit(TEXT("transfer"))?TEXT("Again, and deeper. The feeder is going. The transfer switch in the service bay will throw the standby generator in, if it has fuel.")
     :TEXT("Again, and deeper. The feeder is going. The standby generator is outside, behind the control room."),7);
   }
  }
  if(SkySag<=0)
  {
   SkySag=0;DipOver();
   const int32 Thrown=Backup||!Field?-1:Field->SkyTransfer();
   const bool Up=Field&&Field->HasBackupPower();bSkyRode=Up;SkyDark=0;
   if(M->Audio&&bAtSaro&&!Up){M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=.5f,.Rate=.7f});M->Audio->Beep(110.f,.7f,.05f,0.f,TEXT("sine"));}
   Tell(Thrown==1?TEXT("The mains drop out. Down in the service bay the transfer switch clunks over, and behind the control room the standby generator coughs and takes the load.")
    :Thrown==0?TEXT("The mains drop out. The transfer switch clunks over and the standby generator turns and does not catch: no fuel for it. Every lamp in the station is out.")
    :Up?TEXT("The mains drop out. The standby generator takes the load: the lamps dip once and hold, and the line recorder goes on writing.")
    :TEXT("Every lamp in the station goes out at once. No storm, no fault bell. The mains are just gone."),8);
   UE_LOG(LogTemp,Display,TEXT("S47: sky cut: mains out for %.0f s, standby %s"),SkyOut,Up?TEXT("carrying the station"):Thrown==0?TEXT("dry"):TEXT("not running"));
  }
  return;
 }
 SkyOut-=Dt;if(!Backup)SkyDark+=Dt;else if(SkyDark<12)bSkyRode=true;
 if(SkyOut<=0)
 {
  SkyOut=0;
  if(M->Audio&&bAtSaro)for(int32 K=0;K<3;++K)M->Audio->Sfx(TEXT("rack_switch"),FS47Sound{.Gain=bIn?.4f:.12f,.Rate=.8f+.1f*K,.When=.22f*K});
  {
   // FIX10-10: the mains try to come back and the feeder's protection locks out. An ordinary feeder fault from here: the remote
   // feeder (ff:feeder, road) is mended as any other, the generator carries the station meanwhile, and the county crew gets to it in the end.
   SetPowerFault(true);SkyFaultUntil=WorldClock+SkyFaultMinutes*60;
   // POWER-CHOICE-20261112: the mains the sabotage took (FS47Attention): the same lockout, said as what it is, with the night's choice in it.
   if(Attention&&Attention->Sabotage()==FS47Attention::ESab::Mains)
    Tell(Backup?TEXT("Relays clatter through the rack, catch and drop out again: the feeder has locked out, and the protection names no fault. No storm, no load. Something was done to it out at the remote feeder on the county road. The standby generator carries the station, loud, for as long as its tank lasts.")
     :TEXT("Relays clatter through the rack, catch and drop out again. The feeder has locked out and the protection names no fault: no storm, no load. Something was done to it out at the remote feeder on the county road. Mend it out there in the dark, or start the loud standby generator behind the control room."),9);
   else Tell(Backup?TEXT("Relays clatter through the rack, catch and drop out again: the feeder has locked out. The standby generator carries the station on its tank; the remote feeder out on the county road needs mending.")
    :TEXT("Relays clatter through the rack, catch and drop out again. The feeder has locked out and the station stays dark. Mend the remote feeder on the county road, or start the standby generator behind the control room."),9);
   UE_LOG(LogTemp,Display,TEXT("S47: sky cut: the feeder locks out (dark for %.0f s, standby %s); the county restores it at clock %.0f"),SkyDark,Backup?TEXT("running"):TEXT("off"),SkyFaultUntil);
  }
 }
}
bool FS47FreeformSession::RequirePower()
{
 if(HasPower())return true;
 bAudioPlaying=false;Feedback=TEXT("No power to this instrument. Restore the feeder or transfer to the fuelled generator. Retained papers can still be read.");Changed(Feedback);return false;
}
bool FS47FreeformSession::GeneratorCaseRecording() const
{
 return Work.ContainsByPredicate([](const FJob& J){return J.Stage==EJobStage::Integrating&&J.CaseTest>=0&&J.bCaseValid&&CaseCondition(J.CaseLine,J.CaseTest)==ECaseCondition::Generator;});
}
bool FS47FreeformSession::TubeWatched() const
{
 return M&&M->Player&&US47Audio::InControlRoom(S47Three::ToThree(M->Player->EyeUE()));
}
void FS47FreeformSession::AddDay(int32 Number)
{
 // PLAY-31-34 (14 Nov): the day shift puts in new tubes for those that burned out of age before this 08:00 (every way the day turns
 // comes through here: the clock, a rest, a wait); a tube put out by sabotage stays out until a pair from the store.
 // REVIEW (14 Nov): not in front of the player: with him in the control room it waits until he is out (Step)
 if(const int32 Back=DayShiftTubes(Number,TubeWatched()))UE_LOG(LogTemp,Display,TEXT("S47: day shift replaced %d burned-out ceiling tube%s for day %d"),Back,Back==1?TEXT(""):TEXT("s"),Number);
 if(Work.ContainsByPredicate([&](const FJob& J){return J.Day==Number;}))return;
 // DAY-WORK-MORE-20261125 (s47.loop.DayWorkMore): from day 2 the day's day surveys after its three cards (5 to 7 in all), each knowing how many
 const TArray<FS47FreeformJobs::FCard> Deck=FS47FreeformJobs::GenerateWith(JobSeed,Number,DayWorkMoreLive());
 for(const auto& Card:Deck){FJob J;J.Id=FString::Printf(TEXT("FF-D%04d-J%d"),Number,Card.Slot+1);J.Day=Number;J.Slot=Card.Slot;J.Source=Card.Source;J.Card=Card;J.bGenerated=true;J.DayCards=Deck.Num();Work.Add(J);}
 if(Deck.Num()>FS47FreeformJobs::DailyCount)UE_LOG(LogTemp,Display,TEXT("S47: day %d has %d cards (%d day surveys from %s)"),Number,Deck.Num(),Deck.Num()-FS47FreeformJobs::DailyCount,*FS47FreeformCases::Clock(FS47FreeformJobs::OpensAt(Deck[FS47FreeformJobs::DailyCount])));
}
void FS47FreeformSession::LapseExpiredReferences()
{
 for(int32 I=Work.Num()-1;I>=0;--I)
 {
  const FJob& Card=Work[I];
  if(!DayThreePair(Card)||Card.Stage>EJobStage::Pointed||Card.Elapsed>0||!Card.OriginalPage.IsEmpty())continue;
  if(ReferenceWindow(WorldClock,Card.Id==NightReferenceId))continue;
  if(Selected==I){Selected=-1;Settle=0;bCrossRunning=false;}
  else if(Selected>I)--Selected;
  Work.RemoveAt(I);
 }
}
int32 FS47FreeformSession::LapseUntakenCards()
{
 LapseExpiredReferences();
 // CHAIN-5-20261109: a card nobody began (still New, nothing recorded) does not wait for ever: at the turn of the day it falls away.
 // Kept: case tests (a planned test stays until recorded), the training card, cards begun, paid or already worked, and today's cards.
 // It leaves no mark on Ward's count: she counts filed work and its quality, and a card that lapses was never filed (not taken, not wrong).
 // REVIEW-20261113 (the HUD and OPS said a card missed at 23:30 or 04:00 "waits for the next night", and it was gone at 08:00):
 // DECISIONS, the night watch, «det venter fra 04:00 til neste natt». So an evening's card (from day 2) gets that one more night: it
 // lapses at the second turn of the day after its own, once its next window has shut too. The first day's cards lapse as before.
 if(!RulesLive()||Tutorial>0)return 0;
 const FString Was=Work.IsValidIndex(Selected)?Work[Selected].Id:FString();
 const int32 Gone=Work.RemoveAll([this](const FJob& J){return J.bGenerated&&J.CaseTest<0&&!J.bCaseRecorded&&!TrainingCard(J)&&J.Day<DayNumber-(J.Day>=2||DaySurveyCard(J)?1:0)&&J.Stage==EJobStage::New&&J.Elapsed<=0&&!J.bPaid&&!J.bPrinted&&J.OriginalPage.IsEmpty();});
 if(Gone<=0)return 0;
 const int32 Now=Work.IndexOfByPredicate([&Was](const FJob& J){return J.Id==Was;});
 Selected=Now>=0?Now:FMath::Max(0,Work.IndexOfByPredicate([](const FJob& J){return J.Stage!=EJobStage::Filed;}));
 UE_LOG(LogTemp,Display,TEXT("S47: %d untaken cards lapsed at the turn of the day"),Gone);
 return Gone;
}
FS47FreeformSession::FJob* FS47FreeformSession::Job(){return Work.IsValidIndex(Selected)?&Work[Selected]:nullptr;}
const FS47FreeformSession::FJob* FS47FreeformSession::CurrentJob()const{return Work.IsValidIndex(Selected)?&Work[Selected]:nullptr;}
FS47Profile FS47FreeformSession::Profile(int32 Source){return FS47Observing::Runs()[FMath::Clamp(Source,0,3)].P;}
FS47Profile FS47FreeformSession::EffectiveProfile(const FJob& J)const{return J.bGenerated?J.Card.Receiver:Profile(J.Source);}
const FS47Profile* FS47FreeformSession::ConsoleProfile()const
{
 if(!Active()||!CurrentJob())return nullptr;
 static FS47Profile P;P=EffectiveProfile(*CurrentJob());return &P;
}
double FS47FreeformSession::TargetAz()const{if(const FJob* J=CurrentJob()){auto P=EffectiveProfile(*J);return(P.Az[0]+P.Az[1])/2+(J->CaseTest>=0&&CaseCondition(J->CaseLine,J->CaseTest)==ECaseCondition::OffSource?FS47FreeformCases::OffSourceDegrees:0);}return 0;}
double FS47FreeformSession::TargetEl()const{return CurrentJob()?(CurrentJob()->bGenerated?CurrentJob()->Card.El:FS47Observing::Runs()[CurrentJob()->Source].El):25;}
double FS47FreeformSession::SourceSeconds()const{return CurrentJob()?(CurrentJob()->bGenerated?CurrentJob()->Card.Seconds:FS47Observing::Runs()[CurrentJob()->Source].Seconds):18;}
FString FS47FreeformSession::Reference(const FJob& J)const{return TEXT("SARO / ")+J.Id;}
FString FS47FreeformSession::JobLine(const FJob& J)const
{
 return FString::Printf(TEXT("D%02d / %s / %s / %s%s%s"),J.Day,*J.Id,FS47Observing::Runs()[J.Source].Source,*StageText(J.Stage),J.bAnomaly?TEXT(" / INVESTIGATE"):TEXT(""),J.CaseTest>=0?*(TEXT(" / CASE TEST: ")+CaseTestName(J.CaseLine,J.CaseTest).ToUpper()):TEXT(""));
}
int32 FS47FreeformSession::AvailableDishCount()const
{
 int32 Count=0;if(M&&M->Web)for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishRemoteAvailable(I))++Count;
 return Count;
}
int32 FS47FreeformSession::ArrayUpCount()const
{
 // D45-20261110: one count wherever the station goal is shown (the goal line, OPS, the notebook, the toasts)
 if(M&&M->Web&&M->Web->DishCount()>0)return AvailableDishCount();
 return Field&&Field->ArrayWear().bActive?27-Field->ArrayWear().DownCount():27;
}
double FS47FreeformSession::MeasurementRateForCount(int32 Count)
{
 // Gameplay balance from available antenna pairs, not a full radiometer simulation.
 const int32 N=FMath::Clamp(Count,0,27);
 return N<24?0.:double(N*(N-1))/(27.*26.);
}
bool FS47FreeformSession::ArrayBlocked()const{return AvailableDishCount()<(Field&&Field->ArrayWear().bActive?FS47ArrayWear::MinDishes:24);}
double FS47FreeformSession::ArrayMeasurementRate()const{return Field&&Field->ArrayWear().bActive?FS47ArrayWear::RateForCount(AvailableDishCount()):MeasurementRateForCount(AvailableDishCount());}
double FS47FreeformSession::ReceiverReception()const
{
 if(!CurrentJob()||!M||!M->Web||!HasPower())return 0;
 double Sum=0;const double Az=TargetAz(),El=TargetEl();
 for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishRemoteAvailable(I))
 {
  const double AzError=FMath::FindDeltaAngleDegrees(M->Web->DishAz(I),Az);
  const double ElError=M->Web->DishEl(I)-El;
  Sum+=FMath::Exp(-FMath::Square(AzError/.35)-FMath::Square(ElError/.5));
 }
 // A commanded bearing is not an encoder measurement. Let a moving/settling
 // array reveal the source gradually, without changing acquisition requirements.
 // A worn array sounds thin rather than silent; a whole one is unchanged.
 const double Reception=Field&&Field->ArrayWear().bActive?FMath::Sqrt(FMath::Clamp(Sum/27.,0.,1.)):FMath::Clamp(Sum/27.,0.,1.);
 return PointReady()?Reception*(.25+.75*FMath::Clamp(Settle,0.,1.)):FMath::Min(.6,Reception);
}
// D45-20261110 (Tom: the target does not show on the receiver until the array has locked): what the receiver shows and plays of the
// source while the array comes round. Before pointing a trace of it in the side lobes; while slewing it grows with how close the
// dishes are (a beam of some degrees, not the recording's narrow one); on target it rises with the settle. Picture and sound only.
double FS47FreeformSession::ReceiverApproach()const
{
 const FJob* J=CurrentJob();if(!J||!M||!M->Web||!HasPower())return 0;
 if(J->Stage==EJobStage::New)return .12;
 if(PointReady())return FMath::Lerp(.8,1.,FMath::Clamp(Settle,0.,1.));
 double Sum=0;int32 N=0;const double Az=TargetAz(),El=TargetEl();
 for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishRemoteAvailable(I))
 {++N;const double E=FMath::Sqrt(FMath::Square(FMath::FindDeltaAngleDegrees(M->Web->DishAz(I),Az))+FMath::Square(M->Web->DishEl(I)-El));Sum+=FMath::Exp(-FMath::Square(E/6.));}
 return FMath::Clamp(.12+.68*(N?Sum/N:0.),0.,.8);
}
double FS47FreeformSession::ArrayErrorDeg()const
{
 if(!CurrentJob()||!M||!M->Web)return 0;
 double Worst=0;const double Az=TargetAz(),El=TargetEl();
 for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishRemoteAvailable(I))Worst=FMath::Max(Worst,FMath::Max(FMath::Abs(FMath::FindDeltaAngleDegrees(M->Web->DishAz(I),Az)),FMath::Abs(M->Web->DishEl(I)-El)));
 return Worst;
}
FString FS47FreeformSession::ArrayMeasurementStatus()const
{
 const int32 N=AvailableDishCount();const bool Worn=Field&&Field->ArrayWear().bActive;const int32 Least=Worn?FS47ArrayWear::MinDishes:24;
 // (RX-LOOK gjennomgang 14 Nov: the receiver's prompt says this while the array is blocked; its numbers by the glass's formatter)
 // R8A-20261117 (the terminal critic: «restore the outer branches» named nothing to go to): worn names the branch next in the order
 FString State;
 if(N<Least)State=FString::Printf(TEXT("BLOCKED: inspect ARRAY (left PC); need %s"),*S47RxLook::Num(double(Least)));
 else if(N>=27)State=TEXT("FULL RATE");
 else if(const auto* Next=Worn&&Field->ArrayWear().DownCount()>0?Field->ArrayWear().NextBranch():nullptr)State=FString::Printf(TEXT("WORN: repair the %s at %s"),*FString(Next->Title).ToLower(),Next->Junction);
 else State=TEXT("DEGRADED: repair restores rate");
 return FString::Printf(TEXT("ARRAY %s/27 / MEASUREMENT RATE %s%% / %s"),*S47RxLook::Num(double(N)),*S47RxLook::Num(100*ArrayMeasurementRate()),*State);
}
// R8A-20261117 (the terminal critic: S13 on the grid, S-13 beside it): ARRAY STATUS writes antenna ids as its grid does, S13
static FString R8aGridIds(FString Text)
{
 for(int32 I=Text.Len()-3;I>=0;--I)if(Text[I]==TEXT('S')&&Text[I+1]==TEXT('-')&&FChar::IsDigit(Text[I+2])&&(I==0||!FChar::IsAlpha(Text[I-1])))Text.RemoveAt(I+1);
 return Text;
}
FString FS47FreeformSession::TrackingArrayLine()const
{
 // R8A-20261117: ArrayMeasurementStatus's figures on one short line for TRACKING's state box; blocked says so, the fix is ARRAY's
 const int32 N=AvailableDishCount();const int32 Least=Field&&Field->ArrayWear().bActive?FS47ArrayWear::MinDishes:24;
 return FString::Printf(TEXT("%s/27 ANTENNAS / %s%% RATE%s"),*S47RxLook::Num(double(N)),*S47RxLook::Num(100*ArrayMeasurementRate()),N<Least?TEXT(" / BLOCKED: SEE ARRAY (left PC)"):TEXT(""));
}
FVector2D FS47FreeformSession::AimAzEl()
{
 const FJob* J=CurrentJob();if(!J||!M||!M->Web)return FVector2D::ZeroVector;
 if(AimJob!=J->Id)
 {
  // A new job starts from where the array points now; the player finds the source from there.
  double Az=0,El=0;int32 N=0;
  for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishRemoteAvailable(I)){Az+=M->Web->DishAz(I);El+=M->Web->DishEl(I);++N;}
  AimJob=J->Id;Aim=N?FVector2D(FMath::Clamp(Az/N,0.,180.),FMath::Clamp(El/N,0.,90.)):FVector2D(90,45);bAimLocked=AimOnTarget();
  if(bAimLocked)FoundJobs.Add(J->Id); // TOM-TRACK-20261117
 }
 return Aim;
}
bool FS47FreeformSession::AimOnTarget()const
{
 // The plot covers azimuth 0 to 180, so a target is compared where the plot can show it.
 static constexpr double Tolerance=3;
 return CurrentJob()&&AimJob==CurrentJob()->Id&&FMath::Abs(Aim.X-FMath::Clamp(TargetAz(),0.,180.))<=Tolerance&&FMath::Abs(Aim.Y-FMath::Clamp(TargetEl(),0.,90.))<=Tolerance;
}
double FS47FreeformSession::AimNearness(FVector2D AzEl)const
{
 // D45-20261110: the tracking plot's search tick and cursor; the larger of the two axis errors, so 1 is exactly where AimOnTarget locks
 static constexpr double Tolerance=3,Far=60;
 if(!CurrentJob())return 0;
 const double E=FMath::Max(FMath::Abs(AzEl.X-FMath::Clamp(TargetAz(),0.,180.)),FMath::Abs(AzEl.Y-FMath::Clamp(TargetEl(),0.,90.)));
 return FMath::IsFinite(E)?1-FMath::Clamp((E-Tolerance)/(Far-Tolerance),0.,1.):0.;
}
void FS47FreeformSession::SetAim(FVector2D AzEl)
{
 if(!CurrentJob())return;AimAzEl();
 Aim=FVector2D(FMath::Clamp(AzEl.X,0.,180.),FMath::Clamp(AzEl.Y,0.,90.));
 const bool bOn=AimOnTarget();
 if(bOn)Aim=FVector2D(FMath::Clamp(TargetAz(),0.,180.),FMath::Clamp(TargetEl(),0.,90.)); // Settles on the source.
 // TRACK-PEAK-20261124: the point reached the first time for the job is unmistakable: the relay behind the glass, then the lock chip
 // (the chip alone on coming back onto it)
 if(bOn&&!bAimLocked&&M&&M->Audio){const bool bFirst=TrackPeak()&&!FoundJobs.Contains(CurrentJob()->Id);if(bFirst)M->Audio->Play(TEXT("rack_switch"),.28f);M->Audio->Beep(1320.f,.12f,.16f,bFirst?.05f:0.f);}
 bAimLocked=bOn;
 if(bOn)FoundJobs.Add(CurrentJob()->Id); // TOM-TRACK-20261117: found stays found for this job
}
bool FS47FreeformSession::SourceFound()const
{
 const FJob* J=CurrentJob();
 return J&&(FindOnReceiver()||FoundJobs.Contains(J->Id)||AimOnTarget()||J->Stage>=EJobStage::Pointed); // FIND-ONCE-20261124: the card's figures from the start
}
bool FS47FreeformSession::PointReady()const
{
 const FVector2D Off=bCrossRunning?Cross[CrossPoint]:FVector2D::ZeroVector;
 return CurrentJob()&&EncodersAt(TargetAz()+Off.X,TargetEl()+Off.Y);
}
bool FS47FreeformSession::EncodersAt(double Az,double El)const
{
 if(!M||!M->Web||M->Web->DishCount()!=27||!HasPower())return false;
 int32 Count=0;for(int32 I=0;I<27;++I)if(M->Web->DishRemoteAvailable(I))
 {++Count;if(FMath::Abs(FMath::FindDeltaAngleDegrees(M->Web->DishAz(I),Az))>.1||FMath::Abs(M->Web->DishEl(I)-El)>.1)return false;}
 return Count>=(Field&&Field->ArrayWear().bActive?FS47ArrayWear::MinDishes:24);
}
S47J::FObj FS47FreeformSession::CaptureSoundState()const
{
 auto O=S47J::New();S47J::Set(O,TEXT("liveQueued"),double(LiveCapture?LiveCapture->QueuedSamples():0));S47J::Set(O,TEXT("liveRendered"),double(LiveCapture?LiveCapture->RenderedSamples():0));S47J::Set(O,TEXT("tapeQueued"),double(TapeCapture?TapeCapture->QueuedSamples():0));S47J::Set(O,TEXT("tapeRendered"),double(TapeCapture?TapeCapture->RenderedSamples():0));return O;
}
bool FS47FreeformSession::UsesCapturedAudio() const
{
 const auto* J=CurrentJob();return UseCapturedSound(J?(AudioSourceIndex==0?&J->CaptureOriginal:&J->CaptureControl):nullptr,FParse::Param(FCommandLine::Get(),TEXT("NoSound")));
}
FString FS47FreeformSession::AudioCaptureStatus() const
{
 if(FParse::Param(FCommandLine::Get(),TEXT("NoSound")))return TEXT("SOUND DISABLED / COMPATIBLE TRANSPORT");
 const auto* J=CurrentJob();const auto* C=J?(AudioSourceIndex==0?&J->CaptureOriginal:&J->CaptureControl):nullptr;
 return C&&C->Enabled()?(UsesCapturedAudio()?FString(TEXT("CAPTURED RECEIVER SOUND")):FString(TEXT("REFERENCE SOUND: CAPTURE INTERRUPTED"))):FString();
}
bool FS47FreeformSession::QueueCapture(S47CaptureSound::FTrack& Track,double From,double To,double Dt,double Rate,const S47CaptureSound::FFrame& Input)
{
 if(!Track.Eligible()||Track.Complete)return false;
 if(!M||!M->Audio||!M->Audio->Ctx||!M->Audio->SfxBus){Track.Interrupt(TEXT("Receiver capture unavailable; retained measurements use compatible reference sound."));return false;}
 if(!LiveCapture)LiveCapture=MakeShared<FS47CapturePlayer>(M->Audio->Ctx.ToSharedRef(),M->Audio->SfxBus);
 if(!Track.Append(From,To,Dt,Rate,Input.Frequency,Input.Gain,Input.Bandwidth,Input.Quality))
 {Track.Interrupt(TEXT("Receiver capture was interrupted; retained measurements use compatible reference sound."));LiveCapture->Stop();return false;}
 // Live blocks need real-time signal. A worn array records slower, so only the tape keeps the capture.
 if(Rate<1-1e-6&&!Track.bMonitorOnly){Track.bMonitorOnly=true;LiveCapture->Stop();}
 const bool bLive=!Track.bMonitorOnly;
 if(bLive&&!LiveCapture->Queue(Track))
 {Track.Interrupt(TEXT("Receiver capture missed its audio deadline; retained measurements use compatible reference sound."));LiveCapture->Stop();return false;}
 if(To>=Track.Duration-1e-6)Track.Complete=true;
 return bLive;
}
void FS47FreeformSession::InterruptCapture(const FString& Why)
{
 bool Active=false;if(auto* J=Job()){Active=(J->CaptureOriginal.Eligible()&&!J->CaptureOriginal.Complete)||(J->CaptureControl.Eligible()&&!J->CaptureControl.Complete);J->CaptureOriginal.Interrupt(Why);J->CaptureControl.Interrupt(Why);}
 if(Active&&LiveCapture)LiveCapture->Stop();
}
// PROOF1-TUNE-20261126 (proof30 of 0.9.213: night 12's anomaly take lost the mains at 20:44, the array swung off by itself at 03:58, and the
// take stayed Integrating: every card of nights 12-16 was refused, "Finish the active recording...", until night 16's taking reset it
// (TakenAway). The week's cash fell $50 short, weeks 2 and 3 ended at -$12 and -$4.) At the turn of the day a take from an earlier day
// that is not rolling now goes back to Pointed, as TakenAway and Recover do; the card stays and is recorded again. 0 = as before.
static TAutoConsoleVariable<int32> CVarStaleTakeReset(TEXT("s47.loop.StaleTakeReset"),1,TEXT("PROOF1-TUNE-20261126: at 08:00 a take begun on an earlier day that is not recording now (power, pointing or tuning lost) goes back to Pointed, so it no longer blocks every new card. Default 1 (Tom 26 Nov); 0 = as before (it waits until a taking or a lost-contact resets it)."),ECVF_Default);
void FS47FreeformSession::Step(double Dt)
{
 if(!bActive||!M||!M->Web||!M->Story||!FMath::IsFinite(Dt)||Dt<=0)return;
 // FIX-20261110 (Tom, point 4): the first step inside the dark station says where the switches are, once.
 if(bMailboxStart&&!bDarkTold&&!bStationLocked&&M->RoomLights&&S47SaroSave::InStation(M))
 {
  bDarkTold=true;
  if(!M->RoomLights->ManualEnabled(TEXT("corridor"))&&M->UI)M->UI->Toast(TEXT("Dark inside, and it smells of dust and warm electronics. The light switches glow orange on the walls."),7);
 }
 if(bRestoreAngles&&M->Web->IsLoaded())
 {
  bRestoreAngles=false;for(int32 I=0;I<27;++I){M->Web->SnapDish(I,SavedAngles[I*4],SavedAngles[I*4+1]);M->Web->PointDish(I,SavedAngles[I*4+2],SavedAngles[I*4+3],9,true);}
 }
 const double D=FMath::Min(Dt,.1);
 S47AlienAgenda::SetTonight(RulesLive()?NightOf(Clock()):0); // ALIEN-AGENDA-20261124: the night the figures' owners read (no session of their own)
 StepAgendaOriginals(D); // AGENDA-W3W4-20261125: the originals kept here, sought in weeks three and four (S47AgendaOriginals.cpp)
 S47Hive::StepGame(M,*this,D); // HIVE-20261125: the night's plan, the memory and the journal (S47HiveGame.cpp; nothing with s47.alien.Hive 0)
 StepCrosstalk(D); // CROSSTALK-20261125: the hive's emissions at the receiver (S47Crosstalk.cpp; nothing with s47.alien.Hive 0 or s47.signal.Crosstalk 0)
 StepBeatWake(D); // WAKE-FOR-BEAT-20261127: the drives heard after a rest broken for the array's turn
 FS47FieldTicker::Step(M,*this,D);
 FS47HiveFieldManifest::Step(M,*this,D);
 // FLERNATT-LENGRE-20261120: the cut's seconds are the night's seconds, as the Director's events are (TestEventPace; 1 outside F10's
 // natural run). At x60 its 45 + 140 real seconds held the station dark for two days and every card of three nights gave up.
 if(!Held())StepSky(D*(Director?FMath::Max(1.,Director->TestPaceNow()):1.));
 StepPulse(D); // FIELD-SOURCES-20261114 trinn 2
 StepDiscover(D); // DISCOVER-20261114: the kit's empty jars near a source, said once
 StepFirstShiftDeadline(); // LOOP-R1-20261116
 // PLAY-31-34 (REVIEW 14 Nov): the day shift's new tube, held back at 08:00 while the player was in the control room, once he is out
 if(WornTubeCount()>0&&TubeWornDay<DayNumber&&!TubeWatched())
  if(const int32 Back=DayShiftTubes(DayNumber))UE_LOG(LogTemp,Display,TEXT("S47: day shift replaced %d burned-out ceiling tube%s for day %d, the control room empty"),Back,Back==1?TEXT(""):TEXT("s"),DayNumber);
 // FIX10-10: a lockout left by a passage that nobody mended: the county line crew restores the feeder in the end.
 if(bPowerFault&&SkyFaultUntil>0&&WorldClock>=SkyFaultUntil)
 {
  SetPowerFault(false);
  const bool bHere=M->Web->Area()==TEXT("saro");
  if(bHere&&M->UI)M->UI->Toast(Field&&Field->GeneratorRunning()?TEXT("The county line crew has been out to the feeder. Relays clatter through the rack: the mains are back. The standby generator is still running on its tank; stop it behind the control room.")
   :TEXT("The county line crew has been out to the feeder. Relays clatter through the rack and the tubes strike: the mains are back."),8);
  UE_LOG(LogTemp,Display,TEXT("S47: sky cut: the county line crew restored the feeder"));
 }
 const bool Powered=HasPower();
 if(Dt>.100001||ArrayMotionHeld()||!Powered)InterruptCapture(TEXT("Continuous receiver capture interrupted; retained measurements use compatible reference sound."));
 if(CaptureStartStage&&(!Powered||Held()||!bAudioOpen||!AudioDesk||!AudioDesk->ListeningPosition()))
 {NoteAudioStop(TEXT("start cancelled: held, unpowered or away from the deck"),Dt);CaptureStartStage=0;if(TapeCapture)TapeCapture->Stop();bAudioPlaying=false;}
 if(!Powered&&bAudioPlaying){NoteAudioStop(TEXT("no power"),Dt);if(TapeCapture)TapeCapture->Stop();bAudioPlaying=false;}
 if(Dt>.100001&&UsesCapturedAudio()&&TapeCapture&&bAudioPlaying){NoteAudioStop(TEXT("timing: frame over 100 ms"),Dt);TapeCapture->Stop();bAudioPlaying=false;Changed(TEXT("Playback paused after a timing interruption. Press PLAY to resume at the retained position."));}
 if(TapeCapture&&(!Powered||Held()||!bAudioOpen||!AudioDesk||!AudioDesk->ListeningPosition()||(!bAudioPlaying&&AudioCursor<(AudioSourceIndex==0?18.:8.)-.001)))TapeCapture->Stop();
 // M1-POWERFELT-20261122: a live cut in the room: dip, brief recovery, deeper dip (SaroDark's relay pattern), then the cut below
 bool bSagHold=false;
 if(S47M1::PowerFelt()&&M->SaroNight&&M->SaroNight->Power)
 {
  auto* Pw=M->SaroNight->Power.Get();US47Audio* Au=IsValid(M->Audio)?M->Audio.Get():nullptr;
  // HumLevel holds every hum in the game: only SARO's may die with SARO's supply (lead review: not the town's while the player is there)
  US47Audio* AuHum=(Au&&M->Web&&M->Web->Area()==TEXT("saro"))?Au:nullptr;
  if(PowerSagT<0&&bPowerApplied&&bLastPower&&!Powered&&!M->Story->FeederPowerHeld()){PowerSagT=0;PowerSagLast=-1;}
  if(PowerSagT>=0)
  {
   if(Powered){PowerSagT=-1;Pw->Restore();} // the supply came back during the sag (the hum follows below)
   else if(!AuHum||(M->World&&M->World->bBusy)){PowerSagT=-1;} // nobody at SARO to see it, or the world loading: straight to the cut (regression stage 90)
   else
   {
    const int32 St=S47M1::PowerSagStage(PowerSagT);PowerSagT+=D;
    if(St!=PowerSagLast)
    {
     PowerSagLast=St;
     if(St==0){Pw->Cut();Pw->Set(.35,.5);if(AuHum)AuHum->HumLevel(.3f,.03f);}
     else if(St==1){Pw->Restore();if(AuHum)AuHum->HumLevel(.85f,.1f);}
     else if(St==2){Pw->Cut();Pw->Set(.2,.35);if(AuHum)AuHum->HumLevel(.12f,.03f);}
     else
     {
      PowerSagT=-1; // the cut: the room's hum falls away (below)
      // the rack's relay clack every time; Story's TripK3 sounds it itself only when its bank is powered and K3 closed
      if(Au&&!M->Story->BankIn())Au->Play(TEXT("rack_switch"),1.f,M->Web->PropLocation(TEXT("rack")),.62f);
     }
    }
    bSagHold=St<3;
   }
  }
 }
 if(!bSagHold&&(!bPowerApplied||Powered!=bLastPower))
 {
  if(Field&&bPowerApplied&&!Powered)Field->GenFlickerEnd(); // GENERATOR-20261120: the lights whole again before SARO's power keeps them as they are
  // Keep physical circuits and telemetry in agreement; retained targets resume
  // only once the feeder or fuelled backup supplies the actual hardware again.
  TArray<FVector2D> Targets;for(int32 I=0;I<M->Web->DishCount();++I)Targets.Add({M->Web->DishTargetAz(I),M->Web->DishTargetEl(I)});
  M->Story->ApplyFeederPower(!Powered);
  for(int32 I=0;I<Targets.Num();++I)
  {
   const bool Local=Field&&Field->ServiceStage()>=7&&Field->ServiceStage()<=8&&M->Web->DishId(I)==Field->ServiceDishId();
   M->Web->PointDish(I,Targets[I].X,Targets[I].Y,Local||bCrossRunning?2.2:9.,true);
  }
  if(bPowerApplied&&!bLastPower&&Powered)S47FreeformTerminal::PowerOn(); // D45-20261110: the sets come on with the supply (not on load, not on sitting down)
  if(Field&&bPowerApplied&&!bLastPower&&Powered)Field->GenFlickerBegin(); // GENERATOR-20261120: on the generator, the lights flicker back as it catches
  bLightsBackOwed=bPowerApplied&&!bLastPower&&Powered; // POWER-RESTORE-20261115: said at the station, now or when the player is next inside
  M->Story->Rx.bPowered=Powered;bPowerApplied=true;bLastPower=Powered;
  if(!Powered&&TerminalOnGlass()&&M->UI)M->UI->Close();
 }
 if(bLightsBackOwed&&(!Powered||(!Held()&&S47SaroSave::InStation(M))))
 {
  if(Powered&&M->UI)M->UI->Thought(TEXT("Lights. Finally."),3.5f);
  bLightsBackOwed=false;
 }
 // M1-POWERFELT-20261122 (lead review): SARO's hums die with its supply while the player is there, and are whole anywhere else or with
 // power; a Continue into the dark comes out right too. Not during the sag, which sets its own levels.
 if(S47M1::PowerFelt()&&PowerSagT<0&&IsValid(M->Audio)&&M->Web)
 {
  const float HumWant=(!Powered&&M->Web->Area()==TEXT("saro"))?0.f:1.f;
  if(FMath::Abs(M->Audio->HumHeld()-HumWant)>.01f)M->Audio->HumLevel(HumWant,HumWant>0?.15f:.1f);
 }
 if(PowerToastIn>=0){PowerToastIn-=D;if(PowerToastIn<0){const FString T=PowerToastText;PowerToastText.Empty();if(bPowerFault)Changed(T);}} // M1-POWERFELT-20261122
 M->Web->SetWorkMotionPaused(ArrayMotionHeld());
 if(!Held())
 {
  const double PreviousClock=WorldClock;
  WorldClock=AdvanceClock(WorldClock,D);int32 NowDay=FMath::Max(1,int32(FMath::FloorToDouble((WorldClock-8*3600)/SecondsPerDay))+1);
  if(DayNumber==3&&int32(PreviousClock/60.)!=int32(WorldClock/60.))LapseExpiredReferences();
  const bool bDayTurned=NowDay!=DayNumber; // PROOF1-TUNE-20261126
  if(NowDay!=DayNumber){DayNumber=NowDay;AddDay(DayNumber);const int32 Lapsed=LapseUntakenCards();Changed(Lapsed>0?FString::Printf(TEXT("New daily observing jobs are on the operations terminal. %d card%s nobody began lapsed at 08:00; work under way remains available."),Lapsed,Lapsed==1?TEXT(""):TEXT("s")):FString(TEXT("New daily observing jobs are on the operations terminal. Work under way remains available.")));}
  // PROOF1-TUNE-20261126 (s47.loop.StaleTakeReset): a take from an earlier day left stalled does not hold the new day's cards
  if(bDayTurned&&CVarStaleTakeReset.GetValueOnAnyThread()!=0)if(FJob* StaleJob=Job())
   if(StaleJob->Stage==EJobStage::Integrating&&StaleJob->Day<DayNumber&&!(PointReady()&&Settle>=1&&M->Story&&M->Story->Rx.Pass(EffectiveProfile(*StaleJob))))
   {
    UnfitCaseRelay(*StaleJob);StaleJob->Stage=EJobStage::Pointed;StaleJob->Elapsed=0;Settle=0;bCrossRunning=false;
    UE_LOG(LogTemp,Display,TEXT("S47: stale take %s (day %d) reset to pointed at the turn of day %d (s47.loop.StaleTakeReset)"),*StaleJob->Id,StaleJob->Day,DayNumber);
    Changed(FString::Printf(TEXT("Last night's take of %s was cut off and is not on the tape. The card is still open: point and record it again, or take another."),*StaleJob->Id));
   }
  M->Story->SetClock(FMath::Fmod(WorldClock,86400.));
  AutosaveAt+=D;if(AutosaveAt>=30){AutosaveAt=0;Changed();}
  StepCaseReplies();
  StepPointOut(); // PLAN-CHECK-5 / P3
  StepWeeklyReview();
  StepBillWarning(); // LOOP-R8B-20261117
  StepRewards(D); // LOOP-R2A-20261116: the morning sheet at 08:00, the catalog opened by field work
 }
 if(!ArrayMotionHeld())StepWork(D);
 StepSkyFix(); // RX-ACQUIRE-SKY-20261113: a lock on the sky chart becomes the job's fix, and the page goes over to TUNE
 if(AudioDesk)AudioDesk->Step(D);
 if(Decor)Decor->Step(D); // ROOM-DECOR-20261106-03: the rooms' frames and the shelf placed as their rooms are drawn, the spaceman's nod
 if(FarmSite)FarmSite->Step(D);
 if(Taken)Taken->Step(D);
 if(Aftermath)Aftermath->Step(D);
 if(Deputy)Deputy->Step(D);
 if(Gear)Gear->Step(D);
 if(Places)Places->Step(D);
 if(StrikeField)StrikeField->Step(D); // STRIKE-FIELD-20261116
 if(Balloon)Balloon->Step(D); // D48-20261110: the beacon, the box's errands
 if(Predecessor)Predecessor->Step(D);
 if(Mail)Mail->Step(D);
 if(Tips&&!Held())Tips->Step(D);
 if(TownUse)TownUse->Step(D);
 if(TownSites)TownSites->Step(D);
 if(Townsfolk&&!Held())Townsfolk->Step(D);
 if(Visitors&&!Held())Visitors->Step(D);
 if(MotelNight)MotelNight->Step(D);
 if(TruckLamp)TruckLamp->Step(D);
 if(WorkLights)WorkLights->Step(D); // ECON-FOLLOW-20261122
 if(Outfit)Outfit->Step(D);
 if(YardAlarm)YardAlarm->Step(D);
 if(Care&&!Held())Care->Step(D);
 if(TripCamera)TripCamera->Step(D);
 if(TrailCamera)TrailCamera->Step(D);
 if(Round&&!Held())Round->Step(D);
 if(RoadCar)RoadCar->Step(D);
 if(Happenings)Happenings->Step(D);
 if(WeekCase)WeekCase->Step(D);
 if(WeekPost)WeekPost->Step(D);
 if(WeekChurch)WeekChurch->Step(D);
 if(WeekField)WeekField->Step(D);
 if(Scripts)Scripts->Step(D);
 if(NightLog)NightLog->Step(D);
 if(Tape)Tape->Step(Dt);
 if(PinBoard&&Active()){MinuteLook+=Dt;if(MinuteLook>=1.){MinuteLook=0;if(PinBoard->AtSaro())AskWhatCameBack();}} // D46-20261110: the same-minute question at SARO, once a second, now that no pinboard asks it
 if(Darkroom)Darkroom->Step(D);
 if(Enlarger)Enlarger->Step(Dt); // DARKROOM-BENCH-20261122: the machine beside the wet bench, and -S47DarkroomTest
 if(WardReport)WardReport->Step(Dt);
 if(SkyAnswer)SkyAnswer->Step(Dt);
 if(Weather)Weather->Step(D);
 if(Fatigue)Fatigue->Step(D);
 if(SaroRoom)SaroRoom->Step(); // STORY-OUT-20261123: the room's radio follows SARO's power
 if(Handling)Handling->Step(D);
 if(Cot)Cot->Step(D);
 if(Hide)Hide->Step(D); // N1110
 if(Attention&&!Held())Attention->Step(D); // N1110
 if(DoorLoop&&!Held())DoorLoop->Step(D); // N1110 (N1110-6)
 if(SaroKnows){SaroKnows->StepCall(Dt);if(!Held())SaroKnows->Step(D);} // SARO-KNOWS-20261114; NUMBER-CALL-20261117: the call goes on with the line's panel open
 if(IndoorDread)IndoorDread->Step(D);
 if(FarmNight&&!S47CountyMap::IsCountyE(M?M->Web?M->Web->GetWorld():nullptr:nullptr))FarmNight->Step(D);
 if(HouseDoors)HouseDoors->Step(D);
 if(bAudioOpen&&!Held())StepAudio(CaptureStartStage?Dt:D);
 TransportSound();
 StepDriveCheck(Dt);
 if(M->Audio&&(!bAudioPlaying||!bAudioOpen||Held()||!HasPower()||!AudioDesk||!AudioDesk->ListeningPosition()))M->Audio->ReceiverRecordingOff();
 // D48-20261110 (D46-15): an unusual take that points out at the land (extra ticks, no instrument cause) carries the night's visitor
 // under its noise, round the ticks (S47AlienKinds): live at the receiver while it records, again at the reel deck while the original
 // plays there.
 // The kind is the night's lean, the level the tier of the hour it was recorded; nothing new is saved.
 if(M->Audio)
 {
  const FJob* SigJob=Job();
  const bool bSigTake=SigJob&&SigJob->bAnomaly&&SigJob->Phenomenon.IsEmpty()&&SigJob->CaseTest<0&&SigJob->ReferenceClock>0; // (LOOP-ANOMALY-ANY-CARD-20261113: on any card that carries it)
  const int32 SigNight=bSigTake?NightOf(SigJob->ReferenceClock):1;
  // SCEN-CAIRN-20261121: on the cairn man's nights the take is his chord (FS47Cairn::TakeKind; the night's lean otherwise).
  const ES47AlienKind SigKind=FS47Cairn::TakeKind(Seed(),SigNight,S47AlienKinds::NightLean(Seed(),SigNight));
  const uint32 SigSeed=bSigTake?S47AlienKinds::TakeSeed(Seed(),SigJob->Id):0u;
  const float SigLevel=bSigTake?S47AlienKinds::TierLevel(S47NightTiers::AtClock(SigJob->ReferenceClock,SigNight)):0.f;
  const bool bSigLive=bSigTake&&SigJob->Stage==EJobStage::Integrating&&!ArrayMotionHeld()&&HasPower()&&Settle>=1&&M->Story&&M->Story->Rx.Pass(EffectiveProfile(*SigJob))
   &&!Held()&&TerminalOnGlass()&&ActiveTerminal==1&&M->World&&M->World->Area==TEXT("saro"); // heard where the monitor is heard
  const bool bSigReel=bSigTake&&bAudioPlaying&&bAudioOpen&&!Held()&&HasPower()&&AudioDesk&&AudioDesk->ListeningPosition()&&AudioSourceIndex==0;
  S47AlienKinds::Follow(M->Audio,TEXT("take"),bSigLive,SigJob?SigJob->Elapsed:0.,SigKind,SigSeed,SigLevel);
  S47AlienKinds::Follow(M->Audio,TEXT("reel"),bSigReel,AudioCursor,SigKind,SigSeed,SigLevel);
  // EVIDENCE-DOSSIER slice 2: heard through, it is the far two's tape in the files (the near three's is on the field tape)
  if(bSigTake&&(bSigLive||bSigReel))DossierHeardTake(SigNight,SigJob->Id,int32(SigKind),int32(S47NightTiers::AtClock(SigJob->ReferenceClock,SigNight)),bSigLive?SigJob->Elapsed:AudioCursor);
 }
 if(Field)Field->Step(D);
 if(CaseField)CaseField->Step(D);
 if(Director)Director->Step(D);
 StepPrinter(D);
 StepSopCard();
 StepTelex(D); // TELEX-20261109
 IngestObservations();
 if(SimpleCasesOn())for(int32 PieceAt=0;PieceAt<FS47FreeformCases::CaseCount;++PieceAt)SettlePieces(PieceAt); // CASES-WARD-20261124
 if(bRouteAskDue){bRouteAskDue=false;AskOriginalRoute();} // CASES-WARD-20261124: the binder's question, asked off the binder's own key
 StepEquipmentFeedback();
 StepTutorial();
 StepDaleAsks(); // TASKS-TEN-20261113 (change 7)
 StepPin(); // TASKS-TEN-20261113 (change 10)
 StepDirection(); // LOOP-DIRECTION-20261120: Dale's read at 19:00 and the errand at 20:45
 // Unlike the original Story console, the physical Freeform receiver owns its monitor here.
 if(M->Audio)
 {
  const FJob* Job=CurrentJob();
  const bool Listen=Job&&Powered&&M->Story->Rx.bPowered&&!Held()&&TerminalOnGlass()&&ActiveTerminal==1&&M->World&&M->World->Area==TEXT("saro");
  // SIGNAL-EXT-03 (S47SignalInstrument.h): the monitor carries to the TRACKING desk, a little further off, so that a sweep of the array
  // away from the source and back (the cross, the beams, a slew) is heard where it is made, once the array is sent to the job's source
  // (while the plot is hunted it stays quiet, as before). The captured take stays the receiver's own. Only a source the shared basis
  // knows carries there, as the instrument's frame (TrackingFar, the dials) is only for it: without the basis TRACKING is silent, as before.
  const bool ListenFar=!Listen&&S47SignalInstrument::On()&&Job&&Basis(Job->Source)&&Job->Stage>=EJobStage::Pointed&&Powered&&M->Story->Rx.bPowered&&!Held()&&TerminalOnGlass()&&ActiveTerminal==2&&M->World&&M->World->Area==TEXT("saro");
  if(LiveCapture)LiveCapture->Audible(Listen);
  if(LiveCapture&&LiveCapture->Pending())
  {
   M->Audio->ReceiverMonitorOff();
   // SIGNAL-EXT-05: the captured take is the pulsar's own pulse on the take's clock, as clear as each frame was captured (S47CaptureSound):
   // the displays kick on the same pulses
   if(Listen&&S47SignalInstrument::On()&&Basis(Job->Source))
    S47SignalInstrument::Heard(Job->Source,Job->Elapsed,S47SignalBasis::Clarity(M->Story->Rx.Quality(CardOf(*Job))*ReceiverReception()*DeskTone()),M->Audio->Ctx.IsValid()?M->Audio->Ctx->CurrentTime():0.,S47SignalInstrument::NeighbourMhz(CardOf(*Job)));
   else {if(BasisEar.Session==this)BasisEar.Silence();S47SignalInstrument::Unheard();}
  }
  // D45-20261110: what is heard fades in over the slew instead of stepping in at lock (the capture keeps ReceiverReception)
  else if(Listen||ListenFar)
  {
   const FS47Profile& RxCard=CardOf(*Job);
   double Heard=FMath::Max(ReceiverReception(),ReceiverApproach()*.6)*DeskTone(); // LOOP-DESK-20261120: thinner as the take level wanders
   S47SignalInstrument::FMonitor Shape; // SIGNAL-EXT-03: unset, the monitor as before, unless the instrument shapes it
   // SIGNAL-EXT-02 (S47SignalBasis.h): the card source's own rhythm comes up out of the hiss as the dial and the array close on it: its
   // beats on the open monitor before and after the take (the take's own are StepWork's, on its clock), the texture swelling on them,
   // both as clear as what the monitor hears. The first time a session hears a source clearly, the receiver says so (once a source).
   if(Basis(Job->Source))
   {
    if(BasisEar.Session!=this){BasisEar=FBasisEar();BasisEar.Session=this;}
    const bool bInstrument=S47SignalInstrument::On();
    S47SignalInstrument::FHeard Dial;
    if(bInstrument)
    {
     // SIGNAL-EXT-03: the array as it really is: its dishes' speed (fringes while they move, gone as they settle) and the source's own
     // bearing (an off-source control loses it, a source east of the card's bearing is faint there and strong on the east beam)
     const int32 Count=FMath::Min(M->Web->DishCount(),32);
     const bool bLast=BasisEar.MotionFrame+1==GFrameCounter&&BasisEar.Dishes==Count;
     double Swept=0;int32 Answering=0;
     for(int32 I=0;I<Count;++I)
     {
      const double Az=M->Web->DishAz(I),El=M->Web->DishEl(I);
      if(bLast&&M->Web->DishRemoteAvailable(I)){Swept+=FMath::Abs(FMath::FindDeltaAngleDegrees(BasisEar.DishAz[I],Az))+FMath::Abs(El-BasisEar.DishEl[I]);++Answering;}
      BasisEar.DishAz[I]=Az;BasisEar.DishEl[I]=El;
     }
     BasisEar.Dishes=Count;BasisEar.MotionFrame=GFrameCounter;
     S47SignalInstrument::Track(BasisEar.Motion,Answering>0?Swept/Answering/D:0.,D);
     BasisEar.Share=S47SignalInstrument::TrueShare(Count,[this](int32 I,double& Az,double& El){if(!M->Web->DishRemoteAvailable(I))return false;Az=M->Web->DishAz(I);El=M->Web->DishEl(I);return true;},TargetAz(),TargetEl(),TrueOffDeg(*Job));
     Heard=FMath::Min(1.,Heard*BasisEar.Share*S47SignalInstrument::Fringe(BasisEar.Motion));
     // the dials as the ear takes them (the take level's drift too: HIGH clips, LOW sinks), and the monitor's frame from them
     Dial=S47SignalInstrument::Dials(M->Story->Rx,RxCard,DeskShown()?S47SignalInstrument::NeedleDrift(DeskNeedle(*Job),S47LoopDesk::Tolerance(RxCard),S47LoopDesk::Range(RxCard)):0.);
     Shape.bSet=true;Shape.Far=Listen?1.:S47SignalInstrument::TrackingFar;Shape.SignalMul=Dial.Signal;Shape.NoiseMul=Dial.Noise;Shape.Bandwidth=Dial.Bandwidth;
     // SIGNAL-EXT-05: the neighbour station's key, at its own frequency past the card's window: heard as far as the band reaches it (so
     // never on a take), the same marks the zoom and the waterfall draw. The monitor's own random key gives way to it (bOwnNeighbour).
     const double AudioNow=M->Audio->Ctx.IsValid()?M->Audio->Ctx->CurrentTime():0.;
     if(BasisEar.AudioWas>=0&&AudioNow>BasisEar.AudioWas&&AudioNow-BasisEar.AudioWas<.5)
     {
      const float InBand=S47SignalInstrument::NeighbourInBand(M->Story->Rx,S47SignalInstrument::NeighbourMhz(RxCard));
      if(InBand>0.f)
      {
       const float KeyGain=InBand*float(1.-.7*FMath::SmoothStep(.55,1.,M->Story->Rx.Quality(RxCard)*Heard))*float(Shape.Far)*Dial.Level;
       S47SignalInstrument::NeighbourMarks(BasisEar.AudioWas,AudioNow,[this,KeyGain](const S47SignalBasis::FSound& X){M->Audio->Beep(X.Hz,X.Len,X.Gain*KeyGain,0,X.Wave);});
      }
      CrosstalkEar(BasisEar.AudioWas,AudioNow,float(Shape.Far)*Dial.Level); // CROSSTALK-20261125: an unscheduled carrier keys beside the neighbour, as far as the band reaches it
     }
     BasisEar.AudioWas=AudioNow;Shape.bOwnNeighbour=true;
    }
    const float Plain=S47SignalBasis::Clarity(M->Story->Rx.Quality(RxCard)*Heard);
    const float C=bInstrument?S47SignalInstrument::Clear(Plain,Dial,BasisEar.Motion):Plain;
    const bool bTake=Job->Stage==EJobStage::Integrating;
    const double Clock=bTake?Job->Elapsed:M->Audio->Ctx.IsValid()?M->Audio->Ctx->CurrentTime():0.;
    if(!bTake&&BasisEar.Source==Job->Source&&BasisEar.Was>=0&&Clock>BasisEar.Was&&Clock-BasisEar.Was<.5)
    {
     if(bInstrument)InstrumentSounds(*M->Audio,Job->Source,BasisEar.Was,Clock,0,C,Dial,Shape.Far);
     else BasisSounds(*M->Audio,Job->Source,BasisEar.Was,Clock,0,C);
    }
    BasisEar.Was=bTake?-1.:Clock;BasisEar.Source=Job->Source;
    // SIGNAL-EXT-05: what the monitor plays this frame, on its own clock and as clear as it hears it: the TUNE zoom and the waterfall
    // kick on these beats and draw this neighbour, and nothing else
    if(bInstrument)S47SignalInstrument::Heard(Job->Source,Clock,C,BasisEar.AudioWas,S47SignalInstrument::NeighbourMhz(RxCard));
    if(bInstrument)
    {
     // SIGNAL-EXT-03: what is wrong by ear, said once a job on the TUNE page, where the dials are: it has to have held a moment, and the
     // source has to be there to be heard (no word for a dial still far off). During the take the TAKE LEVEL readout says it.
     if(BasisEar.FaultJob!=Job->Id){BasisEar.FaultJob=Job->Id;BasisEar.FaultTold=0;BasisEar.FaultWas=0;BasisEar.FaultFor=0;}
     const S47SignalInstrument::EFault Wrong=S47SignalInstrument::Fault(Dial);const int32 FaultKind=int32(Wrong);
     BasisEar.FaultFor=FaultKind==BasisEar.FaultWas?BasisEar.FaultFor+D:0.;BasisEar.FaultWas=FaultKind;
     if(FaultKind>0&&Listen&&!bTake&&ReceiverTab==1&&Plain>=.25f&&BasisEar.FaultFor>=.8&&!(BasisEar.FaultTold&(1u<<uint32(FaultKind)))&&M->UI)
     {
      BasisEar.FaultTold|=1u<<uint32(FaultKind);
      M->UI->Toast(S47SignalInstrument::Toast(Wrong,RxCard),6);
      UE_LOG(LogTemp,Display,TEXT("S47: signal instrument: %s, fault %d (through %.2f, smear %.2f, flood %.2f, overload %.2f, under %.2f, pitch %+.0f Hz)"),*Job->Id,FaultKind,Dial.Through,Dial.Smear,Dial.Flood,Dial.Overload,Dial.Under,Dial.Pitch);
     }
    }
    const uint32 Bit=1u<<uint32(Job->Source);
    if(Listen&&!bTake&&C>=.9f&&!(BasisEar.Told&Bit)&&M->UI)
    {
     BasisEar.Told|=Bit;
     M->UI->Toast(FString::Printf(TEXT("RECEIVER / %s: %s. Its own pattern: you will know it again."),FS47Observing::Runs()[Job->Source].Source,S47SignalBasis::Of(Job->Source).Rhythm),6);
     UE_LOG(LogTemp,Display,TEXT("S47: signal basis: %s heard clear on the monitor (clarity %.2f)"),FS47Observing::Runs()[Job->Source].Source,C);
    }
    Heard*=S47SignalBasis::Swell(Job->Source,Clock,C);
   }
   if(Shape.bSet)S47SignalInstrument::SetMonitor(Shape);
   M->Audio->MonitorReceiver(M->Story->Rx,RxCard,FString::Printf(TEXT("freeform-source-%d"),Job->Source),Heard);
  }
  else {M->Audio->ReceiverMonitorOff();if(BasisEar.Session==this)BasisEar.Silence();S47SignalInstrument::Unheard();}
  // NUMBERS-STATION-20261203 (S47NumbersStation.h; s47.rx.Numbers): between channels on the TUNE page, never on a take or a capture
  StepNumbers(Listen&&ReceiverTab==1&&Job->Stage!=EJobStage::Integrating&&!(LiveCapture&&LiveCapture->Pending()),Listen?&CardOf(*Job):nullptr,D);
 }
 StepRxSearch(D); // RX-SEARCH-SOUND-20261113: Tom's search layer, heard where the monitor is (S47FreeformSky.cpp)
 // M7-HUD-20261109: the card gets the short line; the pause menu and the notebook keep the whole of it
 // TASKS-TEN-20261113 (change 5): one line only: the second line for a case (HudCaseLine) is gone; the cases are on NOW's open matters
 // TASKS-TEN-20261113 (change 10): with a pin, one line beside it when something else closes within 30 minutes
 if(M->UI&&M->Mode==US47Main::EMode::Play){const FString Card=HudCard();const FString Soon=bPinLive?CloseSoonLine():FString();M->UI->Objective(Soon.IsEmpty()?Card:Card+TEXT("\n")+Soon);}
}
int32 FS47FreeformSession::PendingPrint(const FJob& J)
{
 if(J.Stage==EJobStage::Chart)return 0;
 if(J.Stage==EJobStage::Registered)return 1;
 if(J.Stage==EJobStage::Recorded&&J.Phenomenon==TEXT("duplicate_print")&&J.bControl&&J.ControlAt>=8&&!J.bDuplicateCollected&&!J.bDuplicateRejected)return 2;
 return -1;
}
double& FS47FreeformSession::PrintFeed(FJob& J,int32 Kind){return Kind==0?J.ChartFeed:Kind==1?J.PacketFeed:J.DuplicateFeed;}
double FS47FreeformSession::PrintFeed(const FJob& J,int32 Kind){return Kind==0?J.ChartFeed:Kind==1?J.PacketFeed:J.DuplicateFeed;}
int32 FS47FreeformSession::PrinterIndex()const
{
 // A started sheet stays on the platen until collected, regardless of selected job.
 int32 First=INDEX_NONE;
 for(int32 I=0;I<Work.Num();++I)if(const int32 Kind=PendingPrint(Work[I]);Kind>=0)
 {
  if(PrintFeed(Work[I],Kind)>0)return I;
  if(First==INDEX_NONE)First=I;
 }
 return First;
}
FString FS47FreeformSession::PrinterJobId()const{const int32 I=PrinterIndex();return I==INDEX_NONE?FString():Work[I].Id;}
double FS47FreeformSession::PrinterProgress()const{const int32 I=PrinterIndex();return I==INDEX_NONE?-1.:PrintFeed(Work[I],PendingPrint(Work[I]))/PrinterSeconds;}
int32 FS47FreeformSession::SheetIndex()const
{
 // CASES-OPS-20261109: a result sheet waits behind any job's paper, so that the work's own papers keep their order.
 // PLAYTEST-20261115 (Tom: two result sheets came one after the other): a sheet the printer has started stays on the platen, as a job's
 // paper does (PrinterIndex). Before, a finished sheet for test 1 left uncollected was passed by the next test's chart and came off
 // just ahead of test 2's own sheet, so the two read as one job printed twice.
 return CaseSheets.IsEmpty()||(PrinterIndex()!=INDEX_NONE&&CaseSheets[0].Feed<=0)?-1:0;
}
double FS47FreeformSession::SheetProgress()const{return CaseSheets.IsEmpty()?-1.:CaseSheets[0].Feed/PrinterSeconds;}
FString FS47FreeformSession::PrinterHint()const
{
 const int32 I=SheetIndex()==0?INDEX_NONE:PrinterIndex(); // PLAYTEST-20261115: a started sheet first
 if(I==INDEX_NONE&&!CaseSheets.IsEmpty())
 {
  const FResultSheet& Sh=CaseSheets[0];
  if(IsBearingSlip(Sh))return Sh.Feed>=PrinterSeconds?FString(TEXT("PRINTER: Collect the bearing slip."))
   :FString::Printf(TEXT("PRINTER: bearing slip %s. %s"),HasPower()?TEXT("feeding paper"):TEXT("feed paused"),HasPower()?TEXT("Wait for the printer to finish before collecting."):TEXT("Restore power to finish; progress is retained.")); // D45-20261110: no ticking figure on the task card
  if(Sh.Feed>=PrinterSeconds)return FString::Printf(TEXT("PRINTER: Collect the result sheet for %s."),FS47FreeformCases::Def(Sh.Line).Title); // Tom 13 Nov: cases carry no number
  return FString::Printf(TEXT("PRINTER: case result sheet %s. %s"),HasPower()?TEXT("feeding paper"):TEXT("feed paused"),HasPower()?TEXT("Wait for the printer to finish before collecting."):TEXT("Restore power to finish; progress is retained."));
 }
 if(I==INDEX_NONE)return TEXT("PRINTER: No paper waiting.");
 const auto& J=Work[I];const int32 Kind=PendingPrint(J);const double Progress=PrintFeed(J,Kind);
 if(Progress>=PrinterSeconds)return TEXT("PRINTER: Collect ")+J.Id+(Kind==0?TEXT(" original chart."):Kind==1?(Places&&Places->HeldFor(J.Id)?TEXT(" registered packet; its last page is tonight's bearing."):TEXT(" registered packet.")):TEXT(" separate duplicate; retain the original.")); // REVIEW-20261113
 return FString::Printf(TEXT("PRINTER: %s %s. %s"),*J.Id,HasPower()?TEXT("feeding paper"):TEXT("feed paused"),HasPower()?TEXT("Wait for the printer to finish before collecting."):TEXT("Restore power to finish; progress is retained."));
}
void FS47FreeformSession::StopPrinterFeedback()
{
 if(bPrinterFeedback&&!IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(M)&&!M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed)&&IsValid(M->Audio))M->Audio->Stop(TEXT("ffPrinter"),.04f);
 bPrinterFeedback=false;
}
void FS47FreeformSession::StepPrinter(double Dt)
{
 // CASES-OPS-20261109: with no job's paper waiting, a case's result sheet (SheetIndex) feeds the same way, with the same sound.
 // PLAYTEST-20261115: a sheet already started keeps the printer ahead of a job's paper (SheetIndex).
 const int32 Sheet=SheetIndex();
 const int32 I=Sheet>=0?INDEX_NONE:PrinterIndex();
 const bool Running=(I!=INDEX_NONE||Sheet>=0)&&HasPower()&&!Held();
 if(Running)
 {
  double& Feed=I!=INDEX_NONE?PrintFeed(Work[I],PendingPrint(Work[I])):CaseSheets[Sheet].Feed;const double Before=Feed;
  Feed=FMath::Min(PrinterSeconds,Feed+FMath::Max(0.,Dt));
  if(Before<PrinterSeconds&&Feed>=PrinterSeconds)Changed(PrinterHint());
 }
 const double Progress=I!=INDEX_NONE?PrinterProgress():SheetProgress(); // (with I set, no sheet is on the platen)
 const bool OnSite=M&&M->Web&&M->Web->IsLoaded()&&M->Web->Area()==TEXT("saro")&&M->World&&M->World->Area==TEXT("saro");
 if(OnSite)M->Web->SetPrinterPaper(Progress<0?-1.f:FMath::Clamp(float(Progress),.001f,1.f));
 const bool Audible=Running&&Progress<1&&OnSite&&M->Audio;
 if(Audible&&!bPrinterFeedback){M->Audio->Loop(TEXT("ffPrinter"),TEXT("printer"),.8f,M->Web->PropLocation(TEXT("printer")));bPrinterFeedback=true;}
 else if(!Audible)StopPrinterFeedback();
}
double FS47FreeformSession::MotorHeard(double Dist,int32 Turning)
{
 const double Floor=MotorFloor*FMath::Clamp(Turning/10.,0.,1.); // no distance: the array turning, heard all over SARO
 return FMath::Max(Floor,FMath::IsFinite(Dist)?MotorNear*FS47FreeformWorld::GenHeard(FMath::Max(0.,Dist),false):0.);
}
void FS47FreeformSession::StopEquipmentFeedback()
{
 if(bMotorFeedback&&!IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(M)&&!M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed)&&IsValid(M->Audio))M->Audio->StopMotors(MotorKey);
 bMotorFeedback=false;
}
void FS47FreeformSession::CommandFeedback()
{
 if(!M||!M->Web||!M->Audio||ArrayMotionHeld()||M->Web->Area()!=TEXT("saro"))return;
 bool Accepted=false;for(int32 I=0;I<M->Web->DishCount();++I)Accepted|=M->Web->DishRemoteAvailable(I);
 if(!Accepted)return;
 M->Audio->RelayClack(M->Story->RackAt(),false);++CommandClicks;
}
void FS47FreeformSession::StepEquipmentFeedback()
{
 const bool Available=M&&M->Web&&M->Web->IsLoaded()&&M->Web->Area()==TEXT("saro")&&M->World&&M->World->Area==TEXT("saro")&&M->Mode==US47Main::EMode::Play&&!ArrayMotionHeld()&&HasPower();
 TArray<FVector2D> Current;
 if(M&&M->Web&&M->Web->IsLoaded())for(int32 I=0;I<M->Web->DishCount();++I)Current.Add({M->Web->DishAz(I),M->Web->DishEl(I)});
 bool Moved=false;double Nearest=TNumericLimits<double>::Max();int32 Turning=0;
 if(Available&&Current.Num()==FeedbackEncoders.Num())for(int32 I=0;I<Current.Num();++I)if(EncoderChanged(FeedbackEncoders[I],Current[I]))
 {
  Moved=true;++Turning; // PT-DISHMOTOR-20261117: the motor is heard from the nearest dish that turns, not everywhere at once
  if(M->Player)Nearest=FMath::Min(Nearest,FVector2D(M->Player->Pos.X-M->Web->DishX(I),M->Player->Pos.Z-M->Web->DishZ(I)).Size());
 }
 // Rebaseline even while held: restoring an encoder pose or returning to SARO
 // must not sound like a movement that occurred in front of the player.
 FeedbackEncoders=MoveTemp(Current);
 // ARRAY-SOUND2-20261124: with the dishes heard where they stand, through the walls, the bed under them is halved indoors (no doubling up)
 const double Heard=Moved?MotorHeard(M&&M->Player?Nearest:0.,Turning)*(S47ArrayWork::Sound()?1.-.5*S47IndoorAudio::Current():1.):0.;
 if(Moved&&M->Audio&&!bMotorFeedback){M->Audio->StartMotors(MotorKey,Heard);bMotorFeedback=true;}
 else if(Moved&&M->Audio)M->Audio->MotorLevel(MotorKey,Heard);
 else if(!Moved)StopEquipmentFeedback();
 if(Field)
 {
  const int32 Completed=Field->ServiceCompletions();
  if(Completed>LastServiceFeedback&&Available&&M->Audio)
  {
   // The saved World counter changes only after the real out-and-back test.
   const FVector At=Field->InteractionPoint(TEXT("ff:service"));
   M->Audio->RelayClack(At,false);++ServiceClicks;
  }
  LastServiceFeedback=Completed;
 }
}
void FS47FreeformSession::StepWork(double Dt)
{
 FJob* J=Job();if(!J)return;
 if(J->Stage==EJobStage::New&&!ArrayJob.IsEmpty()&&ArrayJob!=J->Id)ReleaseForNewJob(); // D48-20261110: a job selected some other way (planned case test, OPS)
 // LOOP-SIMPLE-20261124 (s47.loop.DeckDecides): a take left waiting for RETAIN TAKE (an older save, or no power as it ended) is retained
 // by the station once it can be
 if(DeckDecides()&&RetainWaits(*J)&&DeckRetain())Changed(DeckNextLine());
 S47CaptureSound::FFrame CaptureInput;
 if(M&&M->Story){CaptureInput.Frequency=M->Story->Rx.Frequency;CaptureInput.Gain=M->Story->Rx.Gain;CaptureInput.Bandwidth=M->Story->Rx.Bandwidth;CaptureInput.Quality=M->Story->Rx.Quality(EffectiveProfile(*J))*ReceiverReception();}
 if(J->Stage==EJobStage::Integrating&&J->CaptureOriginal.Eligible()&&(!PointReady()||Settle<1||!M||!M->Story||!M->Story->Rx.Pass(EffectiveProfile(*J))))InterruptCapture(TEXT("Receiver lock interrupted; retained measurements use compatible reference sound."));
 // Critic 12 Nov: a job back at the start is decided again when it is next tuned; tuned now, the take is decided once (DecideTake).
 if(J->Stage==EJobStage::New&&J->TakeDecided>=0){J->TakeDecided=-1;J->bTakeOut=false;J->TakePhen.Empty();J->SourceId.Empty();}
 if(J->Stage==EJobStage::Pointed&&J->TakeDecided<0&&J->CaseTest<0&&Tutorial!=1&&ReceiverReady())DecideTake(*J);
 StepAnomalyReveal(Dt);
 if(J->Stage==EJobStage::Pointed&&DetectedJob!=J->Id&&ReceiverReady()&&AnomalyAhead()&&AnomalyShow()>=EAnomalyShow::BlinkOn){DetectedJob=J->Id;Changed(TEXT("ANOMALY DETECTED. RECEIVER (centre PC), RECORD tab: press START RECORDING."));if(M)S47Thoughts::Later(TEXT("anomaly"),1.5);} // UI-20261112: the player's own thought as the anomaly shows
 if(J->Stage==EJobStage::Pointed||J->Stage==EJobStage::Integrating)
 {
  Settle=PointReady()?FMath::Min(1.,Settle+Dt):0;
  StepCrossIdle(Dt);
  if(J->Stage==EJobStage::Integrating&&J->CaseTest>=0&&J->bCaseValid)
  {
   const auto Cond=CaseCondition(J->CaseLine,J->CaseTest);
   // CASETEST-20261109: stopped at once and kept planned (SpoilCaseTest); the same job is recorded again.
   if(Cond==ECaseCondition::Generator&&Field&&M&&M->Web&&M->Web->IsLoaded()&&!Field->GeneratorRunning())SpoilCaseTest(*J,TEXT("the standby generator stopped, so the recording was no longer off the mains. Refuel or restart it behind the control room,"));
   // Wait for the scene on Continue, then invalidate the control even if the player left the SARO area entirely.
   else if(Cond==ECaseCondition::DoorsSealed&&M&&M->Web&&M->Web->IsLoaded()&&M->Player&&M->World&&!M->World->bBusy&&!StationSealed())SpoilCaseTest(*J,TEXT("the station was opened, or you left the control room, during the sealed-station test. Shut both doors and stay inside,"));
  }
  if(J->Stage==EJobStage::Integrating&&Settle>=1&&M&&M->Story&&M->Story->Rx.Pass(EffectiveProfile(*J)))
  {
   const double Was=J->Elapsed;
   J->Elapsed=FMath::Min(SourceSeconds(),J->Elapsed+Dt*ArrayMeasurementRate());
   // LOOP-DESK-20261120: the take level drifts and GAIN holds it (StepDesk); what is captured thins with it as the monitor does
   if(DriftLive(*J)){StepDesk(*J,J->Elapsed-Was);CaptureInput.Quality*=DeskTone();}
   const bool Captured=QueueCapture(J->CaptureOriginal,Was,J->Elapsed,Dt,ArrayMeasurementRate(),CaptureInput);
   // SIGNAL-EXT-04 (S47SignalKept.h): what the receiver makes of the take this frame, worked out once: heard below (at the receiver and
   // from the TRACKING desk) and kept on the take's own tape stretch by stretch, so that the reel deck plays it later as it was heard
   // now, whatever the dials say then. A captured pulsar frame is its own sound (the capture's quality, unshaped); with the instrument
   // off, the shared basis's clarity alone. The source's own bearing as the ear has it, or as the array stands when nobody listens.
   S47SignalInstrument::FHeard NowDial;float NowC=0.f;bool bNowDial=false;
   if(Basis(J->Source)&&S47SignalKept::On()&&J->Elapsed>Was)
   {
    if(Was<=0.||!J->AsHeard.Begun(J->Source,SourceSeconds()))J->AsHeard.Begin(J->Source,SourceSeconds());
    NowC=S47SignalBasis::Clarity(CaptureInput.Quality);double KeptQ=CaptureInput.Quality,KeptBw=CaptureInput.Bandwidth;
    if(!Captured&&S47SignalInstrument::On())
    {
     const FS47Profile& KeptCard=CardOf(*J);
     NowDial=S47SignalInstrument::Dials(M->Story->Rx,KeptCard,DriftLive(*J)?S47SignalInstrument::NeedleDrift(DeskNeedle(*J),S47LoopDesk::Tolerance(KeptCard),S47LoopDesk::Range(KeptCard)):0.);
     const bool bFresh=BasisEar.Session==this&&BasisEar.MotionFrame+1>=GFrameCounter;
     double Share=bFresh?BasisEar.Share:S47SignalInstrument::TapeShare(TrueOffDeg(*J));
     if(!bFresh&&M->Web&&M->Web->IsLoaded())Share=S47SignalInstrument::TrueShare(FMath::Min(M->Web->DishCount(),32),[this](int32 I,double& Az,double& El){if(!M->Web->DishRemoteAvailable(I))return false;Az=M->Web->DishAz(I);El=M->Web->DishEl(I);return true;},TargetAz(),TargetEl(),TrueOffDeg(*J));
     KeptQ=FMath::Min(1.,CaptureInput.Quality*Share);
     NowC=S47SignalInstrument::Clear(S47SignalBasis::Clarity(KeptQ),NowDial,bFresh?BasisEar.Motion:S47SignalInstrument::FMotion());
     KeptBw=NowDial.Bandwidth>=0?NowDial.Bandwidth:CaptureInput.Bandwidth;bNowDial=true;
    }
    J->AsHeard.Add(Was,J->Elapsed,NowC,KeptQ,CaptureInput.Gain,KeptBw,NowDial);
   }
   if(bCrossRunning)
   {
    // LOOP-DESK-20261120: by hand, each point read waits for the next click on TRACKING (PickCross); the auto scan dwells longer
    const bool bDesk=DeskLive(*J),bHand=CrossByHand();
    CrossSample+=Dt*ArrayMeasurementRate();
    if(CrossSample>=(bDesk&&!bHand?2+S47LoopDesk::AutoDwell:2.))
    {
     if(bDesk)CrossRead(CrossPoint);
     if(CrossPoint<4){++CrossPoint;if(bHand)Settle=CrossSample=0;else PointCross();}else bCrossRunning=false;
    }
   }
   // LOOP-ANOMALY-ANY-CARD-20261113: the extra ticks are heard live on whichever card carries them; the pulsar's own beat on the pulsar's
   // SIGNAL-EXT-02: with the shared basis every card source beats its own rhythm (the pulsar's heard as before, the others at the
   // receiver's monitor) and the extra ticks keep their times in the source's own colour, all as clear as the take's reception
   if(Basis(J->Source)&&M->Audio&&!Captured)
   {
    float C=S47SignalBasis::Clarity(CaptureInput.Quality);
    const bool bEar=HasPower()&&M->Story&&M->Story->Rx.bPowered&&!Held()&&TerminalOnGlass()&&ActiveTerminal==1&&M->World&&M->World->Area==TEXT("saro");
    // SIGNAL-EXT-03 (S47SignalInstrument.h): at the receiver, and from the TRACKING desk a little further off, the take's beats as the
    // dials and the take level shape them, as clear as the source's own bearing and the dishes' stillness let them be (the monitor's
    // reading of the array, Step); the extra ticks keep their times and their sound. Elsewhere the pulsar's beat as before.
    const bool bFar=!bEar&&S47SignalInstrument::On()&&HasPower()&&M->Story&&M->Story->Rx.bPowered&&!Held()&&TerminalOnGlass()&&ActiveTerminal==2&&M->World&&M->World->Area==TEXT("saro");
    if(S47SignalInstrument::On()&&(bEar||bFar))
    {
     const FS47Profile& TakeCard=CardOf(*J);
     // (SIGNAL-EXT-04: with the take kept as heard, the very reading it keeps)
     const S47SignalInstrument::FHeard Dial=bNowDial?NowDial:S47SignalInstrument::Dials(M->Story->Rx,TakeCard,DriftLive(*J)?S47SignalInstrument::NeedleDrift(DeskNeedle(*J),S47LoopDesk::Tolerance(TakeCard),S47LoopDesk::Range(TakeCard)):0.);
     const bool bEarKnown=BasisEar.Session==this;
     C=bNowDial?NowC:S47SignalInstrument::Clear(S47SignalBasis::Clarity(FMath::Min(1.,CaptureInput.Quality*(bEarKnown?BasisEar.Share:1.))),Dial,bEarKnown?BasisEar.Motion:S47SignalInstrument::FMotion());
     const double Far=bEar?1.:S47SignalInstrument::TrackingFar;
     InstrumentSounds(*M->Audio,J->Source,Was,J->Elapsed,SourceSeconds(),C,Dial,Far);
     if(J->Source==1||PlainAnomaly(*J))for(double At:J->TraceTicks)if(Was<At&&J->Elapsed>=At)InstrumentTick(*M->Audio,J->Source,C,Far);
    }
    else
    {
     if(J->Source==1||bEar)BasisSounds(*M->Audio,J->Source,Was,J->Elapsed,SourceSeconds(),C);
     if(J->Source==1||PlainAnomaly(*J))for(double At:J->TraceTicks)if(Was<At&&J->Elapsed>=At)BasisTick(*M->Audio,J->Source,C);
    }
   }
   else if((J->Source==1||PlainAnomaly(*J))&&M->Audio&&!Captured)
   {
    for(double At:J->TraceTicks)if(Was<At&&J->Elapsed>=At)M->Audio->Beep(1240,.008f,.1f,0,TEXT("square"));
    if(J->Source==1)for(double At=PulsarPeriod;At<=SourceSeconds();At+=PulsarPeriod)if(Was<At&&J->Elapsed>=At)M->Audio->Beep(820,.012f,.16f,0,TEXT("square"));
   }
   // GAMEPLAY-LOOP-01: the receiver says it as soon as the first extra tick is on tape (once a take)
   if(PlainAnomaly(*J)&&!J->TraceTicks.IsEmpty()&&Was<J->TraceTicks[0]&&J->Elapsed>=J->TraceTicks[0]&&M->UI)M->UI->Toast(TEXT("ANOMALY DETECTED / extra ticks off the work card. Let the take run."),4);
   if(J->Elapsed>=SourceSeconds()&&!bCrossRunning)
   {
    if(DayThreePair(*J))J->ReferenceEndedAt=WorldClock;
    FinishDesk(*J); // LOOP-DESK-20261120: the share held decides the quality the take ends with
    // GAMEPLAY-LOOP-01 (Tom, 12 November): the unusual take has no chart to fetch. RX-ANOMALY-FLOW-20261113 (Tom 13 November): it is
    // retained on the receiver's RECORD tab, with its 8-second reference (RetainTake), before the reel deck. The instrument
    // discrepancies and routine work keep their chart.
    // LOOP-SIMPLE-20261124 (s47.loop.DeckDecides): the station retains it by itself; the reel deck is the next step
    if(PlainAnomaly(*J)){J->Stage=EJobStage::Recorded;S47AlienAgenda::Answer(WorldClock); /* ALIEN-AGENDA-20261124: the light may answer a take of them */Changed(DeckRetain()?FString(DeckNextLine()):FString(TEXT("ANOMALY ON TAPE. RECEIVER (centre PC), RECORD tab: press RETAIN TAKE.")),S47Feedback::TierOf(S47Feedback::EEvent::AnomalyOnTape));}
    // LOOP-SIMPLE-20261124 (s47.loop.AutoFile): a routine take keeps its original by itself; no chart to fetch, OPS next
    else if(AutoKeepRoutine(*J))Changed(TEXT("RECORDING COMPLETE. The original is kept in the notebook by itself; no chart to collect. NEXT: OPS (corner PC), DAILY WORK: register the routine result."),S47Feedback::TierOf(S47Feedback::EEvent::ChartQueued));
    else {J->Stage=EJobStage::Chart;Changed(TEXT("PRINTER: Recording complete; paper feed queued. Wait for the printer to finish, then collect the original chart."),S47Feedback::TierOf(S47Feedback::EEvent::ChartQueued));}
   }
  }
 }
 if(J->bControl&&J->ControlAt<8)
 {
  if(J->Phenomenon==TEXT("wrong_source"))
  {
   const double Az=TargetAz()+BeamOffsets[J->BeamPoint];
   J->BeamSettle=EncodersAt(Az,TargetEl())?FMath::Min(1.,J->BeamSettle+Dt):0;
   if(J->BeamSettle>=1)
   {
    const double Sample=FMath::Min(Dt*ArrayMeasurementRate(),8./3.-J->BeamSample);
    J->BeamSample+=Sample;J->ControlAt=FMath::Min(8.,J->ControlAt+Sample);
    if(J->BeamSample>=8./3.-1e-6)
    {
     double ActualAz=0,ActualEl=0;int32 Count=0;
     for(int32 I=0;I<27;++I)if(M->Web->DishRemoteAvailable(I)){ActualAz+=M->Web->DishAz(I);ActualEl+=M->Web->DishEl(I);++Count;}
     ActualAz/=FMath::Max(1,Count);ActualEl/=FMath::Max(1,Count);
     J->BeamAz.Add(ActualAz);J->BeamEl.Add(ActualEl);J->BeamAmplitude.Add(BeamLevel(ActualAz,TargetAz()+.5));
     if(J->BeamPoint<2){++J->BeamPoint;PointBeamControl();}
     else {J->bBeamVerified=true;J->ControlAt=8;Changed(TEXT("OPS (corner PC): DAILY WORK / Select this job and press Compare and register the retained instrument measurements. West, east and centre sampling is complete; the array is back at centre."));if(Director)Director->Use(TEXT("ff:control"));}
    }
   }
  }
  else
  {
   const double ControlWas=J->ControlAt;
   J->ControlAt=FMath::Min(8.,J->ControlAt+Dt);
   CaptureInput.Quality=1.; // independently driven internal reference, not a sky reception claim
   QueueCapture(J->CaptureControl,ControlWas,J->ControlAt,Dt,1,CaptureInput); // The internal reference runs at full speed whatever the array can do.
   if(J->ControlAt>=8)
   {
    J->ControlReferenceClock=WorldClock;J->ControlReceiverClock=WorldClock+(J->Phenomenon==TEXT("time_disagreement")?3.2:0);J->bClockMeasured=J->Phenomenon==TEXT("time_disagreement");
    if(J->bClockMeasured)Changed(TEXT("OPS (corner PC): DAILY WORK / Select this job and press Compare and register the retained instrument measurements to compare original and control clock offsets."));
    else if(J->Phenomenon==TEXT("duplicate_print"))Changed(TEXT("PRINTER: Register check complete; duplicate feed queued. Wait for the printer to finish, then collect and compare it with the retained original at OPS (corner PC)."));
    else if(PlainAnomaly(*J))Changed(J->bAudioReviewed?FString():FString(J->bPrinted?(RepeatReview()?TEXT("REFERENCE ON TAPE. NEXT: REEL DECK (wall table). Cue to the extra ticks and play them, then MARK and RETAIN."):TEXT("REFERENCE ON TAPE. NEXT: REEL DECK (wall table), play the take and its reference, mark the extra ticks, press RETAIN.")):TEXT("REFERENCE ON TAPE. RECEIVER (centre PC), RECORD tab: press RETAIN TAKE."))); // RX-ANOMALY-FLOW-20261113
    else Changed(TEXT("REEL DECK (wall table): Review the original and control recordings; the internal control is complete."));
    // (D45-20261110: a control recorded before the chart was collected says the same; the chart waits at the printer for OPS)
    if(Director)Director->Use(TEXT("ff:control"));
   }
  }
 }
}
FVector2D FS47FreeformSession::CrossOffsetNow()const{return Cross[FMath::Clamp(CrossPoint,0,4)];} // LOOP-DESK-20261120
void FS47FreeformSession::PointCross()
{
 Settle=CrossSample=0;if(M&&M->Web)M->Web->PointDishes(TargetAz()+Cross[CrossPoint].X,TargetEl()+Cross[CrossPoint].Y,2.2);
}
void FS47FreeformSession::PointBeamControl()
{
 FJob* J=Job();if(!J)return;J->BeamSettle=J->BeamSample=0;
 if(M&&M->Web)M->Web->PointDishes(TargetAz()+BeamOffsets[J->BeamPoint],TargetEl(),2.2);
}
// TURN-ENVELOPE-20261124 (s47.array.SlewTime): POINT ARRAY's move at a believable pace, each dish at its own speed for its own
// move so that they arrive together (S47ArrayWork::BelievableSlew: the angle at 2 deg/s, never quicker than Base, lengthened to at most 8 s);
// off: every dish at Base as before. The encoders (PointReady) and Settle wait for the real arrival either way.
static void S47PointArrayAtPace(AS47Web* W,double Az,double El,double Base)
{
 if(!W)return;
 if(!S47ArrayWork::SlewTime()){W->PointDishes(Az,El,Base);return;}
 const double ToEl=FMath::Clamp(El,-5.,90.);double Most=0,Old=0,Wide=0;
 for(int32 I=0;I<W->DishCount();++I)
 {
  const double DAz=Az-W->DishAz(I),DEl=ToEl-W->DishEl(I); // (the drives step the plain difference, AS47Web::Tick)
  const double Slew=S47ArrayWork::BelievableSlew(DAz,DEl,Base);
  if(W->PointDish(I,Az,El,Slew)){Most=FMath::Max(Most,S47ArrayWork::SlewSeconds(DAz,DEl,Slew));Old=FMath::Max(Old,S47ArrayWork::SlewSeconds(DAz,DEl,Base));Wide=FMath::Max(Wide,FMath::Max(FMath::Abs(DAz),FMath::Abs(DEl)));}
 }
 UE_LOG(LogTemp,Display,TEXT("S47: array slew: to az %.1f el %.1f, the widest move %.1f deg in %.1f s (the old drives at %.0f deg/s: %.1f s; s47.array.SlewTime 1)"),Az,ToEl,Wide,Most,Base,Old);
}
void FS47FreeformSession::ReleaseForNewJob()
{
 // D48-20261110 (Tom: many array tests in a row with only RECORDS and POINT ARRAY): a job is its own pointing and its own tuning. When the
 // last job's array and receiver would still serve this one (the same bearing, or a card that is the same), the array is released to
 // zenith and the receiver stands down, so this job has to be pointed and tuned for real. A different target needed the slew anyway.
 const FJob* J=CurrentJob();if(!J||ArrayJob.IsEmpty()||ArrayJob==J->Id||J->Stage!=EJobStage::New||!M||!M->Web||!M->Story||!M->Web->IsLoaded()){return;}
 ArrayJob.Empty();AimJob.Empty();
 bool bThere=false;int32 Count=0;
 for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishRemoteAvailable(I)){++Count;if(FMath::Abs(FMath::FindDeltaAngleDegrees(M->Web->DishAz(I),TargetAz()))<=.5&&FMath::Abs(M->Web->DishEl(I)-TargetEl())<=.5)bThere=true;else{bThere=false;break;}}
 auto& R=M->Story->Rx;const auto P=EffectiveProfile(*J);
 const bool bTuned=R.Pass(P);
 if(!(Count>0&&bThere)&&!bTuned)return;
 if(Count>0&&bThere)S47PointArrayAtPace(M->Web.Get(),0,90,9); // TURN-ENVELOPE-20261124
 if(bTuned)
 {
  R.Frequency=P.F+(P.F+.4<=S47Signal::FMax?.4:-.4);
  R.Gain=FMath::Clamp(P.Gain[0]>=10?P.Gain[0]-8:P.Gain[1]+8,0.,100.);
  R.Bandwidth=FMath::Clamp(P.Bw[0]>=10?P.Bw[0]-8:P.Bw[1]+8,0.,100.);
 }
 Feedback=S47TextCritic::T(TEXT("TRACKING (right PC): Point the array and tune the card for this job first."),TEXT("TRACKING (right PC): The array was left on the last target and the receiver on its tuning. Point the array for this job and tune its work card."));
}
bool FS47FreeformSession::SelectJob(int32 Index)
{
 if(!Work.IsValidIndex(Index))return false;
 if(Tutorial>0&&Work[Index].Id!=TutorialJobId){Changed(TEXT("Finish your FIRST SHIFT job before switching work orders. The other jobs will still be waiting in DAILY WORK."));return false;}
 const FJob* Current=CurrentJob();if(Current&&(Current->Stage==EJobStage::Integrating||(Current->bControl&&Current->ControlAt<8))){Changed(TEXT("Finish the active recording or control before selecting another job."));return false;}
 CaptureStartStage=0;if(TapeCapture)TapeCapture->Stop();
 Selected=Index;FieldFocus=-1;bGuideFocus=false;Settle=0;bCrossRunning=false;bAudioPlaying=false;AudioCursor=0;
 // D45-20261110: the card's bearing is the receiver's bearing from the moment the job is chosen, so the target is on the receiver at
 // once; pointing is still judged by the encoders (PointReady, ReceiverReady).
 if(M&&M->Story)M->Story->Rx.Azimuth=TargetAz();
 ReleaseForNewJob(); // D48-20261110
 Changed();return true;
}
FString FS47FreeformSession::ThirdCardChoice(const FJob& J)const
{
 if(!S47LoopLedger::On()||J.Slot!=2||J.Stage!=EJobStage::New||J.CaseTest>=0||J.bDuplicateRejected||TrainingCard(J))return FString();
 return J.Source==3?FString(TEXT("Or hydrogen drift at the plain rate: choose at OPS.")):FString::Printf(TEXT("Or Virgo A for $%d more: choose at OPS."),S47LoopLedger::VirgoPay);
}
bool FS47FreeformSession::ChooseThird(bool bVirgo)
{
 FJob* J=Job();if(!J||J->Slot!=2||J->Stage!=EJobStage::New)return false;J->Source=bVirgo?3:2;J->Card=FS47FreeformJobs::Make(JobSeed,J->Day,J->Slot,J->Source);J->bGenerated=true;if(M&&M->Story)M->Story->Rx.Azimuth=TargetAz();Changed();return true; // D45-20261110
}
bool FS47FreeformSession::PointSelected()
{
 if(Tutorial==1){Feedback=TEXT("OPS (corner PC): Open DAILY WORK, read the job card and accept your first job before pointing the array.");Changed(Feedback);return false;}
 FJob* J=Job();if(!J||J->Stage>EJobStage::Pointed||!M||!M->Web||!HasPower())return false;
 if(EveningGated(*J)){Feedback=EveningLine(*J);Changed(Feedback);return false;}
 FieldFocus=-1;bGuideFocus=false;
 J->Stage=EJobStage::Pointed;Settle=0;bCrossRunning=false;ArrayJob=J->Id; // D48-20261110: this job now holds the array
 M->Story->Rx.Azimuth=TargetAz(); // The physical pointing command is the receiver bearing too.
 // TURN-ENVELOPE-20261124: at a believable pace (S47PointArrayAtPace)
 S47PointArrayAtPace(M->Web.Get(),TargetAz(),TargetEl(),9);CommandFeedback();Changed(SkyAcquired()?TEXT("TRACKING (right PC): Command sent. Wait for encoder agreement, then tune and start recording at RECEIVER (centre PC)."):FindOnReceiver()?TEXT("TRACKING (right PC): Command sent. The array turns to the card's field. At RECEIVER (centre PC), find the source on the ACQUIRE sky chart, then tune and record."):TEXT("TRACKING (right PC): Command sent. Wait for encoder agreement, then at RECEIVER (centre PC) find the source on the ACQUIRE sky chart, then tune and record."));return true; // RX-ACQUIRE-SKY-20261113, FIND-ONCE-20261124
}
bool FS47FreeformSession::ReceiverReady() const
{
 // RX-ACQUIRE-SKY-20261113: and the source found on the sky chart, where that rule is live (SkyAcquired).
 const FJob* J=CurrentJob();return J&&J->Stage==EJobStage::Pointed&&HasPower()&&PointReady()&&Settle>=1&&SkyAcquired()&&M&&M->Story&&M->Story->Rx.Pass(EffectiveProfile(*J));
}
FString FS47FreeformSession::ReceiverNextAction() const
{
 const FJob* J=CurrentJob();if(!J)return TEXT("OPS (corner PC): Select an observation in DAILY WORK.");
 if(EveningGated(*J))return AvailableActivities();
 if(J->Stage==EJobStage::Chart||J->Stage==EJobStage::Packet||J->Stage==EJobStage::Filed)return JobNextAction(*J);
 if(!HasPower()){if(PrinterProgress()>=1)return PrinterHint();return SkyMainsOut()&&!bPowerFault?TEXT("MAINS OUT, NO FAULT ON THE FEEDER YET. The fuelled standby generator behind the control room carries the station."):TEXT("Restore the SARO feeder, or start the fuelled standby generator outside behind the control room.");}
 if(J->Stage>=EJobStage::Chart)return JobNextAction(*J);
 // A case test states its physical precondition before the player commits the array.
 if(J->CaseTest>=0&&J->Stage<=EJobStage::Pointed){const FString Missing=CasePrecondition(*J);if(!Missing.IsEmpty())return Missing;}
 if(M&&M->Web&&J->Stage<=EJobStage::Integrating&&ArrayBlocked())return ArrayMeasurementStatus();
 if(J->Stage==EJobStage::New)return FindOnReceiver()||SourceFound()?TEXT("TRACKING (right PC): Point the array at the selected source."):TEXT("TRACKING (right PC): Find the selected source by ear on the plot, then point the array."); // TRACK-REQUIRED-20261124
 if(J->Stage==EJobStage::Integrating)
 {
  if(!M||!M->Story||!M->Story->Rx.Pass(EffectiveProfile(*J)))return TEXT("RECEIVER (centre PC): Restore the work card tuning to resume recording; valid seconds are retained.");
  // Critic 12 Nov: the extra-tick take keeps its original as it ends (RetainOriginal): its next place is the reel deck, not the printer.
  if(bCrossRunning&&CrossWaiting())return FString::Printf(TEXT("TRACKING (right PC), CALIBRATION / 5-POINT: click %s on the cross (AUTO SCAN does it slower)."),S47LoopDesk::PointName(CrossPoint)); // LOOP-DESK-20261120
  if((!PointReady()||Settle<1)&&bCrossRunning&&CrossByHand())return FString::Printf(TEXT("TRACKING (right PC): The array is slewing to %s on the cross; its level reads once the dishes settle."),S47LoopDesk::PointName(CrossPoint));
  if((!PointReady()||Settle<1)&&bCrossRunning&&PlainAnomaly(*J))return DeckDecides()?TEXT("TRACKING (right PC): Automatic reference scan in progress. Wait for the samples; the take goes on, then the REEL DECK (wall table)."):TEXT("TRACKING (right PC): Automatic reference scan in progress. Wait for the samples; the take goes on, then RETAIN TAKE on the RECORD tab."); // LOOP-SIMPLE-20261124
  if(!PointReady()||Settle<1)return bCrossRunning?(AutoFiles(*J)?TEXT("TRACKING (right PC): Automatic reference scan in progress. Wait for the samples; register the result at OPS when recording finishes."):TEXT("TRACKING (right PC): Automatic reference scan in progress. Wait for the samples; collect the original at the PRINTER when recording finishes.")):TEXT("TRACKING (right PC): Restore array pointing to resume recording; valid seconds are retained.");
 }
 // GAMEPLAY-LOOP-01: the unusual take says so for as long as it is written
 if(J->Stage==EJobStage::Integrating&&PlainAnomaly(*J))return AnomalyShow()>=EAnomalyShow::BlinkOn?(DeckDecides()?TEXT("RECEIVER (centre PC): ANOMALY DETECTED. Let the take run to the end; then the REEL DECK (wall table)."):TEXT("RECEIVER (centre PC): ANOMALY DETECTED. Let the take run to the end; then RETAIN TAKE on the RECORD tab.")):TEXT("RECEIVER (centre PC): Recording. Let the take run to the end."); // Tom 15 Nov: nothing of the anomaly before the reveal
 // D45-20261110 (Tom: the task card flickered with the count): the line names the step, the receiver's own readout counts.
 if(J->Stage==EJobStage::Integrating&&DriftLive(*J)&&M&&M->Story)return DeskStatus(*J); // LOOP-DESK-20261120
 if(J->Stage==EJobStage::Integrating)return FString::Printf(TEXT("RECEIVER (centre PC): Recording at the receiver (%s/27 antennas). Keep the tuning, pointing and power valid until the take ends."),*S47RxLook::Num(double(AvailableDishCount())));
 if(J->Stage!=EJobStage::Pointed)return JobNextAction(*J);
 if(!PointReady())return TEXT("TRACKING (right PC): Wait for the commanded direction. If movement stops, inspect isolated elements at ARRAY (left PC).");
 if(Settle<1)return SkyAcquired()?TEXT("RECEIVER (centre PC): Wait one second for the array to settle, then tune the work card."):TEXT("RECEIVER (centre PC): Wait one second for the array to settle, then find the source on the ACQUIRE sky chart.");
 // RX-ACQUIRE-SKY-20261113: the array is on the card; the receiver has to find the source on its chart before the frequency search
 if(!SkyAcquired())return TEXT("RECEIVER (centre PC): ACQUIRE. Steer the reticle to where the bearings cross.");
 const auto P=EffectiveProfile(*J);const auto& R=M->Story->Rx;
 if(R.Pass(P))return AnomalyAhead()&&AnomalyShow()>=EAnomalyShow::BlinkOn?(DeckDecides()?TEXT("RECEIVER (centre PC): ANOMALY DETECTED. RECORD tab: press START RECORDING; the take is kept by itself, then the REEL DECK (wall table)."):TEXT("RECEIVER (centre PC): ANOMALY DETECTED. RECORD tab: press START RECORDING, then RETAIN TAKE.")):TEXT("RECEIVER (centre PC): TUNE tab: press START RECORDING to record this source.");
 if(FMath::Abs(R.Frequency-P.F)>P.FTol)return FString::Printf(TEXT("RECEIVER (centre PC): Tune FREQUENCY to %s MHz (now %s). Watch the carrier peak and received percentage."),*S47RxLook::Num(P.F,3),*S47RxLook::Num(R.Frequency,3));
 if(R.Gain<P.Gain[0]||R.Gain>P.Gain[1])return FString::Printf(TEXT("RECEIVER (centre PC): Set GAIN between %s and %s (now %s)."),*S47RxLook::Num(P.Gain[0]),*S47RxLook::Num(P.Gain[1]),*S47RxLook::Num(R.Gain));
 if(R.Bandwidth<P.Bw[0]||R.Bandwidth>P.Bw[1])return FString::Printf(TEXT("RECEIVER (centre PC): Set BANDWIDTH between %s and %s kHz (now %s)."),*S47RxLook::Num(P.Bw[0]),*S47RxLook::Num(P.Bw[1]),*S47RxLook::Num(R.Bandwidth));
 return TEXT("RECEIVER (centre PC): Fine-tune until the received carrier reaches 100%.");
}
// RX-TABS-DUE-20261113 (Tom 13 Nov: «På receiver: tab som Tuning etc. må blinke når de skal brukes»): ReceiverNextAction's steps, in its
// order, as the tab that holds each one. A step done elsewhere (tracking, the reel deck, OPS, the printer, the binder) or a wait marks
// no tab; nor does the tab already open (its own key carries the cue there: START RECORDING, RECORD INTERNAL CONTROL).
int32 FS47FreeformSession::RxDueTab(const FRxDueIn& In)
{
 auto Pick=[&In](int32 Tab){return Tab==In.Open?-1:Tab;};
 if(!In.bJob||In.bGated||In.bTutorialGate)return -1;
 // After the take: JobNextAction. Only the internal control is the receiver's (its RECORD tab); an unusual take with its case open
 // may be compared on DATA until that page has been seen.
 // RX-ANOMALY-FLOW-20261113: the extra-tick take is retained on RECORD before anything else.
 if(In.Stage>=EJobStage::Chart)return In.bRetain||In.bCanControl?Pick(RxRecord):In.bDataAsk?Pick(RxData):-1;
 if(!In.bPower||In.bCaseWaits)return -1;
 // Tom 13 Nov («ARRAY ikke pulser før tracking»): the pointing is done at the TRACKING PC, so before it nothing is due here, not
 // even ARRAY for too few antennas (TRACKING's own line says so); from Pointed on the rules below hold.
 if(In.Stage==EJobStage::New)return -1;
 if(In.bArrayBlocked)return Pick(RxArray); // isolated antennas: the ARRAY tab shows which
 if(In.Stage==EJobStage::Integrating)
 {
  if(!In.bTuned)return Pick(RxTune);
  if(!In.bPointReady||!In.bSettled)return In.bCrossRunning?-1:Pick(RxArray); // the reference scan is a wait
  return In.bPlainTake?Pick(RxRecord):-1; // recording: keep it valid (RX-ANOMALY-FLOW-20261113: the extra-tick take is retained on RECORD next)
 }
 if(!In.bPointReady)return Pick(RxArray); // slewing
 if(!In.bSky)return Pick(RxAcquire);
 // tune the card, then START RECORDING on TUNE; RX-ANOMALY-FLOW-20261113 (Tom): ANOMALY DETECTED leads to RECORD, which records and retains it
 return In.bAnomalyAhead?Pick(RxRecord):Pick(RxTune);
}
bool FS47FreeformSession::RxDataAsk(const FJob& J)const
{
 if(!PlainAnomaly(J)||J.TraceTicks.IsEmpty()||J.Stage<EJobStage::Chart||RxDataSeenJob==J.Id)return false;
 const auto* C=Cases.Get(0);return C&&C->bOpen&&!C->bConcluded&&Cases.RefTriesLeft(0)>0;
}
int32 FS47FreeformSession::ReceiverDueTab()const
{
 // Asked by each tab every frame: worked out once a frame.
 if(RxDueFrame==GFrameCounter)return RxDueCache;
 FRxDueIn In;In.Open=ReceiverTab;
 if(const FJob* J=CurrentJob())
 {
  In.bJob=true;In.Stage=J->Stage;In.bGated=EveningGated(*J);In.bTutorialGate=Tutorial==1;In.bPower=HasPower();
  In.bCaseWaits=J->CaseTest>=0&&J->Stage<=EJobStage::Pointed&&!CasePrecondition(*J).IsEmpty();
  In.bArrayBlocked=M&&M->Web&&J->Stage<=EJobStage::Integrating&&ArrayBlocked();
  In.bPointReady=PointReady();In.bSettled=Settle>=1;In.bSky=SkyAcquired();
  In.bTuned=M&&M->Story&&M->Story->Rx.Pass(EffectiveProfile(*J));
  In.bCrossRunning=bCrossRunning;In.bCanControl=CanRecordControl();In.bDataAsk=RxDataAsk(*J);
  In.bAnomalyAhead=J->Stage==EJobStage::Pointed&&ReceiverReady()&&AnomalyAhead();In.bPlainTake=J->Stage==EJobStage::Integrating&&PlainAnomaly(*J);In.bRetain=RetainWaits(*J);
 }
 RxDueFrame=GFrameCounter;RxDueCache=RxDueTab(In);return RxDueCache;
}
bool FS47FreeformSession::OpsWorkDueFor(EJobStage Stage,const FString& Next)
{
 return (Stage==EJobStage::Chart||Stage==EJobStage::Recorded)&&(Next.StartsWith(TEXT("OPS (corner PC)"))||Next.StartsWith(TEXT("OPS / DAILY WORK")));
}
bool FS47FreeformSession::OpsWorkDue()const
{
 const FJob* J=CurrentJob();return J&&Tutorial==0&&OpsWorkDueFor(J->Stage,JobNextAction(*J));
}
bool FS47FreeformSession::FirstPulseDue(const FJob& Candidate) const
{
 // The game's first question: the first pulsar anyone records here has the extra ticks on it. Never again by this rule, and
 // never in a save that has already recorded one. Developer fixtures keep their own (TestFirstPulse).
 if((M&&M->Flow&&M->Flow->bDevRun&&!bTestFirstPulse)||(!M&&!bTestFirstPulse))return false;
 if(Tutorial>0||Candidate.Source!=1||Candidate.Slot!=1||Candidate.CaseTest>=0||Findings.Contains(TEXT("pulse-review")))return false;
 return !Work.ContainsByPredicate([&](const FJob& J){return &J!=&Candidate&&J.Source==1&&J.Stage>EJobStage::Pointed;});
}
bool FS47FreeformSession::StartAcquisition()
{
 // LOOP-WEEK1-20261120 (s47.loop.Week1): while the big night has the array on it by itself, RECORD keeps a take of that
 {FString BigSaid;if(Happenings&&Happenings->BigTakeNow(BigSaid)){Feedback=BigSaid;Changed(BigSaid,S47Feedback::TierOf(S47Feedback::EEvent::AnomalyDetected));return true;}}
 if(Tutorial==1){Feedback=TEXT("Accept your FIRST SHIFT job in OPS / DAILY WORK before recording.");return false;}
 FJob* J=Job();
 if(J&&DayThreePair(*J)&&!ReferenceWindow(WorldClock,J->Id==NightReferenceId)){Changed(TEXT("The observing window for this reference has closed."));return false;}
 if(!ReceiverReady()){Feedback=ReceiverNextAction();return false;}
 if(J->CaseTest>=0)
 {
  if(!Cases.Get(J->CaseLine)||!Cases.Get(J->CaseLine)->bOpen||Cases.Get(J->CaseLine)->bConcluded){Feedback=TEXT("This case test no longer belongs to an open case.");return false;}
  const FString Missing=CasePrecondition(*J);if(!Missing.IsEmpty()){Feedback=Missing;Changed(Feedback);return false;}
  if(CaseCondition(J->CaseLine,J->CaseTest)==ECaseCondition::RelaySwap&&!Consume(TEXT("relay"))){Feedback=TEXT("Case test: no spare relay in the depot. Buy one at Caliche.");Changed(Feedback);return false;}
 }
 FieldFocus=-1;bGuideFocus=false;
 FString TakePhenomenon;bool bOut=false;
 // GAMEPLAY-LOOP-01: the receiver said ANOMALY DETECTED by the same rule; critic 12 Nov: by the same answer, decided once (DecideTake).
 const bool bOdd=DecidedTake(*J,TakePhenomenon,bOut);
 J->Stage=EJobStage::Integrating;J->Elapsed=0;J->bAnomaly=bOdd;J->Phenomenon=TakePhenomenon;
 J->bTakeOut=bOdd&&bOut; // LOOP-SLIP-IN-PACKET-20261113: kept past the pointing, so the packet's bearing can say it is the same thing
 // FIELD-SOURCES-20261114 trinn 1: the source of what is out there tonight, named. Trinn 2: any extra pulse with no instrument cause
 // has its source and cause (PulseSourceFor; decided already when the take was, DecideTake), and only the unknown stays "out tonight".
 if(!bOdd||!TakePhenomenon.IsEmpty()||J->CaseTest>=0)J->SourceId.Empty();
 else if(J->SourceId.IsEmpty()){bool bStillOut=J->bTakeOut;J->SourceId=PulseSourceFor(*J,bStillOut);J->bTakeOut=bStillOut;}
 SourceLink(J->SourceId,TEXT("signal"),J->Id);
 if(bOut)UE_LOG(LogTemp,Display,TEXT("S47: freeform: card %s (slot %d, source %d) shows a discrepancy from what is out there tonight"),*J->Id,J->Slot+1,J->Source);
 J->TraceTicks.Reset();J->bLegacyTrace=false;if(J->bAnomaly&&!Specialized(J->Phenomenon))for(double At:Ticks)J->TraceTicks.Add(At);
 J->ReferenceClock=WorldClock;J->ReceiverClock=WorldClock+(J->Phenomenon==TEXT("time_disagreement")?3.2:0);
 // The hidden cause decides what the physical test actually records; the player hears or reads it.
 if(J->CaseTest>=0)
 {
  J->bCaseValid=true;const auto* C=Cases.Get(J->CaseLine);const bool bPresent=C&&FS47FreeformCases::PresentFor(J->CaseLine,C->Truth,J->CaseTest);
  if(FS47FreeformCases::Def(J->CaseLine).Observable==FS47FreeformCases::EObservable::ExtraTicks){if(bPresent)for(double At:Ticks)J->TraceTicks.Add(At);}
  else J->ReceiverClock=WorldClock+(bPresent?FS47FreeformCases::ClockOffset:0);
 }
 int32 Available=0;for(int32 I=0;I<27;++I)Available+=M->Web->DishRemoteAvailable(I)?1:0;J->Quality=double(Available)/27;
 double ActualAz=0;for(int32 I=0;I<27;++I)if(M->Web->DishRemoteAvailable(I))ActualAz+=M->Web->DishAz(I);
 ActualAz/=FMath::Max(1,Available);J->ReceivedLevel=BeamLevel(ActualAz,TargetAz()+(J->Phenomenon==TEXT("wrong_source")?.5:0));
 if(DayThreePair(*J))J->ReferenceTunedMHz=M->Story->Rx.Frequency;
 J->RecordingSoundVersion=2;J->RecordingGain=FMath::Clamp(M->Story->Rx.Gain,0.,100.);J->RecordingBandwidth=FMath::Clamp(M->Story->Rx.Bandwidth,0.,100.);
 J->RecordingQuality=FMath::Clamp(M->Story->Rx.Quality(EffectiveProfile(*J))*ReceiverReception(),0.,1.);
 J->AsHeard.Reset(); // SIGNAL-EXT-04: a new take keeps what it hears as it is written (StepWork), never what an earlier take of this job heard
 // CAPTURE-ANY-NIGHT-20261118: every night's pulsar card (slot 1, 18 s, the capture track's length) keeps its own receiver sound, not
 // only the first night's: Continue (Source==1), the control (StartControl) and the anomaly (SetAnomaly, today's slot 1) already
 // take any day's pulsar. Day 1 alone dated from before day-1 cards lapsed at 08:00.
 if(!FParse::Param(FCommandLine::Get(),TEXT("NoSound"))&&J->Source==1&&J->Slot==1&&J->CaseTest<0&&FMath::IsNearlyEqual(SourceSeconds(),18.,1e-6))
 {J->CaptureOriginal.Begin(J->Id+TEXT("/original"),false,J->TraceTicks);if(LiveCapture)LiveCapture->Stop();}
 bCrossRunning=J->Source==0;CrossPoint=0;IntegrationPulse=0;
 J->DeskHeld=J->DeskCounted=0;DeskWas=-1;bCrossAuto=false;CrossIdle=0; // LOOP-DESK-20261120: a take begins unmeasured; the cross by hand again
 if(bCrossRunning&&!CrossByHand())PointCross();
 else if(bCrossRunning)Settle=CrossSample=0;
 if(PlainAnomaly(*J)){DetectedJob=J->Id;Changed(DeckDecides()?TEXT("ANOMALY DETECTED. RECEIVER (centre PC): Recording. Let the take run to the end, then the REEL DECK (wall table)."):TEXT("ANOMALY DETECTED. RECEIVER (centre PC): Recording. Let the take run to the end, then RETAIN TAKE on the RECORD tab."),S47Feedback::TierOf(S47Feedback::EEvent::AnomalyDetected));return true;}
 if(bCrossRunning&&CrossByHand()){Changed(TEXT("RECEIVER (centre PC): Recording started. TRACKING (right PC), CALIBRATION / 5-POINT: click NORTH to slew the array onto the first point of the cross."),S47Feedback::TierOf(S47Feedback::EEvent::RecordingStarted));return true;} // LOOP-DESK-20261120
 Changed(TEXT("RECEIVER (centre PC): Recording started. Keep tuning, pointing and power valid until the take ends."),S47Feedback::TierOf(S47Feedback::EEvent::RecordingStarted));return true; // D45-20261110: the end of the take says what comes next
}
bool FS47FreeformSession::TakeAnomalous(const FJob& J,FString& Phen,bool& bOutThere)const
{
 const bool bFirstPulse=FirstPulseDue(J);
 // CASES-WARD-20261124 (s47.loop.CasesFromWeek2): the instrument comparisons wait for week two: a card of week one is not made odd by one
 const bool bHeldControls=ControlStepsHeld(J.Day);
 const bool bOddEvent=bAnomaly&&!(bHeldControls&&Specialized(PhenomenonId));
 // After the first case, the next ordinary evening pulsar card can expose the receiver clock path.
 // A live instrument event keeps its own reading. An original already on the desk is the route into the case.
 const auto* First=Cases.Get(0);
 const auto* ClockCase=Cases.Get(1);
 const bool bClockFollowup=!bHeldControls&&Tutorial==0&&J.Day>=2&&J.Source==1&&J.Slot==1&&J.CaseTest<0&&!bOddEvent&&!bFirstPulse
  &&First&&First->bConcluded&&ClockCase&&!ClockCase->bOpen
  &&!Work.ContainsByPredicate([&J](const FJob& Existing)
   {return &Existing!=&J&&Existing.Phenomenon==TEXT("time_disagreement")&&Existing.Stage>=EJobStage::Integrating&&Existing.Stage<EJobStage::Filed;});
 if(bClockFollowup)
 {
  Phen=TEXT("time_disagreement");bOutThere=false;return true;
 }
 // CHAIN-1-20261109: what is out on the land tonight unsettles the pulsar card (no instrument fault of the Director's needed): the
 // plain discrepancy, extra ticks outside the reference period, with no instrument cause to find.
 // LOOP-ANOMALY-ANY-CARD-20261113 (→ M7): from day AnyCardFrom on the third card too (OddCarries); the instrument faults stay the pulsar's.
 // FIELD-SOURCES-20261114 trinn 2: a local cause left as it is (the loose cable, the rig) stays on the pulsar card (PulseStanding)
 const bool bStands=J.CaseTest<0&&!bOddEvent&&!bFirstPulse&&PulseStanding(J)!=nullptr;
 bOutThere=!bStands&&OddCarries(J)&&J.CaseTest<0&&!bOddEvent&&!bFirstPulse&&OutThereTonight();
 const bool bOdd=(J.Slot==1&&bOddEvent&&J.CaseTest<0)||bFirstPulse||bOutThere||bStands;
 Phen=bOdd&&!bOutThere&&!bStands&&!(bFirstPulse&&!bOddEvent)?PhenomenonId:FString();
 return bOdd;
}
int32 FS47FreeformSession::OddCarrier(int32 Seed,int32 Day)
{
 if(Day<AnyCardFrom)return 1;
 // explicit integer mixing (no hash implementation dependency): the same seed and day, the same card, in any Continue
 uint32 V=uint32(Seed)*0x9E3779B1u^(uint32(Day)+0x4f444431u)*0x85EBCA77u;V^=V>>15;V*=0x2C1B3C6Du;V^=V>>12;V*=0x297A2D39u;V^=V>>15;
 return (V&1u)?2:1;
}
bool FS47FreeformSession::OutTakeTonight(const FJob& Except)const
{
 const int32 Night=NightOf(WorldClock);
 return Work.ContainsByPredicate([&](const FJob& X)
 {
  if(&X==&Except||X.CaseTest>=0)return false;
  if(X.Stage==EJobStage::Pointed)return X.TakeDecided==1&&X.bTakeOut;
  return X.Stage>EJobStage::Pointed&&X.bAnomaly&&X.Phenomenon.IsEmpty()&&X.ReferenceClock>0&&NightOf(X.ReferenceClock)==Night;
 });
}
bool FS47FreeformSession::OddCarries(const FJob& J)const
{
 // LOOP-LEDGER-20261120 (s47.loop.Ledger): a Virgo A night card that day (chosen at OPS, or the week's own) takes the night's odd take on
 // the night card's days and on half the pulsar's (S47LoopLedger::VirgoCarrier), from VirgoFrom: moved, never added (one a night, and
 // only what is out there tonight, as ever)
 const bool bVirgo=J.CaseTest<0&&J.Day>=S47LoopLedger::VirgoFrom&&S47LoopLedger::On()&&Work.ContainsByPredicate([&J](const FJob& X){return X.Day==J.Day&&X.Slot==2&&X.Source==3&&X.CaseTest<0;});
 // Before AnyCardFrom, as ever: the pulsar's card (an incident card is a pulsar card too).
 if(!bVirgo&&(J.Day<AnyCardFrom||J.CaseTest>=0))return J.Slot==1;
 if(J.Slot!=1&&J.Slot!=2)return false; // never the pointing cross
 if(OutTakeTonight(J))return false; // at most one a night
 const int32 Carrier=bVirgo?S47LoopLedger::VirgoCarrier(JobSeed,J.Day,J.Day>=AnyCardFrom?OddCarrier(JobSeed,J.Day):1):OddCarrier(JobSeed,J.Day);
 if(J.Slot==Carrier)return true;
 // the other card only once the day's carrier is past without it (worked plainly: its gates did not fit when it was tuned)
 return Work.ContainsByPredicate([&](const FJob& X){return &X!=&J&&X.bGenerated&&X.Day==J.Day&&X.Slot==Carrier&&X.CaseTest<0&&X.Stage>EJobStage::Pointed&&!X.bAnomaly;});
}
bool FS47FreeformSession::MarksTight(double In,double Out)
{
 return MarkCoversTicks(In,Out)&&Out-In<=(Ticks[UE_ARRAY_COUNT(Ticks)-1]-Ticks[0])+TightSlack+1e-6;
}
void FS47FreeformSession::DecideTake(FJob& J)
{
 FString Phen;bool bOutThere=false;
 J.TakeDecided=TakeAnomalous(J,Phen,bOutThere)?1:0;J.TakePhen=Phen;
 // FIELD-SOURCES-20261114 trinn 1: the source of what is out tonight; trinn 2: of any extra pulse, with its cause (only the unknown
 // out tonight stays bTakeOut)
 J.SourceId=J.TakeDecided==1&&Phen.IsEmpty()&&J.CaseTest<0?PulseSourceFor(J,bOutThere):FString();
 J.bTakeOut=J.TakeDecided==1&&bOutThere;
}
bool FS47FreeformSession::DecidedTake(const FJob& J,FString& Phen,bool& bOutThere)const
{
 if(J.TakeDecided<0||J.CaseTest>=0)return TakeAnomalous(J,Phen,bOutThere);
 Phen=J.TakePhen;bOutThere=J.bTakeOut;return J.TakeDecided==1;
}
double FS47FreeformSession::AnomalyDelay(const FString& JobId)
{
 const uint32 H=GetTypeHash(JobId)*2654435761u;return 3.+2.*double((H>>8)&0xFFFF)/65535.;
}
FS47FreeformSession::EAnomalyShow FS47FreeformSession::AnomalyShowAt(double Age,double Delay)
{
 if(Age<Delay)return EAnomalyShow::Analysing;
 const double Since=Age-Delay;if(Since>=AnomalyBlinkSpan)return EAnomalyShow::Steady;
 return int32(Since*2.)%2==0?EAnomalyShow::BlinkOn:EAnomalyShow::BlinkOff;
}
bool FS47FreeformSession::AnomalyCondition(const FJob& J)const
{
 return (J.Stage==EJobStage::Pointed&&ReceiverReady()&&AnomalyAhead())||(PlainAnomaly(J)&&J.Stage>=EJobStage::Integrating&&J.Stage<=EJobStage::Recorded&&!J.bAudioReviewed);
}
FS47FreeformSession::EAnomalyShow FS47FreeformSession::AnomalyShow()const
{
 const FJob* J=CurrentJob();if(!J||!AnomalyCondition(*J))return EAnomalyShow::None;
 return AnomalyShowAt(AnomalyAgeJob==J->Id?AnomalyAge:0.,AnomalyDelay(J->Id));
}
void FS47FreeformSession::StepAnomalyReveal(double Dt)
{
 const FJob* J=CurrentJob();
 if(!J||!AnomalyCondition(*J)){AnomalyAge=0;AnomalyAgeJob.Empty();bAnomalyBeeped=false;return;}
 if(AnomalyAgeJob!=J->Id){AnomalyAgeJob=J->Id;AnomalyAge=0;bAnomalyBeeped=false;}
 AnomalyAge+=FMath::Max(0.,Dt);
 if(!bAnomalyBeeped&&AnomalyAge>=AnomalyDelay(J->Id)){bAnomalyBeeped=true;if(M&&M->Audio){M->Audio->Beep(880.f,.10f,.05f,0,TEXT("square"));M->Audio->Beep(660.f,.14f,.05f,.14f,TEXT("square"));}}
}
bool FS47FreeformSession::AnomalyAhead()const
{
 const FJob* J=CurrentJob();if(!J||J->Stage!=EJobStage::Pointed||J->CaseTest>=0||Tutorial==1)return false;
 // Critic 12 Nov: the decided answer once there is one (asked every frame by the readouts); before that, what it would be.
 if(J->TakeDecided>=0)return J->TakeDecided==1&&!Specialized(J->TakePhen);
 FString Phen;bool bOutThere=false;
 return TakeAnomalous(*J,Phen,bOutThere)&&!Specialized(Phen);
}
// RX-ACQUIRE-SKY-20261113: the same answer for the sky chart, which is seen before the receiver is tuned (and after the take: what
// the take was). Nothing is decided here; a lock on the chart decides it (SkyHeld), as the tuned receiver otherwise would.
bool FS47FreeformSession::SkyOdd()const
{
 const FJob* J=CurrentJob();if(!J||J->CaseTest>=0||Tutorial==1)return false;
 if(J->Stage>EJobStage::Pointed)return PlainAnomaly(*J);
 if(J->TakeDecided>=0)return J->TakeDecided==1&&!Specialized(J->TakePhen);
 FString Phen;bool bOutThere=false;
 return TakeAnomalous(*J,Phen,bOutThere)&&!Specialized(Phen);
}
bool FS47FreeformSession::PlainAnomaly(const FJob& J){return J.bAnomaly&&J.CaseTest<0&&!Specialized(J.Phenomenon);}
bool FS47FreeformSession::TapeHeard(const FJob& J)
{
 const double Last=J.TraceTicks.IsEmpty()?Ticks[UE_ARRAY_COUNT(Ticks)-1]:J.TraceTicks.Last();
 return J.OriginalCovered>=FMath::Min(18.,Last+.3)-1e-6;
}
bool FS47FreeformSession::TicksHeard(const FJob& J)
{
 // one unbroken stretch from at or before the first tick to past the last (the same +0.3 s as TapeHeard): about 9.0 to 12.9 s
 // (a stretch starting at the first tick itself does not sound it: StepAudio beeps a tick only once Was is before it)
 return J.bTicksHeard||(J.HeardFrom>=0&&J.HeardTo>=0&&J.HeardFrom<TicksIn-1e-3&&J.HeardTo>=FMath::Min(18.,TicksOut+.3)-1e-6);
}
void FS47FreeformSession::AdvanceHeard(FJob& J,double Was,double At,bool bOriginal)
{
 double& Covered=bOriginal?J.OriginalCovered:J.ControlCovered;if(Was<=Covered+1e-7)Covered=FMath::Max(Covered,At);
 if(!bOriginal)return;
 // R8C-REEL-20261117: play that starts inside the stretch already heard continues it (a rolling MARK OUT click back into it, say);
 // play from anywhere else starts a new one. A stretch that has covered the tick window is latched (bTicksHeard).
 if(J.HeardTo<0||Was<J.HeardFrom-1e-6||Was>J.HeardTo+1e-6){J.HeardFrom=Was;J.HeardTo=At;}else J.HeardTo=FMath::Max(J.HeardTo,At);
 if(TicksHeard(J))J.bTicksHeard=true;
}
bool FS47FreeformSession::RepeatReview()const{return HasFinding(TEXT("pulse-review"));}
bool FS47FreeformSession::ReviewHeard(const FJob& J)const{return TapeHeard(J)||(RepeatReview()&&TicksHeard(J));}
void FS47FreeformSession::RetainOriginal(FJob& J)
{
 // The page is the one the chart would have carried (PrintJob), kept in the notebook as the take ends; it goes into the packet.
 if(J.bPrinted||!M||!M->Story)return;
 const int32 Was=Selected;const int32 Index=Work.IndexOfByPredicate([&](const FJob& X){return &X==&J;});if(Index==INDEX_NONE)return;
 Selected=Index;J.bPrinted=true;J.ChartFeed=PrinterSeconds;PrintJob(false,false);Selected=Was;
}
bool FS47FreeformSession::RetainWaits(const FJob& J)
{
 // (a take already confirmed on tape by an older build keeps going to OPS, where RegisterComparison keeps its page)
 return PlainAnomaly(J)&&(J.Stage==EJobStage::Chart||J.Stage==EJobStage::Recorded)&&!J.bPrinted&&!J.bAudioReviewed;
}
bool FS47FreeformSession::RecordTabHoldsAnomaly()const
{
 const FJob* J=CurrentJob();if(!J)return false;
 if(J->Stage==EJobStage::Pointed)return ReceiverReady()&&AnomalyAhead();
 if(!PlainAnomaly(*J))return false;
 return J->Stage==EJobStage::Integrating||((J->Stage==EJobStage::Chart||J->Stage==EJobStage::Recorded)&&!J->bAudioReviewed);
}
bool FS47FreeformSession::RetainTake()
{
 // RX-ANOMALY-FLOW-20261113: the receiver's RECORD tab, RETAIN TAKE / RECORD REFERENCE 8 s. Every refusal says why.
 FJob* J=Job();
 if(!J||!PlainAnomaly(*J)){Feedback=TEXT("RECEIVER: Nothing unusual is waiting to be retained here.");return false;}
 if(J->Stage==EJobStage::Integrating){Feedback=TEXT("RECEIVER: The take is still recording. Let it run to the end, then RETAIN TAKE.");return false;}
 if(!RetainWaits(*J)){Feedback=J->bPrinted?TEXT("RECEIVER: This take is already retained. REEL DECK (wall table) next."):TEXT("RECEIVER: This take is past the receiver.");return false;}
 if(!RequirePower()){Feedback=TEXT("RECEIVER: No power. Restore the feeder or start the standby generator, then RETAIN TAKE.");return false;}
 if(J->Stage==EJobStage::Chart)J->Stage=EJobStage::Recorded;
 RetainOriginal(*J);
 if(!J->bPrinted){Feedback=TEXT("RECEIVER: The original page could not be written. Try RETAIN TAKE again.");return false;}
 // the reference: the station's own 8 seconds with the antennas out (the internal control), so the deck has the take and what the
 // station sounds like without the sky. One already recorded at the rack is kept.
 // R8C-REEL-20261117: after one full review in this save the deck asks only for the ticks
 const TCHAR* Deck=RepeatReview()?TEXT("NEXT: REEL DECK (wall table). Cue to the extra ticks and play them, then MARK and RETAIN."):nullptr;
 if(!J->bControl&&StartControl())Feedback=Deck?FString(S47TextCritic::T(TEXT("TAKE KEPT. The 8-second station reference (antennas out) records by itself. "),TEXT("ORIGINAL RETAINED. The 8-second station reference (antennas out) records by itself. ")))+Deck:FString(S47TextCritic::T(TEXT("TAKE KEPT. The 8-second station reference (antennas out) records by itself. NEXT: REEL DECK (wall table), play both, mark the extra ticks, press RETAIN."),TEXT("ORIGINAL RETAINED. The 8-second station reference (antennas out) records by itself. NEXT: REEL DECK (wall table), play both, mark the extra ticks, press RETAIN.")));
 else {Feedback=Deck?FString(J->bControl?S47TextCritic::T(TEXT("TAKE KEPT. Its 8-second reference is on tape. "),TEXT("ORIGINAL RETAINED. Its 8-second reference is on tape. ")):S47TextCritic::T(TEXT("TAKE KEPT. "),TEXT("ORIGINAL RETAINED. ")))+Deck:FString(J->bControl?S47TextCritic::T(TEXT("TAKE KEPT. Its 8-second reference is on tape. NEXT: REEL DECK (wall table), play both, mark the extra ticks, press RETAIN."),TEXT("ORIGINAL RETAINED. Its 8-second reference is on tape. NEXT: REEL DECK (wall table), play both, mark the extra ticks, press RETAIN.")):S47TextCritic::T(TEXT("TAKE KEPT. NEXT: REEL DECK (wall table), play the take, mark the extra ticks, press RETAIN."),TEXT("ORIGINAL RETAINED. NEXT: REEL DECK (wall table), play the take, mark the extra ticks, press RETAIN.")));Changed(Feedback);}
 return true;
}
bool FS47FreeformSession::DeckRetain()
{
 FJob* J=Job();
 if(!DeckDecides()||!J||!RetainWaits(*J)||!M||!M->Story||!HasPower())return false;
 const FString Was=Feedback;
 bHushChanged=true;const bool bOk=RetainTake()&&J->bPrinted;bHushChanged=false;
 if(!bOk)Feedback=Was;
 UE_LOG(LogTemp,Display,TEXT("S47: deck decides: %s retained by the station itself %d (reference %d)"),*J->Id,bOk?1:0,J->bControl?1:0);
 return bOk;
}
bool FS47FreeformSession::AutoKeepRoutine(FJob& J)
{
 if(!AutoFiles(J)||Specialized(J.Phenomenon)||!M||!M->Story)return false;
 const EJobStage Was=J.Stage;J.Stage=EJobStage::Recorded;
 RetainOriginal(J);
 if(!J.bPrinted){J.Stage=Was;return false;}
 // CHAIN-5B-20261109: the array's line of tonight, once a night, that came under the chart
 if(Happenings){const FString Said=Happenings->WordOfTonight(TEXT("printer"));if(!Said.IsEmpty()&&M->UI)M->UI->Toast(Said,8);}
 UE_LOG(LogTemp,Display,TEXT("S47: auto file: routine take %s kept by itself, no chart"),*J.Id);
 return true;
}
bool FS47FreeformSession::ConfirmOnTape(FJob& J)
{
 if(!PlainAnomaly(J)||J.Stage<EJobStage::Chart||J.Stage>=EJobStage::Registered)return false;
 if(RetainWaits(J)){Feedback=TEXT("REEL DECK: Retain the take first: RECEIVER (centre PC), RECORD tab, RETAIN TAKE.");return false;}
 if(!ReviewHeard(J)){Feedback=RepeatReview()?FString(TEXT("REEL DECK: The extra ticks are not heard yet. Cue to the extra ticks (click the trace before 9.3 s) and play them past 12.9 s, then MARK and RETAIN.")) // R8C-REEL-20261117
  :FString::Printf(TEXT("REEL DECK: Not heard yet (%s of 18 s). PLAY the take from the start, past the extra ticks, then RETAIN."),*S47Script::TapeSeconds(FMath::Min(18.,J.OriginalCovered),1,true));return false;}
 // RX-ANOMALY-FLOW-20261113 (Tom: MARK IN and MARK OUT must work): marks the operator set are the operator's. Both set and the ticks
 // outside them: refused, with where they are; one set: the other is filled if that covers; none: filled from before the first tick.
 if(J.MarkStart>=0&&J.MarkEnd>=0&&!MarkCoversTicks(J.MarkStart,J.MarkEnd))
 {Feedback=FString::Printf(TEXT("REEL DECK: The marks (%s to %s s) miss the extra ticks. MARK IN before 9.3 s and MARK OUT after 12.6 s, then RETAIN."),*S47Script::TapeSeconds(J.MarkStart),*S47Script::TapeSeconds(J.MarkEnd));return false;}
 // LOOP-CAREFUL-PAYS-20261113: both marks the operator's own (none filled in below): what the packet's bearing can narrow by and name
 if(!J.bAudioReviewed)J.bOwnMarks=J.MarkStart>=0&&J.MarkEnd>=0;
 if(!MarkCoversTicks(J.MarkStart,J.MarkEnd))
 {
  const double In=J.MarkStart>=0?J.MarkStart:9.,Out=J.MarkEnd>=0?J.MarkEnd:12.9;
  if(!MarkCoversTicks(In,Out)){Feedback=FString::Printf(TEXT("REEL DECK: The %s at %.1f s misses the extra ticks. Set it again (MARK IN before 9.3 s, MARK OUT after 12.6 s), then RETAIN."),J.MarkStart>=0?TEXT("MARK IN"):TEXT("MARK OUT"),J.MarkStart>=0?J.MarkStart:J.MarkEnd);return false;}
  J.MarkStart=In;J.MarkEnd=Out;
 }
 const bool bFirstTime=!J.bAudioReviewed;J.bAudioReviewed=true;
 if(bFirstTime)
 {
  RecordEvidence(TEXT("pulse-review"),TEXT("Original heard at the reel deck. Extra ticks outside the reference period; source unresolved."));
  if(Director){Director->Use(TEXT("ff:control"));Director->Use(TEXT("ff:compare"));}
 }
 // REEL-DIRECT-20261114 (Tom 14 Nov: no needless walk back and forth; critics: the OPS step for a plain anomaly had one valid answer,
 // «source unresolved»): RETAIN at the deck registers it here. The case still opens at the registration (OpenFirstCase, its SOURCE
 // line keeps this original's clock), the packet prints as before. If registering cannot happen now (no power), OPS still can.
 if(RegisterComparison(TEXT("unresolved")))return true;
 Feedback=S47TextCritic::T(TEXT("ANOMALY ON TAPE. Not filed yet: OPS (corner PC), DAILY WORK, Confirm anomaly."),TEXT("ANOMALY CONFIRMED ON TAPE. It could not be registered from the deck now: OPS (corner PC) / DAILY WORK, Confirm anomaly: source unresolved."));
 Changed(Feedback);return true;
}
void FS47FreeformSession::PrintJob(bool bPacket,bool bShow)
{
 FJob* J=Job();if(!J||!M||!M->Story)return;
 FS47Doc D;D.Id=J->Id+(bPacket?TEXT("-packet"):TEXT("-original"));D.Title=(bPacket?TEXT("Registered packet: "):TEXT("Original observation: "))+J->Id;D.Kind=TEXT("printout");D.Stamp=Reference(*J)+FString::Printf(TEXT(" / ORIGINAL COUNTER %.3f"),J->ReferenceClock);
 D.Page=Reference(*J)+TEXT("\n")+FS47Observing::Runs()[J->Source].Source+FString::Printf(TEXT("\nACTUAL ARRAY / QUALITY %.0f %%\nF %.3f MHz / AZ %.1f / EL %.1f\nINTEGRATION %.1f SECONDS\n"),J->Quality*100,EffectiveProfile(*J).F,TargetAz(),TargetEl(),J->Elapsed);
 if(J->Phenomenon==TEXT("time_disagreement"))D.Page+=FString::Printf(TEXT("ORIGINAL SIMULTANEOUS CLOCK READBACK\nRX COUNTER %.3f s / INDEPENDENT COUNTER %.3f s / DELTA %+.3f s\nRun the internal reference before interpreting this mismatch.\n"),J->ReceiverClock,J->ReferenceClock,J->ReceiverClock-J->ReferenceClock);
 else if(J->Phenomenon==TEXT("wrong_source"))D.Page+=FString::Printf(TEXT("CENTRE-BEAM RECEIVED LEVEL %.3f / NORMAL REFERENCE 1.000\nEncoder pointing matches command. An adjacent-beam control is still required; no off-source origin has been established.\n"),J->ReceivedLevel);
 else if(J->Phenomenon==TEXT("duplicate_print"))D.Page+=TEXT("PROVENANCE: ORIGINAL RX RECORD. A printer duplicate has been queued separately. Preserve this original before collecting or comparing the later copy.\n");
 else if(J->bAnomaly)D.Page+=TEXT("Extra ticks outside the reference period. Original retained.\n");
 else if(J->CaseTest>=0)
 {
  D.Page+=TEXT("CASE TEST / ")+CaseTestName(J->CaseLine,J->CaseTest).ToUpper()+TEXT("\nPREDICTION / ")+FS47FreeformCases::Prediction(J->CaseLine,J->CaseTest)+TEXT("\n");
  if(FS47FreeformCases::Def(J->CaseLine).Observable==FS47FreeformCases::EObservable::ClockDelta)D.Page+=FString::Printf(TEXT("SIMULTANEOUS CLOCK READBACK / RX COUNTER %.3f s / INDEPENDENT COUNTER %.3f s / DELTA %+.3f s\n"),J->ReceiverClock,J->ReferenceClock,J->ReceiverClock-J->ReferenceClock);
  if(!J->bCaseValid)D.Page+=TEXT("TEST INVALID / its condition was broken during the recording. It counts for nothing; registering it plans the test again.\n");
  else D.Page+=TEXT("RESULT / ")+FS47FreeformCases::ResultText(J->CaseLine,CaseObserved(*J))+TEXT("\n");
 }
 else D.Page+=TEXT("Result consistent with the current reference; no anomalous origin established.\n");
 D.Page+=FString::Printf(TEXT("CAPTURE CLOCK %.3f SECONDS / OBSERVED INTERVAL %.3f SECONDS\n"),J->ReferenceClock,J->Elapsed);
 // SIGNAL-EXT-04 (S47SignalKept.h): what the take held as the receiver heard it while it was written, from its own record, never from
 // today's dials (an original already printed keeps its page as it was)
 if(const S47SignalKept::FTake* Kp=KeptOf(J))if(const FString Heard=S47SignalKept::Stretch(*Kp,0.,Kp->Length);!Heard.IsEmpty())D.Page+=TEXT("AS HEARD / ")+Heard+TEXT("\n");
 if(!bPacket)
 {
  if(J->OriginalPage.IsEmpty()){J->OriginalPage=D.Page;J->OriginalStamp=D.Stamp;}
  else {D.Page=J->OriginalPage;D.Stamp=J->OriginalStamp;}
 }
 if(bPacket)
 {
  if(Specialized(J->Phenomenon))D.Page+=ControlSummary(*J)+TEXT("\nREGISTERED / PHYSICAL FILING PENDING.");
  else if(!J->bAnomaly)D.Page+=TEXT("FIRST SHIFT TRAINING COPY / ROUTINE RESULT REGISTERED AND PAID.\nTake this labelled packet to the records-room binder. Later routine work is registered digitally; discrepancies require retained originals.\nPHYSICAL FILING PENDING.");
  else D.Page+=(J->bControl?FString::Printf(TEXT("REGISTERED / INTERNAL CONTROL %s SECONDS\n"),*S47Script::TapeSeconds(J->ControlAt,1,true)):FString(TEXT("REGISTERED / CHECKED ON TAPE AT THE REEL DECK\n")))
   +FString::Printf(TEXT("EXTRA TICKS %s TO %s SECONDS / CONCLUSION: SOURCE UNRESOLVED\n%sPHYSICAL FILING PENDING."),*S47Script::TapeSeconds(J->MarkStart),*S47Script::TapeSeconds(J->MarkEnd),*MarkedAsHeard(*J)); // GAMEPLAY-LOOP-01 (REVIEW-20261113: never digits that read 47); SIGNAL-EXT-04: the marked stretch as it was heard
  // LOOP-SLIP-IN-PACKET-20261113 (→ M3): the bearing the registration gave, as the packet's last section (same feed, one collect)
  if(Places)if(const FString Section=Places->PacketSection(J->Id);!Section.IsEmpty())D.Page+=TEXT("\n\n")+Section;
  // FIELD-SOURCES-20261114 trinn 2: what the take shows of its source when there is no bearing of its own to print (never its name)
  if(const FString Pulse=PulsePacketLine(*J);!Pulse.IsEmpty()&&!(Places&&Places->HeldFor(J->Id)))D.Page+=TEXT("\n\n")+Pulse;
  if(!CarePage.IsEmpty())D.Page+=TEXT("\n\n")+CarePage; // LOOP-LEDGER-20261120: HAND FIX / MARKS TIGHT with no bearing
  if(const FString Deaf=DeafPacketLine(J->Id,false);!Deaf.IsEmpty())D.Page+=TEXT("\n\n")+Deaf; // LOOP-ARRAYPULLS-20261124
 }
 D.Transcript=D.Page;M->Story->AddDoc(D);if(bShow&&M->UI)M->UI->Document(D);
}
// LOOP-ARRAYPULLS-20261124 (s47.loop.ArrayPulls): a take whose registration leaned toward a branch that was out (FS47Places::DeafFor) and
// got no bearing: its packet's section (bTail false) or the collect line's tail (true) names the branch, its fault and its parts, that
// MAINTENANCE has it and what mending it gives. Empty when off, when a bearing was held for it after all, or the branch is mended since.
FString FS47FreeformSession::DeafPacketLine(const FString& JobId,bool bTail) const
{
 if(!S47LoopLedger::ArrayPulls()||!Places||Places->HeldFor(JobId))return FString();
 FString Branch;double Az=0;if(!Places->DeafFor(JobId,Branch,Az))return FString();
 if(Field&&Field->ArrayWear().bActive&&Field->ArrayWear().IsRestored(Branch))return FString();
 return bTail?S47LoopLedger::DeafTail(Branch):S47LoopLedger::DeafSection(Branch,S47ArrayWork::SkyWord(Az));
}
bool FS47FreeformSession::CollectChart()
{
 const int32 Pending=PrinterIndex();
 // CASES-OPS-20261109: a printed result sheet comes off the printer on its own, or while a job's paper is still feeding.
 // PLAYTEST-20261115: a sheet on the platen (SheetIndex) comes off before any job's paper.
 if((SheetIndex()==0||Pending==INDEX_NONE||PrintFeed(Work[Pending],PendingPrint(Work[Pending]))<PrinterSeconds)&&CollectResultSheet())return true;
 if(SheetIndex()==0){Feedback=PrinterHint();Changed(Feedback);return false;}
 if(Pending==INDEX_NONE){if(!CaseSheets.IsEmpty()){Feedback=PrinterHint();Changed(Feedback);}return false;}
 const int32 Kind=PendingPrint(Work[Pending]);
 if(PrintFeed(Work[Pending],Kind)<PrinterSeconds){Feedback=PrinterHint();Changed(Feedback);return false;}
 if(Pending!=Selected&&!SelectJob(Pending)){Feedback=TEXT("Paper is waiting for ")+Work[Pending].Id+TEXT(". Finish the active recording or control, then collect it here.");return false;}
 FJob* J=Job();
 // LOOP-LEDGER-20261120 (S47LoopLedger): a careful take (a sky fix by hand, marks tight round the ticks) whose registration got no bearing
 // (none held for its packet) still prints so on its packet, stamped, with a ring round the nearest place found to where it leaned
 const bool bHandFix=J->SkyBy==1,bTightMarks=J->bOwnMarks&&MarksTight(J->MarkStart,J->MarkEnd);
 bool bCare=false,bCareGuess=false;FString CarePlace;
 if(Kind!=0&&Kind!=2&&S47LoopLedger::On()&&RulesLive()&&Places&&PlainAnomaly(*J)&&(bHandFix||bTightMarks)&&!Places->HeldFor(J->Id))
 {
  double RefX=0,RefZ=0;bool bRef=false;
  if(const FS47FieldSources::FSource* Src=J->SourceId.IsEmpty()?nullptr:FieldSources.Find(J->SourceId)){RefX=Src->X;RefZ=Src->Z;bRef=true;}
  else if(Happenings){const int32 Night=NightOf(WorldClock);FString Event,Title;bool bAhead=false;bRef=Happenings->OutTonight(Night,Event,Title,RefX,RefZ,bAhead)&&(!Director||Director->MayPointAt(Event,WorldClock,Night));}
  const int32 Branches=Field&&Field->ArrayWear().bActive?Field->ArrayWear().Restored.Num():0;
  // LOOP-ARRAYPULLS-20261124 (s47.loop.ArrayPulls): the line the take leaned on when its branch was out, and the question mark
  FString DeafBranch;double LeanAz=-1;if(!(S47LoopLedger::ArrayPulls()&&Places->DeafFor(J->Id,DeafBranch,LeanAz)))LeanAz=-1;
  bool bGuess=false;
  CarePlace=Places->CareRing(DayNumber,WorldClock,Branches,FS47Places::CarefulSteps(bHandFix,bTightMarks),RefX,RefZ,bRef,LeanAz,&bGuess);
  CarePage=S47LoopLedger::CareSection(bHandFix,bTightMarks,CarePlace,bGuess);bCare=!CarePage.IsEmpty();bCareGuess=bGuess;
 }
 // The motor needs power; an already completed sheet does not.
 if(Kind==0)
 {
  J->Stage=EJobStage::Recorded;J->bPrinted=true;PrintJob(false);
  // (the anomaly thought now comes as ANOMALY DETECTED shows, GAMEPLAY-LOOP-01; the plain anomaly has no chart)
  // CHAIN-5B-20261109: under the chart, once a night, a line of the array's own log about what is out there tonight (WordOfTonight).
  if(Happenings){const FString Said=Happenings->WordOfTonight(TEXT("printer"));if(!Said.IsEmpty()&&M&&M->UI)M->UI->Toast(Said,8);}
 }
 else if(Kind==2){CollectDuplicate();if(!J->bDuplicateCollected)return false;}
 else
 {
  J->Stage=EJobStage::Packet;PrintJob(true);CarePage.Empty();
  // GAMEPLAY-LOOP-01: an extra-tick take has no chart to collect; the array's line of tonight comes under its packet instead
  if(PlainAnomaly(*J)&&Happenings){const FString Said=Happenings->WordOfTonight(TEXT("printer"));if(!Said.IsEmpty()&&M&&M->UI)M->UI->Toast(Said,8);}
  // LOOP-SLIP-IN-PACKET-20261113 (→ M3): the packet's last page is the bearing: on the map, in the field record and the toast now, and
  // in the notebook under its own name as the slip was ("Bearing slip, D0N"), without a second paper to open.
  FString SlipPage;int32 SlipDay=0;bool bSlipExtra=false;
  if(Places&&Places->ReleasePacket(J->Id,&SlipPage,&SlipDay,&bSlipExtra)&&M&&M->Story)
  {
   FS47Doc Slip;Slip.Id=FString::Printf(TEXT("freeform-bearing-d%d%s"),FMath::Max(1,SlipDay),bSlipExtra?TEXT("-again"):TEXT(""));Slip.Title=FString::Printf(TEXT("Bearing slip, D%02d"),FMath::Max(1,SlipDay));
   Slip.Kind=TEXT("printout");Slip.Stamp=TEXT("CHECK BEFORE NOON");
   Slip.Page=FString::Printf(TEXT("SARO OPS V4.2  BEARING SLIP  %s\nLAST PAGE OF THE ANOMALY PACKET %s\n\n%s"),*TerminalDate(WorldClock),*J->Id,*SlipPage);Slip.Transcript=Slip.Page;
   M->Story->AddDoc(Slip);
  }
 }
 FieldFocus=-1;bGuideFocus=false;StopPrinterFeedback();StepPrinter(0);
 // FEEL-TIERS-20261117: the sheet torn off at the printer is heard there (as S47Observing's paper), and said shortly
 if(M&&M->Audio&&M->Web)M->Audio->Play(TEXT("paper0"),.5f,M->Web->PropLocation(TEXT("printer")));
 // LOOP-R7A-20261117: a duplicate has said itself (its page opens): no second line on top of it
 if(Kind==2){Changed();return true;}
 if(bCare) // LOOP-LEDGER-20261120: the careful work's stamp, and where the ring is, in the one line
 {
  if(M&&IsValid(M->Audio))M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=.55f,.Rate=1.3f});
  PaySoundAt=-1e9;PaySound();
  Changed(S47LoopLedger::CareToast(bHandFix,bTightMarks,CarePlace,bCareGuess)+DeafPacketLine(J->Id,true),S47Feedback::TierOf(S47Feedback::EEvent::ChartCollected));return true;
 }
 Changed(Kind==0?FString(TEXT("Chart collected.")):TEXT("Packet collected.")+DeafPacketLine(J->Id,true),S47Feedback::TierOf(S47Feedback::EEvent::ChartCollected));return true;
}

void FS47FreeformSession::CollectDuplicate()
{
 FJob* J=Job();if(!J||!J->bPrinted||J->bDuplicateCollected||J->bDuplicateRejected||!M||!M->Story)return;
 if(J->OriginalPage.IsEmpty())if(const FS47Doc* D=M->Story->Docs().FindByPredicate([&](const FS47Doc& X){return X.Id==J->Id+TEXT("-original");})){J->OriginalPage=D->Page;J->OriginalStamp=D->Stamp;}
 if(J->OriginalPage.IsEmpty())return;
 const FString OriginalLine=FString::Printf(TEXT("CAPTURE CLOCK %.3f SECONDS / OBSERVED INTERVAL %.3f SECONDS"),J->ReferenceClock,J->Elapsed);
 if(!J->OriginalPage.Contains(OriginalLine,ESearchCase::CaseSensitive))
 {
  // Reject only this unprovable copy, not the retained observation. Persist the
  // disposition so this ready legacy sheet cannot monopolise the printer again.
  J->bDuplicateRejected=true;
  Feedback=S47TextCritic::T(TEXT("Old copy with no capture record. No pay. Pick another job at OPS."),TEXT("Legacy duplicate rejected: this original has no independent capture-counter record. Original retained unchanged; no finding or payment. The printer is available for other observations. Select another job on OPS / DAILY WORK."));
  StopPrinterFeedback();StepPrinter(0);Changed(Feedback);return;
 }
 J->DuplicateClock=J->ReferenceClock+2.4;J->DuplicateInterval=FMath::Max(0.,J->Elapsed-1.);
 const FString DuplicateLine=FString::Printf(TEXT("CAPTURE CLOCK %.3f SECONDS / OBSERVED INTERVAL %.3f SECONDS"),J->DuplicateClock,J->DuplicateInterval);
 J->DuplicatePage=TEXT("SEPARATE PRINTER COPY / ORIGIN UNVERIFIED\n\n")+J->OriginalPage.Replace(*OriginalLine,*DuplicateLine,ESearchCase::CaseSensitive);
 J->DuplicateStamp=Reference(*J)+FString::Printf(TEXT(" / COPY COUNTER %.3f"),J->DuplicateClock);
 FS47Doc D;D.Id=J->Id+TEXT("-duplicate");D.Title=TEXT("Separate printer duplicate: ")+J->Id;D.Kind=TEXT("printout");D.Stamp=J->DuplicateStamp;D.Page=J->DuplicatePage;D.Transcript=D.Page;
 M->Story->AddDoc(D);J->bDuplicateCollected=true;if(M->UI)M->UI->Document(D);Changed();
}
FString FS47FreeformSession::ControlSummary(const FJob& J)const
{
 if(J.bDuplicateRejected)return TEXT("LEGACY DUPLICATE REJECTED / The retained original has no independent capture-counter record. No comparison or finding can be established. Original unchanged; select another observation on OPS / DAILY WORK.");
 if(J.Phenomenon==TEXT("wrong_source"))
 {
  FString Text=TEXT("ADJACENT-BEAM CONTROL / ACTUAL ENCODERS AND SAMPLED AMPLITUDE\n");
  for(int32 I=0;I<J.BeamAz.Num()&&I<J.BeamEl.Num()&&I<J.BeamAmplitude.Num();++I)Text+=FString::Printf(TEXT("%s: AZ %.3f EL %.3f / LEVEL %.3f\n"),I==0?TEXT("WEST"):I==1?TEXT("EAST"):TEXT("CENTRE"),J.BeamAz[I],J.BeamEl[I],J.BeamAmplitude[I]);
  return Text+(J.bBeamVerified?TEXT("All samples follow one second of actual encoder settling. Compare the off-centre maximum against the schedule."):TEXT("Control incomplete; no off-source conclusion yet."));
 }
 if(J.Phenomenon==TEXT("time_disagreement"))return FString::Printf(TEXT("SIMULTANEOUS DEVICE CLOCK READBACKS\nORIGINAL: RX %.3f / INDEPENDENT %.3f / DELTA %+.3f s\nINTERNAL CONTROL: RX %.3f / INDEPENDENT %.3f / DELTA %+.3f s\n%s"),J.ReceiverClock,J.ReferenceClock,J.ReceiverClock-J.ReferenceClock,J.ControlReceiverClock,J.ControlReferenceClock,J.ControlReceiverClock-J.ControlReferenceClock,J.bClockMeasured?TEXT("The clocks still disagree when checked against the station's own reference. That alone doesn't prove time went missing, or that anything in the sky caused it."):TEXT("Timed independent control still required.")); // D45-20261110: plain words, no "not evidence"
 if(J.Phenomenon==TEXT("duplicate_print"))return FString::Printf(TEXT("ORIGINAL: COUNTER %.3f / INTERVAL %.3f s\nSEPARATE COPY: COUNTER %.3f / INTERVAL %.3f s\n%s"),J.ReferenceClock,J.Elapsed,J.DuplicateClock,J.DuplicateInterval,J.bDuplicateCollected?TEXT("The physical copies are retained separately. Compare them with the independent master register; never amend the original."):TEXT("Collect the separate copy at the printer before comparing."));
 return TEXT("Original and internal-reference recordings retained.");
}
bool FS47FreeformSession::CompareInstrument()
{
 if(!RequirePower())return false;
 FJob* J=Job();if(!J||J->Stage!=EJobStage::Recorded||!J->bControl||J->ControlAt<8||!Specialized(J->Phenomenon)){Feedback=J?JobNextAction(*J):FString(TEXT("OPS (corner PC): Select the retained observation in DAILY WORK before comparing."));return false;}
 if(J->bDuplicateRejected){Feedback=ControlSummary(*J);return false;}
 bool Verified=false;
 if(J->Phenomenon==TEXT("wrong_source"))Verified=J->bBeamVerified&&J->BeamAz.Num()==3&&J->BeamEl.Num()==3&&J->BeamAmplitude.Num()==3&&J->BeamAmplitude[1]>J->BeamAmplitude[0]+.25&&J->BeamAmplitude[1]>J->BeamAmplitude[2]+.25;
 else if(J->Phenomenon==TEXT("time_disagreement"))Verified=J->bClockMeasured&&FMath::IsNearlyEqual(J->ReceiverClock-J->ReferenceClock,3.2,.001)&&FMath::IsNearlyEqual(J->ControlReceiverClock-J->ControlReferenceClock,3.2,.001);
 else if(J->Phenomenon==TEXT("duplicate_print")&&J->bDuplicateCollected&&M&&M->Story)
 {
  const FS47Doc* Original=M->Story->Docs().FindByPredicate([&](const FS47Doc& D){return D.Id==J->Id+TEXT("-original");});
  const FS47Doc* Copy=M->Story->Docs().FindByPredicate([&](const FS47Doc& D){return D.Id==J->Id+TEXT("-duplicate");});
  Verified=Original&&Copy&&Original->Page==J->OriginalPage&&Original->Stamp==J->OriginalStamp&&Copy->Page==J->DuplicatePage&&Copy->Stamp==J->DuplicateStamp&&J->DuplicatePage!=J->OriginalPage&&FMath::IsNearlyEqual(J->DuplicateClock-J->ReferenceClock,2.4,.001)&&FMath::IsNearlyEqual(J->Elapsed-J->DuplicateInterval,1.,.001);
 }
 if(!Verified)
 {
  Feedback=J->Phenomenon==TEXT("duplicate_print")?TEXT("PRINTER: Collect the separate duplicate and retain the original before comparing them at OPS (corner PC), DAILY WORK."):
   J->Phenomenon==TEXT("wrong_source")?TEXT("TRACKING (right PC): Complete the west, east and centre measurements before comparing them at OPS (corner PC), DAILY WORK."):
   TEXT("RECEIVER RACK: Complete the independent clock control before comparing original and control readings at OPS (corner PC), DAILY WORK.");return false;
 }
 const auto* ClockCase=Cases.Get(1);
 const bool bNewClockCase=J->Phenomenon==TEXT("time_disagreement")&&ClockCase&&!ClockCase->bOpen;
 // review 24 Nov: a comparison of the same kind on a later night is kept as one more record (Base.dayN, as the director keys its
 // repeats), not dropped as already held: THE DISAGREEING RECORDS gets a further piece for it.
 J->bAudioReviewed=true;RecordEvidence(RepeatKey(J->Phenomenon),ControlSummary(*J));
 if(bNewClockCase&&J->ReferenceClock>0)Cases.SetReference(1,NightOf(J->ReferenceClock),FMath::Fmod(J->ReferenceClock,86400.));
 if(Director&&Director->ActiveEvent()==J->Phenomenon)Director->Use(TEXT("ff:compare"));
 Changed(bNewClockCase&&Cases.Get(1)->bOpen
  ?TEXT("CASE OPENED: DISAGREEING RECORDS. Register this measured comparison in DAILY WORK, then plan a control on the OPS case board.")
  :TEXT("OPS (corner PC): Register the supported instrumental conclusion; the measured comparison is retained."));
 return true;
}
bool FS47FreeformSession::CanRecordControl()const
{
 // D45-20261110: the extra-tick take is on tape the moment it ends (Chart); its chart is only the paper copy, collected later.
 // The instrument discrepancies keep their own order (printer first; their controls are compared at OPS).
 // GAMEPLAY-LOOP-01: never for the extra-tick take; the receiver asks nothing of it after the take.
 const FJob* J=CurrentJob();
 return J&&J->bAnomaly&&!PlainAnomaly(*J)&&!J->bControl&&HasPower()&&J->Stage==EJobStage::Recorded&&J->Phenomenon!=TEXT("wrong_source");
}
bool FS47FreeformSession::StartControl()
{
 // GAMEPLAY-LOOP-01: an extra-tick take may still have one recorded at the physical rack (optional; Use("rack")), never asked for.
 FJob* J=Job();if(!J||!(J->Stage==EJobStage::Recorded||(J->Stage==EJobStage::Chart&&!Specialized(J->Phenomenon)))||!J->bAnomaly||J->bControl||!HasPower())return false;
 FieldFocus=-1;bGuideFocus=false;J->bControl=true;J->ControlAt=0;
 if(!FParse::Param(FCommandLine::Get(),TEXT("NoSound"))&&J->CaptureOriginal.Enabled()&&J->Source==1&&!Specialized(J->Phenomenon)&&J->CaseTest<0)
 {J->CaptureControl.Begin(J->Id+TEXT("/control"),true,{});if(LiveCapture)LiveCapture->Stop();}
 if(J->Phenomenon==TEXT("wrong_source")){J->BeamPoint=0;J->BeamAz.Reset();J->BeamEl.Reset();J->BeamAmplitude.Reset();J->bBeamVerified=false;PointBeamControl();Changed(TEXT("TRACKING (right PC): West, east and centre are measured automatically. Wait for completion, then open DAILY WORK at OPS (corner PC), select this job and press Compare and register the retained instrument measurements."));}
 else Changed(J->Phenomenon==TEXT("duplicate_print")?TEXT("RECEIVER RACK: Checking the master register automatically. When complete, collect the duplicate at the PRINTER; the original is retained."):PlainAnomaly(*J)?(J->bPrinted?S47TextCritic::T(TEXT("TAKE KEPT. The 8-second station reference (antennas out) records by itself. NEXT: REEL DECK (wall table), play both, mark the extra ticks, press RETAIN."),TEXT("ORIGINAL RETAINED. The 8-second station reference (antennas out) records by itself. NEXT: REEL DECK (wall table), play both, mark the extra ticks, press RETAIN.")):TEXT("RECEIVER RACK: The 8-second station reference is running. Then retain the take: RECEIVER (centre PC), RECORD tab, RETAIN TAKE.")) // RX-ANOMALY-FLOW-20261113
  :TEXT("RECEIVER RACK: Eight-second internal reference running automatically; the original is retained. When complete, follow the job hint to OPS for clock measurements or the REEL DECK on the wall table for audio comparison."));
 return true;
}
void FS47FreeformSession::SeekAudio(double At){if(!FMath::IsFinite(At))return;CaptureStartStage=0;if(TapeCapture)TapeCapture->Stop();AudioCursor=FMath::Clamp(At,0.,AudioSourceIndex==0?18.:8.);bAudioPlaying=false;Changed();}
bool FS47FreeformSession::MarkAudioAt(double At)
{
 FJob* J=Job();if(!J||!J->bAnomaly||!(PlainAnomaly(*J)?J->Stage>=EJobStage::Chart:J->ControlAt>=8)||!FMath::IsFinite(At)){Feedback=TEXT("REEL DECK: Nothing unusual is on this tape to mark.");return false;}
 if(RetainWaits(*J)){Feedback=TEXT("REEL DECK: Retain the take first: RECEIVER (centre PC), RECORD tab, RETAIN TAKE.");return false;}
 if(J->Stage>=EJobStage::Registered){Feedback=TEXT("Registered comparison is sealed. Playback is available; its marks cannot be changed.");return false;}
 if(Specialized(J->Phenomenon)){Feedback=TEXT("This is an instrument comparison. Use its measured control at OPS; no extra-tick marks are required.");return false;}
 if(AudioSourceIndex!=0){Feedback=TEXT("REEL DECK: The reference is loaded. Press ORIGINAL, then mark the take.");return false;}
 if(J->bAudioReviewed&&PlainAnomaly(*J)){Feedback=TEXT("REEL DECK: This take is retained with its marks. Press RETAIN to register it.");return false;}
 At=FMath::Clamp(At,0.,18.);
 // RX-ANOMALY-FLOW-20261113: a click on the trace sets the next mark there (MARK IN, then MARK OUT, then a new MARK IN), in order,
 // and says what it set; on a first review the tape stays where it is. R8C-REEL-20261117: in a repeat review it also cues the tape
 // head there (a tape rolling rolls on from there), so a mark before the ticks is where the next PLAY starts; a cue grants no listen.
 const bool bRolling=bAudioPlaying||CaptureStartStage!=0;
 if(J->MarkStart<0||J->MarkEnd>=0){J->MarkStart=At;J->MarkEnd=-1;Feedback=FString::Printf(TEXT("MARK IN %s s. Click again after the last extra tick for MARK OUT."),*S47Script::TapeSeconds(At));}
 else{J->MarkEnd=FMath::Max(J->MarkStart,At);J->MarkStart=FMath::Min(J->MarkStart,At);Feedback=MarkSaid(*J);}
 if(!PlainAnomaly(*J))J->bAudioReviewed=false; // GAMEPLAY-LOOP-01: the extra-tick take's marks are notes; its one listen stands
 if(RepeatReview())
 {
  const FString Said=Feedback;SeekAudio(At);Feedback=Said;
  if(bRolling&&bAudioOpen&&At<18.){if(UsesCapturedAudio()){CaptureStartStage=1;AudioStopWhy.Empty();}else bAudioPlaying=true;}
 }
 Changed();return true;
}
FString FS47FreeformSession::MarkSaid(const FJob& J)
{
 if(J.MarkStart<0)return TEXT("MARK: none yet.");
 if(J.MarkEnd<0)return FString::Printf(TEXT("MARK IN %s s. MARK OUT still to set."),*S47Script::TapeSeconds(J.MarkStart));
 return FString::Printf(TEXT("MARK %s to %s s: %s"),*S47Script::TapeSeconds(J.MarkStart),*S47Script::TapeSeconds(J.MarkEnd),MarkCoversTicks(J.MarkStart,J.MarkEnd)?TEXT("covers the extra ticks. Press RETAIN when heard."):TEXT("misses extra ticks. MARK IN before 9.3 s, MARK OUT after 12.6 s."));
}
bool FS47FreeformSession::AudioAction(const FString& Action)
{
 if((Action==TEXT("play")||Action==TEXT("confirm"))&&!RequirePower())return false;
 // GAMEPLAY-LOOP-01: the extra-tick take is on the deck from the end of the take, with or without a control; the instrument
 // discrepancies still need theirs.
 FJob* J=Job();if(!J||!J->bAnomaly||!(PlainAnomaly(*J)?J->Stage>=EJobStage::Chart:J->ControlAt>=8)){Feedback=TEXT("Nothing unusual on tape yet. An unusual take is recorded and retained at the receiver (centre PC) first.");return false;}
 // RX-ANOMALY-FLOW-20261113 (Tom: from RECORD on the receiver to the reel deck): the take is on the deck once it is retained there.
 if(RetainWaits(*J)&&Action!=TEXT("pause")){Feedback=TEXT("REEL DECK: Retain the take first: RECEIVER (centre PC), RECORD tab, RETAIN TAKE. Then it plays here with its reference.");return false;}
 if(Action==TEXT("control")&&(!J->bControl||J->ControlAt<8)){Feedback=PlainAnomaly(*J)&&J->bControl?FString::Printf(TEXT("REEL DECK: The reference is still recording at the receiver (%.0f of 8 s)."),J->ControlAt):PlainAnomaly(*J)?FString(TEXT("REEL DECK: No reference on this take (retained before the reference was kept). Play the original.")):FString(TEXT("No control on this take. The job needs only the original: press PLAY."));return false;}
 if(Action==TEXT("original")||Action==TEXT("control")||Action==TEXT("pause"))CaptureStartStage=0;
 if(TapeCapture&&(Action==TEXT("original")||Action==TEXT("control")||Action==TEXT("pause")||(Action==TEXT("play")&&(!bAudioPlaying||AudioCursor>=(AudioSourceIndex==0?18.:8.)))))TapeCapture->Stop();
 if(Action==TEXT("original")||Action==TEXT("control")){AudioSourceIndex=Action==TEXT("original")?0:1;AudioCursor=0;bAudioPlaying=false;}
 else if(Action==TEXT("play"))
 {
  if(!bAudioOpen)return false;if(AudioCursor>=(AudioSourceIndex==0?18.:8.))AudioCursor=0;
  if(UsesCapturedAudio()){if(!bAudioPlaying&&!CaptureStartStage){CaptureStartStage=1;AudioStopWhy.Empty();}}
  else bAudioPlaying=true;
 }
 else if(Action==TEXT("pause"))bAudioPlaying=false;
 else if(Action==TEXT("mark_start")||Action==TEXT("mark_end"))
 {
  if(J->Stage>=EJobStage::Registered){Feedback=TEXT("Registered comparison is sealed. Playback is available; its marks cannot be changed.");return false;}
  if(Specialized(J->Phenomenon)){Feedback=TEXT("This is an instrument comparison. Use its measured control at OPS; no extra-tick marks are required.");return false;}
  if(AudioSourceIndex!=0){Feedback=PlainAnomaly(*J)?TEXT("REEL DECK: The reference is loaded. Press ORIGINAL, then mark the take."):TEXT("Mark the original recording, not the quiet internal control.");return false;}
  if(PlainAnomaly(*J)&&J->bAudioReviewed){Feedback=TEXT("REEL DECK: This take is retained with its marks. Press RETAIN to register it.");return false;}
  // RX-ANOMALY-FLOW-20261113 (Tom: MARK IN and MARK OUT must work): each key sets its end at the tape head and says so; an end on
  // the wrong side of the other is refused with the reason (MARK IN after MARK OUT clears the old MARK OUT instead).
  if(Action==TEXT("mark_start"))
  {
   J->MarkStart=AudioCursor;if(J->MarkEnd>=0&&J->MarkEnd<J->MarkStart)J->MarkEnd=-1;
   Feedback=J->MarkEnd<0?FString::Printf(TEXT("MARK IN %s s. Play on past the last extra tick and press MARK OUT."),*S47Script::TapeSeconds(AudioCursor)):MarkSaid(*J);
  }
  else
  {
   if(J->MarkStart>=0&&AudioCursor<J->MarkStart){Feedback=FString::Printf(TEXT("REEL DECK: MARK OUT (%s s) must come after MARK IN (%s s). Play on, or set MARK IN again."),*S47Script::TapeSeconds(AudioCursor),*S47Script::TapeSeconds(J->MarkStart));return false;}
   J->MarkEnd=AudioCursor;Feedback=J->MarkStart<0?FString::Printf(TEXT("MARK OUT %s s. MARK IN still to set (rewind and press it before the first extra tick)."),*S47Script::TapeSeconds(AudioCursor)):MarkSaid(*J);
  }
  if(!PlainAnomaly(*J))J->bAudioReviewed=false;
 }
 else if(Action==TEXT("confirm"))
 {
  if(J->Stage>=EJobStage::Registered){Feedback=TEXT("This comparison is already registered and retained.");return false;}
  if(Specialized(J->Phenomenon))return CompareInstrument();
  // GAMEPLAY-LOOP-01: RETAIN is the same one listen the deck takes by itself (ConfirmOnTape); no second reel, no marks asked for.
  // Seeking does not play skipped audio.
  if(!ConfirmOnTape(*J))return false;
 }
 else return false;
 Changed();return true;
}
void FS47FreeformSession::NoteAudioStop(const TCHAR* Why,double Dt)
{
 AudioStopWhy=Why;UE_LOG(LogTemp,Display,TEXT("S47 capture playback stopped: %s cursor=%.3f source=%d dt=%.3f"),Why,AudioCursor,AudioSourceIndex,Dt);
}
// FIX-20261110 (Tom: more sound on the reel). The deck's transport is heard as a machine: the motor
// taking up and letting go, the rewind running back, a tape changed, a mark set. Read off the state
// each tick, so the wall deck's own keys and the panel's sound the same.
void FS47FreeformSession::TransportSound()
{
 if(!M||!M->Audio||!AudioDesk)return;
 const FJob* J=CurrentJob();const bool Run=bAudioPlaying||CaptureStartStage!=0;const double MarkSum=J?J->MarkStart+J->MarkEnd*3:0;
 const bool Hear=bAudioOpen&&AudioDesk->ListeningPosition()&&!Held();
 if(Hear&&bTransportPrimed)
 {
  US47Audio* A=M->Audio;
  if(Run&&!bTransportRun){A->Play(TEXT("rack_switch"),.5f,FVector::ZeroVector,.8f);A->Beep(96.f,.30f,.05f,.02f,TEXT("sine"));A->Beep(192.f,.18f,.02f,.05f,TEXT("sine"));}
  else if(!Run&&bTransportRun){A->Play(TEXT("click"),.5f,FVector::ZeroVector,.7f);A->Beep(72.f,.14f,.05f,.01f,TEXT("sine"));}
  if(AudioSourceIndex!=TransportSource){A->Play(TEXT("thud_soft"),.36f);A->Play(TEXT("click"),.4f,FVector::ZeroVector,.6f);}
  else if(!Run&&FMath::Abs(AudioCursor-TransportCursor)>.5)
  {
   // the tape runs back (or on) to the place: a whirr as long as the way, and the stop at the end
   const double Way=FMath::Abs(AudioCursor-TransportCursor);const int32 N=FMath::Clamp(int32(Way*1.6),3,22);const bool Back=AudioCursor<TransportCursor;
   A->Play(TEXT("small_switch"),.4f);
   for(int32 K=0;K<N;++K){const float U=float(K)/N;A->Beep((Back?620.f+520.f*U:1140.f-380.f*U),.034f,.022f*(1-.5f*U),.03f+.03f*K,TEXT("sawtooth"));}
  }
  if(J&&!FMath::IsNearlyEqual(MarkSum,TransportMark)){A->Beep(1568.f,.03f,.05f,0,TEXT("square"));A->Beep(2093.f,.05f,.04f,.04f,TEXT("square"));}
 }
 bTransportPrimed=true;bTransportRun=Run;TransportCursor=AudioCursor;TransportSource=AudioSourceIndex;TransportMark=MarkSum;
}
void FS47FreeformSession::StepAudio(double Dt)
{
 if(!HasPower()){if(bAudioPlaying)NoteAudioStop(TEXT("no power"),Dt);bAudioPlaying=false;return;}
 FJob* J=Job();if(!J||!bAudioOpen||!M||!AudioDesk)return;
 if(CaptureStartStage)
 {
  const auto& Capture=AudioSourceIndex==0?J->CaptureOriginal:J->CaptureControl;
  if(!AudioDesk->ListeningPosition()||!UsesCapturedAudio()||!M->Audio||!M->Audio->Ctx||!M->Audio->SfxBus)
  {NoteAudioStop(TEXT("start cancelled: away from the deck or no audio"),Dt);CaptureStartStage=0;if(TapeCapture)TapeCapture->Stop();bAudioPlaying=false;return;}
  if(CaptureStartStage==1)
  {
   if(!TapeCapture)TapeCapture=MakeShared<FS47CapturePlayer>(M->Audio->Ctx.ToSharedRef(),M->Audio->SfxBus);
   if(!TapeCapture->Prepare(Capture)){NoteAudioStop(TEXT("tape preparation failed"),Dt);CaptureStartStage=0;Changed(TEXT("Tape preparation failed. Press PLAY to try again."));return;}
   CaptureStartStage=2;return;
  }
  if(CaptureStartStage==2){CaptureStartStage=3;return;}
  if(Dt>.100001)return;
  CaptureStartStage=0;bAudioPlaying=TapeCapture&&TapeCapture->Ready(Capture)&&TapeCapture->Play(Capture,AudioCursor);
  if(bAudioPlaying){TapeCapture->Audible(true);M->Audio->ReceiverRecordingOff();}
  else{NoteAudioStop(TEXT("start failed: audio context not running or tape not ready"),Dt);Changed(TEXT("Playback could not start. Press PLAY to try again."));}
  return;
 }
 if(!bAudioPlaying)return;
 if(!AudioDesk->ListeningPosition()){NoteAudioStop(TEXT("left the deck"),Dt);bAudioPlaying=false;Changed(TEXT("Playback paused because you left the reel deck. Return and press PLAY to resume."));return;}
 if(UsesCapturedAudio()&&TapeCapture&&!TapeCapture->Aligned(FMath::Min(AudioSourceIndex==0?18.:8.,AudioCursor+Dt)))
 {NoteAudioStop(TEXT("timing: audio clock drifted from the cursor"),Dt);TapeCapture->Stop();bAudioPlaying=false;Changed(TEXT("Playback paused after a timing interruption. Press PLAY to resume at the retained position."));return;}
 const double Was=AudioCursor,Duration=AudioSourceIndex==0?18.:8.;AudioCursor=FMath::Min(Duration,Was+Dt);
 const bool Listening=AudioDesk->ListeningPosition();
 const bool bHeardBefore=TapeHeard(*J);
 // R8C-REEL-20261117: the heard edge and the original's unbroken stretch (AdvanceHeard)
 const bool bTicksBefore=TicksHeard(*J);
 if(Listening)AdvanceHeard(*J,Was,AudioCursor,AudioSourceIndex==0);
 if(AudioSourceIndex==0&&!bHeardBefore&&!bTicksBefore&&!TapeHeard(*J)&&TicksHeard(*J)&&RepeatReview()&&!J->bAudioReviewed&&PlainAnomaly(*J))
  Feedback=J->MarkStart>=0&&J->MarkEnd>=0?TEXT("EXTRA TICKS HEARD. Press RETAIN."):TEXT("EXTRA TICKS HEARD. MARK IN before them, MARK OUT after (keys or a click on the trace), then RETAIN.");
 // RX-ANOMALY-FLOW-20261113 (Tom: RETAIN could not be pressed): hearing the take no longer confirms it by itself; the deck says the
 // listen is done and RETAIN is the operator's (ConfirmOnTape).
 if(AudioSourceIndex==0&&!bHeardBefore&&TapeHeard(*J)&&!J->bAudioReviewed&&PlainAnomaly(*J))
  Feedback=J->MarkStart>=0&&J->MarkEnd>=0?TEXT("TAKE HEARD PAST THE EXTRA TICKS. Press RETAIN."):TEXT("TAKE HEARD PAST THE EXTRA TICKS. MARK IN before them, MARK OUT after (keys or a click on the trace), then RETAIN.");
 if(M->Audio&&Listening)
 {
  const auto& Capture=AudioSourceIndex==0?J->CaptureOriginal:J->CaptureControl;
  bool Captured=false;
  if(UsesCapturedAudio()&&M->Audio->Ctx&&M->Audio->SfxBus)
  {
   if(!TapeCapture)TapeCapture=MakeShared<FS47CapturePlayer>(M->Audio->Ctx.ToSharedRef(),M->Audio->SfxBus);
   Captured=TapeCapture->Play(Capture,AudioCursor);if(Captured){TapeCapture->Audible(true);M->Audio->ReceiverRecordingOff();}
  }
  if(!Captured&&TapeCapture)TapeCapture->Stop();
  // SIGNAL-EXT-02: the original plays its card source's own rhythm and extra ticks (S47SignalBasis), as clear as the take was
  // recorded (its saved quality, never today's tuning), the texture swelling on the beats; the control keeps the station's reference
  const int32 Src=TapeSource(J,AudioSourceIndex!=0);const bool bBasis=S47SignalBasis::Known(Src);const float Clear=TakeClarity(*J);
  // SIGNAL-EXT-04 (S47SignalKept.h): a take kept as it was heard plays so, stretch by stretch: its beats shaped by the dials of that
  // time, its texture at that time's levels (gain, band, the source's and the static's share), each extra tick as clearly as it was
  // heard there. A stretch with nothing kept, the control tape and the switch off as before; today's dials are never asked.
  const S47SignalKept::FTake* Kp=bBasis?KeptOf(J,AudioSourceIndex!=0):nullptr;
  S47SignalKept::FTexture Tex;const bool bTex=Kp&&S47SignalKept::Texture(*Kp,AudioCursor,Tex);
  if(!Captured&&bTex&&(J->RecordingSoundVersion==1||J->RecordingSoundVersion==2))
  {
   S47SignalKept::SetTape(Tex.SignalMul,Tex.NoiseMul);
   M->Audio->MonitorReceiverRecording(FString::Printf(TEXT("freeform-source-%d"),J->Source),Tex.Gain,Tex.Bandwidth,Tex.Quality*S47SignalBasis::Swell(Src,AudioCursor,Kp->ClarityAt(AudioCursor,Clear)),AudioCursor,J->RecordingSoundVersion);
  }
  else if(!Captured&&(J->RecordingSoundVersion==1||J->RecordingSoundVersion==2))
   M->Audio->MonitorReceiverRecording(AudioSourceIndex!=0?FString(TEXT("freeform-reference")):FString::Printf(TEXT("freeform-source-%d"),J->Source),J->RecordingGain,J->RecordingBandwidth,AudioSourceIndex!=0?1.:J->RecordingQuality*(bBasis?S47SignalBasis::Swell(Src,AudioCursor,Clear):1.),AudioCursor,J->RecordingSoundVersion);
  else M->Audio->ReceiverRecordingOff(); // Legacy evidence keeps its original beep-only reconstruction.
  if(!Captured&&bBasis&&Kp)
  {
   KeptSounds(*M->Audio,*Kp,Was,AudioCursor,Duration,Clear);
   for(double At:J->TraceTicks)if(Was<At&&AudioCursor>=At)KeptTick(*M->Audio,*Kp,At,Clear);
  }
  else if(!Captured&&bBasis)
  {
   BasisSounds(*M->Audio,Src,Was,AudioCursor,Duration,Clear);
   for(double At:J->TraceTicks)if(Was<At&&AudioCursor>=At)BasisTick(*M->Audio,Src,Clear);
  }
  else
  {
   if(!Captured)for(double At=PulsarPeriod;At<=Duration;At+=PulsarPeriod)if(Was<At&&AudioCursor>=At)M->Audio->Beep(820,.012f,.16f,0,TEXT("square"));
   if(!Captured&&AudioSourceIndex==0)for(double At:J->TraceTicks)if(Was<At&&AudioCursor>=At)M->Audio->Beep(1240,.008f,.1f,0,TEXT("square"));
  }
  // SIGNAL-EXT-04: the first time a kept fault passes the head (CLIPPING, FADING ...), the deck says what it is, where, and that the tape
  // keeps it so; once a job (the readout says it while it plays, AudioDisplay). Its own statement after the sound chain: the legacy
  // beeps above belong to the chain (no basis source, or captured audio), never to this toast's absence.
  if(Kp&&M->UI)
  {
   if(KeptEar.Session!=this){KeptEar=FKeptEar();KeptEar.Session=this;}
   if(const TCHAR* Word=S47SignalKept::WordAt(*Kp,AudioCursor);Word&&KeptEar.Told!=J->Id)
   {
    KeptEar.Told=J->Id;
    const double From=Kp->BinStart(Kp->BinOf(AudioCursor));
    M->UI->Toast(FString::Printf(TEXT("REEL DECK: %s on tape from %s s, as the receiver heard it then. The tape keeps the take as it was written; retuning the receiver now changes nothing on it."),Word,*S47Script::TapeSeconds(From)),6);
    UE_LOG(LogTemp,Display,TEXT("S47: signal kept: %s plays %s from %.2f s as heard (kept %d of %d stretches, clarity %.2f)"),*J->Id,Word,From,Kp->KeptCount(),S47SignalKept::Bins,Kp->ClarityAt(AudioCursor,Clear));
   }
  }
  // REEL-GHOST-20261114 (critics, Tom «spenning slår faste regler»; it bends «a modal panel is a quiet room», S47HorrorVisual.cpp):
  // on the second pass of a plain anomaly's original, three dull knocks on the tape that were not there the first time, and are not
  // there the third. Once per take; never evidence, never a mark, never a stop, nothing the comparison reads.
  if(AudioSourceIndex==0&&PlainAnomaly(*J))
  {
   if(Was<.5&&AudioCursor>=.5)TapePasses.FindOrAdd(J->Id)++;
   if(TapePasses.FindRef(J->Id)==2&&!TapeGhostDone.Contains(J->Id))
   {
    // SIGNAL-EXT-05 (S47SignalInstrument.h): with the instrument the knocks fall on the take's own extra ticks (the first, the next
    // group's first, the last), so that the horror adds no event the take does not hold; without it at their old times after them
    double Knocks[3]={14.2,14.75,15.4};
    const int32 Count=S47SignalInstrument::On()?S47SignalInstrument::GhostKnocks(J->TraceTicks,Knocks):3;
    for(int32 K=0;K<Count;++K)if(Was<Knocks[K]&&AudioCursor>=Knocks[K])
    {
     const bool bLastKnock=K==Count-1;
     M->Audio->Play(TEXT("thud_soft"),bLastKnock?.16f:.2f,FVector::ZeroVector,bLastKnock?.7f:.8f);
     if(bLastKnock){TapeGhostDone.Add(J->Id);UE_LOG(LogTemp,Display,TEXT("S47: reel ghost: %d knocks on the second pass of %s"),Count,*J->Id);}
    }
   }
  }
 }
 if(AudioCursor>=Duration){bAudioPlaying=false;Changed();}
}
double FS47FreeformSession::AudioLevel()const
{
 if(!bAudioPlaying)return .05;double L=.08;
 // SIGNAL-EXT-02: the original's needle kicks on its own source's beats (S47SignalBasis::Level), the control's on the reference's
 const int32 Src=TapeSource(CurrentJob(),AudioSourceIndex!=0);
 if(const auto* Kp=S47SignalBasis::Known(Src)?KeptOf(CurrentJob(),AudioSourceIndex!=0):nullptr)L=FMath::Max(L,double(S47SignalKept::Level(*Kp,AudioCursor,TakeClarity(*CurrentJob())))); // SIGNAL-EXT-04: as it was heard
 else if(S47SignalBasis::Known(Src))L=FMath::Max(L,double(S47SignalBasis::Level(Src,AudioCursor,TakeClarity(*CurrentJob()))));
 else for(double At=PulsarPeriod;At<=18;At+=PulsarPeriod)L=FMath::Max(L,FMath::Max(0.,1-FMath::Abs(AudioCursor-At)/.06));
 if(AudioSourceIndex==0&&CurrentJob())for(double At:CurrentJob()->TraceTicks)L=FMath::Max(L,FMath::Max(0.,.8-FMath::Abs(AudioCursor-At)/.05));return L;
}
FString FS47FreeformSession::AudioDisplay()const{const FString Status=AudioCaptureStatus();FString Note=Status.IsEmpty()?FString():TEXT(" / ")+Status;
 // SIGNAL-EXT-04 (S47SignalKept.h): while a kept stretch with a fault plays, the readout says what was heard there then
 if(const auto* Kp=bAudioPlaying&&!CaptureStartStage?KeptOf(CurrentJob(),AudioSourceIndex!=0):nullptr)if(const TCHAR* Word=S47SignalKept::WordAt(*Kp,AudioCursor))Note+=FString(TEXT(" / AS HEARD: "))+Word;
 return FString::Printf(TEXT("%s %s/%02d %s"),AudioSourceIndex==0?TEXT("ORG"):TEXT("REF"),*S47Script::TapeSeconds(AudioCursor,1,true,true),AudioSourceIndex==0?18:8,CaptureStartStage?TEXT("LOADING TAPE"):bAudioPlaying?TEXT("PLAY"):CurrentJob()&&CurrentJob()->bLegacyTrace?TEXT("PAUSE / LEGACY RECONSTRUCTION"):TEXT("PAUSE"))+Note;}
bool FS47FreeformSession::RegisterComparison(const FString& Conclusion)
{
 if(!RequirePower())return false;
 FJob* J=Job();
 // GAMEPLAY-LOOP-01: an extra-tick take left at the printer by an older build has no chart to fetch any more; its original is kept here.
 if(J&&J->Stage==EJobStage::Chart&&PlainAnomaly(*J))J->Stage=EJobStage::Recorded;
 // D45-20261110: an instrument discrepancy is registered with its paper: say where it is, never refuse silently.
 if(J&&J->Stage==EJobStage::Chart&&J->bAnomaly){Feedback=J->ChartFeed<PrinterSeconds?PrinterHint():FString::Printf(TEXT("PRINTER: Collect the original chart of %s first. The comparison is registered together with its paper."),*J->Id);Changed(Feedback);return false;}
 if(!J||J->Stage!=EJobStage::Recorded)return false;
 if(J->bDuplicateRejected){Feedback=ControlSummary(*J);return false;}
 const auto* ClockCase=Cases.Get(1);
 const bool bClockCaseWasClosed=ClockCase&&!ClockCase->bOpen;
 if(J->bAnomaly&&Specialized(J->Phenomenon)&&!CompareInstrument())return false;
 const bool bClockOpened=bClockCaseWasClosed&&Cases.Get(1)->bOpen;
 if(J->bAnomaly&&(!J->bAudioReviewed||Conclusion!=(Specialized(J->Phenomenon)?InstrumentConclusion(J->Phenomenon):FString(TEXT("unresolved"))))){Feedback=Specialized(J->Phenomenon)?TEXT("Complete the measured comparison and register its instrumental finding. The controls do not prove an alien origin."):!J->bAudioReviewed?(RetainWaits(*J)?TEXT("RECEIVER (centre PC): RECORD tab, RETAIN TAKE first; then the reel deck."):TEXT("REEL DECK (wall table): Play the take, mark the extra ticks and press RETAIN first.")):TEXT("The tape shows extra ticks, not where they came from. Confirm it as source unresolved.");return false;}
 if(PlainAnomaly(*J)){RetainOriginal(*J);if(!MarkCoversTicks(J->MarkStart,J->MarkEnd)){J->MarkStart=9.;J->MarkEnd=12.9;}} // GAMEPLAY-LOOP-01: the packet carries both
 const bool AlreadyPaid=J->bPaid;
 J->Stage=EJobStage::Registered;
 // Tom, 9 November: the reviewed pulsar comparison, registered as unresolved, is what opens THE REPEATED INTERVAL.
 const bool bOpened=J->bAnomaly&&!Specialized(J->Phenomenon)&&J->CaseTest<0&&OpenFirstCase(*J);
 // CASES-WARD-20261124 (s47.loop.SimpleCases): a registered odd take is a recording brought to THE REPEATED INTERVAL
 if(J->bAnomaly&&!Specialized(J->Phenomenon)&&J->CaseTest<0)BringPiece(0,TEXT("take-")+J->Id,FString::Printf(TEXT("A recording, job %s: extra ticks outside the reference period."),*J->Id),false);
 // The OPS computer has accepted an actual result; opening its screen alone is silent.
 // The whole modem recording: nothing in the panel transition cuts it short.
 if(M&&M->Audio)M->Audio->PcTransferAtOps(M->Web,27.);
 FString PayWhy;bool bAutoFiled=false;
 FString RoutineSlip; // PT160-LOOPS-20261121 (playtest d160: a card's pay was a sentence, never a slip): a routine card's pay, stamped
 if(!J->bAnomaly)
 {
  if(!J->bPaid)
  {
   J->bPaid=true;LastPay=JobPay(*J);J->PaidAmount=LastPay;TArray<FString> Parts;const int32 Bonus=JobBonus(*J,&PayWhy,&Parts);
   const bool bSlip=LastPay>0&&OpenSlip();
   if(bSlip)
   {
    if(DaySurveyCard(*J))SlipNote(FString::Printf(TEXT("DAY SURVEY $%d"),LastPay)); // DAY-PAY-20261125: flat, no split, no bonus
    else
    {
     SlipNote(J->bDocked?FString::Printf(TEXT("$%d half the card's pay, docked"),LastPay):TrainingCard(*J)?FString::Printf(TEXT("$%d the first shift's card"),LastPay):FString::Printf(TEXT("$%d the card's rate"),LastPay-Bonus));
     if(!J->bDocked)for(const FString& P:Parts)SlipNote(P);
    }
   }
   Earn(LastPay);DeskWork(*J);
   if(bSlip)RoutineSlip=CloseSlip(TEXT("ROUTINE RESULT ")+J->Id,FString(),false);
  }
  J->Stage=EJobStage::Filed;
  // LOOP-SIMPLE-20261124 (s47.loop.AutoFile): the binder has it filed, stamped now, with no walk to it
  if(AutoFiles(*J)&&!BinderFiled.Contains(J->Id)){FBinderStamp Stamp;Stamp.Day=DayNumber;Stamp.Clock=FMath::Fmod(FMath::Max(0.,WorldClock),86400.);BinderFiled.Add(J->Id,Stamp);bAutoFiled=true;}
 }
 if(J->CaseTest>=0&&!J->bCaseRecorded){RecordCaseResult(*J);ClearCompletedSelection();return true;}
 // LOOP-1-20261109: a discrepancy points out even with no branch mended. LOOP-SLIP-IN-PACKET-20261113 (→ M3): a discrepancy's bearing is
 // the last page of its packet, not a slip of its own (FS47Places::FTake); LOOP-CAREFUL-PAYS-20261113: a hand fix and tight marks narrow it.
 bool bBearingInPacket=false;
 if(Places)
 {
  if(J->bAnomaly&&J->Stage==EJobStage::Registered)
  {
   FS47Places::FTake Take;Take.Job=J->Id;Take.bHandFix=J->SkyBy==1;Take.bTicks=PlainAnomaly(*J);Take.bTightMarks=Take.bTicks&&J->bOwnMarks&&MarksTight(J->MarkStart,J->MarkEnd);
   Take.bOut=J->bTakeOut;Take.SourceId=J->SourceId;Take.bOwnMarks=J->bOwnMarks;Take.MarkIn=J->MarkStart;Take.MarkOut=J->MarkEnd;
   bBearingInPacket=Places->AfterRegistered(true,&Take)&&Places->HeldFor(J->Id);
  }
  else Places->AfterRegistered(J->bAnomaly);
 }
 const bool WasTutorial=InTutorial();StepTutorial();ClearCompletedSelection();
 if(WasTutorial&&!InTutorial())return true;
 const TCHAR* const Last=bBearingInPacket?TEXT(" Its last page is an off-beam bearing."):TEXT("");
 Feedback=(bOpened||bClockOpened)&&!CasesHeld()?FString::Printf(TEXT("CASE OPENED: %s (OPS / CASE BOARD). Registered: the packet is printing%s Collect it and file its originals in the binder."),FS47FreeformCases::Def(bClockOpened?1:0).Title,bBearingInPacket?TEXT("; its last page is an off-beam bearing."):TEXT("."))
  :J->Stage==EJobStage::Registered?FString::Printf(TEXT("Registered. Packet feed queued; wait for the printer to finish, collect the labelled packet, then file its originals in the binder.%s"),Last):AlreadyPaid?FString(TEXT("Reference check registered. Original retained; no additional payment is due.")):!RoutineSlip.IsEmpty()?FString::Printf(TEXT("Routine result registered; the pay is on the slip. %s%s"),bAutoFiled?TEXT("It is filed in the binder by itself."):TEXT("The original remains in EARLIER WORK and the notebook."),*DeskLine)
   :FString::Printf(TEXT("Routine result registered. $%d credited%s; %s%s"),LastPay,*PayWhy,bAutoFiled?TEXT("it is filed in the binder by itself."):TEXT("the original remains in EARLIER WORK and the notebook."),*DeskLine);
 if(DayThreePair(*J))
 {
  const bool bNight=J->Id==NightReferenceId;
  if(!DayThreeReference(bNight))Feedback=TEXT("Reference original retained. The take crossed its observing window and cannot be used for the paired reading.");
  else if(bNight)Feedback=TEXT("Evening cross filed with the daylight original. Read the comparison in the night log at OPS.");
  else Feedback=TEXT("Daylight cross filed. Tonight you can repeat the 3C 286 reading at OPS, or take your radio into the field.");
 }
 else if(!AlreadyPaid&&DayThreeReferenceOpens()>0&&WorldClock<2.*SecondsInDay+19*3600.)
  Feedback+=TEXT(" Optional today: keep a daylight 3C 286 reading for tonight. See DAILY WORK at OPS.");
 Changed(Feedback);return true;
}
bool FS47FreeformSession::NearBinder() const
{
 if(!M||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->World||M->World->Area!=TEXT("saro")||M->Web->Area()!=TEXT("saro")||M->World->bDriving||M->World->bBusy)return false;
 FVector At;bool bFound=false;
 if(const auto* Item=M->Web->Item(TEXT("binder")))
 {
  // Do not turn a missing prop's fallback zero position into a valid filing site.
  if(Item->bBox||M->Web->ObjAt(Item->Node)){At=S47Three::ToThree(M->Web->PropLocation(TEXT("binder")));bFound=true;}
 }
 if(!bFound&&M->Inter)if(const auto* Item=M->Inter->Get(TEXT("binder"));Item&&Item->Object){At=Item->Object.WorldPosition();bFound=true;}
 if(!bFound||At.ContainsNaN())return false;
 const FVector P=M->Player->Pos;
 return M->Web->Rect(TEXT("annex.zone.records")).Contains(P)&&FVector2D(P.X-At.X,P.Z-At.Z).Size()<=2.4&&FMath::Abs(M->Player->FloorY-At.Y)<=2.;
}
bool FS47FreeformSession::OutThereTonight() const
{
 if(!M||!RulesLive()||InTutorial()||!Happenings||!Places)return false;
 const int32 Night=NightOf(WorldClock);
 // The same gates as the slip itself (FS47Places::AfterRegistered), so that the card never promises one that cannot print.
 if(Director&&!Director->MayPointOut(Night))return false;
 if(Happenings->BigOwns(Night))return false;
 FString Event,Title;double X=0,Z=0;bool bAhead=false;
 if(!Happenings->OutTonight(Night,Event,Title,X,Z,bAhead)||(Director&&!Director->MayPointAt(Event,WorldClock,Night)))return false;
 // FIELD-SOURCES-20261114 trinn 2 (Tom 14 November, point 8): one bearing per source; one that has had its own promises none
 if(SourcesLive())if(const FS47FieldSources::FSource* S=FieldSources.FindFor(Night,Event);S&&FieldSources.Pointed(S->Id))return false;
 return true;
}
bool FS47FreeformSession::FilePacket()
{
 // Another job may have been selected since the packet was collected; its paper still waits here.
 FJob* J=Work.FindByPredicate([](const FJob& X){return X.Stage==EJobStage::Packet;});if(Job()&&Job()->Stage==EJobStage::Packet)J=Job();if(!J)return false;
 if(!NearBinder()){Feedback=TEXT("Take the registered paper packet to the actual records-room binder. The remote archive is read-only.");Changed(Feedback);return false;}
 PaperLine.Empty(); // ECON-FOLLOW-20261122: the write-up's sentence only for a card paid now
 // CASES-WARD-20261124 (s47.ward.OriginalsEarly): the route chosen at the binder (AskOriginalRoute); kept at the station is not paid
 {const int32 Route=RouteNext;RouteNext=0;if(Route>0&&OriginalAsks(*J))J->Routed=FMath::Clamp(Route,1,2);}
 const bool bKeptHere=J->Routed==2&&!J->bPaid;
 J->Stage=EJobStage::Filed;if(bKeptHere){J->bPaid=true;J->PaidAmount=0;LastPay=0;}else if(!J->bPaid){J->bPaid=true;LastPay=JobPay(*J);J->PaidAmount=LastPay;Earn(LastPay);DeskWork(*J);}
 const bool bSheetNow=J->bAnomaly&&!Findings.Contains(TEXT("pulse-archive")); // FELT-WEEK1-REST (3): its record is new tonight
 if(J->bAnomaly)
 {
  RecordEvidence(TEXT("pulse-archive"),TEXT("Original, tape check and registered conclusion physically filed under one reference."));
  if(Director)Director->Use(TEXT("ff:archive"));
 }
 const bool WasTutorial=InTutorial();StepTutorial();ClearCompletedSelection();
 if(bKeptHere){Changed(TEXT("Original kept at the station. It does not go up with the weekly report, and it is not paid."),S47Feedback::TierOf(S47Feedback::EEvent::Filed));return true;} // CASES-WARD-20261124
 if(!(WasTutorial&&!InTutorial()))Changed(FString(TEXT("OPS (corner PC): Select DAILY WORK or RECORDS for follow-up. "))+FiledLine(*J,bSheetNow)+PaperLine,S47Feedback::TierOf(S47Feedback::EEvent::Filed));return true;
}

// FELT-WEEK1-REST-20261114 (3), critics 14 Nov: filing said only «Originals filed; work credited.» Now it says what it paid, whether
// its tape check went on file, and Dr. Ward's count of filed cards toward her floor, the same count as her Monday note (FS47Predecessor::Count).
FString FS47FreeformSession::FiledLine(const FJob& J,bool bSheetNow)const
{
 FString Out=J.PaidAmount>0?FString::Printf(TEXT("Original filed; $%d credited."),J.PaidAmount):FString(TEXT("Original filed."));
 if(bSheetNow)Out+=TEXT(" Its tape check is on file under RECORDS.");
 if(Predecessor)Out+=FString::Printf(TEXT(" Dr. Ward's count: %d of %d cards filed."),Predecessor->Count().Filed,FS47Predecessor::FiledFloor);
 return Out;
}

bool FS47FreeformSession::Spend(int32 Amount,bool bEmergency)
{
 if(Amount<0||Amount>10000)return false;
 if(Cash<Amount)
 {
  if(!bEmergency||Loan>0){Feedback=bEmergency?TEXT("A requisition balance is still standing. OPS: Registered daily work clears it first. An outage's feeder-repair fuse is the one exception."):TEXT("Insufficient budget. OPS: Register paid daily work, or request an essential requisition at the Caliche counter.");return false;}
  Loan=Amount-Cash;Cash=0;
 }
 else Cash-=Amount;
 Changed();return true;
}
bool FS47FreeformSession::CanRegisterPhotoEvidence() const
{
 if(bLabRegister)return HasPower()&&M&&M->Player&&M->World&&!M->World->bDriving; // LOOP-DESK-20261120: the wet bench's RegisterAtBench stands in for the OPS desk
 if(bCounterRegister)return M&&M->Player&&M->World&&!M->World->bDriving; // PHOTO-LOOP-20261122: the Caliche film counter (RegisterAtCounter), on the town's own power
 if(!HasPower()||!M||!M->Player||!M->World||!M->Web||!M->Web->IsLoaded()||M->World->Area!=TEXT("saro")||M->Web->Area()!=TEXT("saro")||M->World->bDriving||M->World->bBusy)return false;
 const auto* Item=M->Web->Item(TEXT("opsTerminal"));if(!Item||(!Item->bBox&&!M->Web->ObjAt(Item->Node)))return false;
 const FVector At=S47Three::ToThree(M->Web->PropLocation(TEXT("opsTerminal"))),P=M->Player->Pos;
 return !At.ContainsNaN()&&FVector2D(P.X-At.X,P.Z-At.Z).Size()<=2.8&&FMath::Abs(M->Player->FloorY-At.Y)<=2.;
}
bool FS47FreeformSession::ChargeEmergencyFeederFuse()
{
 const int32 Missing=FMath::Max(0,5-Cash);if(Loan>1000000-Missing)return false;
 Cash=FMath::Max(0,Cash-5);Loan+=Missing;Changed();return true;
}
void FS47FreeformSession::Earn(int32 Amount)
{
 if(Amount<=0||Amount>10000)return;
 // M7: pay clears the requisition, then what is carried on the weekly sheet, and only then goes into the budget, so that work just
 // before the assessment still counts against the carried line.
 const int32 Paid=FMath::Min(Amount,Loan);Loan-=Paid;
 const int32 Sheet=FMath::Min(Amount-Paid,Carried);Carried-=Sheet;
 Cash=FMath::Min(1000080,Cash+Amount-Paid-Sheet);
 // LOOP-R1-20261116 (Tom: pay that only cleared the credit looked like no pay at all): said, when some of it went there
 LastHeld=Paid+Sheet;
 if(SlipDepth>0){SlipPaid+=Amount;SlipHeld+=LastHeld;} // LOOP-LEDGER-20261120: said on the slip (CloseSlip), the stamp there too
 else if(LastHeld>0&&M&&M->UI)M->UI->Toast(HeldLine(Amount,LastHeld),5);
 // LOOP-R2A-20261116: pay is heard (a short stamp and slip) and counted for the morning sheet by kind
 {const int32 Night=NightOf(WorldClock);if(NightPay.Night!=Night){if(NightPay.Night>0&&NightPay.Night<Night)StepMorningSheet();NightPay=FNightPay();NightPay.Night=Night;}
  (PayAs==EPayAs::Field?NightPay.Field:PayAs==EPayAs::Ward?NightPay.Ward:PayAs==EPayAs::Outside?NightPay.Outside:NightPay.Desk)+=Amount;NightPay.Held+=LastHeld;}
 if(SlipDepth<=0)PaySound();
 Changed();
}
FString FS47FreeformSession::HeldLine(int32 Amount,int32 Held)
{
 return FString::Printf(TEXT("Pay $%d ($%d went to supply credit)."),FMath::Max(0,Amount),FMath::Clamp(Held,0,FMath::Max(0,Amount)));
}
FString FS47FreeformSession::FirstShiftRow() const
{
 return Tutorial>0&&WorldClock>=FirstShiftWarnHour*3600.?FString(FirstShiftRowText()):FString();
}
bool FS47FreeformSession::StepFirstShiftDeadline()
{
 // LOOP-R1-20261116: the night (and the mission, FS47Missions::Facts: !InTutorial) waits on the first shift; at 19:00 it waits no more
 if(Tutorial<=0||WorldClock<FirstShiftEndHour*3600.)return false;
 Tutorial=0;
 RecordEvidence(TEXT("first-shift"),TEXT("FIRST SHIFT / closed at 19:00 by Dr. Ward's office as it stood. Its job stays on DAILY WORK as ordinary work."));
 UE_LOG(LogTemp,Display,TEXT("S47: first shift closed at 19:00, its job %s unfinished"),*TutorialJobId);
 Changed(TEXT("FIRST SHIFT / 19:00. Dr. Ward's office closes the training card as it stands. The job stays on DAILY WORK. The night is yours."));
 return true;
}
void FS47FreeformSession::Refund(int32 Amount){if(Amount<=0||Amount>10000)return;Cash=FMath::Min(1000080,Cash+Amount);Changed();}
int32 FS47FreeformSession::InventoryCount(const FString& Id)const{return Field?Field->InventoryCount(Id):0;}
void FS47FreeformSession::AddItem(const FString& Id,int32 Count){if(Field)Field->AddItem(Id,Count);}
bool FS47FreeformSession::Consume(const FString& Id){return Field&&Field->Consume(Id);}
void FS47FreeformSession::SetPowerFault(bool bFault){if(bPowerFault==bFault)return;bPowerFault=bFault;SkyFaultUntil=0;if(!HasPower())StopPrinterFeedback();
 PowerToastIn=-1;
 // M1-POWERFELT-20261122: live in the room, the sag and the cut come first; the words follow (Step). A load or a restore speaks at once.
 if(bFault&&S47M1::PowerFelt()&&bPowerApplied&&bLastPower){PowerToastText=TEXT("Feeder voltage is unstable. Measure the circuit or transfer to the generator.");PowerToastIn=S47M1::PowerToastDelay;Changed();}
 else Changed(bFault?TEXT("Feeder voltage is unstable. Measure the circuit or transfer to the generator."):TEXT("Feeder supply restored and verified."));
}
void FS47FreeformSession::SetAnomaly(bool bValue)
{
 if(bAnomaly==bValue)return;bAnomaly=bValue;UndecideTakes();
 if(bValue)
 {
  const bool Available=Work.ContainsByPredicate([this](const FJob& J){return J.Day==DayNumber&&J.Slot==1&&J.CaseTest<0&&J.Stage<=EJobStage::Pointed;});
  if(!Available)
  {
   FJob J;J.Id=FString::Printf(TEXT("FF-D%04d-INCIDENT-%04d"),DayNumber,Work.Num());J.Day=DayNumber;J.Slot=1;J.Source=1;J.bPaid=true;Work.Add(J);
   if(CurrentJob()&&CurrentJob()->Stage==EJobStage::Filed)Selected=Work.Num()-1;
  }
 }
 Changed(bValue?TEXT("Pulsar monitor discrepancy. Select the pulsar or incident job at OPS, then record it at the receiver."):FString());
}
void FS47FreeformSession::RecordEvidence(const FString& Id,const FString& Text)
{
 if(Id.IsEmpty())return;
 // (a magnetometer reading at a place already read is kept once, but it is read again: the land's control takes it, LandRecord)
 if(Findings.Contains(Id)){LandRecord(Id);return;}
 Findings.Add(Id,Text);FindingDays.Add(Id,DayNumber);TakenCount+=Id.StartsWith(TEXT("taken-"))?1:0;
 // FEEL-TIERS-20261117: a find out there is heard faintly under its thought (the sky chart's key blip, low); the station's own
 // sheets (the reviews, the morning sheet, the first shift, a case's records) are not finds
 if(M&&!FS47FreeformCases::IsCaseRecord(Id)&&!Id.StartsWith(TEXT("week-review-"))&&!Id.StartsWith(TEXT("morning-sheet-"))&&!Id.StartsWith(TEXT("recovery-"))&&Id!=TEXT("first-shift")&&!FS47Aftermath::QuietFind(Id)) // DREAD-QUIET-20261202: a dread trace is kept without the find's jingle
  RxSfx(TEXT("key_blip"),.22f,.85f,[this]{if(M&&M->Audio)M->Audio->Beep(1480.f,.016f,.012f,.08f,TEXT("square"));});
 if(M)S47Thoughts::Found(Id); // UI-20261112 (Tom): a new find out on the land: the player's own thought (none for the rest; MORE-THOUGHTS-20261115: the first fresh marks their own)
 if(LessonRecordKey(Id)&&RulesLive())
 {
  const int32 Paid=EarnSide(FieldRecordPay,TEXT("field record, a lesson"));
  if(const FString Line=S47Feedback::RecordPayLine(Paid,true);!Line.IsEmpty()&&M&&M->UI)M->UI->Toast(Line,3.5f); // FEEL-TIERS-20261117: EarnSide's line says the amount
 }
 NoteArrayRecord(Id,Text); // LOOP-3-20261109: the array's own log, and when a night record out there was kept
 // CASES-OPS-20261109: a case's own record (a test result, a conclusion, a reply) is no field record and no card on the board; its
 // telex is its one document and the night log has it under WORK (FS47NightLog, CaseRecordLine).
 const bool bCaseRecord=FS47FreeformCases::IsCaseRecord(Id);
 if(PinBoard&&!bCaseRecord)PinBoard->Kept(Id);
 if(M&&M->Story&&!bCaseRecord)
 {
  // Named by what it says, never by its key, and stamped with where the player is, not always the station.
  FString Named=Text;int32 Stop=INDEX_NONE;
  if(Named.FindChar(TEXT('\n'),Stop))Named=Named.Left(Stop);
  if(Named.FindChar(TEXT('.'),Stop)&&Stop>0)Named=Named.Left(Stop);
  Named.TrimStartAndEndInline();
  if(Named.Len()>60){const int32 Space=Named.Left(60).Find(TEXT(" "),ESearchCase::CaseSensitive,ESearchDir::FromEnd);Named=Named.Left(Space>20?Space:60)+TEXT("...");}
  const bool bTrace=FS47FreeformCases::LineForFinding(Id)==FS47FreeformCases::MysteryLine;
  // The station's own ground, not the farm that shares its area.
  const bool bStation=M->Web&&M->Web->Area()==TEXT("saro")&&M->Player&&FVector2D(M->Player->Pos.X,M->Player->Pos.Z).Size()<220;
  const bool bField=Id!=TEXT("carrier_saro")&&(bTrace||Id.StartsWith(TEXT("taken-"))||Id.StartsWith(TEXT("flood-room-"))||Id.Contains(TEXT("_visit"))||Id.Contains(TEXT("_trace"))||!bStation);
  FS47Doc D;D.Id=TEXT("freeform-")+Id;D.Title=Named.IsEmpty()?FString(TEXT("Field record")):TEXT("Field record: ")+Named;D.Kind=TEXT("fieldnote");D.Stamp=FString::Printf(TEXT("%s / DAY %d"),bField?TEXT("IN THE FIELD"):TEXT("SARO"),DayNumber);
  // CLOSE-ENCOUNTERS-20261118: a close encounter in substance says its kind on Hynek's scale under the observation (S47CloseEncounter.h)
  const FString Kind=S47CloseEncounter::RecordLine(S47CloseEncounter::OfRecord(Id));
  D.Page=D.Stamp+TEXT("\n\nOBSERVATION\n")+Text+(Kind.IsEmpty()?FString():TEXT("\n\nCLASSIFICATION\n")+Kind)+TEXT("\n\nInterpretation remains separate from the retained observation. Compare independent sources before assigning an origin.");D.Transcript=D.Page;
  M->Story->AddDoc(D);
  if(bField)S47DreadPrinter::NoteRecord(M,Id,D.Title,Text); // N-65 (s47.dread.PrinterNotes): the printer may type it back on a later night
 }
 OpenCaseFor(Id);
 // CASES-WARD-20261124 (s47.loop.SimpleCases): a finding that fits a question is a piece brought to it. THE REPEATED INTERVAL (line 0)
 // counts its registered takes instead (RegisterComparison), so that one take with its review is not three pieces.
 if(const int32 PieceLine_=FS47FreeformCases::LineForFinding(Id);PieceLine_>0&&!FS47FreeformCases::IsCaseRecord(Id)&&!Id.StartsWith(TEXT("taken-"))&&!Id.StartsWith(TEXT("flood-room-")))
  BringPiece(PieceLine_,Id,PieceLine(Id,Text),PieceFromLand(PieceLine_,Id));
 UpdateMysteries();Changed();
 LandRecord(Id);
 NoteGeigerOpen(Id); // DISCOVER-20261114: the first field record that opens the Geiger tube says what a counter is built from
}
void FS47FreeformSession::UpdateMysteries()
{
 static const TCHAR* Families[3][3]={{TEXT("extra_pulse"),TEXT("feeder_fault"),TEXT("wrong_source")},{TEXT("roof_steps"),TEXT("observer"),TEXT("landing_trace")},{TEXT("time_disagreement"),TEXT("duplicate_print"),TEXT("unsigned_telex")}};
 static const TCHAR* Names[]={TEXT("The repeated interval"),TEXT("Visitors around the base"),TEXT("Disagreeing records")};
 for(int32 Line=0;Line<3;++Line)
 {
  int32 Count=0;int32 First=MAX_int32,Last=0;TArray<FString> Sources;
  for(int32 I=0;I<3;++I)
  {
   const FString Base=Families[Line][I],Prefix=Base+TEXT(".day");bool bFamilySeen=false;
   for(const auto& Record:Findings)
   {
    const bool bOriginal=Record.Key==Base;
    const FString Suffix=Record.Key.StartsWith(Prefix)?Record.Key.Mid(Prefix.Len()):FString();
    bool bDigits=!Suffix.IsEmpty();for(TCHAR C:Suffix)bDigits&=C>=TEXT('0')&&C<=TEXT('9');
    const bool bFollowup=bDigits&&FCString::Atoi(*Suffix)>0;
    // Something at the window, a light come back to the room: these are the same family as a figure seen at the base.
    const bool bKin=Base==TEXT("observer")&&(Record.Key.StartsWith(TEXT("peek-"))||Record.Key.StartsWith(TEXT("flood-room-"))||Record.Key.StartsWith(TEXT("door-visit-"))||Record.Key.StartsWith(TEXT("door-marks-")));
    if(!bOriginal&&!bFollowup&&!bKin)continue;
    const int32 D=FindingDays.FindRef(Record.Key);if(D<1)continue;
    bFamilySeen=true;Sources.Add(Record.Key);First=FMath::Min(First,D);Last=FMath::Max(Last,D);
   }
   Count+=bFamilySeen?1:0;
  }
  Sources.Sort([this](const FString& A,const FString& B){const int32 DA=FindingDays.FindRef(A),DB=FindingDays.FindRef(B);return DA==DB?A<B:DA<DB;});
  // A same-day series remains an initial finding. A later retained follow-up
  // establishes repetition without changing the first day's immutable source.
  const int32 New=Count>=3&&Last>First?3:Count>=2&&Last>First?2:Count>0?1:0;
  const int32 Before=MysterySteps.IsValidIndex(Line)?MysterySteps[Line]:0;
  if(MysterySteps.IsValidIndex(Line))MysterySteps[Line]=FMath::Max(Before,New);
  if(New==3&&Before<3&&M&&M->Story)
  {
   FS47Doc D;D.Id=FString::Printf(TEXT("freeform-mystery-%d"),Line);D.Title=Names[Line];D.Kind=TEXT("comparison");D.Stamp=TEXT("CROSS-DAY COMPARISON / RETAINED SOURCES");
   D.Page=FString(Names[Line])+TEXT("\n\nThe three observation families now have retained records spanning more than one day.\n");
   for(const FString& Key:Sources)D.Page+=FString::Printf(TEXT("DAY %d / %s\n%s\n\n"),FindingDays.FindRef(Key),*Key,*Findings.FindRef(Key));
   D.Page+=TEXT("The pattern is repeatable across days; its origin remains unresolved. Follow-up may continue without ending the station's work.");D.Transcript=D.Page;M->Story->AddDoc(D);
   if(M->UI)M->UI->Toast(TEXT("Cross-day comparison available in the archive."),5);
  }
 }
}
bool FS47FreeformSession::Upgrade(int32 Index)
{
 if(Index==1){Feedback=TEXT("Manual reference comparison is available without an upgrade.");return false;}
 static const int32 Prices[]={60,80,50};if(Index<0||Index>=3||Upgrades[Index]||!Spend(Prices[Index]))return false;
 Upgrades[Index]=true;
 if(Index==0)AddItem(TEXT("relay"),1);
 if(Index==2){AddItem(TEXT("fuse"),2);AddItem(TEXT("relay"),1);}
 Changed(TEXT("Upgrade installed. Its function is listed on the operations work order."));return true;
}
bool FS47FreeformSession::Rest()
{
 return WaitUntil((FMath::FloorToDouble((WorldClock-8*3600)/SecondsPerDay)+1)*SecondsPerDay+8*3600);
}
void FS47FreeformSession::TakenAway(double WorldSeconds)
{
 if(!bActive||bDead||!FMath::IsFinite(WorldSeconds)||WorldSeconds<=0)return;
 bAudioPlaying=false;
 FJob* J=Job();if(J&&J->Stage==EJobStage::Integrating){UnfitCaseRelay(*J);J->Stage=EJobStage::Pointed;J->Elapsed=0;Settle=0;bCrossRunning=false;} // CASETEST-20261109: a fitted swap relay back
 TestAdvance(WorldSeconds);
 if(Fatigue)Fatigue->Lost(WorldSeconds); // FATIGUE-20261108: no sleep in it
}
void FS47FreeformSession::Recover(const FString& Why)
{
 if(!bActive||bDead)return;
 bAudioPlaying=false;
 if(bDeadly){bDead=true;Changed(TEXT("Contact. Load the last saved case to continue."));return;}
 FJob* J=Job();if(J&&J->Stage==EJobStage::Integrating){UnfitCaseRelay(*J);J->Stage=EJobStage::Pointed;J->Elapsed=0;Settle=0;bCrossRunning=false;} // CASETEST-20261109: a fitted swap relay back, once, as TakenAway
 FS47FieldTicker::BeforeClockSkip(M,*this,WorldClock+15*60.);
 WorldClock+=15*60;DayNumber=FMath::Max(1,int32(FMath::FloorToDouble((WorldClock-8*3600)/SecondsPerDay))+1);AddDay(DayNumber);LapseUntakenCards();
 if(M&&M->UI)M->UI->Fade(true,TEXT("CONTACT LOST"));
 bRecovering=M&&M->Story;const int32 Epoch=++RecoveryEpoch;
 if(M&&M->Player)M->Player->Place(0,-1.2,0);
 if(M&&M->Web){M->Web->SetDoorById(TEXT("doorSouth"),false,true);M->Web->SetDoorById(TEXT("doorEast"),false,true);}
 RecordEvidence(FString::Printf(TEXT("recovery-%d-%d"),DayNumber,Findings.Num()),TEXT("Returned to shelter after contact. Current uncompleted recording interrupted; secured records and repairs retained. ")+Why);
 if(M&&M->Story)
 {
  TWeakObjectPtr<US47Main> Weak=M;
  M->Story->After(.45,[this,Weak,Epoch]
  {
   if(!Weak.IsValid()||!Weak->IsFreeform()||Weak->Freeform.Get()!=this||RecoveryEpoch!=Epoch)return;
   bRecovering=false;if(Weak->UI)Weak->UI->Fade(false);Changed(TEXT("You regain your bearings in the control room. Fifteen minutes have passed; secured work is retained."));
  },TEXT("freeform-recovery"));
 }
 Changed();
}
bool FS47FreeformSession::TestAdvance(double WorldSeconds)
{
 if(!bActive||!FMath::IsFinite(WorldSeconds)||WorldSeconds<0)return false;
 FS47FieldTicker::BeforeClockSkip(M,*this,WorldClock+WorldSeconds);
 WorldClock+=WorldSeconds;DayNumber=FMath::Max(1,int32(FMath::FloorToDouble((WorldClock-8*3600)/SecondsPerDay))+1);AddDay(DayNumber);if(M&&M->Story)M->Story->SetClock(FMath::Fmod(WorldClock,86400.));return true;
}
void FS47FreeformSession::Changed(const FString& Text,S47Feedback::ETier Tier)
{
 // FEEL-TIERS-20261117 (S47Feedback): a receipt is short and clicks; a phase sounds the rack and reads the objective again at once
 using ETier=S47Feedback::ETier;
 if(!M)return;
 M->RequestAutosave();
 if(Text.IsEmpty()||bHushChanged)return; // LOOP-SIMPLE-20261124: DeckRetain's caller says the line
 if(Tier==ETier::Milestone)
 {
  // "TRAINING CARD DONE / Your first card..." is the card's lines, split at " / "
  TArray<FString> L;Text.ParseIntoArray(L,TEXT(" / "),true);while(L.Num()<3)L.Add(FString());
  for(int32 I=3;I<L.Num();++I)L[2]+=TEXT(" / ")+L[I];
  Milestone(L[0],L[1],L[2]);return;
 }
 if(Tier!=ETier::Info)TierSound(Tier);
 if(M->UI)M->UI->Toast(Text,S47Feedback::ToastSecs(Tier));
 if(Tier==ETier::Phase&&M->UI&&M->Mode==US47Main::EMode::Play)M->UI->Objective(HudCard());
}
void FS47FreeformSession::RxSfx(const TCHAR* Name,float Gain,float Rate,TFunctionRef<void()> Else)
{
 if(!M||!IsValid(M->Audio))return;
 LoadSkySounds();
 const FString Key=FString(TEXT("rxa:"))+Name; // (S47FreeformSky.cpp: S47SkySoundKey)
 if(M->Audio->Buf.Contains(Key)){FS47Sound O;O.Gain=Gain;O.Rate=Rate;M->Audio->Sfx(Key,O);}else Else();
}
void FS47FreeformSession::TierSound(S47Feedback::ETier Tier,bool bHint)
{
 using ETier=S47Feedback::ETier;
 if(!M||!IsValid(M->Audio))return;
 US47Audio* A=M->Audio;
 if(Tier==ETier::Receipt){A->Sfx(TEXT("click"),FS47Sound{.Gain=.32f,.Rate=1.1f});return;}
 if(Tier==ETier::Phase)
 {
  S47FreeformTerminal::Sounded(); // LOOP-R7A-20261117: a key's chip does not follow this
  A->Sfx(TEXT("rack_switch"),FS47Sound{.Gain=.30f,.Rate=1.f});
  if(bHint)RxSfx(TEXT("hint"),.5f,1.f,[A]{A->Beep(990.f,.05f,.030f,.05f,TEXT("sine"));A->Beep(990.f,.05f,.030f,.19f,TEXT("sine"));});
  else{A->Beep(1320.f,.030f,.035f,.06f,TEXT("square"));A->Beep(1760.f,.045f,.035f,.105f,TEXT("square"));}
  return;
 }
 if(Tier==ETier::Milestone)
 {
  S47FreeformTerminal::Sounded();
  RxSfx(TEXT("lock_confirm"),.6f,1.f,[A]{A->Beep(1320.f,.10f,.040f,0,TEXT("sine"));A->Beep(1760.f,.22f,.036f,.12f,TEXT("sine"));});
  PaySoundAt=-1e9;PaySound();
 }
}
void FS47FreeformSession::Milestone(const FString& L1,const FString& L2,const FString& L3)
{
 if(!M)return;
 TierSound(S47Feedback::ETier::Milestone);
 if(!M->UI)return;
 // the card when the corner is free; else the same words as a plain line (the day's card may still stand)
 if(!M->UI->LocationCard(L1,L2,L3)){FString All=L1;for(const FString* X:{&L2,&L3})if(!X->IsEmpty())All+=TEXT(" / ")+*X;M->UI->Toast(All,5);}
 M->UI->HoldToasts(S47Feedback::MilestoneHold);
}
void FS47FreeformSession::MissionFiled(const FString& Title)
{
 int32 Filed=0;for(const TCHAR* Id:{TEXT("esperanza-report"),TEXT("saucer-report"),TEXT("alderete-report")})Filed+=Findings.Contains(Id)?1:0;
 if(Filed==1&&S47Feedback::TierOf(S47Feedback::EEvent::FirstMissionFiled)==S47Feedback::ETier::Milestone)
  Milestone(TEXT("FIRST REPORT FILED"),Title.ToUpper(),TEXT("DR. WARD'S OFFICE HAS IT"));
}
void FS47FreeformSession::SetPanel(TSharedRef<SWidget> Widget,bool bLive,bool bAudio)
{
 if(!M||!M->UI)return;
 const TWeakObjectPtr<US47Main> Owner=M;
 M->UI->Open(Widget,[this,Owner]
 {
  if(IsEngineExitRequested()||!Owner.IsValid())return;
  US47Main* Main=Owner.Get();
  if(Main->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed)||Main->Freeform.Get()!=this)return;
  if(Main->Audio){Main->Audio->ReceiverMonitorOff();if(RxSearch)RxSearch->Off(Main->Audio);}
  if(BasisEar.Session==this)BasisEar.Silence();
  S47SignalInstrument::Unheard();
  if(NumbersRx){NumbersRx->Off(Main->Audio);NumbersRx.Reset();} // NUMBERS-STATION-20261203
  bTelemetry=false;bTapePanel=false;TerminalView.Reset();ActiveTerminal=-1;Changed();
 });bTelemetry=bLive;bAudioOpen=bAudio;
}
namespace
{
 namespace T=S47FreeformTerminal;
 // D45-20261110: a stock item in the station's own words, for the array PC's orders and the OPS SUPPLIES page alike
 FString SupplyPartName(const FString& Part)
 {
  return Part==TEXT("fuse")?FString(TEXT("CONTROL FUSE")):Part==TEXT("relay")?FString(TEXT("DRIVE RELAY")):Part==TEXT("splice_kit")?FString(TEXT("SPLICE KIT")):Part==TEXT("drive_motor")?FString(TEXT("DRIVE MOTOR"))
   :Part==TEXT("cell")?FString(TEXT("DRY CELLS")):Part==TEXT("donor")?FString(TEXT("DONOR CONTROLLERS")):Part==TEXT("fuel")?FString(TEXT("FUEL CANS")):Part==TEXT("film")?FString(TEXT("FILM ROLLS")):Part==TEXT("tubes")?FString(TEXT("TUBE PAIRS")):Part.ToUpper();
 }
 FString StatusWord(const FS47FreeformSession::FJob& J,bool bSelected)
 {
  using E=FS47FreeformSession::EJobStage;
  if(J.CaseTest>=0&&!J.bCaseValid&&J.Stage<E::Filed)return TEXT("TEST SPOILED"); // stays on the row, not only in a toast
  if(J.Stage==E::New)return bSelected?TEXT("READY"):J.Slot==2?TEXT("OPTIONAL"):TEXT("QUEUED");
  if(J.Stage==E::Pointed)return TEXT("POINTED");if(J.Stage==E::Integrating)return TEXT("RECORDING");if(J.Stage==E::Chart)return J.bAnomaly&&!Specialized(J.Phenomenon)?TEXT("ANOMALY"):TEXT("AT PRINTER"); // GAMEPLAY-LOOP-01
  if(J.Stage==E::Recorded)return J.bAnomaly&&!Specialized(J.Phenomenon)?(J.bAudioReviewed?TEXT("CONFIRM"):TEXT("ANOMALY")):J.bAnomaly?TEXT("INVESTIGATE"):TEXT("REGISTER");if(J.Stage==E::Registered)return TEXT("PACKET");if(J.Stage==E::Packet)return TEXT("FILE");return TEXT("FILED");
 }
}
// A station file as pages: whole paragraphs where they fit, a long one broken between two sentences.
static TArray<FString> S47StationPages(const FString& Text,int32 Wide,int32 Budget)
{
 TArray<FString> Pages,Paras;Text.ParseIntoArray(Paras,TEXT("\n\n"),true);FString Page;int32 Used=0;
 const auto Lines=[Wide](const FString& P){TArray<FString> Ls;P.ParseIntoArray(Ls,TEXT("\n"),false);int32 N=0;for(const FString& L:Ls)N+=FMath::Max(1,FMath::CeilToInt32(L.Len()/float(Wide)));return N;};
 const auto Flush=[&]{if(!Page.IsEmpty())Pages.Add(Page);Page.Empty();Used=0;};
 for(FString Para:Paras)while(!Para.IsEmpty())
 {
  const int32 Gap=Page.IsEmpty()?0:1,Room=Budget-Used-Gap;
  if(Lines(Para)<=Room){if(Gap)Page+=TEXT("\n\n");Page+=Para;Used+=Gap+Lines(Para);break;}
  int32 Cut=INDEX_NONE;
  if(Room>=4)for(int32 I=Para.Len()-2;I>1;--I) // a list breaks between its lines, running text between two sentences
   if((Para[I]==TEXT('\n')||(!Para.Contains(TEXT("\n"))&&Para[I]==TEXT(' ')&&(Para[I-1]==TEXT('.')||Para[I-1]==TEXT('?')||Para[I-1]==TEXT('"'))))&&Lines(Para.Left(I))<=Room){Cut=I;break;}
  if(Cut!=INDEX_NONE&&Lines(Para.Left(Cut))>=2){if(Gap)Page+=TEXT("\n\n");Page+=Para.Left(Cut);Para=Para.Mid(Cut+1);Flush();}
  else if(Page.IsEmpty()){Page=Para;Para.Empty();Flush();} // longer than a page and nowhere to break: let it run
  else Flush();
 }
 Flush();if(Pages.IsEmpty())Pages.Add(Text);return Pages;
}
void FS47FreeformSession::OpsConsoleAdd(double AtClock,TOptional<double> Shown,const FString& Text)
{
 if(bActive&&!Text.IsEmpty())S47FreeformOpsLog::Add(OpsConsoleLines,NightOf(WorldClock),AtClock,Shown,Text); // OPS-FREEFORM-20261203
}
TArray<FString> FS47FreeformSession::OpsPanelRows(bool& bOutCarries)const
{
 // HORROR-CRIT3-20261203 (s47.hive.OpsLogInQueue): the night's job is the first card with the day's number, never the one selected, so
 // the station's filled lines stay put while the player clicks through the queue; no card of the day: no job lines. Its source name is
 // the card's own (Runs()[Source].Source, as the queue's row shows it). 0: S47FreeformOpsLog::Rows exactly
 const FJob* Job=Work.FindByPredicate([this](const FJob& W){return W.Day==DayNumber;});
 FString JobSource;double JobMhz=0;
 if(Job&&FS47Observing::Runs().IsValidIndex(Job->Source)){JobSource=FS47Observing::Runs()[Job->Source].Source;JobMhz=EffectiveProfile(*Job).F;}
 return S47FreeformOpsLog::PanelRowsNow(OpsConsoleLines,NightOf(WorldClock),FMath::Fmod(FMath::Max(0.,WorldClock),86400.),uint32(JobSeed),JobSource,JobMhz,bOutCarries);
}
bool FS47FreeformSession::StationFileDue()const
{
 // A file released (this morning or before) and never opened marks RECORDS. FIX10-10: the opened set is saved.
 for(int32 I=0;I<S47StationFiles::Count()&&I<32;++I)if(S47StationFiles::Get(I).Day<=Day()&&!(StationFilesSeen&(1u<<I)))return true;
 return false;
}
TSharedRef<SWidget> FS47FreeformSession::OpsShell(int32 Section,TSharedRef<SWidget> Content)
{
 OpsSection=Section;
 const bool CaseWaiting=CaseAwaitingChoice()>=0;
 TArray<T::FNav> Items;
 Items.Add({TEXT("OVERVIEW"),Section==0,[this]{Feedback.Empty();OpsSection=0;OpenOperations();}});
 Items.Add({TEXT("DAILY WORK"),Section==1,[this]{Feedback.Empty();OpsSection=1;OpenOperations();},Section!=1&&OpsWorkDue()}); // RX-TABS-DUE-20261113: confirm, register, compare
 Items.Add({TEXT("CASE BOARD"),Section==2,[this]{Feedback.Empty();OpenCaseBoard(-1);},CaseWaiting});
 Items.Add({TEXT("RECORDS"),Section==3,[this]{Feedback.Empty();if(StationFileDue())ArchiveTab=4;OpenArchive();},StationFileDue()}); // CASES-OPS-20261109: was CASE ARCHIVE
 // D48-20261110 (Tom): no SERVICE here; the array PC's MAINTENANCE tab owns service. OVERVIEW keeps the summary that points there (OpenServiceGuide).
 Items.Add({TEXT("SUPPLIES"),Section==5,[this]{Feedback.Empty();OpsSection=5;OpenOperations();}});
 Items.Add({TEXT("PHOTOGRAPHS"),Section==6,[this]{Feedback.Empty();OpenPhotos();},PhotoDeskDue()}); // FIX-20261110: the film record and its allowance desk
 // Leave space for PHOTOGRAPHS and its due mark at 200% without abbreviating button labels.
 const float MenuShare=FMath::Max(.21f,.1375f*S47Style::UiScale());
 return T::Columns({{MenuShare,S47Kit::Col({T::Nav(Items),T::Small(TEXT("ESC / EXIT  SOP / CARD AT DESK"))})},{1.f-MenuShare,Content}},16);
}
void FS47FreeformSession::OpenOperations()
{
 if(!RequirePower()||!M||!M->UI)return;
 if(OpsSection==6){OpenPhotos();return;} // FIX-20261110: a refresh of the film record stays on it
 const int32 Section=OpsSection==1||OpsSection==5?OpsSection:0;
 TArray<S47Kit::FW> Rows;
 auto Rows4=[this](bool bAll)
 {
  TArray<T::FRow> Out;
  for(int32 Group=0;Group<3;++Group)
  {
   if(Group==2&&!(bAll&&bShowEarlierJobs))continue;
   for(int32 I=0;I<Work.Num();++I)
   {
    const auto& J=Work[I];const bool Active=J.Stage>EJobStage::New&&J.Stage<EJobStage::Filed;
    const int32 InGroup=J.Stage==EJobStage::Filed?2:Active||I==Selected?0:J.Day==DayNumber||(J.CaseTest>=0&&!J.bCaseRecorded)?1:2;if(InGroup!=Group)continue; // a planned case test stays listed on later days
    const int32 Index=I;T::FRow R;R.Cells={J.Id,FS47Observing::Runs()[J.Source].Source,EveningGated(J)?GateWord(J).Replace(TEXT(" / "),TEXT("\n")):StatusWord(J,I==Selected)};R.bSelected=I==Selected&&FieldFocus<0; // WHY-GREY-20261115: a held card says when it opens
    R.Badge=J.CaseTest>=0?TEXT("CASE"):J.bAnomaly?TEXT("ANOM"):FString::Printf(TEXT("P%d"),J.Slot+1);
    R.Action=[this,Index]{SelectJob(Index);OpenOperations();};Out.Add(R);
   }
  }
  // HIVE-AUTHOR-20261203 (s47.hive.FakeJob): once a game the hive's lure is a card on this list, one detail wrong
  if(FString FakeId,FakeSrc,FakeState;S47HiveAuthor::FakeJobRow(*this,FakeId,FakeSrc,FakeState)){T::FRow R;R.Cells={FakeId,FakeSrc,FakeState};R.Badge=TEXT("P3");R.Action=[this]{S47Crosstalk::FakeJobTaken(*this,M);OpenOperations();};Out.Add(R);}
  return Out;
 };
 auto Actions=[this]()->TSharedRef<SWidget>
 {
  TArray<S47Kit::FW> A;const FJob* J=CurrentJob();if(!J)return S47Kit::Col(A);
  if(Tutorial==1)A.Add(T::Button(TEXT("Accept this job and start the shift"),[this]{AcceptTutorialJob();OpenOperations();},true));
  if(J->Slot==2&&J->Stage==EJobStage::New)A.Add(S47Kit::Row({T::Button(S47LoopLedger::On()?S47LoopLedger::NightCardButton(false):FString(TEXT("Third job: hydrogen drift")),[this]{ChooseThird(false);OpenOperations();}),T::Button(S47LoopLedger::On()?S47LoopLedger::NightCardButton(true):FString(TEXT("Third job: Virgo A")),[this]{ChooseThird(true);OpenOperations();})}));
  if(J->Stage==EJobStage::Recorded)
  {
   if(J->bAnomaly)
   {
    if(Specialized(J->Phenomenon))
    {
     A.Add(T::Small(ControlSummary(*J)));
     if(!J->bDuplicateRejected)A.Add(T::Small(TEXT("COMPARE HERE / CONTROL FIRST / MEASUREMENTS KEPT UNCHANGED")));
     const FString Conclusion=InstrumentConclusion(J->Phenomenon);
     const FString Name=J->Phenomenon==TEXT("wrong_source")?TEXT("Compare and register an off-centre maximum; origin unresolved"):J->Phenomenon==TEXT("time_disagreement")?TEXT("Compare and register disagreement in the receiver timing path"):TEXT("Compare and register mismatched duplicate; preserve original");
     if(!J->bDuplicateRejected)A.Add(T::Button(Name,[this,Conclusion]{RegisterComparison(Conclusion);OpenOperations();},true));
    }
    else
    {
     // GAMEPLAY-LOOP-01: one button, once the reel deck has heard it
     A.Add(T::Small(J->bAudioReviewed?TEXT("ANOMALY CHECKED ON TAPE / CONFIRM IT HERE"):TEXT("ANOMALY DETECTED / PLAY THE TAKE AT THE REEL DECK (WALL TABLE) FIRST")));
     A.Add(T::Button(TEXT("Confirm anomaly: source unresolved"),[this]{RegisterComparison(TEXT("unresolved"));OpenOperations();},true));
    }
   }
   else A.Add(T::Button(J->CaseTest>=0&&!J->bCaseRecorded?(JobPay(*J)>0?FString::Printf(TEXT("Register observation and case test result / $%d"),JobPay(*J)):FString(TEXT("Register observation and case test result / for the case"))):J->bPaid?FString(TEXT("Register retained reference / no additional payment")):FString::Printf(TEXT("Register routine result / $%d"),JobPay(*J)),[this]{RegisterComparison(TEXT("normal"));OpenOperations();},true));
  }
  // GAMEPLAY-LOOP-01: an extra-tick take from an older build, still at Chart: the same one button (RegisterComparison keeps its original)
  else if(J->Stage==EJobStage::Chart&&PlainAnomaly(*J)&&J->bAudioReviewed)
  {
   A.Add(T::Small(TEXT("ANOMALY CHECKED ON TAPE / CONFIRM IT HERE")));
   A.Add(T::Button(TEXT("Confirm anomaly: source unresolved"),[this]{RegisterComparison(TEXT("unresolved"));OpenOperations();},true));
  }
  return S47Kit::Col(A);
 };
 int32 Remaining=0,TodayRemaining=0,EarlierRemaining=0,Rejected=0;
 for(const auto& X:Work)if(X.Stage!=EJobStage::Filed&&X.bDuplicateRejected)++Rejected;
 for(const auto& X:Work)if(X.Stage!=EJobStage::Filed&&!X.bDuplicateRejected){++Remaining;if(X.Day==DayNumber)++TodayRemaining;else if(X.Day<DayNumber)++EarlierRemaining;}
 const FString QueueExplanation=QueueLine(Remaining,TodayRemaining,EarlierRemaining,Rejected); // CASES-OPS-20261109: a system line
 const FJob* J=CurrentJob();
 // R8A-20261117 (the terminal critic: NEXT STEP sat below the fold at the foot of this panel): the next step leads it
 auto Account=T::Panel(TEXT("STATION ACCOUNT"),S47Kit::Col({
  T::Small(TEXT("NEXT STEP")),T::Banner(TAttribute<FString>::CreateLambda([this]{return Objective().ToUpper();}),true),
  T::Value(TEXT("OPERATING BUDGET"),FString::Printf(TEXT("$%d"),Cash)),T::Value(TEXT("REQUISITION"),FString::Printf(TEXT("$%d"),Loan)),
  T::Value(TEXT("SARO"),Predecessor?Predecessor->AccountLine():FString(TEXT("IN SERVICE"))),
  // LOOP-R3A-20261116: "DAY 8 / $40 SO FAR" was cut in the value column: the day and the sheet on rows of their own
  [this]{FString Day,Sheet;if(!NextReviewText().Split(TEXT(" / "),&Day,&Sheet)){Day=NextReviewText();}Sheet.RemoveFromEnd(TEXT(" SO FAR"));
   return S47Kit::Col({T::Value(TEXT("NEXT REVIEW"),Day),T::Value(TEXT("WEEKLY SHEET"),Sheet.IsEmpty()?FString():Sheet+TEXT(" so far"))});}(),
  T::Value(TEXT("SELECTED JOB"),FieldFocus>=0?FString(TEXT("FIELD CASE: "))+FS47FreeformCases::Def(FieldFocus).Title:J?FString(FS47Observing::Runs()[J->Source].Source):FString(TEXT("NONE")),true)}));
 auto AddReferenceChoice=[&]()
 {
  const double Opens=DayThreeReferenceOpens();
  if(Opens>WorldClock)
  {
   Rows.Add(T::Button(FString::Printf(TEXT("Optional 3C 286 daylight baseline / wait to %s and review consequences"),*FS47FreeformCases::Clock(Opens)),
    [this,Opens]{OpenWaitConfirmation(Opens);},true));
   return;
  }
  if(CanStartDayThreeReference())
  {
   const TCHAR* Label=DayThreeReference()?TEXT("Repeat the daylight 3C 286 reading for the night log / unpaid"):TEXT("Record a daylight baseline on 3C 286 for tonight / unpaid");
   Rows.Add(T::Button(Label,[this]{if(StartReferenceCheck())OpsSection=1;OpenOperations();},true));
   return;
  }
  if(!Work.ContainsByPredicate([this](const FJob& X){return X.Stage!=EJobStage::Filed&&!X.bDuplicateRejected&&!EveningGated(X);}))
   Rows.Add(T::Button(TEXT("Start an optional reference check / no payment"),[this]{if(StartReferenceCheck())OpsSection=1;OpenOperations();},true));
 };
 if(Section==0)
 {
  {
   // CASES-OPS-20261109: the morning's case replies wait in the tray that day, with Ward's and Reyes's papers. TELEX-20261109: what
   // was torn off the telex lies there, newest first, the day it was torn off and the next; what is still on the machine is not here.
   TArray<S47Kit::FW> Replies;
   if(!TelexSheets.IsEmpty())Replies.Add(T::Small(TelexSheets.Num()==1?FString(TEXT("TELEX / ONE PAPER ON THE MACHINE / TEAR IT OFF THERE")):FString::Printf(TEXT("TELEX / %d PAPERS ON THE MACHINE / TEAR THEM OFF THERE"),TelexSheets.Num())));
   for(int32 I=TelexTorn.Num()-1;I>=0;--I)
   {
    const FTelexSheet& Paper=TelexTorn[I];if(DayNumber-Paper.Day>1)continue;
    Replies.Add(T::Button(TEXT("READ / ")+Paper.Title,[this,Paper]
    {
     if(!M||!M->UI)return;
     const FS47Doc* Doc=M->Story?M->Story->Docs().FindByPredicate([&Paper](const FS47Doc& D){return D.Id==Paper.DocId;}):nullptr;
     if(Doc){M->UI->Document(*Doc);return;}
     FS47Doc Copy;Copy.Id=Paper.DocId;Copy.Title=Paper.Title;Copy.Kind=TEXT("telex");Copy.Stamp=Paper.Stamp;Copy.Page=Paper.Page;Copy.Transcript=Paper.Page;M->UI->Document(Copy);
    },true));
   }
   for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)
   {
    const FString Key=FString::Printf(TEXT("case%d-reply"),Line+1);const auto* Y=FS47FreeformCases::Def(Line).Mystery;
    // (an older save's reply, or one the full machine filed at once: there is no telex paper for it)
    if(!Y||!HasFinding(Key)||FindingDays.FindRef(Key)!=DayNumber||OnTelex(TEXT("freeform-")+Key)||InTelexTray(TEXT("freeform-")+Key))continue;
    Replies.Add(T::Button(TEXT("READ / ")+FString(Y->ReplyTitle),[this,DocId=TEXT("freeform-")+Key]
    {
     if(!M||!M->Story||!M->UI)return;
     if(const FS47Doc* Doc=M->Story->Docs().FindByPredicate([&DocId](const FS47Doc& D){return D.Id==DocId;}))M->UI->Document(*Doc);
    },true));
   }
   if(Predecessor)Predecessor->OpsRows(Rows,Replies);else if(!Replies.IsEmpty())Rows.Add(T::Panel(TEXT("IN THE TRAY"),S47Kit::Col(Replies)));
  }
  if(NightLog)NightLog->OpsRows(Rows);
  if(WardReport)WardReport->OpsRows(Rows);
  if(Tutorial==0)
  {
   TArray<S47Kit::FW> Continue;
   const int32 Next=ContinueJob(); // CASETEST-20261109: a case test that can be recorded now first
   if(Work.IsValidIndex(Next))
   {
    const FJob& NextJob=Work[Next];const bool bCaseNext=NextJob.CaseTest>=0&&!NextJob.bCaseRecorded;
    Continue.Add(T::Small(bCaseNext?TEXT("CASE TEST READY NOW / ITS WINDOW IS OPEN AND ITS CONDITION MET"):TEXT("JOB AVAILABLE NOW / UNFINISHED WORK KEEPS")));
    Continue.Add(T::Button(TEXT("Continue observation / ")+(bCaseNext?TEXT("CASE TEST: ")+CaseTestName(NextJob.CaseLine,NextJob.CaseTest).ToUpper()+(NextJob.bCaseValid?FString():FString(TEXT(", TAKE IT AGAIN")))+TEXT(" / "):FString())+NextJob.Id+TEXT(" / ")+FS47Observing::Runs()[NextJob.Source].Source,[this,Next]
    {
     const bool bGo=SelectJob(Next);T::Answer(bGo);if(bGo){OpsSection=1;OpenOperations();}
    },true));
   }
   else if(double LaterUp=0;const FJob* Later=NextEveningCard(LaterUp))Continue.Add(T::Small(EveningLine(*Later))); // LOOP-NIGHT-WATCH-20261113: the soonest
   else Continue.Add(T::Small(Rejected>0?TEXT("QUEUE / LEGACY ORIGINALS ONLY / REFERENCE CHECK BELOW, NO PAYMENT / NEW JOBS 08:00"):TEXT("QUEUE / DAILY OBSERVATIONS COMPLETE / REFERENCE CHECK BELOW, NO PAYMENT")));
   FString Photo;
   const FS47Album* Album=M&&M->Night?M->Night->Album.Get():nullptr;
   if(Album&&Album->PendingLabPhoto())Photo=S47PhotoOwn::PayAtOps()?TEXT("PHOTO LAB / WET BENCH: close the door and switch on the safelight, then develop your exposed photograph. File the print for pay here, under PHOTOGRAPHS."):S47PhotoOwn::PayAtBench()?TEXT("PHOTO LAB / WET BENCH: close the door and switch on the safelight, then develop, fix and collect your exposed photograph. It is paid at the bench."):TEXT("PHOTO LAB / WET BENCH: close the door and switch on the safelight, then develop, fix and collect your exposed photograph. Keep its original before submitting it at OPS."); // PLAY-1126-11; D45-20261110
   else if(CameraLeftOut())Photo=TEXT("YOUR CAMERA is still out where you stood before the gap. Your film and prints are safe here; go and get it.");
   else if(M&&M->FieldCamera&&!M->FieldCamera->bHave)Photo=TEXT("PHOTO LAB / ARCHIVE BENCH: collect the camera before going out. The reserve-film carton is beside it; prepare for an observation whenever you choose.");
   else if(Album&&Album->Left()<=0)Photo=InventoryCount(TEXT("film"))>0?TEXT("PHOTO LAB / RESERVE-FILM CARTON: load one stock roll into your camera; retained photographs remain unchanged."):S47PartsAtHand::On()?TEXT("CALICHE STORE: buy a film roll (it goes in your pouch as you pay); then load it at PHOTO LAB. Your existing photographs remain retained."):TEXT("CALICHE STORE: buy a film roll and deliver it to GARAGE RECEIVING; then load it at PHOTO LAB. Your existing photographs remain retained.");
   else if(Album)Photo=FString::Printf(TEXT("CAMERA READY / %d exposures remain. You can take a field photograph now; return to PHOTO LAB to develop it before OPS registration. A photograph does not guarantee a paid finding."),Album->Left());
   // LOOP-R3A-20261116: only the job in the box; the camera and the station goal under it, as notes (the goal is also on NOW)
   Rows.Add(T::Panel(TEXT("CONTINUE TODAY"),S47Kit::Col(Continue)));
   if(const FErrand Lead=MainFieldLead();Lead.IsSet())Rows.Add(T::Small(Lead.Full));
   if(!Photo.IsEmpty())Rows.Add(T::Small(Photo));
   if(const FString Goal=StationGoalLine();!Goal.IsEmpty())Rows.Add(T::Small(Goal));
   else if(const FString KitGoal=StationKitLine();!KitGoal.IsEmpty())Rows.Add(T::Small(KitGoal)); // LOOP-R4A-20261117
  }
  Rows.Add(T::Small(QueueExplanation));
  AddReferenceChoice();
  if(!Work.ContainsByPredicate([](const FJob& X){return X.Source==0&&X.Stage==EJobStage::Filed;}))
   Rows.Add(T::Small(TEXT("OPTIONAL / 3C 286 CALIBRATION CROSS / A NORMAL REFERENCE FOR LATER COMPARISONS")));
  auto Today=T::Panel(TEXT("TODAY'S WORK"),S47Kit::Col({T::Table({TEXT("JOB"),TEXT("SOURCE"),TEXT("STATUS")},{1.25f,1.35f,1.f},Rows4(false))}));
  // FEEL-TIERS-20261117 (the critic's OPS at 16:9: the key row under the jobs was cut). R8A-20261117: the keys straight under the job
  // table, one above the other, so the taller account panel beside them no longer pushes OPEN SELECTED JOB below the fold
  auto JobKeys=S47Kit::Col({T::Big(FString(TEXT("OPEN SELECTED JOB")),[this]{OpsSection=1;OpenOperations();},1),T::Button(TEXT("EARLIER WORK"),[this]{bShowEarlierJobs=true;OpsSection=1;OpenOperations();})});
  Rows.Add(T::Columns({{.6f,S47Kit::Col({Today,JobKeys})},{.4f,Account}},12));
  Rows.Add(Actions());
  if(const FString Plan=TonightPlan();!Plan.IsEmpty())Rows.Add(T::Panel(FString(),T::Small(Plan)));
  if(!Feedback.IsEmpty())Rows.Add(T::Small(Feedback));
  const double Dusk=DuskWaitAt(WorldClock,DayNumber); // D45-20261110: 18:20 on the first day
  if(Dusk>WorldClock+60)Rows.Add(T::Button(TEXT("Wait until dusk / review time and equipment first"),[this,Dusk]{OpenWaitConfirmation(Dusk);}));
  double Up=0;
  if(const FJob* Later=NextEveningCard(Up))
  {
   Rows.Add(T::Button(FString::Printf(TEXT("Wait until %s is up at %s / review time and equipment first"),FS47Observing::Runs()[Later->Source].Source,*FS47FreeformCases::Clock(Up)),[this,At=Up]{OpenWaitConfirmation(At);},true));
  }
  const int32 PlanLine=FieldFocus>=0?FieldFocus:J?J->CaseLine:-1;double Target=0;
  if(CaseWaitTarget(PlanLine,Target))Rows.Add(T::Button(TEXT("Wait until five minutes before this test / review consequences"),[this,Target]{OpenWaitConfirmation(Target);},true));
  Rows.Add(T::Columns({{.5f,T::Big(FString(TEXT("REST UNTIL MORNING")),[this]{OpenWaitConfirmation((FMath::FloorToDouble((WorldClock-8*3600)/SecondsPerDay)+1)*SecondsPerDay+8*3600);})},{.5f,T::Big(FString(TEXT("ARRAY / MAINTENANCE")),[this]{OpenServiceGuide();})}},10));
  if(Predecessor)Predecessor->OpsKeys(Rows);
  OpenTerminal(3,TEXT("OPS / MAIN MENU"),OpsShell(0,S47Kit::Col(Rows)));
  return;
 }
 if(Section==1)
 {
  Rows.Add(T::Small(QueueExplanation));
  AddReferenceChoice();
  if(FieldFocus>=0)Rows.Add(T::Panel(TEXT("ACTIVE FIELD TEST"),T::Banner(TAttribute<FString>::CreateLambda([this]{return FieldNextAction(FieldFocus).ToUpper();}),true)));
  // OPS-FREEFORM-20261203 (s47.hive.OpsFreeform): the console log with the work, the night's last lines in the page's small text,
  // the Hive's among them as the system's own; on screen with the mark's dots it is the OPS line noticed (as SHOW LOG, AS47Story::OpsRan).
  // HORROR-CRIT3-20261203 (s47.hive.OpsLogInQueue): in the work queue's column under SHOW EARLIER WORK, on screen without scrolling
  // (0: under the page, below the fold)
  TSharedPtr<SWidget> LogPanel;
  if(S47FreeformOpsLog::On())
  {
   const int32 LogNight=NightOf(WorldClock);bool bCarries=false;
   const TArray<FString> LogRows=OpsPanelRows(bCarries); // (HORROR-CRIT3-20261203, s47.hive.OpsLogInQueue: among the station's own rows)
   // HORROR-CRIT3-20261203 (s47.hive.HonestNotice, horror critique 3 change 4): noticed only when a line with the dots not counted before
   // has stood in view (where it stands: not scrolled away or below the fold) for 3 s with the page open on the glass; 0: drawn is noticed
   if(S47HiveMark::HonestNoticeOn())
   {
    if(!LogRows.IsEmpty())
    {
     const FString Fresh=S47FreeformOpsLog::CarryingRow(LogRows);
     // HORROR-CRIT3-20261203 (s47.hive.OpsLogInQueue): with the station's rows around it, the foreign row itself is what must stand in
     // view (the rows above and below are their own text); 0, or no row with the dots: the whole panel watched, as before
     const int32 FreshAt=S47FreeformOpsLog::WatchedRow(S47FreeformOpsLog::InQueueOn(),LogRows);
     // HORROR-CRIT4-20261203 (s47.hive.OpsType): the row types itself in only where it is its own widget (FreshAt), weeks 3-4, not typed
     // whole before this session; this one condition decides both the typing and its hold on the honest notice
     const bool bTypes=FreshAt!=INDEX_NONE&&!Fresh.IsEmpty()&&S47FreeformOpsLog::TypeOn()&&S47FreeformOpsLog::TypeNight(LogNight)&&OpsTypedRow!=Fresh;
     const auto OnPainted=[this,Fresh,LogNight,bTypes](double InView,double PaintedAt)
     {
      // (the clock, the row watched and the seconds are the session's: a rebuilt page goes on counting)
      const bool bOpen=TerminalOnGlass()&&ActiveTerminal==3&&S47HiveMark::RestOn();
      // HORROR-CRIT4-20261203 (s47.hive.OpsType): weeks 3-4 the row types itself in while the page is open; the honest notice counts only
      // once it is whole (0, weeks 1-2, or typed whole before this session: whole at once, as before)
      bool bWhole=true;
      if(bTypes&&OpsTypedRow!=Fresh)
      {
       bWhole=S47FreeformOpsLog::TypeStep(OpsTypeOpen,OpsTypeEpoch,OpsTypeRow,Fresh,true,TerminalOnGlass()&&ActiveTerminal==3,TerminalPageEpoch,PaintedAt,LogNight)>=Fresh.Len();
       if(bWhole)OpsTypedRow=Fresh;
      }
      if(S47FreeformOpsLog::SeenStep(OpsSeenAcc,OpsSeenPaint,OpsSeenRow,Fresh,OpsCountedRow,InView,bOpen&&bWhole,PaintedAt,S47HiveMark::OpsSeenS)){OpsCountedRow=Fresh;S47HiveMark::NoteNoticed(S47HiveMark::EChannel::OpsLine,LogNight);}
     };
     if(FreshAt==INDEX_NONE)LogPanel=S47FreeformOpsLog::Watched(T::Panel(S47FreeformOpsLog::Title,T::Small(FString::Join(LogRows,TEXT("\n")))),OnPainted);
     else
     {
      const TArray<FString> Above(LogRows.GetData(),FreshAt),Below(LogRows.GetData()+FreshAt+1,LogRows.Num()-FreshAt-1);
      TArray<S47Kit::FW> LogParts;
      if(!Above.IsEmpty())LogParts.Add(T::Small(FString::Join(Above,TEXT("\n"))));
      // HORROR-CRIT4-20261203 (s47.hive.OpsType): weeks 3-4, the row as far as it has typed (nothing as the page opens, a cursor while it
      // types); whole once typed this session; 0 and weeks 1-2 the row whole, as before
      const auto Shown=[this,Fresh,LogNight]()->int32
      {
       if(OpsTypedRow==Fresh||!S47FreeformOpsLog::TypeOn())return Fresh.Len();
       if(OpsTypeRow!=Fresh||OpsTypeOpen<0.||OpsTypeEpoch!=TerminalPageEpoch)return 0; // (not begun on this opening of the page yet)
       return S47FreeformOpsLog::TypedChars(true,LogNight,FPlatformTime::Seconds()-OpsTypeOpen,Fresh.Len());
      };
      LogParts.Add(S47FreeformOpsLog::Watched(bTypes?T::SmallTyping(Fresh,Shown):T::Small(Fresh),OnPainted));
      if(!Below.IsEmpty())LogParts.Add(T::Small(FString::Join(Below,TEXT("\n"))));
      LogPanel=T::Panel(S47FreeformOpsLog::Title,S47Kit::Col(LogParts,0.f));
     }
    }
   }
   else
   {
    if(!LogRows.IsEmpty())LogPanel=T::Panel(S47FreeformOpsLog::Title,T::Small(FString::Join(LogRows,TEXT("\n"))));
    if(bCarries&&S47HiveMark::RestOn())S47HiveMark::NoteNoticed(S47HiveMark::EChannel::OpsLine,LogNight);
   }
  }
  const bool bLogInQueue=LogPanel.IsValid()&&S47FreeformOpsLog::InQueueOn();
  TArray<S47Kit::FW> QueueCol={T::Table({TEXT("ID"),TEXT("SOURCE"),TEXT("STATE")},{1.4f,1.3f,1.f},Rows4(true)),
   T::Big(FString(bShowEarlierJobs?TEXT("HIDE EARLIER WORK"):TEXT("SHOW EARLIER WORK")),[this]{bShowEarlierJobs=!bShowEarlierJobs;OpenOperations();})};
  if(bLogInQueue)QueueCol.Add(LogPanel.ToSharedRef());
  auto Queue=T::Panel(FString::Printf(TEXT("WORK QUEUE (DAY %02d)"),DayNumber),S47Kit::Col(QueueCol));
  TArray<S47Kit::FW> D;
  if(J)
  {
   const auto P=EffectiveProfile(*J);
   D.Add(T::Heading(FS47Observing::Runs()[J->Source].Source,44));
   // TOM-TRACK-20261117: the card gives the source, not where it stands in the sky; that is found by ear at TRACKING
   const bool bFound=SourceFound();
   D.Add(T::Value(TEXT("AZ"),bFound?FString::Printf(TEXT("%.1f°"),TargetAz()):FString(TEXT("--- (BY EAR)"))));D.Add(T::Value(TEXT("EL"),bFound?FString::Printf(TEXT("%.1f°"),TargetEl()):FString(TEXT("---"))));
   D.Add(T::Value(TEXT("FREQUENCY"),FString::Printf(TEXT("%.3f MHz"),P.F)));D.Add(T::Value(TEXT("INTEGRATION"),FString::Printf(TEXT("%.0f s"),SourceSeconds())));
   // LOOP-CASH-20261123 review: an unpaid case test (s47.econ.CaseTestsUnpaid) says it is for the case, with no bonus or assist words
   if(!J->bPaid&&J->CaseTest>=0&&JobPay(*J)==0)D.Add(T::Value(TEXT("PAYS NOW"),FString(TEXT("FOR THE CASE (NO CARD PAY)"))));
   else if(!J->bPaid&&DaySurveyCard(*J))D.Add(T::Value(TEXT("PAYS NOW"),FString::Printf(TEXT("DAY SURVEY $%d%s"),JobPay(*J),JobPay(*J)>0?TEXT(""):DayNumber-J->Day>1?TEXT(" / LAPSED"):TEXT(" / THE WEEK'S SURVEY PAY IS SPENT")))); // DAY-PAY-20261125
   else if(!J->bPaid)D.Add(T::Value(TEXT("PAYS NOW"),FString::Printf(TEXT("$%d%s%s"),JobPay(*J),J->bDocked?TEXT(" / HALF RATE"):DayNumber-J->Day>1?TEXT(" / LATE"):TEXT(""),
    RulesLive()&&!TrainingCard(*J)&&!CleanBonusFor(*J)?TEXT(" / FIX BY ASSIST / NO CLEAN BONUS"):RulesLive()&&!TrainingCard(*J)&&J->Stage<EJobStage::Recorded?*FString::Printf(TEXT(" / +$%d IF THE RECORDING READS"),CleanBonus):TEXT("")))); // LOOP-CAREFUL-PAYS-20261113
   // M7: what the evening's cards have taken (time is the second currency)
   if(RulesLive())D.Add(T::Value(TEXT("TONIGHT"),FString::Printf(TEXT("%d CARDS FILED / FIELD ALLOWANCE LEFT THIS WEEK $%d OF $%d (PHOTOS, RECORDS AND TIPS PAY FROM IT)"),CardsTonight(),SideLeftThisWeek(),SideCapNow())));
   if(J->Stage<=EJobStage::Pointed)D.Add(T::Value(TEXT("STEPS"),JobSteps(!FindOnReceiver(),SkyRuleLive()))); // TRACK-REQUIRED-20261124: the work card's four steps
   D.Add(T::Small(TEXT("NEXT STEP")));D.Add(T::Banner(TAttribute<FString>::CreateLambda([this]{return Objective().ToUpper();}),true));
  }
  else D.Add(T::Small(TEXT("NO JOB SELECTED")));
  Rows.Add(T::Columns({{.55f,Queue},{.45f,T::Panel(TEXT("SELECTED JOB"),S47Kit::Col(D))}}));
  Rows.Add(Actions());
  if(!Feedback.IsEmpty())Rows.Add(T::Small(Feedback));
  if(LogPanel.IsValid()&&!bLogInQueue)Rows.Add(LogPanel.ToSharedRef());
  OpenTerminal(3,TEXT("OPS / DAILY WORK"),OpsShell(1,S47Kit::Col(Rows)));
  return;
 }
 // SUPPLIES: stock, purchases and documentation credits.
 // D45-20261110 (Tom: the stores list must be sorted better): what the work in hand needs on top (the next branch's parts, an open relay
 // order, the lamp's dry cells), the depot's stock beside it; then the stores list in bands: what can be bought now (what the budget
 // covers first, then by price), what is coming (by its first day, then price) and what is in hand. Each with TRUCK, FIELD or STATION.
 // The work block stands outside the list's box, so it is always in sight; the box takes what the 1200 x 900 tube has left.
 {
  TArray<S47Kit::FW> NowRows;
  if(Field&&Field->ArrayWear().bActive)if(const auto* GoalBranch=Field->ArrayWear().NextBranch())
  {
   NowRows.Add(T::Small(FString::Printf(TEXT("STATION GOAL / %s AT %s (+%d ANTENNAS)"),GoalBranch->Title,GoalBranch->Junction,GoalBranch->Dishes.Num())));
   if(GoalBranch->Gives&&*GoalBranch->Gives)NowRows.Add(T::Small(TEXT("GIVES ")+FString(GoalBranch->Gives).ToUpper()+TEXT("."))); // LOOP-R4A-20261117
   for(const auto& Need:GoalBranch->Needs){const int32 Have=Field->PartsOwned(Need.Item);NowRows.Add(T::Value(SupplyPartName(Need.Item),FString::Printf(TEXT("NEED %d / HAVE %d"),Need.Count,Have),Have<Need.Count));} // PARTS-AT-HAND-20261124: the parcel too
   NowRows.Add(T::Small(FString(GoalBranch->Id)==TEXT("centre")?FString(TEXT("The splice is made up at CALIBRATION / REPAIR from two good antenna leads and foil.")):S47PartsAtHand::On()?FString(TEXT("A parcel with you or in the truck counts. ")+(GoalBranch->Needs.Num()>0?Field->PartsSource(FString(GoalBranch->Needs[0].Item),FString()):FString())) /* REVIEW2-20261124: a branch with no parts */:FString(TEXT("The CALICHE STORE sells the parts. Unpack the parcel at GARAGE RECEIVING."))));
  }
  if(Field&&(Field->HasArrayFault()||ServiceGuide==1))
  {
   const int32 Have=InventoryCount(TEXT("relay"));const bool bFitted=Field->ServiceStage()>=5;
   // PT160: a fault of the new kinds is named by how it reads (NO POWER, NO DRIVE, SKEWED); the part is found at the dish
   if(S47ArrayWork::Faults()&&Field->OrderFaultKind()!=S47ArrayWork::EFault::None)
    NowRows.Add(T::Value(Field->ServiceDishId()+TEXT(" ORDER"),bFitted?FString(TEXT("FITTED")):Field->DishStatus(Field->ServiceDishId()),false));
   else NowRows.Add(T::Value(Field->ServiceDishId()+TEXT(" RELAY ORDER"),bFitted?FString(TEXT("FITTED")):FString::Printf(TEXT("NEED 1 / HAVE %d"),Have),!bFitted&&Have<1));
  }
  if(M&&M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bHave)
   NowRows.Add(T::Value(TEXT("FLASHLIGHT"),FString::Printf(TEXT("%.0f%% / DRY CELLS %d"),100*M->Night->Flashlight->BatteryLevel(),InventoryCount(TEXT("cell"))),M->Night->Flashlight->Low()&&InventoryCount(TEXT("cell"))<1));
  if(NowRows.IsEmpty())NowRows.Add(T::Small(TEXT("NOTHING ON ORDER FOR THE WORK IN HAND.")));
  NowRows.Add(T::Value(TEXT("OPERATING BUDGET"),Loan>0?FString::Printf(TEXT("$%d / REQUISITION $%d"),Cash,Loan):FString::Printf(TEXT("$%d"),Cash)));
  TArray<S47Kit::FW> Stock;
  for(const TCHAR* Item:{TEXT("fuse"),TEXT("relay"),TEXT("drive_motor"),TEXT("splice_kit"),TEXT("donor"),TEXT("cell"),TEXT("fuel"),TEXT("film"),TEXT("tubes")})Stock.Add(T::Value(SupplyPartName(Item),FString::Printf(TEXT("%d"),InventoryCount(Item))));
  if(Field)Stock.Add(T::Value(TEXT("GENERATOR TANK"),FString::Printf(TEXT("%.1f h"),Field->GeneratorHours())));
  Rows.Add(T::Columns({{.52f,T::Panel(TEXT("FOR THE WORK NOW"),S47Kit::Col(NowRows))},{.48f,T::Panel(TEXT("DEPOT STOCK"),S47Kit::Col(Stock))}},12));
 }
 static const TCHAR* Names[]={TEXT("Relay reserve / $60"),TEXT("Reference comparison / $80"),TEXT("Field service kit / $50")};
 if(Upgrades[0]&&Upgrades[2])Rows.Add(T::Small(TEXT("UPGRADES / RELAY RESERVE AND FIELD SERVICE KIT INSTALLED.")));
 else
 {
  TArray<S47Kit::FW> U;for(int32 I=0;I<3;++I){if(I==1)continue;const int32 Index=I;U.Add(T::Button(Upgrades[I]?FString(Names[I])+TEXT(" / INSTALLED"):FString(Names[I]),[this,Index]{Upgrade(Index);OpenOperations();},false,!Upgrades[I]));}
  Rows.Add(T::Panel(TEXT("UPGRADES"),S47Kit::Col({T::Small(TEXT("A relay reserve means fewer repeat failures. The field kit has two fuses and a relay, and you can compare readings by hand.")),S47Kit::Row(U)})));
 }
 {
  // What is on offer, what it costs and what it waits for. Everything the station can get hold of stands here, in its band.
  struct FOffer{const FS47KitOffer* Def;int32 Price;FString Waits;};
  TArray<FOffer> CanBuy,Coming,InHand,Posted,Town;
  // TOWN-SHOPS-20261114: OPS issues the station's parts; the operator's own field gear is on the catalog (FS47Openings::ByMail)
  const bool bPost=Mail&&Mail->Live();
  for(const auto& Offer:FS47Openings::Defs())
  {
   const FOffer Entry{&Offer,KitPrice(Offer.Id),KitWaits(Offer.Id)};
   (HasKit(Offer.Id)?InHand:FS47Openings::InTown(Offer.Id)?Town:bPost&&FS47Openings::ByMail(Offer.Id)?Posted:Entry.Waits.IsEmpty()?CanBuy:Coming).Add(Entry);
  }
  CanBuy.StableSort([this](const FOffer& A,const FOffer& B){const bool CA=Cash>=A.Price,CB=Cash>=B.Price;return CA!=CB?CA:A.Price<B.Price;});
  Coming.StableSort([this](const FOffer& A,const FOffer& B){const int32 DA=KitDay(A.Def->Id),DB=KitDay(B.Def->Id);return DA!=DB?DA<DB:A.Price<B.Price;});
  const auto Tagged=[](const FOffer& O){return FString::Printf(TEXT("%s / %s"),FS47Openings::Kind(O.Def->Id),O.Def->Title);};
  const auto Under=[](const FString& Words){return SNew(SBox).Padding(FMargin(22,0,0,6))[T::Small(Words)];};
  TSharedRef<SScrollBox> Offers=SNew(SScrollBox);
  Offers->AddSlot()[T::Text(CanBuy.IsEmpty()?FString(TEXT("CAN BUY NOW / NOTHING YET")):FString::Printf(TEXT("CAN BUY NOW / BUDGET $%d"),Cash),1)];
  for(const FOffer& O:CanBuy)
  {
   const FString Id=O.Def->Id;
   Offers->AddSlot()[T::Button(FString::Printf(TEXT("%s / $%d"),*Tagged(O),O.Price),[this,Id]{BuyKit(Id);OpenOperations();},false,Cash>=O.Price)];
   Offers->AddSlot()[Under(S47GearEdge::ShopWords(*O.Def))]; // GEAR-EDGE-20261124: with what it eases
  }
  if(!Coming.IsEmpty())Offers->AddSlot()[T::Text(TEXT("COMING"),1)];
  for(int32 I=0;I<Coming.Num();++I)
  {
   const FOffer& O=Coming[I];const int32 From=KitDay(O.Def->Id); // LOOP-R4A-20261117
   if(DayNumber<From)
   {
    Offers->AddSlot()[T::Small(FString::Printf(TEXT("%s / $%d / FROM DAY %d"),*Tagged(O),O.Price,From))];
    if(I<2)Offers->AddSlot()[Under(TEXT("Then it waits for ")+O.Waits+TEXT("."))];
   }
   else Offers->AddSlot()[T::Small(FString::Printf(TEXT("%s / $%d / WAITS FOR %s"),*Tagged(O),O.Price,*O.Waits.ToUpper()))];
  }
  if(!Posted.IsEmpty())
  {
   Offers->AddSlot()[T::Text(TEXT("BY MAIL / WESTERN SURPLUS CATALOG, NOT FROM OPS"),1)];
   for(const FOffer& O:Posted)Offers->AddSlot()[T::Small(FString::Printf(TEXT("%s / %s"),*Tagged(O),O.Waits.IsEmpty()?TEXT("ON THE CATALOG NOW, SPECIAL ORDER"):*(TEXT("ON THE CATALOG WHEN IT HAS ")+O.Waits.ToUpper())))];
  }
  if(!Town.IsEmpty()) // CAMERA-UPGRADES-20261116
  {
   const bool bLamps=Town.ContainsByPredicate([](const FOffer& O){return FS47Openings::HandLamp(O.Def->Id);}); // FLASHLIGHT-20261124: the register too
   Offers->AddSlot()[T::Text(bLamps?TEXT("IN CALICHE / THE GAS STATION'S FILM COUNTER AND REGISTER, NOT FROM OPS"):TEXT("IN CALICHE / THE GAS STATION'S FILM COUNTER, NOT FROM OPS"),1)];
   for(const FOffer& O:Town)Offers->AddSlot()[T::Small(FString::Printf(TEXT("%s / $%d"),*Tagged(O),O.Price))];
  }
  if(!InHand.IsEmpty())
  {
   TArray<FString> HeldNames;for(const FOffer& O:InHand)HeldNames.Add(Tagged(O));
   Offers->AddSlot()[T::Text(TEXT("IN HAND"),1)];
   Offers->AddSlot()[T::Small(FString::Join(HeldNames,TEXT("; ")))];
  }
  Rows.Add(T::Panel(TEXT("STORES LIST"),SNew(SBox).HeightOverride(Upgrades[0]&&Upgrades[2]?330:270)[Offers]));
 }
 if(Director&&PhotoDeskDue())Rows.Add(T::Small(TEXT("FIELD PHOTOGRAPHS / An allowance is waiting under PHOTOGRAPHS.")));
 if(!Feedback.IsEmpty())Rows.Add(T::Small(Feedback));
 OpenTerminal(3,TEXT("OPS / SUPPLIES"),OpsShell(5,S47Kit::Col(Rows)));
}

// FIX-20261110 (Tom: OPS gets its own tab for the photographs the operator takes). The film record: every frame exposed, read off the
// station's video digitizer in the tube's own phosphor, with what the lab and the allowance desk have done with it. The claims and the
// field records OPS pays for stand here now (they stood under SUPPLIES); a frame that is not developed has nothing to read yet.
static constexpr int32 PhotoStrip=6; // D48-20261110: frames on one contact strip (was a sheet of nine)
bool FS47FreeformSession::FieldRecordDue(const FS47AlbumShot& P) const
{
 if(P.bUnavailable||P.Url.IsEmpty()||!P.Enlarged.IsEmpty()||NightPhotoRegistered(P.Id))return false;
 if(!P.Text.StartsWith(TEXT("Trip camera"))&&NightPhotoShows(P.Clock,P.Targets).IsEmpty())return false; // TOM-PHOTOCLAIM-20261117: its subject in the frame
 return !Director||!Director->PhotoClaims().ContainsByPredicate([&P](const auto& C){return C.PhotoId==P.Id;});
}
bool FS47FreeformSession::PhotoDeskDue() const
{
 if(Director)for(const auto& C:Director->PhotoClaims())if(!C.bPaid)return true;
 if(M&&M->Night&&M->Night->Album){const auto& Shots=M->Night->Album->Shots();for(int32 I=Shots.Num()-1;I>=0&&I>=Shots.Num()-12;--I)if(Shots[I].IsDeveloped()&&FieldRecordDue(Shots[I]))return true;}
 return false;
}
// PAY-AT-OPS-20261127 (s47.econ.PayAtOps, S47PhotoOwn.h): what is filed for pay, and the one key that pays it at the OPS PC
void FS47FreeformSession::FiledPrints(TArray<S47PhotoLoop::FFiled>& Out,TArray<FString>* Rows) const
{
 Out.Reset();if(Rows)Rows->Reset();
 if(!M||!M->Night||!M->Night->Album)return;
 const TArray<FS47AlbumShot>& Shots=M->Night->Album->Shots();
 const int32 Allowance=SideLeftThisWeek();
 auto Frame=[&Shots](const FString& Id){const int32 I=Shots.IndexOfByPredicate([&Id](const FS47AlbumShot& S){return S.Id==Id;});return I>=0?FString::Printf(TEXT("F%02d"),I+1):Id;};
 auto Ready=[this](const FS47AlbumShot* S){return S&&!S->bUnavailable&&!S->Url.IsEmpty()&&S->IsDeveloped()&&!PhotoFogged(S->Id);};
 if(Director)for(const FS47FreeformDirector::FPhotoClaim& C:Director->PhotoClaims())
 {
  if(C.bPaid)continue;
  const FS47AlbumShot* Shot=Shots.FindByPredicate([&C](const FS47AlbumShot& S){return S.Id==C.PhotoId;});
  if(!Ready(Shot))continue; // not developed yet: not filed (the darkroom first)
  if(!Shot->Targets.ContainsByPredicate([&C](const TPair<FString,FVector2D>& Tg){return Tg.Key==TEXT("freeform:")+C.Id;}))continue; // as RegisterPhotoClaim: its subject on the frame
  const int32 Base=FS47FreeformDirector::ClaimReward(C),Owed=S47PhotoLoop::Grade()?S47PhotoLoop::GradedPay(Base,Shot->Grade):Base;
  Out.Add(S47PhotoLoop::FFiled{C.Id,Owed,false});
  if(Rows)Rows->Add(S47PhotoLoop::FiledRow(Frame(C.PhotoId),C.Title,FMath::Min(Allowance,Owed)));
 }
 for(int32 I=Shots.Num()-1;I>=0;--I)
 {
  const FS47AlbumShot& P=Shots[I];
  if(!Ready(&P)||!FieldRecordDue(P))continue;
  const int32 Owed=EvidencePay(FieldRecordPay);
  Out.Add(S47PhotoLoop::FFiled{FString(FiledRecordKey)+P.Id,Owed,false});
  if(Rows)Rows->Add(S47PhotoLoop::FiledRow(Frame(P.Id),TEXT("field record, ")+P.Text,FMath::Min(Allowance,Owed)));
 }
}
int32 FS47FreeformSession::PayFiledPrints()
{
 if(!Director||!CanRegisterPhotoEvidence())return 0;
 TArray<S47PhotoLoop::FFiled> Filed;FiledPrints(Filed);
 const S47PhotoLoop::FFiledPlan Plan=S47PhotoLoop::PlanFiled(Filed,SideLeftThisWeek());
 if(Plan.Keys.IsEmpty())return 0;
 // Both keys use the same registration, including when the weekly allowance is already used.
 const bool bSlip=OpenSlip();
 const int32 RecordLen=FCString::Strlen(FiledRecordKey);
 int32 Registered=0;
 for(const FString& Key:Plan.Keys)
 {
  const bool bRegistered=Key.StartsWith(FiledRecordKey)?Director->RegisterFieldRecord(Key.Mid(RecordLen)):Director->RegisterPhotoClaim(Key);
  Registered+=bRegistered?1:0;
 }
 if(bSlip)
 {
  if(Registered>0)CloseSlip(TEXT("PHOTO PAY"),FString::Printf(TEXT("%d of %d prints registered."),Registered,Plan.Keys.Num()));
  else{SlipDepth=0;SlipLines.Reset();}
 }
 if(Registered<=0&&M&&M->UI)M->UI->Toast(S47PhotoLoop::NothingFiledLine(),5);
 UE_LOG(LogTemp,Display,TEXT("S47: OPS photo pay: %d of %d filed prints registered ($%d listed, $%d of the allowance left)"),Registered,Plan.Keys.Num(),Plan.Owed,SideLeftThisWeek());
 return Registered;
}
void FS47FreeformSession::PhotoDeskRows(TArray<TSharedRef<SWidget>>& Rows)
{
 if(Director)
 {
  TArray<S47Kit::FW> Claims;
  for(const auto& Claim:Director->PhotoClaims())
  {
   const FString Id=Claim.Id;
   const bool Orb=Id.StartsWith(TEXT("dusk_orb."));
   if(Claim.bPaid&&!Orb)continue;
   // D48-20261110: the frame read on the screen has its register key beside the picture (OpenPhotos); the desk keeps the rest
   const bool bBeside=Claim.PhotoId==PhotoPick;
   if(bBeside&&!Orb)continue;
   Claims.Add(T::Small(Claim.Title+TEXT(" / ORIGINAL ")+Claim.PhotoId));
   const auto* Shot=M->Night&&M->Night->Album?M->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& P){return P.Id==Claim.PhotoId;}):nullptr;
   if(!Shot||Shot->bUnavailable||Shot->Url.IsEmpty())Claims.Add(T::Small(TEXT("ORIGINAL UNAVAILABLE / This photograph cannot be submitted. Existing incident records are retained.")));
   else if(!Shot->IsDeveloped())Claims.Add(T::Small(S47PhotoOwn::PayAtOps()?TEXT("UNDEVELOPED ORIGINAL / PHOTO LAB: Develop it at the wet bench. Then it is paid here."):S47PhotoOwn::PayAtBench()?TEXT("UNDEVELOPED ORIGINAL / PHOTO LAB: Develop, fix and collect this photograph at the wet bench. It is paid there."):TEXT("UNDEVELOPED ORIGINAL / PHOTO LAB: Develop, fix and collect this photograph at the wet bench before submitting it.")));
   else
   {
    if(!Claim.bPaid){if(!bBeside)Claims.Add(T::Button(SideLeftThisWeek()<=0?FString(TEXT("Register photograph / $0 field allowance")):FString::Printf(TEXT("Register photograph / $%d field allowance"),EvidenceStanding()?FS47FreeformDirector::ClaimReward(Claim):Claim.Reward),[this,Id]{Director->RegisterPhotoClaim(Id);OpenPhotos();},true,CanRegisterPhotoEvidence(),PhotoWhy()));}
    else Claims.Add(T::Small(TEXT("ORIGINAL REGISTERED")));
   }
   // Payment follows the current best incident image; an existing control plan
   // retains its independently frozen original even if that newer image is absent
   // or still undeveloped. New plans still require an available developed image.
   if(Orb&&(Claim.ControlPlannedAt>=0||(Shot&&!Shot->bUnavailable&&!Shot->Url.IsEmpty()&&Shot->IsDeveloped())))
   {
     const bool Planned=Claim.ControlPlannedAt>=0;
     const auto& AlbumShots=M->Night->Album->Shots();
     const auto* Baseline=Planned?AlbumShots.FindByPredicate([&](const FS47AlbumShot& S){return S.Id==Claim.ControlOriginalId;}):Shot;
     if(Planned&&Claim.ControlPhotoId.IsEmpty())
     {
      const bool Available=Baseline&&!Baseline->bUnavailable&&!Baseline->Url.IsEmpty()&&Baseline->IsDeveloped()&&Baseline->Pose.IsSet()&&Baseline->Pose->Valid();
      if(Director->PhotoControlFocusId()==Id)Claims.Add(T::Small(TEXT("FOLLOWING THIS RETURN PLAN / Camera and NOW guidance")));
      else Claims.Add(T::Button(TEXT("Follow this return plan"),[this,Id]{if(Director)Director->FollowPhotoControl(Id);OpenPhotos();},false,Available&&CanRegisterPhotoEvidence()));
     }
     const auto* Control=Planned?AlbumShots.FindByPredicate([&](const FS47AlbumShot& S){return !S.bUnavailable&&!S.Url.IsEmpty()&&S.IsDeveloped()&&(Claim.ControlPhotoId.IsEmpty()?S.Targets.ContainsByPredicate([&](const TPair<FString,FVector2D>& T){return T.Key==TEXT("freeform-control:")+Id;}):S.Id==Claim.ControlPhotoId);}):nullptr;
     auto PhotoCard=[](const FS47AlbumShot* S,const FString& Label)->S47Kit::FW
     {
      if(!S||S->bUnavailable||!S->IsDeveloped()||S->Url.IsEmpty())return T::Small(Label+TEXT(" / ORIGINAL UNAVAILABLE"));
      const int32 Seconds=int32(FMath::Fmod(FMath::Max(0.,S->Clock),86400.)),Day=FMath::Max(1,int32(FMath::FloorToDouble((S->Clock-28800.)/86400.))+1);
      return S47Kit::Col({T::Small(Label),
       SNew(SBox).HAlign(HAlign_Center)[T::Picture(S47Image::FromDataUrl(S->Url),240.f)],
       T::Small(FString::Printf(TEXT("%s / D%d %02d:%02d:%02d"),*S->Id,Day,Seconds/3600,(Seconds/60)%60,Seconds%60))});
     };
     if(Control)
     {
      Claims.Add(T::Columns({{.5f,PhotoCard(Baseline,TEXT("FIRST ORIGINAL"))},{.5f,PhotoCard(Control,TEXT("LATER CONTROL"))}},10));
      const FString ControlId=Control->Id;
      if(Claim.ControlPhotoId.IsEmpty()&&!Director->CanRegisterPhotoControl(Id,ControlId))Claims.Add(T::Small(TEXT("COMPARISON UNAVAILABLE / Powered OPS and both developed originals with matching-view records are required. Existing records stay unchanged.")));
      if(Claim.ControlPhotoId.IsEmpty())Claims.Add(T::Button(TEXT("Retain comparison / no payment"),[this,Id,ControlId]{if(Director)Director->RegisterPhotoControl(Id,ControlId);OpenPhotos();},false,Director->CanRegisterPhotoControl(Id,ControlId)));
      else Claims.Add(T::Small(TEXT("COMPARISON RETAINED / Both originals unchanged. Identity and shared cause unresolved.")));
     }
     else
     {
      Claims.Add(PhotoCard(Baseline,TEXT("FIRST ORIGINAL")));
      Claims.Add(T::Small(Director->PhotoControlHint(Id)));
      if(!Planned&&Shot&&Shot->Pose.IsSet())Claims.Add(T::Button(TEXT("Plan return to original viewpoint / no payment"),[this,Id]{if(Director)Director->PlanPhotoControl(Id);OpenPhotos();},false,CanRegisterPhotoEvidence()));
      if(Planned)Claims.Add(T::Small(!Baseline||Baseline->bUnavailable||Baseline->Url.IsEmpty()||!Baseline->IsDeveloped()||!Baseline->Pose.IsSet()||!Baseline->Pose->Valid()?TEXT("CONTROL UNAVAILABLE / The frozen original view is unavailable. This plan and existing originals remain retained without a comparison."):TEXT("NEXT / After the passage ends, take the matching view and develop the separate original at PHOTO LAB. Compare both here.")));
     }
   }
   // Optional research idea comes after the independent free return-photo route.
   if(Orb)
   {
    if(Claim.LocalNoisePlannedAt>=0)Claims.Add(T::Small(Director->LocalNoisePlanHint(Id)));
    else if(Shot&&!Shot->bUnavailable&&!Shot->Url.IsEmpty()&&Shot->IsDeveloped())
    {
     Claims.Add(T::Small(TEXT("Optional: keep an idea for a later local-noise recording. It does not explain the light or unlock equipment. You can repeat the photograph now.")));
     Claims.Add(T::Button(TEXT("Keep a local-noise check for later / no payment"),[this,Id]{if(Director)Director->PlanLocalNoiseCheck(Id);OpenPhotos();},false,CanRegisterPhotoEvidence()));
    }
   }
  }
  if(!Claims.IsEmpty())Rows.Add(T::Panel(TEXT("FIELD PHOTOGRAPHS / FIELD ALLOWANCE"),S47Kit::Col(Claims)));
  // LOOP-3-20261109 (HELHETLIG_LOKKE step 3): a photograph from one of the night's happenings out there, or a trip camera frame, is a
  // field record OPS registers once for field allowance under the week's cap (FS47FreeformDirector::RegisterFieldRecord). Dr. Ward counts
  // the album either way; this only pays. The newest few.
  TArray<S47Kit::FW> Records;int32 Listed=0;
  if(M&&M->Night&&M->Night->Album)
  {
   const auto& Shots=M->Night->Album->Shots();
   for(int32 I=Shots.Num()-1;I>=0&&Listed<4;--I)
   {
    const FS47AlbumShot& P=Shots[I];
    if(!FieldRecordDue(P)||P.Id==PhotoPick)continue; // D48-20261110: the frame on the screen registers beside the picture
    ++Listed;const FString ShotId=P.Id;
    Records.Add(T::Small(FString::Printf(TEXT("%s / %s / %s"),*P.Id,*FS47Places::SlipClock(P.Clock),*P.Text.Left(60))));
    if(!P.IsDeveloped())Records.Add(T::Small(TEXT("UNDEVELOPED ORIGINAL / PHOTO LAB: Develop, fix and collect it at the wet bench first.")));
    else Records.Add(T::Button(FString::Printf(TEXT("Register field record / $%d field allowance"),SideLeftThisWeek()<=0?0:EvidencePay(FieldRecordPay)),[this,ShotId]{if(Director)Director->RegisterFieldRecord(ShotId);OpenPhotos();},false,CanRegisterPhotoEvidence(),PhotoWhy()));
   }
  }
  if(!Records.IsEmpty())Rows.Add(T::Panel(TEXT("FIELD RECORDS / A NIGHT OUT ON THE LAND"),S47Kit::Col(Records)));
 }
}
void FS47FreeformSession::OpenPhotos()
{
 if(!RequirePower()||!M||!M->UI)return;
 if(Enlarger)Enlarger->DevelopedAll(); // DEVELOP-FINDS-20261117: frames developed before the developing brought small things out
 static const TArray<FS47AlbumShot> None;
 const TArray<FS47AlbumShot>& Shots=M->Night&&M->Night->Album?M->Night->Album->Shots():None;
 auto Lost=[](const FS47AlbumShot& P){return P.bUnavailable||P.Url.IsEmpty();};
 auto Paid=[this](const FS47AlbumShot& P){return NightPhotoRegistered(P.Id)||(Director&&Director->PhotoClaims().ContainsByPredicate([&P](const auto& C){return C.PhotoId==P.Id&&C.bPaid;}));};
 auto Due=[this,&Lost](const FS47AlbumShot& P){return !Lost(P)&&((Director&&Director->PhotoClaims().ContainsByPredicate([&P](const auto& C){return C.PhotoId==P.Id&&!C.bPaid;}))||FieldRecordDue(P));};
 int32 Latent=0,Registered=0,Owed=0,Pick=INDEX_NONE,FirstDue=INDEX_NONE;
 for(int32 I=Shots.Num()-1;I>=0;--I)
 {
  const FS47AlbumShot& P=Shots[I];
  if(!Lost(P)&&!P.IsDeveloped())++Latent;
  if(Paid(P))++Registered;else if(Due(P)){++Owed;if(FirstDue<0&&P.IsDeveloped())FirstDue=I;}
  if(P.Id==PhotoPick)Pick=I;
 }
 // D48-20261110 (Tom: the tab and what is on it must read better). The frame read is the main element, large at the left; its facts
 // and its one amber key stand beside it; one contact strip of six larger thumbnails runs under them, turned a strip at a time; the
 // allowance desk's retained plans and comparisons come last. Everything the common night needs stands on one 1200 x 900 screen.
 const int32 Strips=FMath::Max(1,(Shots.Num()+PhotoStrip-1)/PhotoStrip);
 if(Pick<0&&Shots.Num()){Pick=FirstDue>=0?FirstDue:Shots.Num()-1;PhotoPick=Shots[Pick].Id;PhotoPage=(Shots.Num()-1-Pick)/PhotoStrip;}
 PhotoPage=FMath::Clamp(PhotoPage,0,Strips-1);
 TArray<S47Kit::FW> Rows,Desk;
 PhotoDeskRows(Desk);
 // one line: the count, and the one thing that matters most about it
 const FString Standing=Owed>0?FString::Printf(TEXT("%d ALLOWANCE%s DUE"),Owed,Owed==1?TEXT(""):TEXT("S")):Latent>0?FString::Printf(TEXT("%d NOT DEVELOPED"),Latent):FString::Printf(TEXT("%d REGISTERED"),Registered);
 Rows.Add(T::Banner(FString::Printf(TEXT("FILM RECORD / %d FRAME%s / %s"),Shots.Num(),Shots.Num()==1?TEXT(""):TEXT("S"),*Standing),Owed>0));
 // PAY-AT-OPS-20261127 (s47.econ.PayAtOps): PHOTO PAY, what the darkroom and the film counter filed, and the one key that pays it here;
 // it stands under the picture row (the picture stays at the top of the 1200 x 900 glass)
 TSharedPtr<SWidget> PhotoPay;
 if(S47PhotoOwn::PayAtOps()&&Director&&RulesLive())
 {
  TArray<S47PhotoLoop::FFiled> Filed;TArray<FString> FiledRows;FiledPrints(Filed,&FiledRows);
  const int32 Left=SideLeftThisWeek();
  const S47PhotoLoop::FFiledPlan Plan=S47PhotoLoop::PlanFiled(Filed,SideLeftThisWeek());
  if(!Plan.Keys.IsEmpty())
  {
   TArray<S47Kit::FW> Pay;
   for(int32 I=0;I<FiledRows.Num()&&I<3;++I)Pay.Add(T::Small(FiledRows[I]));
   if(FiledRows.Num()>3)Pay.Add(T::Small(FString::Printf(TEXT("and %d more"),FiledRows.Num()-3)));
   Pay.Add(T::Small(S47PhotoLoop::FiledSum(Plan,Left,SideCapNow())));
   Pay.Add(T::Button(Left<=0?FString(TEXT("REGISTER FILED PRINTS")):Plan.Keys.Num()>1?FString::Printf(TEXT("PAY %d FILED PRINTS"),Plan.Keys.Num()):FString(TEXT("PAY THE FILED PRINT")),
    [this]{PayFiledPrints();OpenPhotos();},true,CanRegisterPhotoEvidence(),PhotoWhy()));
   PhotoPay=T::Panel(TEXT("PHOTO PAY"),S47Kit::Col(Pay));
  }
 }
 if(Shots.IsEmpty())
  Rows.Add(T::Paper(TEXT("NO FRAMES ON RECORD.\n\nCarry the field camera when you go out. Develop, fix and collect the film at the PHOTO LAB wet bench.\n\nThis terminal reads developed originals off the video digitizer. A photograph the station can put a time and a place to is worth a field allowance, registered here.")));
 else
 {
  const FS47AlbumShot& P=Shots[Pick];const bool bRead=!Lost(P)&&P.IsDeveloped();
  const int32 Seconds=int32(FMath::Fmod(FMath::Max(0.,P.Clock),86400.)),Day=FMath::Max(1,int32(FMath::FloorToDouble((P.Clock-28800.)/86400.))+1);
  // DEVELOP-FINDS-20261117: a frame may be the photograph of more than one claim (one the developing brought out): the unpaid one first
  const auto* Claim=Director?Director->PhotoClaims().FindByPredicate([&P](const auto& K){return K.PhotoId==P.Id&&!K.bPaid;}):nullptr;
  if(!Claim&&Director)Claim=Director->PhotoClaims().FindByPredicate([&P](const auto& K){return K.PhotoId==P.Id;});
  const bool bClaimDue=Claim&&!Claim->bPaid&&bRead,bRecordDue=!Claim&&bRead&&FieldRecordDue(P);
  // the place in plain words (FS47Places::PhotoPlaceLine); TOM-PHOTOCLAIM-20261117: a place of the land in the frame is named itself,
  // the same place its claim names (FramePlace), not the area the truck stands in
  FString Named=P.Text;if(Named.EndsWith(TEXT(".")))Named.LeftChopInline(1);
  const bool bOneName=bRead&&!Named.IsEmpty()&&Named.Len()<=24&&!Named.Contains(TEXT(" and "))&&!Named.Contains(TEXT(","))&&!Named.StartsWith(TEXT("Trip camera"))&&!Named.StartsWith(TEXT("Too dark"))&&!Named.StartsWith(TEXT("Nothing came out"));
  const FString Where=FS47Places::PhotoPlaceLine(P.Place,P.Text,bRead,bRead?FS47Places::FramePlace(P.Targets,Claim?Claim->Id:FString()):FString());
  // what the station has put to the frame: its claim, the night's record it is from, or what the camera saw
  FString Shows;
  if(Lost(P))Shows=TEXT("Nothing to read; the original is gone.");
  else if(!P.IsDeveloped())Shows=TEXT("Nothing read yet; the film is not developed.");
  else if(Claim)Shows=Claim->Title;
  else if(P.Text.StartsWith(TEXT("Trip camera")))Shows=P.Text;
  else if(const FString Record=NightPhotoShows(P.Clock,P.Targets);!Record.IsEmpty()){int32 Dot=INDEX_NONE;Shows=TEXT("From the night's record: ")+(Record.FindLastChar(TEXT('.'),Dot)?Record.Mid(Dot+1):Record).Replace(TEXT("-"),TEXT(" ")).Replace(TEXT("_"),TEXT(" "));}
  else if(!bOneName&&!P.Text.IsEmpty())Shows=S47PhotoGaze::PrintCaption(P);
  else Shows=TEXT("Nothing registered.");
  if(bRead&&P.bOdd)Shows+=TEXT(" Operator mark: something is in this frame.");
  if(!P.Enlarged.IsEmpty()){const int32 Of=Shots.IndexOfByPredicate([&P](const FS47AlbumShot& S){return S.Id==P.Enlarged;});Shows=(Of>=0?FString::Printf(TEXT("A print of F%02d. "),Of+1):FString(TEXT("A print. ")))+Shows;}
  Shows=Shows.Left(1).ToUpper()+Shows.Mid(1);
  const FString Receipt=Claim&&Claim->bPaid?FindingText(TEXT("photo-registration.")+Claim->Id):FindingText(TEXT("field-registration.")+P.Id);
  const bool bZeroAllowance=Receipt.Contains(TEXT("\nField allowance: $0"))||Receipt.Contains(TEXT("\nField record credit: $0"));
  const FString State=Lost(P)?TEXT("ORIGINAL LOST"):P.bInTrail?TEXT("NOT DEVELOPED / STILL IN THE TRAIL CAMERA"):P.LabStage==0?TEXT("NOT DEVELOPED / EXPOSED"):P.LabStage==1?TEXT("NOT DEVELOPED / IN THE TANK"):P.LabStage==2?TEXT("NOT DEVELOPED / NOT COLLECTED")
   :Paid(P)?(bZeroAllowance?TEXT("REGISTERED / $0 FIELD ALLOWANCE"):TEXT("REGISTERED / ALLOWANCE PAID"))
   :Due(P)?(SideLeftThisWeek()<=0?TEXT("DEVELOPED / READY TO REGISTER"):TEXT("DEVELOPED / ALLOWANCE DUE")):TEXT("DEVELOPED / NOTHING TO CLAIM");
  // the one amber key: register what pays; otherwise the next thing to do with the frame is in the darkroom, so the operator stands up
  auto StandUp=[this](const FString& Note){if(M&&M->UI)M->UI->Toast(Note,4.f);if(const auto View=TerminalView.Pin())View->Leave();};
  const S47Kit::FW Act=[&]()->S47Kit::FW
  {
   if(Lost(P))return T::Small(TEXT("The original is gone. The record stays as it is."));
   if(!P.IsDeveloped())return T::Button(TEXT("GO TO THE DARKROOM"),[StandUp]{StandUp(TEXT("PHOTO LAB / Develop, fix and collect the film at the wet bench."));},true);
   if(bClaimDue){const FString ClaimId=Claim->Id;return T::Button(FString::Printf(TEXT("REGISTER / $%d"),SideLeftThisWeek()<=0?0:(EvidenceStanding()?FS47FreeformDirector::ClaimReward(*Claim):Claim->Reward)),[this,ClaimId]{if(Director)Director->RegisterPhotoClaim(ClaimId);OpenPhotos();},true,CanRegisterPhotoEvidence(),PhotoWhy());}
   if(bRecordDue){const FString ShotId=P.Id;return T::Button(FString::Printf(TEXT("REGISTER RECORD / $%d"),SideLeftThisWeek()<=0?0:EvidencePay(FieldRecordPay)),[this,ShotId]{if(Director)Director->RegisterFieldRecord(ShotId);OpenPhotos();},true,CanRegisterPhotoEvidence(),PhotoWhy());}
   // DEVELOP-FINDS-20261117 (Tom): what the enlarger could find, the developing has found; no print to make for it
   return T::Small(P.Enlarged.IsEmpty()?TEXT("Developed. Nothing on it for OPS to register."):TEXT("A print. Nothing further to do with it here."));
  }();
  auto Fact=[](const FString& Name,const FString& Shown){return S47Kit::Col({T::Small(Name),T::Text(Shown)},0);};
  TArray<S47Kit::FW> Facts;
  Facts.Add(T::Value(TEXT("FRAME"),FString::Printf(TEXT("%02d OF %02d"),Pick+1,Shots.Num())));
  Facts.Add(T::Value(TEXT("TAKEN"),FString::Printf(TEXT("DAY %02d / %02d:%02d"),Day,Seconds/3600,(Seconds/60)%60)));
  Facts.Add(Fact(TEXT("PLACE"),Where));
  Facts.Add(Fact(TEXT("SHOWS"),Shows));
  Facts.Add(T::Banner(State,Due(P)&&bRead));
  Facts.Add(Act);
  const FString Title=FString::Printf(TEXT("FRAME %02d / %s %02d:%02d"),Pick+1,*TerminalDate(P.Clock),Seconds/3600,(Seconds/60)%60);
  Rows.Add(T::Columns({{.58f,T::Panel(Title,SNew(SBox).HAlign(HAlign_Center)[T::Picture(bRead?S47Image::FromDataUrl(P.Url):nullptr,440.f)],true)},{.42f,T::Panel(FString(),S47Kit::Col(Facts))}},12));
  if(PhotoPay.IsValid())Rows.Add(PhotoPay.ToSharedRef()); // PAY-AT-OPS-20261127
  // the strip: newest first, six to a strip, the keys at its ends turning it
  TArray<TPair<float,S47Kit::FW>> Cells;
  Cells.Add({.07f,T::Button(TEXT("<"),[this]{--PhotoPage;PhotoPick.Reset();PhotoPickSheet();},false,PhotoPage>0)});
  for(int32 C=0;C<PhotoStrip;++C)
  {
   const int32 I=Shots.Num()-1-(PhotoPage*PhotoStrip+C);
   if(I<0){Cells.Add({.86f/PhotoStrip,S47Kit::FW(SNew(SBox))});continue;}
   const FS47AlbumShot& S=Shots[I];const FString Id=S.Id;const bool bSeen=!Lost(S)&&S.IsDeveloped();
   const TCHAR* Mark=Lost(S)?TEXT(" LOST"):!S.IsDeveloped()?TEXT(" FILM"):Paid(S)?TEXT(" PAID"):Due(S)?TEXT(" DUE"):TEXT("");
   Cells.Add({.86f/PhotoStrip,T::Picture(bSeen?S47Image::FromDataUrl(S.Url):nullptr,96.f,FString::Printf(TEXT("F%02d%s"),I+1,Mark),I==Pick,[this,Id]{PhotoPick=Id;OpenPhotos();},bSeen&&Due(S))});
  }
  Cells.Add({.07f,T::Button(TEXT(">"),[this]{++PhotoPage;PhotoPick.Reset();PhotoPickSheet();},false,PhotoPage<Strips-1)});
  Rows.Add(T::Panel(Strips>1?FString::Printf(TEXT("CONTACT STRIP / %d OF %d / NEWEST FIRST"),PhotoPage+1,Strips):FString(TEXT("CONTACT STRIP / NEWEST FIRST")),T::Columns(Cells,8)));
 }
 // The desk's retained plans and comparisons under the strip (what pays on the frame read stands beside its picture).
 Rows.Append(Desk);
 if(!Feedback.IsEmpty())Rows.Add(T::Small(Feedback));
 OpenTerminal(3,TEXT("OPS / PHOTOGRAPHS"),OpsShell(6,S47Kit::Col(Rows)));
}
// Turning the sheet: the newest frame on the sheet turned to is the one read.
void FS47FreeformSession::PhotoPickSheet()
{
 if(M&&M->Night&&M->Night->Album){const auto& Shots=M->Night->Album->Shots();const int32 I=Shots.Num()-1-FMath::Max(0,PhotoPage)*PhotoStrip;if(Shots.IsValidIndex(I))PhotoPick=Shots[I].Id;}
 OpenPhotos();
}
void FS47FreeformSession::OpenTracking()
{
 if(!RequirePower()||!M||!M->UI||!M->Web)return;
 if(!CurrentJob()){if(SaroKnows&&SaroKnows->PlotOpen())OpenBearingPlot();return;} // LOOP-R5A-20261117: the plot needs no job
 const auto P=EffectiveProfile(*CurrentJob());const FString Name=FS47Observing::Runs()[CurrentJob()->Source].Source;
 // TOM-TRACK-20261117 (Tom, d98: «den gule sirkelen gjør det for lett ... SOURCE kommer først når du har funnet riktig sted»): the
 // source's place (ring, AZ / EL figures, TARGET box) is shown once it is found: the marker on it, or the array already pointed there.
 // Until then the player hunts by the search tick (drag over the plot, or the AZ / EL keys, which tick too).
 // FIND-ONCE-20261124: with s47.rx.FindOnReceiver (default) the figures show from the start and POINT ARRAY needs no search here;
 // the plot stays as a display (and for HOLD THE ARRAY HERE). The source is found on the receiver's ACQUIRE chart.
 auto Found=[this]{return SourceFound();};
 auto Hidden=[this,Found](double V){return Found()?FString::Printf(TEXT("%.1f°"),V):FString(TEXT("---"));};
 auto ArrayAzEl=[this]{double Az=0,El=0;int32 N=0;for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishRemoteAvailable(I)){Az+=M->Web->DishAz(I);El+=M->Web->DishEl(I);++N;}return N?FVector2D(Az/N,El/N):FVector2D(0,0);};
 auto Source=T::Panel(TEXT("SOURCE"),S47Kit::Col({T::Value(TEXT("TARGET"),Name,true),T::Value(TEXT("FREQ"),FString::Printf(TEXT("%.3f MHz"),P.F)),
  T::Value(TEXT("AZ"),TAttribute<FString>::CreateLambda([this,Hidden]{return Hidden(TargetAz());})),T::Value(TEXT("EL"),TAttribute<FString>::CreateLambda([this,Hidden]{return Hidden(TargetEl());}))}),true);
 auto Done=[this]{const FJob* J=CurrentJob();if(!J||J->Source!=0)return 0;return J->Stage>=EJobStage::Chart?5:bCrossRunning?CrossPoint:0;};
 // LOOP-DESK-20261120: on a live card the cross is the player's: a click on the next point (or its key) slews the array there; AUTO SCAN is
 // the slower fallback. The keys are only on a calibration card's page (the page keeps its height for the rest).
 TArray<S47Kit::FW> CalRows={T::FivePoint(Done,[this]{return bCrossRunning;},[this]{return CurrentJob()&&CurrentJob()->Source==0;},[this](int32 Point){PickCross(Point);}),
  T::Value(TEXT("PROGRESS"),TAttribute<FString>::CreateLambda([Done]{return FString::Printf(TEXT("%d / 5"),Done());}))};
 if(CurrentJob()->Source==0&&DeskLive(*CurrentJob()))
 {
  CalRows.Add(T::ButtonLive(TAttribute<FString>::CreateLambda([this]{return FString::Printf(TEXT("MEASURE %s"),S47LoopDesk::PointName(CrossPoint));}),[this]{PickCross(CrossPoint);},true,
   TAttribute<bool>::CreateLambda([this]{return CrossWaiting();}),TAttribute<FString>(FString(TEXT("THE CROSS RUNS ONCE THE RECORDING HAS STARTED; ONE POINT AT A TIME, AS EACH IS READ.")))));
  CalRows.Add(T::Button(TEXT("AUTO SCAN / SLOWER"),[this]{AutoCross();},false,TAttribute<bool>::CreateLambda([this]{return bCrossRunning&&CrossByHand();}),FString(TEXT("NO CROSS RUNNING BY HAND."))));
 }
 auto Cal=T::Panel(TEXT("CALIBRATION / 5-POINT"),S47Kit::Col(CalRows),true);
 auto Nudge=[this](double Az,double El){return [this,Az,El]{const FVector2D A=AimAzEl();SetAim(FVector2D(A.X+Az,A.Y+El));T::Probe(float(AimNearness(Aim)));};};
 auto Plot=T::Panel(FString::Printf(TEXT("AZ / EL PLOT (TARGET %s)"),*Name),S47Kit::Col({T::SkyPlot([this]{return AimAzEl();},ArrayAzEl,Name,[this](FVector2D At){SetAim(At);},[this]{return AimOnTarget();},[this,Found]{return Found()?FVector2D(TargetAz(),TargetEl()):FVector2D(-1,-1);}),
  // Without a mouse: 5° steps always land within the marker's 3° of the source.
  T::Columns({{1.f,T::Button(TEXT("AZ -5"),Nudge(-5,0))},{1.f,T::Button(TEXT("AZ +5"),Nudge(5,0))},{1.f,T::Button(TEXT("EL -5"),Nudge(0,-5))},{1.f,T::Button(TEXT("EL +5"),Nudge(0,5))}},6)}),true);
 auto Current=T::Panel(TEXT("CURRENT (ARRAY)"),S47Kit::Col({T::Value(TEXT("AZ"),TAttribute<FString>::CreateLambda([ArrayAzEl]{return FString::Printf(TEXT("%.1f°"),ArrayAzEl().X);}),true),T::Value(TEXT("EL"),TAttribute<FString>::CreateLambda([ArrayAzEl]{return FString::Printf(TEXT("%.1f°"),ArrayAzEl().Y);}),true)}),true);
 auto Target=T::Panel(TEXT("TARGET"),S47Kit::Col({T::Value(TEXT("AZ"),TAttribute<FString>::CreateLambda([this,Hidden]{return Hidden(TargetAz());}),true),T::Value(TEXT("EL"),TAttribute<FString>::CreateLambda([this,Hidden]{return Hidden(TargetEl());}),true)}),true);
 TArray<S47Kit::FW> Right={Current,Target,
  // R8A-20261117 (the terminal critic: the orange box wrapped into six lines and pushed POINT ARRAY's reason off the glass): the
  // state alone in the box, the array's count and rate on one small line under it (the repair itself is ARRAY's to say)
  T::Banner(TAttribute<FString>::CreateLambda([this]{if(const FJob* G=CurrentJob();G&&EveningGated(*G))return EveningLine(*G);if(TrackPeak()&&CurrentJob()&&CurrentJob()->Stage==EJobStage::New){AimAzEl();if(AimOnTarget())return FString(TEXT("ON SOURCE / LOCKED: POINT ARRAY"));if(!FindOnReceiver())return FString(TEXT("SEARCHING: FIND THE SOURCE BY EAR"));} // TRACK-PEAK-20261124
   return FString(PointReady()?Settle>=1?TEXT("ON TARGET / STEADY"):TEXT("ON TARGET / SETTLING"):CurrentJob()&&CurrentJob()->Stage==EJobStage::Pointed?TEXT("ARRAY MOVING"):TEXT("READY TO POINT"));}),
   // TRACK-PEAK-20261124: while the search runs the line stands still; it lights (pulses) when the + is on the source
   TAttribute<bool>::CreateLambda([this]{if(TrackPeak()&&CurrentJob()&&CurrentJob()->Stage==EJobStage::New&&!FindOnReceiver()){AimAzEl();return AimOnTarget();}return !PointReady();})),
  T::Note(TAttribute<FString>::CreateLambda([this]{return TrackingArrayLine();}),20,TAttribute<FLinearColor>(S47Kit::Css(0x8cffa4)*.85f)),
  T::Text(TAttribute<FString>::CreateLambda([this]{AimAzEl();return FString::Printf(TEXT("YELLOW + AZ %.1f° EL %.1f°%s"),Aim.X,Aim.Y,AimOnTarget()?TrackPeak()?TEXT("\n>> ON SOURCE / LOCKED <<"):TEXT("\nON THE SOURCE"):TEXT(""));}),TAttribute<int32>(0)), // TRACK-PEAK-20261124
  T::Big(FString(TEXT("POINT ARRAY")),[this]{const bool bGo=PointSelected();T::Answer(bGo);if(bGo)M->UI->Close();},1,TAttribute<bool>::CreateLambda([this]{return PointOffered();}), // FIND-ONCE-20261124
   TAttribute<FString>::CreateLambda([this]{AimAzEl();return PointWhy();}))}; // WHY-GREY-20261115
 if(SaroKnows&&SaroKnows->PlotOpen())Right.Add(T::Button(TEXT("PLOT A BEARING FROM STATION"),[this]{OpenBearingPlot();})); // LOOP-R5A-20261117
 // ANSWER-20261108: any point of the sky, off schedule, held until the array is pointed elsewhere.
 Right.Add(T::Button(TEXT("HOLD THE ARRAY HERE / OFF SCHEDULE"),[this]{AimAzEl();if(SkyAnswer&&SkyAnswer->Hold(Aim.X,Aim.Y))M->UI->Close();},false,TAttribute<bool>::CreateLambda([this]{AimAzEl();const auto* J=CurrentJob();return SkyAnswer.IsValid()&&!AimOnTarget()&&Aim.Y>=FS47Answer::MinEl&&!(J&&J->Stage==EJobStage::Integrating);})));
 if(CurrentJob()->Phenomenon==TEXT("wrong_source")&&CurrentJob()->Stage==EJobStage::Recorded)
 {
  Right.Add(T::Text(TAttribute<FString>::CreateLambda([this]{const auto* J=CurrentJob();return J?FString::Printf(TEXT("ADJACENT CONTROL %d/3 / SETTLE %.1f s / SAMPLE %.1f s"),J->BeamPoint+1,J->BeamSettle,J->BeamSample):FString();}),TAttribute<int32>(0)));
  Right.Add(T::Button(TEXT("Measure west, east and centre beams"),[this]{if(StartControl())M->UI->Close();},true,!CurrentJob()->bControl,FString(TEXT("BEAMS ALREADY MEASURED FOR THIS JOB.")))); // WHY-GREY-20261115
 }
 TArray<S47Kit::FW> Rows;
 // R8A-20261117: the right column a little wider, so POINT ARRAY's reason takes two lines and not four
 Rows.Add(T::Columns({{.26f,S47Kit::Col({Source,Cal})},{.44f,Plot},{.30f,S47Kit::Col(Right)}},12));
 {
  // PT-RATECURVE-20261117: the numbers from the rate itself, not written in (with the wear on, six is the least and each repair is faster)
  const bool bWear=Field&&Field->ArrayWear().bActive;const int32 Least=bWear?FS47ArrayWear::MinDishes:24,Now=AvailableDishCount();
  auto Rate=[bWear](int32 N){return 100*(bWear?FS47ArrayWear::RateForCount(N):MeasurementRateForCount(N));};
  Rows.Add(T::Small(FString::Printf(TEXT("Watch the actual dishes through the window. Fewer antennas mean slower acquisition (%d/27 now: %.0f%% rate; %d/27: %.0f%%; 27/27: 100%%); fewer than %d block array measurements until repaired."),Now,Rate(Now),Least,Rate(Least),Least)));
 }
 const FString Page=TEXT("TRACKING / ARRAY CONTROL");
 T::HideTitleTab(Page); // TOM-TRACK-20261117: no «TRACKING / ARRAY CONTROL» box under SARO TRACKING
 OpenTerminal(2,Page,S47Kit::Col(Rows),true,S47Gamepad::UsingGamepad()?S47Kit::DefaultFocus(Plot):nullptr);
}
// LOOP-R5A-20261117 (paper test: «oppdagelsen gjøres for spilleren»): April's figure is the player's to plot. The dial is its own,
// 0 to 359 (the array's plot stops at 180), in the same 5-degree steps; within 5 of the file's figure the circle is pencilled, once.
void FS47FreeformSession::OpenBearingPlot()
{
 if(!RequirePower()||!M||!M->UI||!SaroKnows||!SaroKnows->PlotOpen())return;
 auto Turn=[this](double By){return [this,By]{if(SaroKnows)SaroKnows->TurnDial(By);};};
 TArray<S47Kit::FW> Rows;
 Rows.Add(T::Small(TEXT("A bearing from the station, pencilled across the land map. Set the azimuth, then plot it.")));
 Rows.Add(T::Value(TEXT("FROM"),FString(TEXT("SARO"))));
 Rows.Add(T::Small(FString::Printf(TEXT("WITHIN %.0f DEG IS A FIX"),FS47SaroKnows::PlotTolerance)));
 Rows.Add(T::Value(TEXT("AZ"),TAttribute<FString>::CreateLambda([this]{return SaroKnows?FString::Printf(TEXT("%03.0f°"),FS47Places::Whole(SaroKnows->Dial())):FString();}),true));
 Rows.Add(T::Columns({{1.f,T::Button(TEXT("AZ -45"),Turn(-45))},{1.f,T::Button(TEXT("AZ -5"),Turn(-5))},{1.f,T::Button(TEXT("AZ +5"),Turn(5))},{1.f,T::Button(TEXT("AZ +45"),Turn(45))}},6));
 Rows.Add(T::Columns({{1.f,T::Button(TEXT("AZ -1"),Turn(-1))},{1.f,T::Button(TEXT("AZ +1"),Turn(1))}},6));
 Rows.Add(T::Big(FString(TEXT("PLOT THE BEARING")),[this]{const bool bGo=SaroKnows&&SaroKnows->PlotBearing();T::Answer(bGo);if(bGo&&M&&M->UI)M->UI->Close();},1));
 OpenTerminal(2,TEXT("TRACKING / PLOT A BEARING FROM STATION"),S47Kit::Col(Rows),true);
}
void FS47FreeformSession::StartDriveCheck()
{
 if(DriveCheckAt>=0||!RequirePower()||!M||!M->Web)return;
 DriveCheckAt=0;DriveCheckDish=-1;DriveCheckResult.Reset();DriveCheckTone=0;
 if(M->Audio){M->Audio->Play(TEXT("rack_switch"),.40f);M->Audio->Beep(180.f,.30f,.030f,.02f,TEXT("sawtooth"));}
}
void FS47FreeformSession::StepDriveCheck(double Dt)
{
 if(DriveCheckAt<0||!M||!M->Web)return;
 // The check belongs to the terminal: leaving it, or losing the feeder, drops the run and nothing is learnt.
 if(ActiveTerminal!=0||!HasPower()){DriveCheckAt=-1;DriveCheckDish=-1;if(M->Audio)M->Audio->Beep(220.f,.12f,.03f);return;}
 if(Held())return;
 DriveCheckAt+=Dt;
 const int32 Count=M->Web->DishCount(),Now=int32(DriveCheckAt/.3);
 if(Now>=Count){FinishDriveCheck();return;}
 if(Now!=DriveCheckDish)
 {
  DriveCheckDish=Now;
  if(M->Audio)
  {
   const bool bUp=M->Web->DishRemoteAvailable(Now);
   M->Audio->Play(TEXT("small_switch"),bUp?.22f:.12f,FVector::ZeroVector,bUp?1.35f:.8f);
   M->Audio->Beep(bUp?620.f+14.f*Now:240.f,.045f,.020f,.03f,bUp?TEXT("square"):TEXT("sawtooth"));
  }
 }
}
void FS47FreeformSession::FinishDriveCheck()
{
 DriveCheckAt=-1;DriveCheckDish=-1;DriveCheckDay=DayNumber;
 const int32 Count=M&&M->Web?M->Web->DishCount():27,Up=AvailableDishCount();
 const FString Next=Field?Field->NextServiceDish():FString();
 const bool bReserve=HasUpgrade(0);
 if(Field&&Field->HasArrayFault()){DriveCheckTone=2;DriveCheckResult=FString::Printf(TEXT("%s: DRIVE FAULT CONFIRMED / SEE MAINTENANCE"),*Field->ServiceDishId());} // D45-20261110: the order is issued on this PC now
 else if(FaultDueLater())
 {
  DriveCheckTone=2;
  DriveCheckResult=FString::Printf(TEXT("%s: RELAY CHATTERS UNDER LOAD. IT WILL NOT LAST PAST %02d:00. A STATION ROUND WITH A RELAY IN STOCK CATCHES IT / RELAYS IN STOCK %d"),*Next,int32(FS47NightRhythm::FaultHour(JobSeed,DayNumber)),InventoryCount(TEXT("relay")));
 }
 else if(RulesLive()&&FS47NightRhythm::FaultDay(JobSeed,DayNumber+1,bReserve))
 {
  DriveCheckTone=1;
  DriveCheckResult=FString::Printf(TEXT("%s: CONTACT RESISTANCE CREEPING. NOT TODAY. HAVE A RELAY IN STOCK TOMORROW / RELAYS IN STOCK %d"),*Next,InventoryCount(TEXT("relay")));
 }
 else if(Up<Count){DriveCheckTone=1;DriveCheckResult=FString::Printf(TEXT("%d OF %d DRIVES ANSWER. THE REST ARE ISOLATED AT THE PEDESTAL: FIELD WORK"),Up,Count);}
 else{DriveCheckTone=0;DriveCheckResult=FString::Printf(TEXT("%d DRIVES WITHIN LIMITS"),Count);}
 if(M&&M->Audio)
 {
  if(DriveCheckTone==2){M->Audio->Beep(440.f,.16f,.045f);M->Audio->Beep(330.f,.26f,.045f,.20f);M->Audio->Beep(440.f,.16f,.045f,.56f);M->Audio->Beep(330.f,.26f,.045f,.76f);}
  else if(DriveCheckTone==1){M->Audio->Beep(660.f,.10f,.035f);M->Audio->Beep(495.f,.20f,.035f,.14f);}
  else{M->Audio->Beep(880.f,.07f,.03f);M->Audio->Beep(1175.f,.07f,.03f,.09f);M->Audio->Beep(1568.f,.12f,.03f,.18f);}
 }
 UE_LOG(LogTemp,Display,TEXT("S47: drive check: day %d, %s"),DayNumber,*DriveCheckResult);
}
void FS47FreeformSession::OpenStatus()
{
 if(!RequirePower()||!M||!M->UI||!M->Web)return;
 // D45-20261110 (Tom: maintenance is done on this PC): STATUS is the page it was, MAINTENANCE the faults, their order and the work orders
 static const TCHAR* StatusTabs[]={TEXT("STATUS"),TEXT("MAINTENANCE")};
 TArray<T::FNav> TabItems;for(int32 I=0;I<2;++I)TabItems.Add({StatusTabs[I],StatusTab==I,[this,I]{StatusTab=I;OpenStatus();}});
 if(StatusTab==1){OpenTerminal(0,TEXT("ARRAY STATUS / MAINTENANCE"),S47Kit::Col({T::Tabs(TabItems),MaintenancePage()}),true);return;}
 const int32 Count=M->Web->DishCount();SelectedDish=FMath::Clamp(SelectedDish,0,FMath::Max(0,Count-1));
 auto Short=[this](int32 I){return M->Web->DishId(I).Replace(TEXT("-"),TEXT(""));};
 auto State=[this](int32 I){if(DriveCheckAt>=0)return I==DriveCheckDish?1:!M->Web->DishRemoteAvailable(I)?2:0;if(I==SelectedDish)return 1;if(!M->Web->DishRemoteAvailable(I))return 2;return FMath::Abs(FMath::FindDeltaAngleDegrees(M->Web->DishAz(I),M->Web->DishTargetAz(I)))>.1||FMath::Abs(M->Web->DishEl(I)-M->Web->DishTargetEl(I))>.1?3:0;};
 // D45-20261110: a fault picked on the grid is also the one MAINTENANCE opens on
 auto Pick=[this](int32 I){SelectedDish=I;if(Field){if(const auto* Down=Field->ArrayWear().BranchOfDish(M->Web->DishId(I)))MaintPick=Down->Id;else if(M->Web->DishId(I)==Field->ServiceDishId()&&(Field->HasArrayFault()||ServiceGuide==1))MaintPick=TEXT("relay");}
  if(Field&&M->Web->DishId(I)==Field->ServiceDishId()){Field->DiagnoseService();RecordEvidence(TEXT("service-diagnosed-")+Field->ServiceDishId(),Field->ServiceDishId()+TEXT(" command/encoder status inspected at the status terminal."));}
  if(RepairRowOn())ChooseRepair(RepairForDish(M->Web->DishId(I))); // PLAY2-REPAIR-20261124: on the task list
  OpenStatus();};
 auto Grid=T::Panel(FString::Printf(TEXT("ARRAY STATUS / %d ANTENNAS"),Count),S47Kit::Col({T::AntennaGrid(Count,Short,State,Pick),
  T::Columns({{.5f,T::Banner(TAttribute<FString>::CreateLambda([this,Count]{return FString::Printf(TEXT("%d / %d AVAILABLE"),AvailableDishCount(),Count);}),TAttribute<bool>::CreateLambda([this,Count]{return AvailableDishCount()<Count;}))},
              {.5f,T::Banner(TAttribute<FString>::CreateLambda([this]{return bPowerFault?FString(HasPower()?TEXT("FEEDER FAULT / ON GENERATOR"):TEXT("FEEDER VOLTAGE UNSTABLE")):SkySag>0?FString(TEXT("LINE VOLTAGE SAGGING")):SkyOut>0?FString(TEXT("MAINS LOST / ON GENERATOR")):FString(TEXT("FEEDER NORMAL"));}),TAttribute<bool>::CreateLambda([this]{return bPowerFault||SkyCutLive();}))}}),
  // FIX-20261110 (Tom: the array PC has too little to do): the drive check runs every element against a dummy load and says what
  // it heard (see StartDriveCheck); the grid above shows the element under test.
  T::Columns({{.62f,T::Meter(TEXT("DRIVE CHECK"),TAttribute<FString>::CreateLambda([this,Short]{return DriveCheckAt>=0&&DriveCheckDish>=0?Short(DriveCheckDish)+TEXT(" / DUMMY LOAD"):DriveCheckDay==DayNumber?FString(TEXT("RUN TODAY")):FString(TEXT("NOT RUN TODAY"));}),
    TAttribute<float>::CreateLambda([this,Count]{return DriveCheckAt>=0?float(FMath::Clamp(DriveCheckAt/(.3*FMath::Max(1,Count)),0.,1.)):DriveCheckDay==DayNumber?1.f:0.f;}))},
   {.38f,T::Big(FString(TEXT("RUN DRIVE CHECK")),[this]{StartDriveCheck();},1,TAttribute<bool>::CreateLambda([this]{return DriveCheckAt<0;}),FString(TEXT("CHECK RUNNING: WATCH THE DRIVE READOUT.")))}}),
  T::Text(TAttribute<FString>::CreateLambda([this]{return DriveCheckAt>=0?FString(TEXT("TESTING / KEEP THE TERMINAL OPEN")):DriveCheckDay==DayNumber?DriveCheckResult:FString(TEXT("Runs every drive against a dummy load. About 8 seconds."));}),
   TAttribute<int32>::CreateLambda([this]{return DriveCheckAt<0&&DriveCheckDay==DayNumber&&DriveCheckTone>0?-1:0;})),
  T::Small(TEXT("KEY / outline READY / amber SELECTED OR UNDER TEST / red ISOLATED OR FAULT / blinking MOVING"))}));
 const int32 Dish=SelectedDish;
 auto Detail=T::Panel(Short(Dish)+TEXT(" / ANTENNA DETAIL"),S47Kit::Col({
  T::Value(TEXT("MODE"),TAttribute<FString>::CreateLambda([this,Dish]{return M->Web->DishRemoteAvailable(Dish)?FString(TEXT("REMOTE")):FString(TEXT("ISOLATED / LOCAL"));}),true),
  T::Value(TEXT("ACTUAL"),TAttribute<FString>::CreateLambda([this,Dish]{return FString::Printf(TEXT("AZ %.1f° EL %.1f°"),M->Web->DishAz(Dish),M->Web->DishEl(Dish));})),
  T::Value(TEXT("TARGET"),TAttribute<FString>::CreateLambda([this,Dish]{return FString::Printf(TEXT("AZ %.1f° EL %.1f°"),M->Web->DishTargetAz(Dish),M->Web->DishTargetEl(Dish));})),
  T::Value(TEXT("DRIVE"),TAttribute<FString>::CreateLambda([this,Dish]{return !M->Web->DishRemoteAvailable(Dish)?FString(TEXT("SERVICE")):FMath::Abs(FMath::FindDeltaAngleDegrees(M->Web->DishAz(Dish),M->Web->DishTargetAz(Dish)))>.1||FMath::Abs(M->Web->DishEl(Dish)-M->Web->DishTargetEl(Dish))>.1?FString(TEXT("MOVING")):FString(TEXT("READY"));}),true),
  S47ArrayWork::Faults()?T::Value(TEXT("STATE"),TAttribute<FString>::CreateLambda([this,Dish]{return Field?Field->DishStatus(M->Web->DishId(Dish)):FString(TEXT("OK"));}),true) // ARRAY-WORK-20261120
  :T::Value(TEXT("RELAY"),TAttribute<FString>::CreateLambda([this,Dish]{return Field&&M->Web->DishId(Dish)==Field->ServiceDishId()&&Field->HasArrayFault()?FString(TEXT("FAULT")):FString(TEXT("OK"));}),true)}),true);
 TArray<S47Kit::FW> Service;
 // D45-20261110: the fault list and the work orders are on the MAINTENANCE tab; here only what is open and the way there
 Service.Add(T::Text(TAttribute<FString>::CreateLambda([this]{return R8aGridIds(MaintenanceLine());}),TAttribute<int32>::CreateLambda([this]{return Field&&(Field->HasArrayFault()||Field->ArrayWear().DownCount()>0||ServiceGuide==1)?-1:0;})));
 Service.Add(T::Big(FString(TEXT("OPEN MAINTENANCE")),[this]{StatusTab=1;OpenStatus();},1));
 Service.Add(T::Big(FString(TEXT("INSPECT SERVICE RECORD")),[this]{OpenArchive(false);},2));
 TArray<S47Kit::FW> Rows;Rows.Add(T::Tabs(TabItems));
 // ARRAY-WORK-20261120 (s47.array.Alarm): the alarm across the top, and the key that silences it
 if(Field&&Field->AlarmLive())Rows.Add(T::Columns({{.68f,T::Banner(TAttribute<FString>::CreateLambda([this]{return Field&&Field->AlarmLive()?FString::Printf(TEXT("ALARM / %s STOPPED WORKING / SEE MAINTENANCE"),*FString::Join(Field->AlarmDishes(),TEXT(" "))):FString(TEXT("ALARM ACKNOWLEDGED"));}),TAttribute<bool>(true))},
  {.32f,T::Big(FString(TEXT("ACKNOWLEDGE ALARM")),[this]{if(Field){const TArray<FString> Rang=Field->AlarmDishes();Field->AckAlarm();if(RepairRowOn()&&Rang.Num())ChooseRepair(RepairForDish(Rang[0]));}OpenStatus();},1)}},10));
 // R8A-20261117: on this PC the worn line says where to start: "Repair the west branch at S13 (OPEN MAINTENANCE)"
 Rows.Add(T::Text(TAttribute<FString>::CreateLambda([this]
 {
  FString Line=R8aGridIds(ArrayMeasurementStatus()).Replace(TEXT("MEASUREMENT RATE"),TEXT("RATE"));
  if(Line.ReplaceInline(TEXT(" / WORN: repair "),TEXT(" / Repair "))>0)Line+=TEXT(" (OPEN MAINTENANCE)");
  return Line;
 }),TAttribute<int32>(0)));
 // FIX-20261110: what the array has been pulled toward (FS47Places' bearings, as the slips print them) and what it is picking up
 // out of band right now (the same interference the screens tear with).
 TArray<S47Kit::FW> Beam;
 Beam.Add(T::Meter(TEXT("OUT-OF-BAND PICKUP"),TAttribute<FString>::CreateLambda([this]{const float L=ScreenInterference();return FString(L>.55f?TEXT("STRONG / NOT A SOURCE ON THE CARD"):L>.18f?TEXT("RISING"):L>.04f?TEXT("TRACE"):TEXT("QUIET"));}),
  TAttribute<float>::CreateLambda([this]{return ScreenInterference();})));
 if(Places&&Places->Bearings().Num())
 {
  const auto& Fixes=Places->Bearings();
  for(int32 I=Fixes.Num()-1;I>=0&&I>=Fixes.Num()-3;--I)
  {
   // D45-20261110: in plain words and no degree sign, as the slip has it now
   const auto& B=Fixes[I];const bool bWarm=FS47Places::Live(B,WorldClock);
   Beam.Add(T::Text(FString::Printf(TEXT("DAY %d %s / %03.0f DEG (%s), GIVE OR TAKE %.0f%s / %s"),B.Day,B.Clock>=0?*FS47Places::SlipClock(B.Clock):TEXT("--:--"),B.Az,*FS47Places::CompassWord(B.Az).ToUpper(),B.Spread,B.bCar?TEXT(" / FROM THE TRUCK"):TEXT(""),
    bWarm?(B.bRing?TEXT("CIRCLED ON YOUR MAP UNTIL NOON"):TEXT("ON YOUR MAP UNTIL NOON")):TEXT("EXPIRED")),bWarm?-1:0));
  }
 }
 else Beam.Add(T::Small(TEXT("NO BEARINGS YET. When a registered observation picks up something away from where the dishes were pointed, its direction from the station shows here and on your map.")));
 Rows.Add(T::Columns({{.6f,S47Kit::Col({Grid,T::Panel(TEXT("OFF THE MAIN BEAM"),S47Kit::Col(Beam))})},{.4f,S47Kit::Col({Detail,T::Panel(TEXT("MAINTENANCE"),S47Kit::Col(Service),true)})}},12));
 OpenTerminal(0,TEXT("ARRAY STATUS / MAINTENANCE"),S47Kit::Col(Rows),true);
}
FString FS47FreeformSession::MaintenanceLine()const
{
 // D45-20261110: open faults (branches and the relay order) and the one the operator works next
 if(!Field)return TEXT("MAINTENANCE / NO OPEN FAULTS");
 const auto& Wear=Field->ArrayWear();const bool bRelay=Field->HasArrayFault()||ServiceGuide==1;
 int32 Open=bRelay?1:0;if(Wear.bActive)Open+=Wear.Ordered().Num();
 const FString AntNote=S47M1Follow::MaintenanceNote(*this,NightOf(WorldClock)); // M1-FOLLOW-20261122: an antenna that creaked is to be looked at
 if(Open==0)return AntNote.IsEmpty()?FString(TEXT("MAINTENANCE / NO OPEN FAULTS")):TEXT("MAINTENANCE / NO OPEN FAULTS / ")+AntNote;
 const auto* Next=Wear.NextBranch();
 const FString Unit=bRelay&&(!Next||(ServiceGuide==1&&bGuideFocus))?Field->ServiceDishId():FString(Next->Junction);
 return FString::Printf(TEXT("MAINTENANCE / %d FAULT%s / NEXT %s"),Open,Open==1?TEXT(""):TEXT("S"),*Unit)+(AntNote.IsEmpty()?FString():TEXT(" / ")+AntNote);
}
TSharedRef<SWidget> FS47FreeformSession::MaintenancePage()
{
 // D45-20261110 (Tom: the array PC is where maintenance is done, and the player picks what is mended first and in what order, as long
 // as the parts are there): every open fault with the parts on hand, the order it is worked in (MAKE THIS NEXT / MOVE UP / MOVE DOWN),
 // and the relay work order issued and signed off here. The work itself stays at the cabinets. At most six rows: no scrolling.
 struct FFault{FString Id,Unit,Where,Parts;int32 Kind=0;}; // Kind 0 branch, 1 relay work order, 2 off remote for another reason
 TArray<FFault> Faults;
 const bool bWear=Field&&Field->ArrayWear().bActive;
 const bool bRelay=Field&&(Field->HasArrayFault()||ServiceGuide==1);
 const bool bRelayFirst=bRelay&&(ServiceGuide==1&&bGuideFocus);
 // ARRAY-WORK-20261120 (s47.array.Faults): the list says which branch and which antennas by number, and how they read (OK, NO DRIVE,
 // NO POWER, SKEWED, SABOTAGE?); never the part: that is found at the dish
 const bool bKinds=S47ArrayWork::Faults();
 const auto BranchOf=[](const FString& Dish){for(const auto& Br:FS47ArrayWear::Branches())for(const TCHAR* D:Br.Dishes)if(Dish==D)return FString(Br.Title);return FString(TEXT("CORE"));};
 const auto Numbers=[](const FS47ArrayWear::FBranch& Br){TArray<FString> N;for(const TCHAR* D:Br.Dishes)N.Add(D);return FString::Join(N,TEXT(" "));};
 auto AddRelay=[this,&Faults,bKinds,BranchOf]{const int32 S=Field->ServiceStage();const FString Dish=Field->ServiceDishId();
  // PT160 (playtest d160, 355): the order keeps its fault's kind after the test passed (OrderFaultKind), so a fuse job never reads RELAY
  if(bKinds&&Field->OrderFaultKind()!=S47ArrayWork::EFault::None){Faults.Add({TEXT("relay"),Dish+TEXT(" / ")+BranchOf(Dish),Dish,S==9?TEXT("TESTED"):S>=5?TEXT("FITTED"):Field->DishStatus(Dish),1});return;}
  Faults.Add({TEXT("relay"),Dish+TEXT(" RELAY"),Dish,S==9?TEXT("TESTED"):S>=5?TEXT("FITTED"):Field->PartsOwned(TEXT("relay"))>0?TEXT("READY"):TEXT("SHORT"),1});};
 if(bRelayFirst)AddRelay();
 if(bWear)for(const auto* B:Field->ArrayWear().Ordered())Faults.Add(bKinds?FFault{B->Id,B->Title,Numbers(*B),S47ArrayWork::StatusWord(S47ArrayWork::BranchFault(B->Id),false),0}
  :FFault{B->Id,B->Title,FString::Printf(TEXT("%s +%d"),B->Junction,B->Dishes.Num()-1),Field->BranchNeeds(*B).IsEmpty()?TEXT("READY"):TEXT("SHORT"),0});
 if(bRelay&&!bRelayFirst)AddRelay();
 if(M&&M->Web)for(int32 I=0;I<M->Web->DishCount()&&Faults.Num()<6;++I)
 {
  const FString Dish=M->Web->DishId(I);
  if(M->Web->DishRemoteAvailable(I)||(Field&&(Field->ArrayWear().BranchOfDish(Dish)||(bRelay&&Dish==Field->ServiceDishId()))))continue;
  Faults.Add({TEXT("dish:")+Dish,Dish+TEXT(" OFF REMOTE"),Dish,TEXT("-"),2});
 }
 // "planned": a relay work order with no fault open yet (the first S-03 service, or planned maintenance)
 if(!Faults.ContainsByPredicate([this](const FFault& Fa){return Fa.Id==MaintPick;})&&!(MaintPick==TEXT("planned")&&!bRelay))MaintPick=Faults.Num()?Faults[0].Id:FString(TEXT("planned"));
 TArray<T::FRow> Lines;
 for(int32 I=0;I<Faults.Num();++I)
 {
  const FFault& Fa=Faults[I];const FString Pick=Fa.Id;
  Lines.Add({{Fa.Kind==2?FString(TEXT("-")):FString::FromInt(I+1),Fa.Unit,Fa.Where,Fa.Parts},Fa.Id==MaintPick,[this,Pick]{MaintPick=Pick;if(RepairRowOn())ChooseRepair(Pick);OpenStatus();},I==0&&Fa.Kind!=2?FString(TEXT("NEXT")):FString()});
 }
 TArray<S47Kit::FW> Left;
 // ARRAY-WORK-20261120 (s47.array.Alarm): the alarm, until it is acknowledged here
 if(Field&&Field->AlarmLive())
 {
  Left.Add(T::Banner(TAttribute<FString>::CreateLambda([this]{return Field&&Field->AlarmLive()?FString::Printf(TEXT("ALARM / %s STOPPED WORKING"),*FString::Join(Field->AlarmDishes(),TEXT(" "))):FString(TEXT("ALARM ACKNOWLEDGED"));}),TAttribute<bool>(true)));
  Left.Add(T::Big(FString(TEXT("ACKNOWLEDGE ALARM")),[this]{if(Field){const TArray<FString> Rang=Field->AlarmDishes();Field->AckAlarm();if(RepairRowOn()&&Rang.Num())ChooseRepair(RepairForDish(Rang[0]));}OpenStatus();},1)); // PLAY2-REPAIR-20261124
 }
 if(Faults.Num())Left.Add(T::Table({TEXT("#"),TEXT("FAULT"),TEXT("ANTENNAS"),bKinds?TEXT("STATUS"):TEXT("PARTS")},bKinds?TArray<float>{.06f,.30f,.40f,.24f}:TArray<float>{.08f,.40f,.27f,.25f},Lines));
 else Left.Add(T::Text(TEXT("NO OPEN FAULTS. RUN THE DRIVE CHECK ON THE STATUS TAB TO CATCH THE NEXT ONE BEFORE IT FAILS."),0));
 if(Faults.Num()&&!bRelay)Left.Add(T::Button(ServiceGuide==0?TEXT("FIRST RELAY SERVICE / S-03"):TEXT("PLANNED RELAY SERVICE"),[this]{MaintPick=TEXT("planned");OpenStatus();}));
 // PARTS-AT-HAND-20261124: the parts' line (s47.loop.PartsAtHand)
 const TCHAR* PartsAt=S47PartsAtHand::On()?TEXT("Parts in your pouch, in a parcel with you or in the truck parked by the box are at hand there."):TEXT("Parts go in your pouch from GARAGE RECEIVING.");
 Left.Add(T::Small(bKinds?FString(TEXT("What failed shows at the dish: NO DRIVE hums and does not turn, NO POWER has a dead pilot lamp, SKEWED hangs off the array. "))+PartsAt:FString(PartsAt)+TEXT(" The repair itself is done at the cabinet in the field.")));
 if(Field&&!Field->TestPower())Left.Add(T::Text(TEXT("NO POWER: a repair's movement test needs mains or the backup generator running."),-1));
 TArray<S47Kit::FW> R;FString Title;
 if(const auto* B=bWear?FS47ArrayWear::Branch(MaintPick):nullptr;B&&!Field->ArrayWear().IsRestored(MaintPick))
 {
  Title=FString(B->Title)+TEXT(" / ORDER");
  if(bKinds)
  {
   // ARRAY-WORK-20261120: the antennas and how they read; the part is found at the junction
   R.Add(T::Text(FString::Printf(TEXT("OUT / %s / %s"),*Numbers(*B),*S47ArrayWork::StatusWord(S47ArrayWork::BranchFault(B->Id),false)),-1));
   R.Add(T::Small(FString::Printf(TEXT("Look at the junction cabinet beside %s before you fetch parts: open its box and see what failed. The repair is done there in steps; %d antennas come back with it."),B->Junction,B->Dishes.Num())));
  }
  else
  {
   R.Add(T::Text(FString(B->Fault),0));
   for(const auto& Need:B->Needs){const int32 Have=Field->PartsOwned(Need.Item);R.Add(T::Text(S47PartsAtHand::On()?FString::Printf(TEXT("%s / NEED %d / %s"),*SupplyPartName(Need.Item),Need.Count,*Field->PartsHave(Need.Item).ToUpper()):FString::Printf(TEXT("%s / NEED %d / HAVE %d"),*SupplyPartName(Need.Item),Need.Count,Have),Have<Need.Count?-1:0));} // PARTS-AT-HAND-20261124
   R.Add(T::Small(FString::Printf(TEXT("Work at the junction cabinet beside %s. %d antennas come back with it."),B->Junction,B->Dishes.Num())));
  }
  if(B->Gives&&*B->Gives)R.Add(T::Text(TEXT("GIVES / ")+FString(B->Gives).ToUpper(),0)); // LOOP-R4A-20261117
  const TArray<const FS47ArrayWear::FBranch*> Order=Field->ArrayWear().Ordered();const int32 At=Order.IndexOfByKey(B);
  const bool bFirst=Field->ArrayWear().NextBranch()==B&&!bRelayFirst;const FString Id(B->Id);
  R.Add(T::Big(FString(TEXT("MAKE THIS NEXT")),[this,Id]{
   Field->PlanBranch(Id,0);bGuideFocus=false; // an open relay order is kept, only no longer first
   if(const auto* Picked=FS47ArrayWear::Branch(Id))Feedback=FString::Printf(TEXT("%s IS NEXT. The station goal and the lamps in the field now point to its junction at %s. Marked on your map."),Picked->Title,Picked->Junction); // D45-20261110
   if(RepairRowOn()&&ChooseRepair(Id,false))Feedback+=TEXT(" Its repair is on your task list."); // PLAY2-REPAIR-20261124
   Changed(Feedback);OpenStatus();},1,!bFirst));
  R.Add(T::Columns({{.5f,T::Button(TEXT("MOVE UP"),[this,Id,At]{Field->PlanBranch(Id,At-1);OpenStatus();},false,At>0)},{.5f,T::Button(TEXT("MOVE DOWN"),[this,Id,At]{Field->PlanBranch(Id,At+1);OpenStatus();},false,At>=0&&At<Order.Num()-1)}},10));
 }
 else if(MaintPick.StartsWith(TEXT("dish:")))
 {
  const FString Dish=MaintPick.Mid(5);Title=Dish;
  R.Add(T::Text(FString::Printf(TEXT("%s is held off remote control by other work. No fault is logged against it here, and nothing needs ordering."),*Dish),0));
 }
 else
 {
  const FString Dish=Field?Field->ServiceDishId():FString(TEXT("S-03"));const int32 Have=Field?Field->InventoryCount(TEXT("relay")):0;
  Title=((Field&&Field->HasArrayFault())||ServiceGuide==1?Dish+TEXT(" RELAY"):FString(TEXT("RELAY SERVICE")))+TEXT(" / ORDER");
  const bool bKind=bKinds&&Field&&Field->OrderFaultKind()!=S47ArrayWork::EFault::None; // PT160: also once tested, until signed off
  const FString Pouch=Field?FString::Printf(TEXT("IN YOUR POUCH / RELAYS %d / FUSES %d / DRIVE MOTORS %d"),Field->InventoryCount(TEXT("relay")),Field->InventoryCount(TEXT("fuse")),Field->InventoryCount(TEXT("drive_motor"))):FString();
  if(bKind)Title=Dish+TEXT(" / ")+(Field->HasArrayFault()?Field->DishStatus(Dish):FString(TEXT("TESTED")))+TEXT(" / ORDER");
  if(ServiceGuide==1&&Field)
  {
   R.Add(T::Text(ServiceObjective(),-1));
   if(bKind)R.Add(T::Text(Pouch,0));else
   R.Add(T::Text(FString::Printf(TEXT("DRIVE RELAY / NEED %d / HAVE %d"),Field->ServiceStage()<5?1:0,Have),Field->ServiceStage()<5&&Have<1?-1:0));
   if(CanCompleteServiceGuide())R.Add(T::Big(FString(TEXT("SIGN OFF: REMOTE RESTORED")),[this]{CompleteServiceGuide();OpenStatus();},1));
   else R.Add(T::Big(FString(TEXT("MAKE THIS NEXT")),[this]{bGuideFocus=true;FieldFocus=-1;Feedback=ServiceObjective();Changed(Feedback);OpenStatus();},1,!bGuideFocus,FString(TEXT("ALREADY YOUR NEXT STEP: IT LEADS THE TASK LIST.")))); // WHY-GREY-20261115
  }
  else
  {
   if(bKind&&!Field->QuickTaskLine().IsEmpty())R.Add(T::Text(Field->QuickTaskLine(),0)); // QUICK-REPAIR-20261124: the part and the next step
   else if(bKind)R.Add(T::Text(FString::Printf(TEXT("%s (%s) stopped answering remote: %s. What failed shows at the dish; the part is found there. The work order keeps it off remote until its movement test has passed."),*Dish,*BranchOf(Dish),*Field->DishStatus(Dish)),0));
   else R.Add(T::Text(Field&&Field->HasArrayFault()?FString::Printf(TEXT("%s: its command relay has failed. The work order keeps it off remote until a new relay is in and its movement test has passed."),*Dish)
    :ServiceGuide==0?FString(TEXT("FIRST RELAY SERVICE / S-03. Learn to change a drive relay and run its movement test. The order takes S-03 off remote until then."))
    :FString(TEXT("PLANNED RELAY SERVICE. The order picks one antenna and takes it off remote until its relay is changed and tested.")),0));
   if(bKind)R.Add(T::Text(Pouch,0));else R.Add(T::Text(FString::Printf(TEXT("DRIVE RELAY / NEED 1 / HAVE %d"),Have),Have<1?-1:0));
   R.Add(T::Big(FString(TEXT("ISSUE WORK ORDER / USE STOCK")),[this]{const bool bGo=StartServiceGuide(false);T::Answer(bGo);if(bGo)MaintPick=TEXT("relay");OpenStatus();},1));
   R.Add(T::Button(TEXT("ISSUE WORK ORDER / BUY AND HAUL PARTS"),[this]{if(StartServiceGuide(true))MaintPick=TEXT("relay");OpenStatus();}));
   R.Add(T::Small(S47PartsAtHand::On()?TEXT("Buy and haul: a relay bought in Caliche is in your pouch at once; a donor rides in the truck's parcel. Donors are tested at CALIBRATION / REPAIR first."):TEXT("Buy and haul: a relay or donor bought in Caliche, carried in the truck and unpacked at GARAGE RECEIVING. Donors are tested at CALIBRATION / REPAIR first."))); // PARTS-AT-HAND-20261124
  }
 }
 return T::Columns({{.58f,T::Panel(TEXT("FAULT LIST / YOUR ORDER"),S47Kit::Col(Left))},{.42f,T::Panel(Title,S47Kit::Col(R),true)}},12);
}
void FS47FreeformSession::OpenReceiver()
{
 if(!RequirePower()||!M||!M->UI||!M->Story||!CurrentJob())return;
 auto& R=M->Story->Rx;const auto P=EffectiveProfile(*CurrentJob());
 R.Azimuth=TargetAz(); // No second, contradictory azimuth dial. D45-20261110: the card's bearing from its selection on (SelectJob).
 const FString Name=FS47Observing::Runs()[CurrentJob()->Source].Source;
 // RX-ACQUIRE-SKY-20261113 (Tom 13 November: ACQUIRE and TUNE were nearly the same page): ACQUIRE is the sky chart, where the source
 // is found; TUNE is the frequency search, with the recording key and the tape. A job opens on the chart until its source is
 // acquired and on TUNE from then on; a tab picked by hand stays until that changes.
 {const FString TabKey=CurrentJob()->Id+(SkyAcquired()?TEXT("+"):TEXT("-"));if(TabKey!=SkyTabKey){SkyTabKey=TabKey;ReceiverTab=SkyAcquired()?1:0;}}
 ReceiverTab=ReceiverTabFor(ReceiverTab); // FIND-ONCE-20261124: TUNE waits for the ACQUIRE fix, however the page was asked for
 TSharedPtr<SWidget> SkyKeys;
 static const TCHAR* TabNames[]={TEXT("ACQUIRE"),TEXT("TUNE"),TEXT("ARRAY"),TEXT("RECORD"),TEXT("DATA")};
 // RX-TABS-DUE-20261113: the tab that holds the next step breathes amber with a marker until it is opened (ReceiverDueTab).
 if(ReceiverTab==RxData)RxDataSeenJob=CurrentJob()->Id;
 TArray<T::FNav> TabItems;for(int32 I=0;I<5;++I){T::FNav Tab{TabNames[I],ReceiverTab==I,[this,I]{PickReceiverTab(I);}};Tab.Due=[this,I]{return ReceiverDueTab()==I;};TabItems.Add(Tab);}
 // RX-LOOK-20261113 (-> M3, M6; Tom 13 November: «Få receiver til grafisk å se mer ut som bilde nr. to. Masse FX.»): the receiver has
 // its own frame on every tab (T::RxFrame): the header, the tab row, the state banner (what the array and the receiver are doing, in
 // words, with the antennas on remote, the measurement rate and the card's frequency: D45-20261110's line beside the tabs, now the
 // banner), the page, the next step in words and the keys that work here. One reading a frame for all of it (RxLive); the page
 // fills the height the frame tells it.
 const TSharedRef<FS47RxFeed> Feed=RxFeed();
 const TSharedRef<float> BodyHigh=MakeShared<float>(T::RxBodyRoom(SS47ScreenView::ContentHigh(true)));
 TArray<S47Kit::FW> Rows;
 auto Quality=[this]{const auto* J=CurrentJob();return J?M->Story->Rx.Quality(EffectiveProfile(*J)):0.;};
 auto Controls=[this]{return T::Columns({
  // RX-LOOK gjennomgang 14 Nov: the dials' readouts through the glass's own formatter (S47RxLook::Num: no number shows a 47, a dial
  // swept across one steps past it the same way each time); the stored values are untouched.
  {1.f,T::Control(TEXT("FREQUENCY"),TAttribute<FString>::CreateLambda([this]{return S47RxLook::Num(M->Story->Rx.Frequency,3)+TEXT(" MHz");}),1419.5f,1420.7f,.001f,TAttribute<float>::CreateLambda([this]{return float(M->Story->Rx.Frequency);}),[this](float V){M->Story->Rx.Frequency=V;})},
  {1.f,T::Control(TEXT("GAIN"),TAttribute<FString>::CreateLambda([this]{return S47RxLook::Num(M->Story->Rx.Gain);}),0,100,1,TAttribute<float>::CreateLambda([this]{return float(M->Story->Rx.Gain);}),[this](float V){M->Story->Rx.Gain=V;})},
  {1.f,T::Control(TEXT("BANDWIDTH"),TAttribute<FString>::CreateLambda([this]{return S47RxLook::Num(M->Story->Rx.Bandwidth)+TEXT(" kHz");}),1,100,1,TAttribute<float>::CreateLambda([this]{return float(M->Story->Rx.Bandwidth);}),[this](float V){M->Story->Rx.Bandwidth=V;})}},10);};
 if(ReceiverTab==0)
 {
  // RX-ACQUIRE-SKY-20261113: the sky chart (S47FreeformSky.cpp). It has the keys first while there is a search to steer.
  Rows.Add(SkyPage(SkyKeys,Feed,BodyHigh));
 }
 else if(ReceiverTab==1)
 {
  // RX-ACQUIRE-SKY-20261113: the frequency search, on the page ACQUIRE used to share with it: the zoomed spectrum (at ACQUIRE's old
  // height, so the page with the tape strip still fits the glass), the dials, the recording key and the tape.
  // D48-20261110 (D46-14, Tom: every receiver tab needs something to do): the target zoomed so one dial step shows, and a carrier-lock
  // meter that moves while the dials turn; the work card's windows stand in one line under it.
  // RX-LOOK-20261113: the zoomed spectrum stays the main thing here; the waterfall stands beside it (the same window, centred on the
  // dial, so the line slides to the middle as the dial comes onto the card), and the next step is the frame's own line.
  Rows.Add(SNew(SBox).HeightOverride(232)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,8,0)[T::RxPanel(TEXT("FINE TUNING (MHz)"),T::TuneZoom([this]{return M->Story->Rx;},[this]{return EffectiveProfile(*CurrentJob());},
    // SIGNAL-EXT-05 (S47SignalInstrument.h): the zoom's peak kicks on the beats the monitor plays, on its clock and as clear as it hears
    // them (with Calm flashes it stands); CARRIER LOCK keeps the steady lock
    [this,Quality]{S47SignalInstrument::FNow Now;const double Q=Quality();if(!S47SignalInstrument::On()||(M&&M->Flow&&M->Flow->bCalmFlash)||!S47SignalInstrument::HeardNow(Now))return Q;return Q*double(S47SignalInstrument::Kick(Now.Source,Now.Clock,Now.Clarity));},206,
    // TUNE-VARIETY-20261124: the job's own look (fixed by the job, asked again each frame, never drawn anew)
    [this]{const FJob* LookJob=CurrentJob();return LookJob?T::TuneLook(TuneSeed(*LookJob),LookJob->Source,FS47FreeformJobs::TuneVariety()):T::FTuneLook();}),
    FString::Printf(TEXT("TARGET %s +/- %s  |  GAIN %s-%s  |  BW %s-%s kHz"),*S47RxLook::Num(P.F,3),*S47RxLook::Num(P.FTol,3),*S47RxLook::Num(P.Gain[0]),*S47RxLook::Num(P.Gain[1]),*S47RxLook::Num(P.Bw[0]),*S47RxLook::Num(P.Bw[1])))]
   +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(300)[T::RxPanel(TEXT("SIGNAL WATERFALL"),SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)[SNew(SS47RxFall).Feed(Feed)],
    TAttribute<FString>::CreateLambda([Feed]{return FString::Printf(TEXT("+/- %s kHz"),*S47RxLook::Num(1000.*S47RxLook::HalfSpan(Feed->Now().Scope.FTol)));}))]]]);
  Rows.Add(Controls());
  // D45-20261110 (Tom: record the control at the receiver right after the take): the same key records an unusual take's control.
  auto Start=T::Big(TAttribute<FString>::CreateLambda([this]
  {
   if(BigTakeOpen())return FString(TEXT("RECORD WHAT THE ARRAY HEARS")); // LOOP-WEEK1-20261120
   const auto* J=CurrentJob();if(!J)return FString(TEXT("START RECORDING"));
   if(J->Stage==EJobStage::Integrating)return FString(TEXT("RECORDING..."));
   if(J->bControl&&J->ControlAt<8&&J->Phenomenon!=TEXT("wrong_source"))return PlainAnomaly(*J)?FString::Printf(TEXT("REFERENCE %s / 8 s"),*S47Script::TapeSeconds(J->ControlAt,1,true)):FString::Printf(TEXT("CONTROL %s / 8 s"),*S47Script::TapeSeconds(J->ControlAt,1,true));
   if(CanRecordControl())return FString(TEXT("RECORD CONTROL / 8 s"));
   if(RetainWaits(*J))return FString(TEXT("RETAIN: RECORD TAB")); // RX-ANOMALY-FLOW-20261113: the take is retained on RECORD
   if(PlainAnomaly(*J)&&J->Stage>=EJobStage::Chart&&J->Stage<=EJobStage::Recorded&&!J->bAudioReviewed)return FString(TEXT("ON TAPE / REEL DECK")); // GAMEPLAY-LOOP-01
   return J->Stage>=EJobStage::Chart?FString(TEXT("RECORDING RETAINED")):FString(TEXT("START RECORDING"));
  }),[this]{if(!BigTakeOpen()&&CanRecordControl())StartControl();else StartAcquisition();},1,TAttribute<bool>::CreateLambda([this]{return ReceiverReady()||CanRecordControl()||BigTakeOpen();}),
   TAttribute<FString>::CreateLambda([this]{return RecordWhy();})); // WHY-GREY-20261115
  Start=T::DueRing(Start,[this]{return (ReceiverReady()&&!AnomalyAhead())||CanRecordControl()||BigTakeOpen();}); // RX-TABS-DUE-20261113: the key the TUNE page is due for (RX-ANOMALY-FLOW-20261113: an anomaly is RECORD's)
  Start=T::HoldRoom(Start); // PT160 (playtest d160, 382->383): the grey key's reason going at the lock no longer moves the page and its keys
  Rows.Add(T::Split({
   {1.15f,T::Readout(TEXT("CARRIER LOCK"),TAttribute<FString>::CreateLambda([this,Quality]
   {
    const int32 Percent=S47Signal::CarrierPercent(Quality());
    const TCHAR* Said=Percent>=100?TEXT("LOCKED"):Percent>=70?TEXT("CLOSE"):TEXT("SEARCHING");
    // SIGNAL-EXT-03 (S47SignalInstrument.h): what is wrong by ear where it is one (CLIPPING, SMEARING, NOISY, GAIN LOW, FADING), in the
    // old word's place; the percent and the lock are the carrier's as before
    if(const FJob* J=CurrentJob();J&&S47SignalInstrument::On()&&Basis(J->Source)&&M&&M->Story)
    {
     const FS47Profile& WordCard=CardOf(*J);
     const double Drift=DeskShown()?S47SignalInstrument::NeedleDrift(DeskNeedle(*J),S47LoopDesk::Tolerance(WordCard),S47LoopDesk::Range(WordCard)):0.;
     if(const TCHAR* Own=S47SignalInstrument::Word(S47SignalInstrument::Fault(S47SignalInstrument::Dials(M->Story->Rx,WordCard,Drift)),Percent>=100))Said=Own;
    }
    return FString::Printf(TEXT("%s %% %s"),*S47RxLook::Num(double(Percent)),Said);
   }))},
   // LOOP-DESK-20261120: while a drifting take is written, the same place reads TAKE LEVEL (CENTRED, HIGH +n, LOW -n) over the share held
   {.9f,SNew(SOverlay)
    +SOverlay::Slot()[SNew(SBox).Visibility(TAttribute<EVisibility>::CreateLambda([this]{return DeskShown()?EVisibility::Collapsed:EVisibility::Visible;}))
     [T::Readout(TEXT("OFF TARGET"),TAttribute<FString>::CreateLambda([this]{const auto* J=CurrentJob();return J?S47RxLook::Num(M->Story->Rx.Frequency-EffectiveProfile(*J).F,3,0,true)+TEXT(" MHz"):FString();}))]]
    +SOverlay::Slot()[SNew(SBox).Visibility(TAttribute<EVisibility>::CreateLambda([this]{return DeskShown()?EVisibility::Visible:EVisibility::Collapsed;}))
     [T::Readout(TEXT("TAKE LEVEL"),TAttribute<FString>::CreateLambda([this]{return DeskLevelText();}),TAttribute<float>::CreateLambda([this]{return DeskHoldFill();}))]]},
   {.85f,T::Readout(TEXT("RECORDING"),TAttribute<FString>::CreateLambda([this]{const auto* J=CurrentJob();return S47RxLook::TakeCount(J?J->Elapsed:0.,SourceSeconds());}))},
   {1.1f,Start}}));
  // D45-20261110 (Tom: cooler animations when you record): the receiver's own tape, seen while the take or its control is written and
  // while an unusual take waits for its control: REC lamp, reels, needles and the pen. Collapsed otherwise; an idle page stays still.
  auto OnControl=[this]{const auto* J=CurrentJob();return J&&J->bControl&&J->Phenomenon!=TEXT("wrong_source");};
  auto Writing=[this,OnControl]{const auto* J=CurrentJob();return J&&(J->Stage==EJobStage::Integrating||(OnControl()&&J->ControlAt<8));};
  auto Rolling=[this,Writing]{const auto* J=CurrentJob();if(!J||!Writing())return false;return J->Stage!=EJobStage::Integrating||(PointReady()&&Settle>=1&&M&&M->Story&&M->Story->Rx.Pass(EffectiveProfile(*J)));};
  auto TapeAt=[this,OnControl]{const auto* J=CurrentJob();return !J?0.:OnControl()?J->ControlAt:J->Elapsed;};
  auto TapeSpan=[this,OnControl]{return OnControl()?8.:SourceSeconds();};
  auto TapeTicks=[this,OnControl]{const auto* J=CurrentJob();return J&&!OnControl()?J->TraceTicks:TArray<double>();};
  auto TapeKey=[this,OnControl]{const auto* J=CurrentJob();return J?TakeSeed(*J,OnControl()?1:0):0u;};
  auto TapePulse=[this,OnControl]{const auto* J=CurrentJob();return J&&(OnControl()||J->Source==1)?PulsarPeriod:0.;};
  // SIGNAL-EXT-02: the trace draws the card source's own rhythm and extra ticks, as clear as the take reads (S47SignalBasis)
  auto TapeSrc=[this,OnControl]{return TapeSource(CurrentJob(),OnControl());};
  auto TapeClear=[this]{const auto* J=CurrentJob();return J?TakeClarity(*J):1.f;};
  auto TapeKept=[this,OnControl]{return KeptOf(CurrentJob(),OnControl());}; // SIGNAL-EXT-04: the pen writes the take as it is heard
  auto TapeName=[this,OnControl]{const auto* J=CurrentJob();return !J?FString():OnControl()?FString(TEXT("CONTROL / ANTENNAS OUT, THE STATION'S OWN REFERENCE")):TEXT("TAKE ")+J->Id+TEXT(" / WHAT THE ANTENNAS HEAR");};
  const TAttribute<EVisibility> StripShown=TAttribute<EVisibility>::CreateLambda([this,Writing]{const auto* J=CurrentJob();return J&&(Writing()||(J->bAnomaly&&!Specialized(J->Phenomenon)&&(J->Stage==EJobStage::Chart||J->Stage==EJobStage::Recorded)))?EVisibility::Visible:EVisibility::Collapsed;});
  Rows.Add(SNew(SBox).Visibility(StripShown).HeightOverride(78)[T::Columns({ // D45: 120 ran 37 over the glass (InternalControlEarly)
   {1.f,SNew(SS47TapeReels).Phosphor(true).Recording_Lambda(Writing).Playing_Lambda(Rolling).Control_Lambda(OnControl).Cursor_Lambda(TapeAt).Length_Lambda(TapeSpan).Ticks_Lambda(TapeTicks).Seed_Lambda(TapeKey).Period_Lambda(TapePulse).Source_Lambda(TapeSrc).Clarity_Lambda(TapeClear).AsHeard_Lambda(TapeKept)},
   {1.35f,SNew(SS47TapeScope).Phosphor(true).Recording(true).Playing_Lambda(Rolling).Control_Lambda(OnControl).Cursor_Lambda(TapeAt).Length_Lambda(TapeSpan).Ticks_Lambda(TapeTicks).Seed_Lambda(TapeKey).Period_Lambda(TapePulse).Source_Lambda(TapeSrc).Clarity_Lambda(TapeClear).AsHeard_Lambda(TapeKept).Caption_Lambda(TapeName)}},10)]);
  // RX-LOOK-20261113: in the tape strip's place while nothing is being written: the in-phase and quadrature traces (noise until the
  // carrier locks, two clean sines a quarter turn apart once it has). The same height, so the page stands still either way.
  const TAttribute<EVisibility> TracesShown=TAttribute<EVisibility>::CreateLambda([StripShown]{return StripShown.Get()==EVisibility::Visible?EVisibility::Collapsed:EVisibility::Visible;});
  Rows.Add(SNew(SBox).Visibility(TracesShown).HeightOverride(78)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,8,0)[T::RxPanel(TEXT("I (IN-PHASE)"),SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)[SNew(SS47RxIq).Feed(Feed)],
    TAttribute<FString>::CreateLambda([Feed]{return FString::Printf(TEXT("LOCK %s %%"),*S47RxLook::Num(100.*FMath::Clamp(Feed->Now().Scope.Strength,0.,1.)));}))]
   +SHorizontalBox::Slot().FillWidth(1)[T::RxPanel(TEXT("Q (QUADRATURE)"),SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)[SNew(SS47RxIq).Feed(Feed).bQuadrature(true)])]]);
  // RX-LOOK round 2 (13 November, the first look in the engine: an empty band of some 70 units stood between the strips and the
  // next step's line): the page takes the frame's whole body. The dials, the readouts and the strip keep their own heights; the
  // zoomed spectrum and the waterfall beside it have everything they leave (232 units before, about 290 now).
  {
   const TSharedRef<SVerticalBox> TunePage=SNew(SVerticalBox);
   for(int32 I=0;I<Rows.Num();++I)
   {
    if(I==0)TunePage->AddSlot().FillHeight(1)[Rows[I]];
    else TunePage->AddSlot().AutoHeight().Padding(0,6,0,0)[Rows[I]];
   }
   const S47Kit::FW Whole=SNew(SBox).HeightOverride(TAttribute<FOptionalSize>::CreateLambda([BodyHigh]{return FOptionalSize(FMath::Max(430.f,*BodyHigh-2.f));}))[TunePage];
   Rows.Reset();Rows.Add(Whole);
  }
 }
 else if(ReceiverTab==2)
 {
  // D48-20261110 (D46-14): the 27 antennas as the status PC draws them (T::AntennaGrid), here live for this job: lit steady where an
  // antenna is on remote and on the target, pulsing while it slews, red where it is off remote.
  const int32 Dishes=M->Web->DishCount();
  auto DishOff=[this](int32 I){return !M->Web->DishRemoteAvailable(I);};
  auto DishState=[this,DishOff](int32 I){if(DishOff(I))return 2;return FMath::Abs(FMath::FindDeltaAngleDegrees(M->Web->DishAz(I),TargetAz()))>.1||FMath::Abs(M->Web->DishEl(I)-TargetEl())>.1?3:0;};
  auto Short=[this](int32 I){return M->Web->DishId(I).Replace(TEXT("-"),TEXT(""));};
  auto Slew=[this]{return PointReady()?1.f:float(FMath::Clamp(1.-ArrayErrorDeg()/90.,0.,1.));};
  Rows.Add(T::Panel(FString(),S47Kit::Col({T::TitleRow(TEXT("ARRAY / ANTENNAS ON THIS TARGET"),(SourceFound()?FString::Printf(TEXT("%s  |  AZ %s EL %s"),*Name,*S47RxLook::Num(TargetAz(),1),*S47RxLook::Num(TargetEl(),1)):FString::Printf(TEXT("%s  |  AZ --- EL ---"),*Name))),T::AntennaGrid(Dishes,Short,DishState,nullptr)})));
  Rows.Add(T::Columns({
   {1.3f,T::Meter(TEXT("SLEW PROGRESS"),TAttribute<FString>::CreateLambda([this]{return PointReady()?FString(Settle>=1?TEXT("ON TARGET / STEADY"):TEXT("ON TARGET / SETTLING")):FString::Printf(TEXT("%s\u00b0 TO GO"),*S47RxLook::Num(ArrayErrorDeg(),1));}),TAttribute<float>::CreateLambda(Slew))},
   {1.f,T::Value(TEXT("POINTING / OFF"),TAttribute<FString>::CreateLambda([this,Dishes,DishState]{int32 On=0,Off=0;for(int32 I=0;I<Dishes;++I){const int32 St=DishState(I);On+=St==0;Off+=St==2;}return FString::Printf(TEXT("%s / %s"),*S47RxLook::Num(double(On)),*S47RxLook::Num(double(Off)));}),true)}},10));
  Rows.Add(T::Small(TEXT("Steady = on remote and on target. Pulsing = still moving. Red = off remote. Antennas are commanded from TRACKING (right PC); this receiver records only while pointing, tuning and power are all valid.")));
 }
 else if(ReceiverTab==3)
 {
  const FJob* J=CurrentJob();
  const bool ControlPanel=J->bAnomaly&&!PlainAnomaly(*J)&&J->Stage==EJobStage::Recorded; // GAMEPLAY-LOOP-01: the extra-tick take asks for no control
  // D48-20261110 (D46-14): the tape strip of the last take, the levels it was written at and the take list. The job's own facts stand in two
  // columns. While an unusual take waits for its control the page keeps to the control (the strip and the job), as it always did.
  const bool OnCtl=J->bControl&&J->Phenomenon!=TEXT("wrong_source");
  auto TapeAt=[this]{const auto* X=CurrentJob();return !X?0.:X->Stage>=EJobStage::Chart||X->Stage==EJobStage::Integrating?X->Elapsed:0.;};
  auto TapeKey=[this]{const auto* X=CurrentJob();return X?TakeSeed(*X,0):0u;};
  auto TapePulse=[this]{const auto* X=CurrentJob();return X&&X->Source==1?PulsarPeriod:0.;};
  auto TapeSrc=[this]{return TapeSource(CurrentJob(),false);}; // SIGNAL-EXT-02: the original's own source, as above
  auto TapeClear=[this]{const auto* X=CurrentJob();return X?TakeClarity(*X):1.f;};
  auto TapeKept=[this]{return KeptOf(CurrentJob());}; // SIGNAL-EXT-04: the take as it was heard
  // RX-ANOMALY-FLOW-20261113: the strip writes the take while it records here (the anomaly is recorded on this page)
  auto Writing=[this]{const auto* X=CurrentJob();return X&&X->Stage==EJobStage::Integrating;};
  auto Rolling=[this]{const auto* X=CurrentJob();return X&&X->Stage==EJobStage::Integrating&&PointReady()&&Settle>=1&&M&&M->Story&&M->Story->Rx.Pass(EffectiveProfile(*X));};
  Rows.Add(SNew(SBox).HeightOverride(78)[T::Columns({
   {1.f,SNew(SS47TapeReels).Phosphor(true).Recording_Lambda(Writing).Playing_Lambda(Rolling).Control(OnCtl).Cursor_Lambda(TapeAt).Length_Lambda([this]{return SourceSeconds();}).Ticks_Lambda([this]{const auto* X=CurrentJob();return X?X->TraceTicks:TArray<double>();}).Seed_Lambda(TapeKey).Period_Lambda(TapePulse).Source_Lambda(TapeSrc).Clarity_Lambda(TapeClear).AsHeard_Lambda(TapeKept)},
   {1.35f,SNew(SS47TapeScope).Phosphor(true).Recording_Lambda(Writing).Playing_Lambda(Rolling).Control(OnCtl).Cursor_Lambda(TapeAt).Length_Lambda([this]{return SourceSeconds();}).Ticks_Lambda([this]{const auto* X=CurrentJob();return X?X->TraceTicks:TArray<double>();}).Seed_Lambda(TapeKey).Period_Lambda(TapePulse).Source_Lambda(TapeSrc).Clarity_Lambda(TapeClear).AsHeard_Lambda(TapeKept).Caption_Lambda([this]{const auto* X=CurrentJob();return X?FString(TEXT("TAKE "))+X->Id+TEXT(" / ON TAPE"):FString();})}},10)]);
  // RX-ANOMALY-FLOW-20261113 (Tom 13 November: from the receiver's RECORD tab to the sound confirmed at the reel deck, with a reference):
  // from ANOMALY DETECTED until it is retained, this page holds the extra-tick take: START RECORDING, the take written on the strip,
  // then RETAIN TAKE, which keeps the original page and records the 8-second station reference. It stands where the levels and the
  // take list stand otherwise, so the page keeps its height.
  auto AnomalyHere=[this]{return RecordTabHoldsAnomaly();};
  if(!ControlPanel)
  {
   // D69-20261113: the key and the REFERENCE status read the same tenths, cut down (never rounded up), so «8.0 / 8 s» is not shown
   // while the reference is still recording and the key is dim
   auto RefTenths=[](const FJob& X){return FMath::FloorToDouble(FMath::Clamp(X.ControlAt,0.,8.)*10.)/10.;};
   auto Key=T::Big(TAttribute<FString>::CreateLambda([this,RefTenths]
   {
    if(BigTakeOpen())return FString(TEXT("RECORD WHAT THE ARRAY HEARS")); // LOOP-WEEK1-20261120
    const auto* X=CurrentJob();if(!X)return FString();
    if(X->Stage==EJobStage::Pointed)return FString(TEXT("START RECORDING"));
    if(X->Stage==EJobStage::Integrating)return TEXT("RECORDING ")+S47RxLook::TakeCount(X->Elapsed,SourceSeconds());
    if(RetainWaits(*X))return FString(TEXT("RETAIN TAKE / RECORD REFERENCE 8 s"));
    if(X->bControl&&X->ControlAt<8)return FString::Printf(TEXT("REFERENCE %s / 8 s"),*S47Script::TapeSeconds(RefTenths(*X),1,true));
    return FString(TEXT("RETAINED / REEL DECK NEXT"));
   }),[this]{const auto* X=CurrentJob();if(BigTakeOpen()||(X&&X->Stage==EJobStage::Pointed)){if(!StartAcquisition())Changed(Feedback);}else if(!RetainTake())Changed(Feedback);},1,
   TAttribute<bool>::CreateLambda([this]{const auto* X=CurrentJob();return BigTakeOpen()||(X&&((X->Stage==EJobStage::Pointed&&ReceiverReady())||RetainWaits(*X)));}),
   // WHY-GREY-20261115: only before the take (the label itself says RECORDING, REFERENCE and RETAINED after it; the page has no room to spare)
   TAttribute<FString>::CreateLambda([this]{const auto* X=CurrentJob();return X&&X->Stage<=EJobStage::Pointed?RecordWhy():FString();}));
   Key=T::DueRing(Key,[this]{const auto* X=CurrentJob();return BigTakeOpen()||(X&&((X->Stage==EJobStage::Pointed&&ReceiverReady()&&AnomalyAhead())||RetainWaits(*X)));});
   auto TakeState=[this]{const auto* X=CurrentJob();if(!X)return FString();
    if(X->Stage<=EJobStage::Pointed)return FString(TEXT("NOT RECORDED"));
    if(X->Stage==EJobStage::Integrating)return TEXT("RECORDING ")+S47RxLook::TakeCount(X->Elapsed,SourceSeconds());
    return FString(X->bPrinted?TEXT("RETAINED / IN NOTEBOOK"):TEXT("ON TAPE / NOT RETAINED"));};
   auto RefState=[this,RefTenths]{const auto* X=CurrentJob();if(!X||!X->bControl)return FString(TEXT("NOT RECORDED"));return X->ControlAt<8?FString::Printf(TEXT("RECORDING %s / 8 s"),*S47Script::TapeSeconds(RefTenths(*X),1,true)):FString(TEXT("ON TAPE"));};
   // D69-20261113: TAKE and REFERENCE read as one phrase side by side; each column has its title above its status, a rule between
   auto Cell=[](const TCHAR* Title,TFunction<FString()> State){return S47Kit::Col({T::Note(FString(Title),20,TAttribute<FLinearColor>(S47Kit::Css(0x8cffa4)),false),
    T::Note(TAttribute<FString>::CreateLambda(State),26,TAttribute<FLinearColor>(S47Kit::Css(0xffb84a)),false)},2);};
   Rows.Add(SNew(SBox).Visibility_Lambda([AnomalyHere]{return AnomalyHere()?EVisibility::Visible:EVisibility::Collapsed;})[T::Panel(TEXT("ANOMALY / RECORD IT, THEN RETAIN IT"),S47Kit::Col({
    // R8C-REEL-20261117 (soft hint): once retained, the line says the deck is ready, with the reference's live tenths
    T::Note(TAttribute<FString>::CreateLambda([this,RefTenths]{const auto* X=CurrentJob();
     if(!X||!X->bPrinted||RetainWaits(*X))return FString(TEXT("Record the take here. RETAIN TAKE keeps its page in your notebook and records 8 s of the station's own reference, antennas out. The reel deck plays both."));
     return X->bControl?FString::Printf(TEXT("TAPE ON REEL DECK (wall table) / REFERENCE %s/8 s"),*S47Script::TapeSeconds(RefTenths(*X),1,true)):FString(TEXT("TAPE ON REEL DECK (wall table) / NO REFERENCE"));}),
     20,TAttribute<FLinearColor>(S47Kit::Css(0x8cffa4)*.8f)),
    T::Split({{1.f,Cell(TEXT("TAKE"),TakeState)},{1.f,Cell(TEXT("REFERENCE"),RefState)}}),
    Key}))]);
  }
  if(!ControlPanel)
  {
   TArray<T::FRow> Takes;
   for(int32 I=Work.Num()-1;I>=0&&Takes.Num()<4;--I)
   {
    const FJob& X=Work[I];
    Takes.Add({{X.Id,FString(FS47Observing::Runs()[X.Source].Source).Left(10),StageText(X.Stage)},X.Id==J->Id,nullptr,X.bAnomaly?FString(TEXT("ODD")):FString()});
   }
   Rows.Add(SNew(SBox).Visibility_Lambda([AnomalyHere]{return AnomalyHere()?EVisibility::Collapsed:EVisibility::Visible;})[T::Columns({
    {.9f,T::Panel(FString(),S47Kit::Col({T::TitleRow(TEXT("LEVELS"),FString()),
      T::Meter(TEXT("SIGNAL LEVEL"),TAttribute<FString>::CreateLambda([this]{const auto* X=CurrentJob();return S47RxLook::Num(100*FMath::Clamp(X?X->ReceivedLevel:0.,0.,1.))+TEXT(" %");}),TAttribute<float>::CreateLambda([this]{const auto* X=CurrentJob();return float(FMath::Clamp(X?X->ReceivedLevel:0.,0.,1.));})),
      T::Meter(TEXT("CARRIER LOCK"),TAttribute<FString>::CreateLambda([Quality]{return S47RxLook::Num(double(S47Signal::CarrierPercent(Quality())))+TEXT(" %");}),TAttribute<float>::CreateLambda([Quality]{return float(Quality());})),
      T::Meter(TEXT("TAPE USED"),TAttribute<FString>::CreateLambda([this]{const auto* X=CurrentJob();return S47RxLook::TakeCount(X?X->Elapsed:0.,SourceSeconds());}),TAttribute<float>::CreateLambda([this]{const auto* X=CurrentJob();return X?float(FMath::Clamp(X->Elapsed/FMath::Max(1.,SourceSeconds()),0.,1.)):0.f;}))}))},
    {1.1f,T::Panel(FString(),S47Kit::Col({T::TitleRow(TEXT("TAKE LIST"),FString()),T::Table({TEXT("TAKE"),TEXT("SOURCE"),TEXT("STAGE")},{.8f,1.f,1.4f},Takes)}))}},10)]);
  }
  TArray<S47Kit::FW> JobRows={
   T::Columns({{1.f,T::Value(TEXT("JOB"),J->Id,true)},{1.4f,T::Value(TEXT("STAGE"),TAttribute<FString>::CreateLambda([this]{return CurrentJob()?StageText(CurrentJob()->Stage):FString();}),true)}},10),
   T::Columns({{1.f,T::Value(TEXT("RECORDED"),TAttribute<FString>::CreateLambda([this]{const auto* X=CurrentJob();return FString::Printf(TEXT("%s / %s s"),*S47Script::TapeSeconds(X?X->Elapsed:0.,1,true),*S47RxLook::Num(SourceSeconds()));}),true)},
    {1.4f,T::Value(TEXT("ORIGINAL"),TAttribute<FString>::CreateLambda([this]{const auto* X=CurrentJob();if(!X)return FString(); // RX-ANOMALY-FLOW-20261113: live, it changes on this page
     return X->bPrinted?FString(PlainAnomaly(*X)?TEXT("KEPT / IN NOTEBOOK"):TEXT("COLLECTED / IN NOTEBOOK")):RetainWaits(*X)?FString(TEXT("ON TAPE / RETAIN IT HERE")):X->Stage==EJobStage::Chart?FString(TEXT("WAITING AT PRINTER")):FString(TEXT("NOT YET RECORDED"));}),true)}},10)};
  if(!ControlPanel)JobRows.Add(SNew(SBox).Visibility_Lambda([AnomalyHere]{return AnomalyHere()?EVisibility::Collapsed:EVisibility::Visible;})[T::Small(TEXT("Originals print at the table by the service-yard door. Valid recorded seconds are retained if tuning or pointing is lost."))]);
  Rows.Add(T::Panel(FString(),S47Kit::Col(JobRows)));
  if(ControlPanel)
  {
   const bool Beam=J->Phenomenon==TEXT("wrong_source");
   const FString Why=Beam
    ?TEXT("The chart may not belong to this source. Short samples west, east and back on centre show whether the array was really hearing it here. The original is not changed.")
    :TEXT("Something in the original does not match the work card. The control takes the antennas out of the path and records eight seconds of the station's own reference signal, kept apart from the original. If the oddity is in the control too, the equipment is making it. If not, it came from outside and stays unexplained.");
   const FString After=Beam?TEXT("Start it from TRACKING (right PC). Then compare at OPS, DAILY WORK.")
    :J->Phenomenon==TEXT("time_disagreement")?TEXT("It runs by itself. Then compare the clock readings at OPS, DAILY WORK.")
    :J->Phenomenon==TEXT("duplicate_print")?TEXT("It runs by itself. The printer then feeds a separate copy to compare at OPS, DAILY WORK.")
    :TEXT("It runs by itself. Then listen to both recordings at the reel deck on the wall table.");
   Rows.Add(T::Panel(TEXT("INTERNAL CONTROL / THE SKY OR THE STATION?"),S47Kit::Col({
    T::Small(Why),
    T::Value(TEXT("CONTROL"),TAttribute<FString>::CreateLambda([this]{const auto* X=CurrentJob();return !X||!X->bControl?FString(TEXT("NOT RECORDED")):X->ControlAt<8?FString::Printf(TEXT("RUNNING %s / 8 s"),*S47Script::TapeSeconds(X->ControlAt,1,true)):FString(TEXT("COMPLETE"));}),true),
    T::Small(After)})));
   if(!Beam&&!J->bControl)Rows.Add(T::DueRing(T::Big(FString(TEXT("RECORD INTERNAL CONTROL / 8 SECONDS")),[this]{const bool bGo=StartControl();T::Answer(bGo);if(bGo)OpenReceiver();else Changed(NextAction());},1,true),[this]{return CanRecordControl();})); // RX-TABS-DUE-20261113
  }
 }
 else
 {
  // D48-20261110 (D46-14, D46-16): the last take as a spectrogram beside a known source to compare it with. The reference is chosen here and
  // heard at the reel deck; MATCH says the take sounds like it. A man-made source in the take's hash shows in its picture; an unusual take
  // shows none of them. The work card stands beside them.
  DataRef=FMath::Clamp(DataRef,0,FS47ReceiverSound::Count()-1);
  auto HasTake=[this]{const auto* J=CurrentJob();return J&&J->Elapsed>0;};
  auto TakeLook=[this](float At,float Pitch)->float
  {
   const auto* J=CurrentJob();if(!J)return 0.f;
   if(At*SourceSeconds()>J->Elapsed)return 0.f; // not recorded yet
   // SIGNAL-EXT-02: with the shared basis the take shows its own source (its rhythm as lines or bands, the hydrogen line creeping up),
   // as clear as it reads, and its extra ticks in the source's colour; the hidden cause's marks below are as they were
   const bool bBasis=Basis(J->Source);const float Clear=bBasis?TakeClarity(*J):1.f;const double HalfCol=.5*SourceSeconds()/56.;
   const S47SignalKept::FTake* Kp=bBasis?KeptOf(J):nullptr; // SIGNAL-EXT-04: each stretch as it was heard while it was written
   float V=Kp?S47SignalKept::Spectro(*Kp,At*SourceSeconds(),SourceSeconds(),Pitch,HalfCol,Clear):bBasis?S47SignalBasis::Spectro(J->Source,At*SourceSeconds(),SourceSeconds(),Pitch,Clear,HalfCol):FS47ReceiverSound::Signature(J->Source==1?6:5,At,Pitch);
   const bool bOdd=J->bAnomaly&&!J->TraceTicks.IsEmpty();
   if(bOdd)
   {
    // The hidden cause of the first case leaves its mark under the take: the feeder's lines or a local transmitter's sweeps. The sky leaves none.
    const auto* C=Cases.Get(0);const int32 Cause=C?C->Truth:2;
    if(Cause==0)V=FMath::Max(V,.6f*FS47ReceiverSound::Signature(8,At,Pitch));
    else if(Cause==1)V=FMath::Max(V,.6f*FS47ReceiverSound::Signature(TakeSeed(*J,0)%2?9:7,At,Pitch));
    if(Kp)for(const double Tick:J->TraceTicks)V=FMath::Max(V,S47SignalKept::TickSpectro(*Kp,Tick,At*SourceSeconds()-Tick,Pitch,HalfCol,Clear));
    else if(bBasis)for(const double Tick:J->TraceTicks)V=FMath::Max(V,S47SignalBasis::TickSpectro(J->Source,At*SourceSeconds()-Tick,Pitch,Clear,HalfCol));
    else for(const double Tick:J->TraceTicks)if(FMath::Abs(At*SourceSeconds()-Tick)<.5*SourceSeconds()/56.)V=FMath::Max(V,.95f);
   }
   return V;
  };
  const int32 Refs=FS47ReceiverSound::Count();
  auto RefLook=[this](float At,float Pitch){return FS47ReceiverSound::Signature(DataRef,At,Pitch);};
  auto RefShown=[this]{return FString::Printf(TEXT("%s / %s"),FS47ReceiverSound::NameOf(DataRef),FS47ReceiverSound::KindOf(DataRef)==1?TEXT("MAN-MADE"):TEXT("NATURAL"));};
  auto Odd=[this]{const auto* J=CurrentJob();return J&&J->bAnomaly&&!J->TraceTicks.IsEmpty()&&J->Stage>=EJobStage::Chart;};
  const TArray<S47Kit::FW> Left={T::Paper(JobLine(*CurrentJob())),T::Paper(P.Card)};
  // SIGNAL-EXT-02: over the take's spectrogram, how much of its source's own pattern it shows (S47SignalBasis::State)
  const FJob* DataJob=CurrentJob();
  // SIGNAL-EXT-04: a take kept as heard, as clearly as it was heard over the whole take
  const S47SignalKept::FTake* DataKept=KeptOf(DataJob);
  const FString TakeTitle=DataJob&&Basis(DataJob->Source)&&DataJob->Elapsed>0?FString(TEXT("LAST TAKE / "))+S47SignalBasis::State(DataKept?DataKept->Mean(TakeClarity(*DataJob)):TakeClarity(*DataJob)):FString(TEXT("LAST TAKE / FREQUENCY OVER TIME"));
  Rows.Add(T::Columns({
   {.8f,T::Panel(TEXT("WORK CARD"),S47Kit::Col(Left))},
   {1.2f,T::Panel(FString(),S47Kit::Col({
    T::TitleRow(TakeTitle,S47RxLook::Num(SourceSeconds())+TEXT(" s")),T::Spectrogram(TakeLook,HasTake,128), // RX-LOOK-20261113: 150 and 110, lower for the frame's body (round 2: 128 and 92, the body is 8 lower)
    T::TitleRow(TEXT("KNOWN SOURCE FOR COMPARISON"),TAttribute<FString>::CreateLambda(RefShown)),T::Spectrogram(RefLook,[]{return true;},92)}))}},10));
  Rows.Add(T::Note(TAttribute<FString>::CreateLambda([this]{return FString(FS47ReceiverSound::BlurbOf(DataRef));}),20,TAttribute<FLinearColor>(S47Kit::Css(0x8cffa4))));
  Rows.Add(T::Columns({
   {1.f,T::Button(TEXT("< PREVIOUS"),[this,Refs]{DataRef=(DataRef+Refs-1)%Refs;OpenReceiver();})},
   {1.f,T::Button(TEXT("NEXT >"),[this,Refs]{DataRef=(DataRef+1)%Refs;OpenReceiver();})},
   {1.6f,T::Big(TAttribute<FString>::CreateLambda([this,Odd]{const auto* C=Cases.Get(0);return Odd()?FString::Printf(TEXT("THE TAKE SOUNDS LIKE THIS / %s LEFT"),*S47RxLook::Num(double(C?Cases.RefTriesLeft(0):0))):FString(TEXT("MATCH: AN UNUSUAL TAKE IS NEEDED"));}),[this]{MarkReference(DataRef);OpenReceiver();},1,TAttribute<bool>::CreateLambda(Odd))}},10));
  Rows.Add(T::Small(TEXT("Listen to each source at the reel deck on the wall table (NEXT REFERENCE, PLAY REFERENCE). A match that is right rules an explanation out on the OPS case board; a take of something new matches none.")));
 }
 // RX-LOOK-20261113: the frame round the page. The next step in words is the frame's line on every tab (the chart's own on ACQUIRE);
 // F1 to F5 open the tabs where the player has not given those keys to something else, and the key row names only keys that work.
 static const TCHAR* const PageTitle=TEXT("RECEIVER / ACQUISITION");
 if(!TerminalBegin(1,PageTitle))return;
 static const FKey TabKeys[5]={EKeys::F1,EKeys::F2,EKeys::F3,EKeys::F4,EKeys::F5};
 auto KeyFree=[](const FKey& K){for(const S47Keys::FAction& A:S47Keys::Actions())if(S47Keys::Is(A.Id,K))return false;return true;};
 T::FRxFrame Fr;Fr.Title=PageTitle;Fr.Tabs=TabItems;Fr.Body=S47Kit::Col(Rows,6);Fr.BodyHeight=BodyHigh;
 Fr.Header=SNew(SS47RxHeader).Feed(Feed);Fr.Banner=SNew(SS47RxBanner).Feed(Feed);
 // R8A-20261117 (the terminal critic: the same sentence under START RECORDING and in the frame's line): on TUNE, while the key is grey
 // and says why under itself, the frame's line only names where the next step is ("NEXT / TRACKING (RIGHT PC)")
 Fr.Prompt=TAttribute<FString>::CreateLambda([this]
 {
  if(ReceiverTab==RxAcquire)return SkyPrompt();
  // Only while the next step is at TRACKING (the array not yet pointed): after a take the reel deck's own steps stay in the line
  // (rx stage 21, d89 gate 17 Nov).
  if(ReceiverTab==RxTune&&!ReceiverReady()&&!CanRecordControl()&&!RecordWhy().IsEmpty()&&ReceiverNextAction().StartsWith(TEXT("TRACKING")))
  {const FString Next=TerminalNextLine(ReceiverNextAction(),1);if(!Next.IsEmpty())return Next;}
  return ReceiverNextAction().ToUpper();
 });
 Fr.Urgent=TAttribute<bool>::CreateLambda([this]{return ReceiverTab==RxAcquire?SkyFix.IsValid()&&SkyFix->State()==FS47SkyAcquire::EPhase::Search:!ReceiverReady();});
 for(int32 I=0;I<5;++I)if(KeyFree(TabKeys[I]))Fr.Keys.Add(FString::Printf(TEXT("F%d %s"),I+1,TabNames[I]));
 if(ReceiverTab==RxAcquire&&SkyKeys.IsValid())Fr.Keys.Add(TEXT("ARROWS STEER"));
 Fr.Keys.Add(TEXT("CLICK SELECT"));Fr.Keys.Add(TEXT("ESC RETURN TO ROOM"));
 Fr.PadKeys.Add(TEXT("LB / RB TABS"));
 if(ReceiverTab==RxAcquire&&SkyKeys.IsValid())Fr.PadKeys.Add(TEXT("D-PAD STEER"));
 if(ReceiverTab==RxTune)Fr.PadKeys.Add(TEXT("A EDIT / D-PAD ADJUST / HOLD X COARSE"));
 Fr.PadKeys.Add(TEXT("B RETURN TO ROOM"));
 Fr.OnKey=[this,KeyFree](const FKey& K)
 {
  if(K==EKeys::Gamepad_LeftShoulder||K==EKeys::Gamepad_RightShoulder)
  {
   constexpr int32 Count=UE_ARRAY_COUNT(TabKeys);
   const int32 Step=K==EKeys::Gamepad_LeftShoulder?-1:1;
   for(int32 Offset=1;Offset<Count;++Offset)
   {
    const int32 Tab=(ReceiverTab+Step*Offset+Count)%Count;
    if(ReceiverTabFor(Tab)==Tab){PickReceiverTab(Tab);break;}
   }
   return true;
  }
  for(int32 I=0;I<5;++I)if(K==TabKeys[I]&&KeyFree(K)){if(ReceiverTab!=I)PickReceiverTab(I);return true;}
  return false;
 };
 T::SetHumScreen(1);
 const S47Kit::FW Framed=T::RxFrame(Fr);
 T::SetHumScreen(-1);
 TerminalShow(1,Framed,true,SkyKeys,true);
}
// D48-20261110 (D46-16): the take against a known source. Only an unusual pulsar take with its case open can be compared; the case logic
// (FS47FreeformCases::MarkReference) decides, so a wrong or a natural sound, or a take of the sky, answers the same.
void FS47FreeformSession::MarkReference(int32 Reference)
{
 const FJob* J=CurrentJob();if(!J||!M||Reference<0||Reference>=FS47ReceiverSound::Count())return;
 const FString Name=FString(FS47ReceiverSound::NameOf(Reference));
 if(!J->bAnomaly||J->TraceTicks.IsEmpty()||J->Stage<EJobStage::Chart){Changed(TEXT("Nothing unusual is on tape to compare yet."));return;}
 const auto* C=Cases.Get(0);
 if(!C||!C->bOpen||C->bConcluded){Changed(TEXT("No question is open on this take. Register it at OPS first and the case board opens one."));return;}
 switch(Cases.MarkReference(0,FS47ReceiverSound::FeederCause(Reference)))
 {
 case FS47FreeformCases::EMatch::Matched:
  Changed(Name+TEXT(" is under this take. Something on the ground makes that sound, so the extra ticks do not follow the sky. See the OPS case board."));break;
 case FS47FreeformCases::EMatch::NoMatch:
  Changed(Name+TEXT(" does not match this take.")+(Cases.RefTriesLeft(0)>0?FString::Printf(TEXT(" %d comparison%s left."),Cases.RefTriesLeft(0),Cases.RefTriesLeft(0)==1?TEXT(""):TEXT("s")):FString(TEXT(" No more comparisons on this take; the tests on the case board settle it."))));break;
 default:
  Changed(TEXT("No more comparisons on this take. The tests on the case board settle it."));break;
 }
}
bool FS47FreeformSession::TapeWaits(const FJob& J)
{
 return PlainAnomaly(J)&&J.Stage>=EJobStage::Chart&&J.Stage<EJobStage::Registered&&!J.bAudioReviewed&&!RetainWaits(J); // RX-ANOMALY-FLOW-20261113: retained first
}
void FS47FreeformSession::FollowTapeJob()
{
 // Critic 12 Nov: the deck plays the selected job's take. Another job chosen after the take, the deck would have nothing to play for
 // the anomaly: it threads the oldest take still waiting for its one listen instead (the selected one if it is one).
 const FJob* Now=CurrentJob();
 if(Now&&TapeWaits(*Now))return;
 int32 Oldest=INDEX_NONE;
 for(int32 I=0;I<Work.Num();++I)if(TapeWaits(Work[I])&&(Oldest==INDEX_NONE||Work[I].Day<Work[Oldest].Day))Oldest=I;
 if(Oldest!=INDEX_NONE)SelectJob(Oldest);
}
void FS47FreeformSession::OpenAudio()
{
 if(!RequirePower()||!AudioDesk||!AudioDesk->Ready())return;
 if(!AudioDesk->ListeningPosition()){if(M&&M->UI)M->UI->Toast(TEXT("Recordings are compared at the reel deck on the wall table."),5);return;}
 FollowTapeJob();
 bAudioOpen=true;
}
void FS47FreeformSession::OpenTapePanel()
{
 namespace T=S47FreeformTerminal;
 if(!M||!M->UI||!RequirePower()||!AudioDesk||!AudioDesk->Ready())return;
 if(!AudioDesk->ListeningPosition()){OpenAudio();return;}
 FollowTapeJob();
 const T::FReelLook ReelLook;
 // FIX-20261110: this is a machine, not a terminal: its keys are heavy and nothing beeps (the motor is heard in TransportSound)
 {const TWeakObjectPtr<US47Main> Main=M;T::SetSound([Main](int32 Kind){if(Main.IsValid()&&Main->Audio&&Main->Freeform&&Main->Freeform->TapePanelOpen()&&Kind<3&&!S47UiSound::Play(Main->Audio,S47UiSound::EKind::Transport,true))Main->Audio->Play(Kind==1?TEXT("rack_switch"):TEXT("small_switch"),Kind==1?.42f:.38f,FVector::ZeroVector,Kind==2?1.1f:.95f);});}
 auto Press=[this](const TCHAR* Action){return [this,Action]{if(AudioDesk)AudioDesk->Use(FString(TEXT("ff:audio:"))+Action);};};
 // GAMEPLAY-LOOP-01 (Tom, 12 November): the extra-tick take is on the deck once it is retained at the receiver (RX-ANOMALY-FLOW-
 // 20261113), with its 8-second reference on the REFERENCE key; heard past its ticks and marked, RETAIN (the operator's press) confirms it.
 auto CanCompare=TAttribute<bool>::CreateLambda([this]{const auto* J=CurrentJob();return J&&PlainAnomaly(*J)&&J->Stage>=EJobStage::Chart;});
 // RX-ANOMALY-FLOW-20261113 (Tom: MARK IN, MARK OUT and a click on the trace must work): the trace takes a click whenever the take
 // could be marked, and the keys are live whenever the take is on the deck; what cannot be done is said (MarkAudioAt, AudioAction),
 // not left as a key that does nothing.
 auto Marking=TAttribute<bool>::CreateLambda([this]{const auto* J=CurrentJob();return J&&PlainAnomaly(*J)&&J->Stage>=EJobStage::Chart&&J->Stage<EJobStage::Registered&&!J->bAudioReviewed;});
 auto Pick=[this](int32 Index){return TAttribute<bool>::CreateLambda([this,Index]{return AudioSourceIndex==Index;});};
 TArray<S47Kit::FW> Rows;
 auto Ready=[this]{const auto* J=CurrentJob();return J&&PlainAnomaly(*J)&&J->Stage>=EJobStage::Chart&&!RetainWaits(*J);};
 // D45-20261110 (Tom: a 1980s high-tech deck that fits one screen without scrolling): one fixed faceplate, every row its own height.
 // A: the four steps as lamps (amber now, green done, dark to come), or the one line that says why there is nothing to compare yet.
 const FLinearColor LampOff=S47Kit::Css(0x3a3e2b),LampOn=S47Kit::Css(0xf0b040),LampDone=S47Kit::Css(0xa4d890),Cream=S47Kit::Css(0xf1e8cf);
 // RX-ANOMALY-FLOW-20261113: the take, its reference (when it has one; optional to hear), the marks and RETAIN
 auto StepNow=[this]
 {
  const auto* J=CurrentJob();if(!J)return 0;if(J->Stage>=EJobStage::Registered||J->bAudioReviewed)return 4;
  if(!ReviewHeard(*J))return 1;
  if(J->bControl&&J->ControlAt>=8&&J->ControlCovered<8&&!RepeatReview())return 2; // R8C-REEL-20261117: the reference stays optional; a repeat review is not held on it
  return 3;
 };
 auto StepCell=[StepNow,LampOff,LampOn,LampDone,Cream](int32 N,TFunction<FString()> Says)
 {
  const auto Tone=[StepNow,N,LampOff,LampOn,LampDone]{const int32 Current=StepNow();return N<Current?LampDone:N==Current?LampOn:LampOff;};
  return S47Kit::FW(SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)[T::Lamp(TAttribute<FLinearColor>::CreateLambda(Tone),14)]
   +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[T::Note(TAttribute<FString>::CreateLambda(Says),16,TAttribute<FLinearColor>::CreateLambda([Tone,LampOff,Cream]{const FLinearColor C=Tone();return C==LampOff?Cream*FLinearColor(1,1,1,.6f):C;}),false)]);
 };
 const S47Kit::FW Lamps=T::Columns({
  {1.25f,StepCell(1,[this]{const auto* J=CurrentJob();if(J&&RepeatReview()&&!TapeHeard(*J))return FString(TicksHeard(*J)?TEXT("1 TICKS HEARD"):TEXT("1 CUE, PLAY THE TICKS"));return FString::Printf(TEXT("1 PLAY THE TAKE %02.0f/18"),J?FMath::Min(18.,J->OriginalCovered):0.);})}, // R8C-REEL-20261117
  {1.25f,StepCell(2,[this]{const auto* J=CurrentJob();if(!J||!J->bControl)return FString(TEXT("2 NO REFERENCE TAPE"));return J->ControlAt<8?FString::Printf(TEXT("2 REFERENCE RECORDING %.0f/8"),J->ControlAt):FString::Printf(TEXT("2 PLAY THE REFERENCE %01.0f/8"),FMath::Min(8.,J->ControlCovered));})},
  {1.3f,StepCell(3,[this]{const auto* J=CurrentJob();return FString(J&&J->Stage>=EJobStage::Registered?TEXT("3 RETAINED AND REGISTERED"):J&&J->bAudioReviewed?TEXT("3 PRESS RETAIN TO REGISTER"):TEXT("3 MARK THE TICKS, RETAIN"));})}});
 const S47Kit::FW Why=T::Note(TAttribute<FString>::CreateLambda([this]
 {
  const auto* J=CurrentJob();
  if(!J||!J->bAnomaly||J->Stage<EJobStage::Chart)return FString(TEXT("Nothing unusual on tape yet. An unusual take is recorded and retained at the receiver (centre PC) first."));
  if(RetainWaits(*J))return FString(TEXT("Not retained yet: RECEIVER (centre PC), RECORD tab, RETAIN TAKE. Then it plays here."));
  if(Specialized(J->Phenomenon))return FString(TEXT("This observation is compared at OPS (corner PC), DAILY WORK, not on tape."));
  return FString();
 }),20,TAttribute<FLinearColor>(LampOn));
 Rows.Add(SNew(SBox).HeightOverride(46).VAlign(VAlign_Center)[SNew(SOverlay)
  +SOverlay::Slot().VAlign(VAlign_Center)[SNew(SBox).Visibility_Lambda([Ready]{return Ready()?EVisibility::Visible:EVisibility::Collapsed;})[Lamps]]
  +SOverlay::Slot().VAlign(VAlign_Center)[SNew(SBox).Visibility_Lambda([Ready]{return Ready()?EVisibility::Collapsed:EVisibility::Visible;})[Why]]]);
 // B: the transport, the take's label on it, the counter's window with the memory marks; C: the tape head's trace and the band display.
 auto TakeKey=[this]{const auto* J=CurrentJob();return J?TakeSeed(*J,AudioSourceIndex):0u;};
 auto Kept=[this]{const auto* J=CurrentJob();return J&&J->bAudioReviewed;};
 auto Pulse=[this]{const auto* J=CurrentJob();return J&&(AudioSourceIndex!=0||J->Source==1)?PulsarPeriod:0.;};
 // SIGNAL-EXT-02: the original's own source and its clarity on the deck's trace and needles; the control is the station's reference
 auto DeckSrc=[this]{return TapeSource(CurrentJob(),AudioSourceIndex!=0);};
 auto DeckClear=[this]{const auto* J=CurrentJob();return J?TakeClarity(*J):1.f;};
 auto DeckKept=[this]{return KeptOf(CurrentJob(),AudioSourceIndex!=0);}; // SIGNAL-EXT-04: the original as it was heard while it was written
 Rows.Add(SNew(SBox).HeightOverride(200)[SNew(SS47TapeReels)
  .Cursor_Lambda([this]{return AudioCursor;}).Length_Lambda([this]{return AudioSourceIndex==0?18.:8.;})
  .Playing_Lambda([this]{return bAudioPlaying&&!CaptureStartStage;}).Loading_Lambda([this]{return CaptureStartStage!=0;})
  .Control_Lambda([this]{return AudioSourceIndex!=0;})
  .Ticks_Lambda([this]{const auto* J=CurrentJob();return J&&AudioSourceIndex==0?J->TraceTicks:TArray<double>();})
  .Seed_Lambda(TakeKey).Retained_Lambda(Kept).Period_Lambda(Pulse).Source_Lambda(DeckSrc).Clarity_Lambda(DeckClear).AsHeard_Lambda(DeckKept)
  .MarkIn_Lambda([this]{const auto* J=CurrentJob();return J?J->MarkStart:-1.;}).MarkOut_Lambda([this]{const auto* J=CurrentJob();return J?J->MarkEnd:-1.;})
  .Caption_Lambda([this]{const auto* J=CurrentJob();return !J?FString():FString::Printf(TEXT("TAKE %s / %s"),*J->Id,AudioSourceIndex==0?TEXT("ORIGINAL 18 s"):TEXT("CONTROL 8 s"));})]);
 const auto Scope=SNew(SS47TapeScope)
  .Cursor_Lambda([this]{return AudioCursor;}).Length_Lambda([this]{return AudioSourceIndex==0?18.:8.;})
  .Control_Lambda([this]{return AudioSourceIndex!=0;}).Playing_Lambda([this]{return bAudioPlaying&&!CaptureStartStage;})
  .MarkIn_Lambda([this]{const auto* J=CurrentJob();return J&&AudioSourceIndex==0?J->MarkStart:-1.;}).MarkOut_Lambda([this]{const auto* J=CurrentJob();return J&&AudioSourceIndex==0?J->MarkEnd:-1.;})
  .Ticks_Lambda([this]{const auto* J=CurrentJob();return J&&AudioSourceIndex==0?J->TraceTicks:TArray<double>();})
  .Seed_Lambda(TakeKey).Retained_Lambda(Kept).Period_Lambda(Pulse).Source_Lambda(DeckSrc).Clarity_Lambda(DeckClear).AsHeard_Lambda(DeckKept)
  .CanMark(Marking).OnMark([this](double At){MarkAudioAt(At);});
 Rows.Add(SNew(SBox).HeightOverride(240)[Scope]);
 // D: one row of transport keys with a lamp over each (lit: the tape loaded, playing, a mark set, the comparison retained).
 auto Keyed=[LampOff,LampOn](TFunction<bool()> On,S47Kit::FW Key)
 {
  return S47Kit::FW(SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,5)[T::Lamp(TAttribute<FLinearColor>::CreateLambda([On,LampOff,LampOn]{return On&&On()?LampOn:LampOff;}),10)]
   +SVerticalBox::Slot().AutoHeight()[Key]);
 };
 Rows.Add(SNew(SBox).HeightOverride(76)[T::Columns({
  {1.5f,Keyed([this]{return AudioSourceIndex==0;},T::Toggle(TEXT("ORIGINAL 18 s"),Pick(0),Press(TEXT("original")),CanCompare))},
  {1.5f,Keyed([this]{return AudioSourceIndex==1;},T::Toggle(TEXT("REFERENCE 8 s"),Pick(1),Press(TEXT("control")),CanCompare))},
  {1.f,Keyed(nullptr,T::Button(TEXT("REWIND"),Press(TEXT("rewind")),false,CanCompare))},
  {1.f,Keyed([this]{return bAudioPlaying||CaptureStartStage!=0;},T::ButtonLive(TAttribute<FString>::CreateLambda([this]{return FString(bAudioPlaying||CaptureStartStage?TEXT("STOP"):TEXT("PLAY"));}),Press(TEXT("play")),true,CanCompare))},
  {1.05f,Keyed([this]{const auto* J=CurrentJob();return J&&J->MarkStart>=0;},T::Button(TEXT("MARK IN"),Press(TEXT("mark_start")),false,CanCompare))},
  {1.1f,Keyed([this]{const auto* J=CurrentJob();return J&&J->MarkEnd>=0;},T::Button(TEXT("MARK OUT"),Press(TEXT("mark_end")),false,CanCompare))},
  {1.1f,Keyed([this]{const auto* J=CurrentJob();return J&&J->bAudioReviewed;},T::Filled(TEXT("RETAIN"),Press(TEXT("retain")),TAttribute<bool>::CreateLambda([this]{const auto* J=CurrentJob();return J&&PlainAnomaly(*J)&&J->Stage>=EJobStage::Chart&&J->Stage<EJobStage::Registered&&!J->bAudioReviewed;})))}},10)]);
 // E: what the mark covers and what the deck last said, in two lines at most.
 Rows.Add(SNew(SBox).HeightOverride(56)[T::Columns({
  {1.f,T::Note(TAttribute<FString>::CreateLambda([this]{const auto* J=CurrentJob();if(!J||J->MarkStart<0)return FString(TEXT("MARK IN before the extra ticks, MARK OUT after: the keys at the tape head, or click the trace."));if(J->MarkEnd<0)return FString::Printf(TEXT("MARK IN %s s / MARK OUT still to set"),*S47Script::TapeSeconds(J->MarkStart));const FString MarkIn=S47Script::TapeSeconds(J->MarkStart),MarkOut=S47Script::TapeSeconds(J->MarkEnd);return MarkCoversTicks(J->MarkStart,J->MarkEnd)?FString::Printf(TEXT("MARK %s-%s s COVERS THE TICKS"),*MarkIn,*MarkOut):FString::Printf(TEXT("MARK %s-%s s MISSES TICKS: from before the first to after the last"),*MarkIn,*MarkOut);}),20,TAttribute<FLinearColor>(LampOn))},
  // RX-ANOMALY-FLOW-20261113: what the deck last said comes first (a refusal, a mark set); the capture's state only when it says nothing.
  // (The first pulsar's capture status stood here all night, so a key that refused left no word on the panel.)
  {1.3f,T::Note(TAttribute<FString>::CreateLambda([this]{const FString Status=AudioCaptureStatus();return FeedbackText().IsEmpty()?Status:FeedbackText();}),20,TAttribute<FLinearColor>(Cream))}},14)]);
 // F: the listening references. The chip says what they are for, in plain words (D45-20261110).
 Rows.Add(SNew(SBox).HeightOverride(60)[T::Columns({
  // D69-20261113: the chip's words were cut at the column's edge; they wrap on two lines inside its outline now
  {1.25f,SNew(SBox).VAlign(VAlign_Center)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("Border")).BorderBackgroundColor(LampOn*FLinearColor(1,1,1,.7f)).Padding(FMargin(8,3))
   [T::Note(TEXT("KNOWN SOUNDS TO COMPARE BY EAR"),15,TAttribute<FLinearColor>(LampOn),true)]]},
  {1.6f,SNew(SBox).VAlign(VAlign_Center)[T::Note(TAttribute<FString>::CreateLambda([this]{return AudioDesk?AudioDesk->ReferenceLabel():FString();}),18,TAttribute<FLinearColor>(Cream))]},
  {1.f,T::Button(TEXT("NEXT REFERENCE"),Press(TEXT("ref_next")),false,true)},
  {1.1f,T::ButtonLive(TAttribute<FString>::CreateLambda([this]{return FString(AudioDesk&&AudioDesk->ReferencePlaying()?TEXT("STOP REFERENCE"):TEXT("PLAY REFERENCE"));}),Press(TEXT("ref_play")),false,true)},
  {.9f,T::Button(TEXT("MATCH"),[this]{if(AudioDesk&&AudioDesk->ReferenceIndex()>=0)MarkReference(AudioDesk->ReferenceIndex());},false,TAttribute<bool>::CreateLambda([this]{return AudioDesk&&AudioDesk->ReferenceIndex()>=0;}))},
  // CLOSE-ENCOUNTERS-20261118 (CE-5): the retained take sent back out on the calibration line, on its own frequency (SendBackTake)
  {1.f,T::Button(TEXT("SEND BACK"),[this]{T::Answer(SendBackTake());},false,TAttribute<bool>::CreateLambda([this]{return ReplyWhy().IsEmpty();}),TAttribute<FString>::CreateLambda([this]{return ReplyWhy();}))}},12)]);
 auto Leave=[this]{if(M&&M->UI)M->UI->Close();};
 // The faceplate is drawn at 1200 x 900 and scaled to the view, so it is one screen at any size; the room is dimmed around it.
 SetPanel(SNew(SS47TapePanel).OnLeave(Leave)
  [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.006f,.007f,.004f,.94f)).Padding(0)
   [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::Both)
    [SNew(SBox).WidthOverride(1200).HeightOverride(900)[T::Faceplate(TEXT("REEL DECK / COMPARE RECORDINGS"),S47Kit::Col(Rows),T::Button(TEXT("ESC / RETURN TO ROOM"),Leave))]]]],false,true);bTapePanel=true;
}
void FS47FreeformSession::OpenArchive(bool bBinderOffGlass)
{
 if(!M||!M->UI)return;const bool Computer=TerminalOnGlass();TArray<S47Kit::FW> Rows;
 // RECORDS-BINDER (-> M3): off the glass the records-room binder is the binder itself (S47FreeformBinder.cpp); what follows is the
 // OPS page. Critic 12 Nov: the logbook, the work order, the shift log, the exception binder and the service record are not the
 // binder: they keep their own paper page (bBinderOffGlass false), and the page's own tabs and rows stay on it.
 if(!Computer&&bBinderOffGlass){OpenBinder();return;}
 auto Paper=[Computer](const FString& T){return Computer?S47FreeformTerminal::Paper(T):S47Kit::Paper(T);};
 auto Plain=[Computer](const FString& T){return Computer?S47FreeformTerminal::Small(T):S47Kit::Small(T);};
 // What needs doing comes first; the record itself is only read.
 if(!ArchiveNote.IsEmpty()){Rows.Add(Paper(ArchiveNote));ArchiveNote.Empty();}
 const FJob* Waiting=CurrentJob()&&CurrentJob()->Stage==EJobStage::Packet?CurrentJob():Work.FindByPredicate([](const FJob& X){return X.Stage==EJobStage::Packet;});
 if(Waiting)
 {
  if(NearBinder())
  {
   Rows.Add(Plain(FString::Printf(TEXT("TO FILE / PACKET %s IN HAND"),*Waiting->Id)));
   Rows.Add(S47Kit::Action(TEXT("FILE PACKET IN THIS BINDER"),[this,Id=Waiting->Id]
   {
    if(RouteNext==0){const FJob* Asking=Work.FindByPredicate([&Id](const FJob& X){return X.Id==Id;});if(Asking&&OriginalAsks(*Asking)){AskOriginalRoute();return;}} // CASES-WARD-20261124
    const bool Filed=FilePacket();UE_LOG(LogTemp,Display,TEXT("S47: binder filing %s: %s"),*Id,Filed?TEXT("filed"):*Feedback);
    ArchiveNote=Filed?FString::Printf(TEXT("FILED / %s IN THE BINDER / CREDITED"),*Id):Feedback;
    OpenArchive(false);
   }));
  }
  else Rows.Add(Paper(FString::Printf(TEXT("TO FILE / PACKET %s WAITING / BINDER: RECORDS ROOM / THIS COPY READ ONLY"),*Waiting->Id)));
 }
 // CASES-OPS-20261109: the old three-family count ("READY TO COMPARE") had nothing to do here: it is gone. The cases are on CASE BOARD.
 if(const FString Gap=Predecessor?Predecessor->ArchiveLabel():FString();!Gap.IsEmpty())
 {
  const auto Open=[this]{if(Predecessor)Predecessor->OpenGap();};
  Rows.Add(Computer?S47FreeformTerminal::Button(Gap,Open):S47Kit::Button(Gap,Open));
 }
 // OPS-RECORDS-20261115 (Tom 15 November, d74 on the TV: «OPS findings må redesignes så den utnytter plassen bedre»): on the glass a
 // record is a row of DAY, TIME, PLACE, its title and its STATE (S47FreeformTerminal::RecordList), the list down to the foot of the
 // glass and the whole record beside it: where it was, the field source of that place and night, what kind of record it is and what
 // it can be set beside. TIME and PLACE are read out of the record's own words (S47Records); nothing new is kept. The paper page
 // (off the glass) is as before: Title, Tag and Detail.
 struct FEntry{FString Key,Title,Tag,Detail;int32 Day=0;FString Time,Place,State,Head,Body;TArray<FString> Facts;bool bNew=false;};
 TArray<FEntry> Tabs[5];
 const auto DayLine=[this](int32 D,const FString& Time){return D>0?FString::Printf(TEXT("DAY %d / %s%s"),D,*S47Game::DateLine(DateOfDay(D)),Time.IsEmpty()?TEXT(""):*(TEXT(" / ")+Time)):FString();};
 // FIX-20261110: the station's own files, as the duty officer releases them. Read only, nothing saved.
 int32 FilesHeld=0;
 for(int32 I=0;I<S47StationFiles::Count();++I)
 {
  const auto& F=S47StationFiles::Get(I);if(F.Day>Day()){++FilesHeld;continue;}
  FEntry E;E.Key=F.Key;E.Title=F.Title;E.Tag=FString::Printf(TEXT("RELEASED DAY %02d / READ ONLY"),F.Day);E.Detail=F.Text;E.Day=F.Day;
  E.bNew=!(I<32&&(StationFilesSeen&(1u<<I)));E.State=E.bNew?TEXT("NEW"):TEXT("READ");
  Tabs[4].Add(MoveTemp(E));
 }
 const auto& RunList=FS47Observing::Runs();
 for(const FJob& J:Work)if(J.bPrinted||!J.OriginalPage.IsEmpty())
 {
  const FString Control=J.bControl?FString::Printf(TEXT("INDEPENDENT CONTROL %s/8 s"),*S47Script::TapeSeconds(J.ControlAt,1,true)):J.bAnomaly&&!Specialized(J.Phenomenon)?FString(J.bAudioReviewed?TEXT("CHECKED ON TAPE"):TEXT("TAPE CHECK PENDING")):FString(TEXT("CONTROL NOT RECORDED"));
  const FString Mark=J.MarkStart>=0&&J.MarkEnd>J.MarkStart?FString::Printf(TEXT(" / MARK %s–%s s"),*S47Script::TapeSeconds(J.MarkStart,2),*S47Script::TapeSeconds(J.MarkEnd,2)):FString();
  const FString Conclusion=!J.bAnomaly?TEXT("ROUTINE RESULT"):!J.bAudioReviewed?TEXT("COMPARISON PENDING"):J.Phenomenon==TEXT("wrong_source")?TEXT("OFF-SOURCE RESPONSE"):J.Phenomenon==TEXT("time_disagreement")?TEXT("CLOCK DISAGREEMENT"):J.Phenomenon==TEXT("duplicate_print")?TEXT("DUPLICATE ORIGINAL"):TEXT("SOURCE UNRESOLVED");
  const FString Heard=KeptOf(&J)?S47SignalKept::Stretch(*KeptOf(&J),0.,KeptOf(&J)->Length):FString();
  FEntry E;E.Key=J.Id;E.Title=FString::Printf(TEXT("%s / ORIGINAL %s-original"),*J.Id,*J.Id);E.Tag=Conclusion+TEXT(" / ")+StageText(J.Stage);
  E.Detail=FString::Printf(TEXT("%s%s\n%s / %s%s"),*Control,*Mark,*Conclusion,*StageText(J.Stage),Heard.IsEmpty()?TEXT(""):*(TEXT("\nAS HEARD / ")+Heard));
  E.Day=J.Day;E.Time=J.bGenerated&&J.Card.SuggestedClock>=0?FS47FreeformCases::Clock(J.CaseTest<0?FS47FreeformJobs::ShownSuggested(J.Card):J.Card.SuggestedClock):FString(); // DAY-WORK-20261124
  E.Place=RunList.IsValidIndex(J.Source)?FString(RunList[J.Source].Source):FString();E.State=StageText(J.Stage);
  E.Head=TEXT("RETAINED ORIGINAL / ")+E.Title;
  E.Facts={DayLine(J.Day,E.Time),TEXT("SOURCE / ")+(E.Place.IsEmpty()?FString(TEXT("NOT RECORDED")):E.Place),TEXT("RESULT / ")+Conclusion,TEXT("STAGE / ")+StageText(J.Stage),
   TEXT("EVIDENCE / ORIGINAL CHART"),TEXT("USE / The station's own record of that source and evening: set a control, or a field record of the same night, beside it.")};
  E.Body=Control+Mark+(Heard.IsEmpty()?FString():TEXT("\nAS HEARD / ")+Heard);
  Tabs[0].Add(MoveTemp(E));
 }
 TArray<S47Records::FPlaceName> PlaceNames;if(EventPlaces)for(const FS47EventPlace& P:EventPlaces->All())PlaceNames.Add({P.Id,P.Title});
 TArray<FString> Keys;Findings.GetKeys(Keys);Keys.Sort([this](const FString& A,const FString& B){const int32 X=FindingDays.FindRef(A),Y=FindingDays.FindRef(B);return X!=Y?X>Y:A<B;});
 for(const FString& K:Keys)
 {
  if(FS47FreeformCases::IsCaseRecord(K))continue; // CASES-OPS-20261109: a case's own records are under CASES
  const bool Investigate=K.StartsWith(TEXT("extra_pulse"))||K.StartsWith(TEXT("feeder_fault"))||K.StartsWith(TEXT("wrong_source"))||K.StartsWith(TEXT("roof_steps"))||K.StartsWith(TEXT("observer"))||K.StartsWith(TEXT("peek-"))||K.StartsWith(TEXT("flood-room-"))||K.StartsWith(TEXT("door-visit-"))||K.StartsWith(TEXT("door-marks-"))||K.StartsWith(TEXT("landing_trace"))||K.StartsWith(TEXT("time_disagreement"))||K.StartsWith(TEXT("duplicate_print"))||K.StartsWith(TEXT("carrier_"));
  const FString Record=Findings.FindRef(K);const bool Bench=K.StartsWith(TEXT("service"))||K.StartsWith(TEXT("workshop"))||K.StartsWith(TEXT("donor"))||K.StartsWith(TEXT("feeder-repair"))||K.StartsWith(TEXT("sample"));
  const int32 FoundDay=FindingDays.FindRef(K);
  // The record's own first sentence names it; internal keys stay internal.
  int32 Stop=INDEX_NONE;Record.FindChar(TEXT('.'),Stop);FString Title=Stop>0?Record.Left(Stop):Record;if(Title.Len()>58)Title=Title.Left(55)+TEXT("...");
  const FString Still=TEXT("\nSTILL UNKNOWN / Whether this repeats under independent conditions.\nPOSSIBLE NEXT CHECK / Retain a later observation and its independent control; compare with this original.");
  FString Entry=FString::Printf(TEXT("DAY %d\nRETAINED RECORD / %s"),FoundDay,*Record);
  if(Investigate)Entry+=Still;
  FEntry E;E.Key=K;E.Title=S47Records::TitleOf(Record);E.Tag=FString::Printf(TEXT("DAY %d"),FoundDay);E.Detail=Entry;E.Day=FoundDay;E.Time=S47Records::TimeOf(Record);
  FString PlaceId,PlaceTitle;S47Records::PlaceOf(K,Record,PlaceNames,PlaceId,PlaceTitle,E.Place);
  FString Lead;
  for(int32 Line=0;Line<FS47FreeformCases::CaseCount&&Lead.IsEmpty();++Line)if(const auto* C=Cases.Get(Line);C&&C->bOpen&&C->Leads.Contains(K))Lead=FS47FreeformCases::Def(Line).Title;
  E.bNew=FoundDay==DayNumber;E.State=!Lead.IsEmpty()?TEXT("CASE LEAD"):E.bNew?TEXT("NEW"):TEXT("RETAINED");
  FString Use;const FString Kind=S47Records::EvidenceOf(K,Record,Use);
  E.Head=Bench?TEXT("RETAINED RECORD / BENCH"):TEXT("RETAINED RECORD");
  E.Facts.Add(DayLine(FoundDay,E.Time));
  if(!E.Place.IsEmpty())E.Facts.Add(TEXT("PLACE / ")+(PlaceTitle.IsEmpty()?E.Place:PlaceTitle));
  // FIELD-SOURCES-20261114 trinn 1: the field source of that place and night, by its place's name, and how much is linked to it
  if(!PlaceId.IsEmpty())for(const FS47FieldSources::FSource& S:FieldSources.All())if(S.Night==FoundDay&&S.Place==PlaceId)
  {
   int32 Linked=0;for(const FS47FieldSources::FLink& L:S.Links)Linked+=L.bRealised?1:0;
   E.Facts.Add(FString::Printf(TEXT("SOURCE / NIGHT %d / %s%s"),S.Night,*SourcePlaceTitle(S),Linked>0?*FString::Printf(TEXT(" / %d LINKED"),Linked):TEXT("")));
   break;
  }
  E.Facts.Add(TEXT("EVIDENCE / ")+Kind);E.Facts.Add(TEXT("USE / ")+Use);
  if(!Lead.IsEmpty())E.Facts.Add(TEXT("CASE LEAD / ")+Lead);
  E.Body=Record;if(Investigate)E.Body+=TEXT("\n")+Still;
  if(E.Title.IsEmpty())E.Title=Title;
  Tabs[Bench?2:1].Add(MoveTemp(E));
 }
 // CASES-OPS-20261109: the cases closed, one line each, the sheet and what came back under it.
 for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)if(const auto* C=Cases.Get(Line);C&&C->bOpen&&C->bConcluded)
 {
  const auto& D=FS47FreeformCases::Def(Line);
  const FString Tag=D.Mystery?(C->bReplied?FString::Printf(TEXT("FILED D%02d / REPLY IN"),C->ConcludeDay):FString::Printf(TEXT("FILED D%02d / REPLY 08:00"),C->ConcludeDay)):FString(TEXT("CONCLUDED"));
  FString Detail=FString::Printf(TEXT("CASE / %s / %s\n%s\n%s"),D.Title,*CaseKind(Line),*CaseNextLine(Line),*CaseSheetHead(Line));
  for(int32 T=0;T<FS47FreeformCases::TestCount;++T)if(C->Results[T].bDone)Detail+=FString::Printf(TEXT("\nTEST %d / %s / D%02d / %s"),T+1,*FString(D.Tests[T].Name).ToUpper(),C->Results[T].Day,*FS47FreeformCases::TestResultText(Line,T,C->Results[T].bPresent));
  if(const FString Reply=FindingText(FString::Printf(TEXT("case%d-reply"),Line+1));!Reply.IsEmpty())Detail+=TEXT("\n\n")+Reply;
  FEntry E;E.Key=FString::Printf(TEXT("case-%d"),Line);E.Title=FString(D.Title);E.Tag=Tag;E.Detail=Detail;E.Day=C->ConcludeDay;
  E.State=D.Mystery?FString(C->bReplied?TEXT("REPLY IN"):TEXT("REPLY 08:00")):FString(TEXT("CONCLUDED")); // the day is its own column
  E.Head=TEXT("CLOSED CASE");E.Facts={DayLine(C->ConcludeDay,FString())};E.Body=Detail;
  Tabs[3].Add(MoveTemp(E));
 }
 // OPS-RECORDS-20261115: the last night first, and within a night the latest first (08:00 opens a night, 07:59 closes it)
 for(int32 I=0;I<4;++I)Tabs[I].StableSort([](const FEntry& A,const FEntry& B){if(A.Day!=B.Day)return A.Day>B.Day;return S47Records::NightMinutes(A.Time)>S47Records::NightMinutes(B.Time);});
 Tabs[4].StableSort([](const FEntry& A,const FEntry& B){return A.Day>B.Day;});
 const bool bNoneRetained=Tabs[0].IsEmpty()&&Tabs[1].IsEmpty()&&Tabs[2].IsEmpty()&&Tabs[3].IsEmpty();
 const FString NoneYet=TEXT("NO RETAINED RECORDS YET. ORIGINALS, FIELD FINDINGS, SERVICE AND CLOSED CASES ARE INDEXED HERE AS THEY ARE RETAINED. PROCEDURE: THE SOP CARD AT THE TERMINAL.");
 TSharedPtr<SWidget> ListKeys;
 {
  ArchiveTab=FMath::Clamp(ArchiveTab,0,4);
  if(Tabs[ArchiveTab].IsEmpty())ArchiveTab=!Tabs[0].IsEmpty()?0:!Tabs[1].IsEmpty()?1:!Tabs[2].IsEmpty()?2:!Tabs[3].IsEmpty()?3:4;
  static const TCHAR* TabNames[]={TEXT("ORIGINALS"),TEXT("FIELD FINDINGS"),TEXT("SERVICE AND BENCH"),TEXT("CASES"),TEXT("STATION FILES")};
  static const TCHAR* GlassTabs[]={TEXT("ORIGINALS"),TEXT("FINDINGS"),TEXT("SERVICE"),TEXT("CASES"),TEXT("STATION")}; // five fit the glass
  const auto& List=Tabs[ArchiveTab];const FEntry* Pick=List.FindByPredicate([&](const FEntry& E){return E.Key==ArchivePick;});if(!Pick&&!List.IsEmpty())Pick=&List[0];
  // A file is longer than the glass: it is read a page at a time.
  TArray<FString> Pages;
  if(ArchiveTab==4&&Pick)
  {
   for(int32 I=0;I<S47StationFiles::Count()&&I<32;++I)if(Pick->Key==S47StationFiles::Get(I).Key)StationFilesSeen|=1u<<I;
   Pages=S47StationPages(Pick->Detail,Computer?54:68,Computer?24:30);
   ArchivePage=FMath::Clamp(ArchivePage,0,FMath::Max(0,Pages.Num()-1));
  }
  const FString Held=FilesHeld>0?FString::Printf(TEXT("%d MORE WITH THE DUTY OFFICER / RELEASED AT 08:00, NOT EVERY MORNING"),FilesHeld):FString(TEXT("ALL FILES RELEASED / READ ONLY"));
  if(Computer)
  {
   TArray<T::FNav> Bar;for(int32 I=0;I<5;++I)Bar.Add({FString::Printf(TEXT("%s %d"),GlassTabs[I],Tabs[I].Num()),I==ArchiveTab,[this,I]{ArchiveTab=I;ArchivePick.Empty();ArchivePage=0;OpenArchive(false);}});
   Rows.Add(T::Tabs(Bar));
   if(bNoneRetained)Rows.Add(T::Small(NoneYet));
   T::FRecordList L;TArray<FString> RowKeys;TArray<int32> Counts;for(int32 I=0;I<5;++I)Counts.Add(Tabs[I].Num());
   static const TCHAR* const ListHead[5][5]={
    {TEXT("DAY"),TEXT("TIME"),TEXT("SOURCE"),TEXT("ORIGINAL"),TEXT("STATE")},{TEXT("DAY"),TEXT("TIME"),TEXT("PLACE"),TEXT("RECORD"),TEXT("STATE")},
    {TEXT("DAY"),TEXT("TIME"),TEXT("PLACE"),TEXT("RECORD"),TEXT("STATE")},{TEXT("DAY"),TEXT("TIME"),TEXT("PLACE"),TEXT("CASE"),TEXT("STATE")},
    {TEXT("DAY"),TEXT("TIME"),TEXT("PLACE"),TEXT("STATION FILE"),TEXT("STATE")}};
   for(const TCHAR* H:ListHead[ArchiveTab])L.Head.Add(H);
   L.Widths={-3.f,-5.f,ArchiveTab==0?-12.f:-10.f,1.f,ArchiveTab==0?-12.f:ArchiveTab==3?-11.f:-9.f};
   for(const FEntry& E:List)
   {
    T::FRecordRow R;R.Key=E.Key;R.Cells={E.Day>0?FString::FromInt(E.Day):FString(),E.Time,E.Place,E.Title,E.State};R.Group=E.Day;R.bNew=E.bNew;
    R.Head=E.Head;R.Facts=E.Facts;R.Body=E.Body;
    if(&E==Pick)L.Selected=L.Rows.Num();
    RowKeys.Add(E.Key);L.Rows.Add(MoveTemp(R));
   }
   L.Empty=bNoneRetained?FString(TEXT("NOTHING RETAINED HERE YET.")):FString(TEXT("NOTHING UNDER THIS TAB YET."));
   L.OnTab=[this,Counts](int32 Dir)
   {
    for(int32 S=1;S<=5;++S){const int32 To=((ArchiveTab+Dir*S)%5+5)%5;if(Counts[To]>0){ArchiveTab=To;ArchivePick.Empty();ArchivePage=0;OpenArchive(false);return;}}
   };
   if(ArchiveTab==4)
   {
    // a file a page at a time, as before: the page in the panel, A turns it; another file is a new page 1
    L.OnPick=[this,RowKeys](int32 I){if(RowKeys.IsValidIndex(I)){ArchivePick=RowKeys[I];ArchivePage=0;OpenArchive(false);}};
    const FString Page=Pages.IsValidIndex(ArchivePage)?Pages[ArchivePage]:FString();const int32 PageCount=Pages.Num();
    const FString Tag=Pick?Pick->Tag:FString();
    if(PageCount>1){L.OnOpen=[this,PageCount](int32){ArchivePage=(ArchivePage+1)%PageCount;OpenArchive(false);};L.OpenLabel=TEXT("NEXT PAGE");}
    L.Detail=[this,Page,PageCount,Tag,Held](int32)->S47Kit::FW
    {
     TArray<S47Kit::FW> Sheet;Sheet.Add(T::Heading(Tag,22));Sheet.Add(T::Paper(Page));
     if(PageCount>1)
     {
      const FString Turn=FString::Printf(TEXT("PAGE %d OF %d / %s"),ArchivePage+1,PageCount,ArchivePage+1<PageCount?TEXT("NEXT PAGE"):TEXT("BACK TO PAGE 1"));
      Sheet.Add(T::Button(Turn,[this,PageCount]{ArchivePage=(ArchivePage+1)%PageCount;OpenArchive(false);},true));
     }
     Sheet.Add(T::Small(Held));
     return S47Kit::Col(Sheet);
    };
   }
   else L.OnPick=[this,RowKeys](int32 I){if(RowKeys.IsValidIndex(I))ArchivePick=RowKeys[I];};
   const S47Kit::FW Records=T::RecordList(L);ListKeys=Records;
   Rows.Add(Records);
  }
  else if(ArchiveTab==4)
  {
   TArray<S47Kit::FW> Sheet;Sheet.Add(Plain(Pages.IsValidIndex(ArchivePage)?Pages[ArchivePage]:FString()));
   if(Pages.Num()>1)
   {
    const FString Turn=FString::Printf(TEXT("PAGE %d OF %d / %s"),ArchivePage+1,Pages.Num(),ArchivePage+1<Pages.Num()?TEXT("NEXT PAGE"):TEXT("BACK TO PAGE 1"));
    const auto Next=[this,N=Pages.Num()]{ArchivePage=(ArchivePage+1)%N;OpenArchive(false);};
    Sheet.Add(S47Kit::Button(Turn,Next,true));
   }
   TArray<S47Kit::FW> Bar;for(int32 I=0;I<5;++I)Bar.Add(S47Kit::Choice(FString::Printf(TEXT("%s %d"),TabNames[I],Tabs[I].Num()),I==ArchiveTab,[this,I]{ArchiveTab=I;ArchivePick.Empty();ArchivePage=0;OpenArchive(false);}));
   Rows.Add(S47Kit::Row(Bar));
   TArray<S47Kit::FW> Left;for(const auto& E:List)Left.Add(S47Kit::Choice(E.Title,&E==Pick,[this,Key=E.Key]{ArchivePick=Key;ArchivePage=0;OpenArchive(false);}));
   Left.Add(S47Kit::Small(Held));if(bNoneRetained)Left.Add(S47Kit::Small(NoneYet));
   Rows.Add(SNew(SHorizontalBox)+SHorizontalBox::Slot().FillWidth(.36f).Padding(0,0,18,0)[S47Kit::Col(Left)]+SHorizontalBox::Slot().FillWidth(.64f)[S47Kit::Col(Sheet)]);
  }
  else
  {
   TSharedRef<SScrollBox> Scroll=SNew(SScrollBox);
   TArray<S47Kit::FW> Bar;for(int32 I=0;I<5;++I)Bar.Add(S47Kit::Choice(FString::Printf(TEXT("%s %d"),TabNames[I],Tabs[I].Num()),I==ArchiveTab,[this,I]{ArchiveTab=I;ArchivePick.Empty();ArchivePage=0;OpenArchive(false);}));
   Rows.Add(S47Kit::Row(Bar));
   for(const auto& E:List)Scroll->AddSlot()[S47Kit::Choice(E.Title,&E==Pick,[this,Key=E.Key]{ArchivePick=Key;OpenArchive(false);},false,E.Tag)];
   Rows.Add(SNew(SBox).HeightOverride(210).VAlign(VAlign_Top)[Scroll]);if(Pick)Rows.Add(Paper(Pick->Detail));
  }
 }
 if(Computer)OpenTerminal(3,TEXT("OPS / RECORDS"),OpsShell(3,S47Kit::Col(Rows)),false,ListKeys);
 else SetPanel(S47Kit::Shell(M->UI,TEXT("SARO / RECORDS"),S47Kit::Col(Rows),1000));
}
bool FS47FreeformSession::StationSealed()const
{
 if(!M||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->World||M->World->Area!=TEXT("saro"))return false;
 return !M->Web->IsDoorOpen(TEXT("doorSouth"))&&!M->Web->IsDoorOpen(TEXT("doorEast"))&&M->Web->Rect(TEXT("room.bounds")).Contains(M->Player->Pos);
}
bool FS47FreeformSession::CaseObserved(const FJob& J)const
{
 if(FS47FreeformCases::Def(J.CaseLine).Observable==FS47FreeformCases::EObservable::ExtraTicks)return !J.TraceTicks.IsEmpty();
 return FMath::Abs(J.ReceiverClock-J.ReferenceClock)>1.;
}
FString FS47FreeformSession::CasePrecondition(const FJob& J)const
{
 if(J.CaseTest<0)return FString();const auto* C=Cases.Get(J.CaseLine);if(!C)return FString();
 switch(CaseCondition(J.CaseLine,J.CaseTest))
 {
  case ECaseCondition::Generator:return Field&&Field->GeneratorRunning()?FString():FString(TEXT("BEHIND THE CONTROL ROOM: START THE FUELLED STANDBY GENERATOR; KEEP THE WHOLE CASE TEST RECORDING ON GENERATOR POWER, OFF THE MAINS"));
  case ECaseCondition::DoorsSealed:return StationSealed()?FString():FString(TEXT("SARO CONTROL ROOM: CLOSE THE SOUTH AND EAST OUTSIDE DOORS AND STAY INSIDE THROUGH THE WHOLE CASE TEST RECORDING"));
  case ECaseCondition::RelaySwap:return InventoryCount(TEXT("relay"))>0||J.Stage>EJobStage::Pointed?FString():FString(TEXT("CALICHE GAS STATION: BUY A RELAY FOR THE TIMING SWAP; PARTS STORAGE AT SARO HAS NONE"));
  default:return FString();
 }
}
void FS47FreeformSession::UnfitCaseRelay(const FJob& J)
{
 // CASETEST-20261109: StartAcquisition fits the spare; a recording stopped short (spoiled, taken, contact) gives it back, unused.
 if(J.CaseTest>=0&&!J.bCaseRecorded&&J.Stage==EJobStage::Integrating&&CaseCondition(J.CaseLine,J.CaseTest)==ECaseCondition::RelaySwap)AddItem(TEXT("relay"),1);
}
void FS47FreeformSession::SpoilCaseTest(FJob& J,const FString& Why)
{
 // CASETEST-20261109: a broken condition used to let the recording run on, register as INVALID and drop the plan. Now it stops at
 // once and the plan stays on the same job: put it right, START RECORDING again. TEST SPOILED stays on the row until then.
 UnfitCaseRelay(J);J.bCaseValid=false;J.Stage=EJobStage::Pointed;J.Elapsed=0;J.TraceTicks.Reset();Settle=0;bCrossRunning=false;
 Feedback=TEXT("TEST SPOILED: ")+Why+TEXT(" then press START RECORDING again for job ")+J.Id+TEXT(". The spoiled run counts for nothing; the test stays planned, no new plan needed.");Changed(Feedback);
}
int32 FS47FreeformSession::ContinueJob()const
{
 // CASETEST-20261109: a planned case test that can be recorded now (its window open, its condition met) comes before a routine job
 // not yet begun; work already under way keeps its place.
 const FJob* J=CurrentJob();
 const bool bBusy=J&&J->Stage>EJobStage::New&&J->Stage!=EJobStage::Filed&&!J->bDuplicateRejected&&!EveningGated(*J);
 if(!bBusy)
 {
  const int32 Case=Work.IndexOfByPredicate([this](const FJob& X)
  {
   const auto* C=Cases.Get(X.CaseLine);
   return X.CaseTest>=0&&!X.bCaseRecorded&&X.Stage<=EJobStage::Pointed&&C&&C->bOpen&&!C->bConcluded&&C->Planned==X.CaseTest&&C->PlannedJob==X.Id
    &&!EveningGated(X)&&CasePrecondition(X).IsEmpty();
  });
  if(Case!=INDEX_NONE)return Case;
 }
 if(J&&J->Stage!=EJobStage::Filed&&!J->bDuplicateRejected&&!EveningGated(*J))return Selected;
 return Work.IndexOfByPredicate([this](const FJob& X){return X.Stage!=EJobStage::Filed&&!X.bDuplicateRejected&&!EveningGated(X);});
}
namespace
{
 // CASES-OPS-20261109: how pressing a case's step is; 0: nothing to do or see.
 int32 CaseStepRank(FS47FreeformSession::ECaseStep S)
 {
  using E=FS47FreeformSession::ECaseStep;
  switch(S){case E::Conclude:return 6;case E::RunPlan:return 5;case E::File:return 4;case E::ChooseTest:return 3;case E::Gather:return 2;case E::AwaitReply:return 1;default:return 0;}
 }
}
int32 FS47FreeformSession::CaseAwaitingChoice()const
{
 // The star on CASE BOARD: only when there is something to do there (CaseStep), the most pressing first.
 int32 Best=-1,BestRank=0;
 for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)
 {
  const ECaseStep S=CaseStep(Line).Step;
  if(S!=ECaseStep::ChooseTest&&S!=ECaseStep::Conclude&&S!=ECaseStep::File)continue;
  if(const int32 R=CaseStepRank(S);R>BestRank){Best=Line;BestRank=R;}
 }
 return Best;
}
FS47FreeformSession::FCaseStep FS47FreeformSession::CaseStep(int32 Line)const
{
 FCaseStep S;const auto* C=Cases.Get(Line);if(!C||!C->bOpen)return S;
 const auto& D=FS47FreeformCases::Def(Line);const FString Title=D.Title;
 if(C->bConcluded)
 {
  if(D.Mystery&&!C->bReplied)
  {
   S.Step=ECaseStep::AwaitReply;S.Next=TEXT("TELEX (control room): THE REPLY ON ")+Title+TEXT(" COMES WITH THE MORNING, AT 08:00.");
   S.Card=TEXT("CASE // ")+Title+TEXT(": REPLY DUE 08:00.");S.Short=Title+TEXT(": REPLY DUE 08:00.");
  }
  // TELEX-20261109: in, and still on the machine: the step is to tear it off there.
  else if(OnTelex(FString::Printf(TEXT("freeform-case%d-%s"),Line+1,D.Mystery?TEXT("reply"):TEXT("records"))))
  {
   S.Step=ECaseStep::AwaitReply;S.Next=TEXT("TELEX (control room): THE REPLY ON ")+Title+TEXT(" IS IN. TEAR IT OFF AT THE TELEX.");
   S.Card=TEXT("TELEX // TEAR OFF THE REPLY ON ")+Title+TEXT(".");S.Short=Title+TEXT(": TEAR OFF THE REPLY AT THE TELEX.");
   S.Task=TEXT("CASE / ")+Title+TEXT(": tear off the reply at the telex in the control room");
  }
  return S;
 }
 // CASES-WARD-20261124: the board shut in week one (s47.loop.CasesFromWeek2); one question and its pieces (s47.loop.SimpleCases)
 if(CasesHeld())return S;
 // One explanation left: that is the step, whatever is still planned (an older save's plan; Plan refuses a new one).
 const int32 Left=Cases.Remaining(Line);
 // (a plan an older save made is run out first, and counts as a piece; with one explanation left there is nothing to run, and the
 // simple board has no conclusion to register or assessment to file: the question gathers like any other, review 24 Nov)
 if(Line==FS47FreeformCases::HiveFollowupLine||(SimpleCasesOn()&&(C->Planned<0||Left<=1)))return GatherStep(Line);
 if(C->Planned>=0&&Left>1)
 {
  const FString Test=CaseTestName(Line,C->Planned);
  S.Card=TEXT("CASE BOARD // FOLLOW THE PLAN FOR ")+Title+TEXT(".");
  if(PlannedFieldTest(Line)>=0){S.Step=ECaseStep::RunPlan;S.Next=FieldNextAction(Line);S.Task=S.Next;S.Short=Title+TEXT(": FIELD TEST, ")+Test.ToUpper()+TEXT(".");return S;}
  S.Task=TEXT("CASE / ")+Test+TEXT(": run job ")+C->PlannedJob;
  const FJob* J=Work.FindByPredicate([&](const FJob& X){return X.Id==C->PlannedJob&&X.CaseLine==Line&&X.CaseTest==C->Planned;});
  S.Step=ECaseStep::RunPlan;S.Short=Title+TEXT(": RUN THE PLANNED TEST.");
  S.Next=TEXT("OPS / DAILY WORK: RUN CASE TEST JOB ")+C->PlannedJob+TEXT(" (")+Test.ToUpper()+TEXT(") FOR ")+Title+TEXT(".");
  // CASETEST-20261109: a spoiled run says so, and that the same job is simply recorded again
  if(J&&!J->bCaseValid&&J->Stage<=EJobStage::Pointed){S.Next=TEXT("OPS / DAILY WORK: TEST SPOILED. RECORD CASE TEST JOB ")+C->PlannedJob+TEXT(" (")+Test.ToUpper()+TEXT(") AGAIN FOR ")+Title+TEXT("; NO NEW PLAN NEEDED.");S.Short=Title+TEXT(": TEST SPOILED, TAKE IT AGAIN.");}
  return S;
 }
 if(Left<=1&&!D.Mystery)
 {
  int32 Cause=-1;for(int32 I=0;I<FS47FreeformCases::CauseCount;++I)if(!Cases.Excluded(Line,I))Cause=I;
  S.Step=ECaseStep::Conclude;
  S.Next=TEXT("OPS / CASE BOARD: REGISTER THE SUPPORTED CONCLUSION FOR ")+Title+(Cause>=0?TEXT(": ")+FString(D.Causes[Cause]).ToUpper():FString())+TEXT(".");
  S.Card=TEXT("CASE BOARD // REGISTER THE CONCLUSION FOR ")+Title+TEXT(".");S.Short=Title+TEXT(": REGISTER THE CONCLUSION.");
  S.Task=TEXT("CASE / ")+Title+TEXT(": register the supported conclusion on the OPS case board");return S;
 }
 const bool bCold=Cases.TrailCold(Line,DayNumber);
 bool bTest=false;
 if(!bCold&&Left>1)for(int32 T=0;T<FS47FreeformCases::TestCount;++T)
  bTest|=!C->Results[T].bDone&&FS47FreeformCases::UnavailableReason(Line,T,HasKit(TEXT("logger2"))).IsEmpty()&&!(D.Tests[T].Access&&!Cases.HasAccess(D.Tests[T].Access));
 const FString Late=LateStep(Line,Findings);
 if(D.Mystery&&(Left<=1||(!bTest&&(Late.IsEmpty()||Late==TEXT("file your assessment")))))
 {
  S.Step=ECaseStep::File;
  S.Next=TEXT("OPS / CASE BOARD: FILE YOUR ASSESSMENT OF ")+Title+(bCold?TEXT(". THE TRAIL HAS GONE COLD."):TEXT("."));
  S.Card=TEXT("CASE BOARD // FILE YOUR ASSESSMENT OF ")+Title+TEXT(".");S.Short=Title+TEXT(": FILE YOUR ASSESSMENT.");
  S.Task=TEXT("CASE / ")+Title+TEXT(": file your assessment on the OPS case board");return S;
 }
 S.Step=ECaseStep::ChooseTest;
 if(!Late.IsEmpty())
 {
  S.Next=TEXT("OPS / CASE BOARD: ")+Title+TEXT(": ")+Late.ToUpper()+TEXT(".");S.Card=TEXT("CASE // ")+Title+TEXT(": ")+Late.ToUpper()+TEXT(".");
  S.Short=Title+TEXT(": LOOK AT THE OTHER PLACE, OR FILE.");S.Task=TEXT("CASE / ")+Title+TEXT(": ")+Late;
 }
 else if(D.Mystery)
 {
  S.Next=TEXT("OPS / CASE BOARD: CHOOSE A CONTROL OR FILE YOUR ASSESSMENT FOR ")+Title+TEXT(".");S.Card=TEXT("CASE BOARD // A CONTROL OR A FILING FOR ")+Title+TEXT(".");
  S.Short=Title+TEXT(": A CONTROL, OR FILE IT.");S.Task=TEXT("CASE / ")+Title+TEXT(": choose a control or file your assessment on the OPS case board");
 }
 else
 {
  S.Next=FString::Printf(TEXT("OPS / CASE BOARD: CHOOSE A TEST FOR %s. %d OF 3 EXPLANATIONS STILL POSSIBLE."),*Title,Left);S.Card=TEXT("CASE BOARD // CHOOSE A TEST FOR ")+Title+TEXT(".");
  S.Short=Title+TEXT(": CHOOSE A TEST.");S.Task=TEXT("CASE / ")+Title+TEXT(": choose a test on the OPS case board");
 }
 return S;
}
int32 FS47FreeformSession::UrgentCase(bool bActionOnly)const
{
 int32 Best=-1,BestRank=0;
 for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)
 {
  const int32 R=CaseStepRank(CaseStep(Line).Step);
  if(R<=0||(bActionOnly&&R<3))continue;
  if(R>BestRank){Best=Line;BestRank=R;}
 }
 return Best;
}
FString FS47FreeformSession::CaseRecordLine(const FString& Key)const
{
 if(!FS47FreeformCases::IsCaseRecord(Key))return FString();
 FString Rest;const int32 Case=FCString::Atoi(*Key.Mid(4));const int32 Line=Case-1;
 const auto* C=Cases.Get(Line);if(!C||!Key.Split(TEXT("-"),nullptr,&Rest))return FString();
 const auto& D=FS47FreeformCases::Def(Line);const FString Head=FString(D.Title)+TEXT(": "); // Tom 13 Nov: the title only, no case number (FS47NightLog::CaseLine knows both)
 if(Rest.StartsWith(TEXT("test")))
 {
  const int32 Test=FCString::Atoi(*Rest.Mid(4))-1;if(Test<0||Test>=FS47FreeformCases::TestCount||!C->Results[Test].bDone)return FString();
  TArray<FString> Out;for(int32 I=0;I<FS47FreeformCases::CauseCount;++I)if(FS47FreeformCases::PresentFor(Line,I,Test)!=C->Results[Test].bPresent)Out.Add(D.Causes[I]);
  return Head+FString(D.Tests[Test].Name).ToLower()+TEXT(" registered")+(Out.IsEmpty()?FString(TEXT(".")):TEXT("; rules out ")+JoinAnd(Out)+TEXT("."));
 }
 if(Rest==TEXT("conclusion"))
 {
  if(!C->bConcluded||C->Conclusion<0)return FString();
  return Head+(D.Mystery?TEXT("assessment filed, "):TEXT("conclusion registered, "))+FString(D.Causes[C->Conclusion]).ToLower()+TEXT(".");
 }
 if(Rest==TEXT("reply"))return Head+TEXT("the reply came in on the telex.");
 return FString();
}
// ---- CASES-OPS-20261109, step 4: the case sheet (OPS / CASE BOARD, the printed result sheet, RECORDS / CASES) ----------------------
FString FS47FreeformSession::CaseKind(int32 Line){return FS47FreeformCases::Def(Line).Mystery?TEXT("ASSESSMENT"):TEXT("TRIAL CASE");}
FString FS47FreeformSession::CaseClosesWhen(int32 Line)
{
 if(Line==FS47FreeformCases::HiveFollowupLine)return TEXT("FILE YOUR REPORT FROM THE RETAINED FIELD FINDING. RECEIPT BY TELEX AT 08:00.");
 // Tom, 9 November (DECISIONS): the two closing rules stay, and the sheet says which one holds: a trial case is answered at once, an
 // assessment the next morning.
 return FS47FreeformCases::Def(Line).Mystery?TEXT("CLOSES WHEN YOU FILE AN ASSESSMENT, ON ANY EVIDENCE. ANSWERED NEXT MORNING: REPLY BY TELEX 08:00.")
  :TEXT("CLOSES WHEN YOUR TESTS RULE OUT ALL BUT ONE. ANSWERED AT ONCE: RECORDS REPLY BY TELEX.");
}
FString FS47FreeformSession::CaseOnClose(int32 Line)const
{
 if(const auto* C=Cases.Get(Line);Line==FS47FreeformCases::HiveFollowupLine||(C&&C->bHive&&S47CaseHonest::On()))
  return TEXT("ON CLOSE: FILING RECEIPT AT 08:00 / DR. WARD REVIEWS THE REPORT ON MONDAY");
 // What closing it brings, as the code will do it (ConcludeCase, StepCaseReplies, SheriffTrust, FS47Predecessor::Count), and only
 // what does not give away the hidden cause: a reply's spare or call-out follows the cause, so it is said as what may come.
 const auto& D=FS47FreeformCases::Def(Line);TArray<FString> Parts;
 if(!D.Mystery){Parts.Add(TEXT("RECORDS REPLY AT ONCE"));if(Line==0)Parts.Add(TEXT("FIELD LOGGER ON LOAN"));}
 else
 {
  Parts.Add(TEXT("REPLY 08:00"));Parts.Add(FString::Printf(TEXT("A CALL-OUT MAY COST $%d"),int32(FS47FreeformCases::CallOutCharge)));
  if(Line==FS47FreeformCases::LostLine)Parts.Add(FString::Printf(TEXT("MAGNETOMETER $%d OFF"),LostHoursDiscount));
 }
 if(!DeputyOnRoute())Parts.Add(TEXT("COUNTY PATROL TAKES IN SARO"));
 else if(Line==1&&SheriffTrust()==1)Parts.Add(TEXT("MORE REGULAR COUNTY PATROLS"));
 if(Predecessor&&Predecessor->Live())Parts.Add(!D.Mystery||CaseSupported(Line)?TEXT("COUNTS IN DR. WARD'S REVIEW"):Line==FS47FreeformCases::LandLine?TEXT("ONE NIGHT: DR. WARD WILL NOT COUNT IT"):TEXT("ONE TRACE: DR. WARD WILL NOT COUNT IT"));
 return TEXT("ON CLOSE: ")+FString::Join(Parts,TEXT(" / "));
}
FString FS47FreeformSession::CaseSource(int32 Line)const
{
 const auto* C=Cases.Get(Line);if(!C||!C->bOpen)return FString();
 const auto& D=FS47FreeformCases::Def(Line);
 const TCHAR* From=Line<=1?TEXT("RETAINED ORIGINAL"):Line==FS47FreeformCases::LostLine?TEXT("LOST TIME"):D.Mystery?TEXT("FIELD TRACE"):TEXT("FIELD OBSERVATION");
 // The original's own clock (FS47FreeformCases::SetReference) when it differs from the opening.
 if(C->RefDay!=C->OpenDay||C->RefClock!=C->OpenClock)
  return FString::Printf(TEXT("SOURCE: %s, REC D%02d %s / OPENED D%02d %s"),From,C->RefDay,*FS47FreeformCases::Clock(C->RefClock),C->OpenDay,*FS47FreeformCases::Clock(C->OpenClock));
 return FString::Printf(TEXT("SOURCE: %s %s D%02d %s"),From,Line<=1?TEXT("/ REC AND OPENED"):TEXT("/ OPENED"),C->OpenDay,*FS47FreeformCases::Clock(C->OpenClock));
}
FString FS47FreeformSession::CaseStanding(int32 Line,int32 Cause)const
{
 const auto* C=Cases.Get(Line);if(!C||!C->bOpen||Cause<0||Cause>=FS47FreeformCases::CauseCount)return FString();
 const bool bMystery=FS47FreeformCases::Def(Line).Mystery!=nullptr;
 if(C->bConcluded&&C->Conclusion==Cause)return bMystery?TEXT("FILED AS YOUR ASSESSMENT"):TEXT("CONCLUDED / SUPPORTED BY YOUR TESTS");
 // The day of the first retained result that rules it out.
 int32 Day=0;
 for(int32 T=0;T<FS47FreeformCases::TestCount;++T)if(C->Results[T].bDone&&FS47FreeformCases::PresentFor(Line,Cause,T)!=C->Results[T].bPresent&&(Day==0||C->Results[T].Day<Day))Day=FMath::Max(1,C->Results[T].Day);
 if(Day>0&&Cases.Excluded(Line,Cause))return FString::Printf(TEXT("RULED OUT D%02d"),Day); // (the land's records may disagree)
 if(Cases.Excluded(Line,Cause))return Line==FS47FreeformCases::LandLine?TEXT("RULED OUT / SAME MINUTE ON ARRAY"):TEXT("RULED OUT / LOST TIME"); // the visitors' wind, after a taking or a room lit from outside; the land's animals and weather, after the same minute on the array (LOOP-3-20261109)
 if(C->bConcluded)return bMystery?TEXT("NOT FILED"):TEXT("RULED OUT");
 return TEXT("STILL POSSIBLE");
}
FString FS47FreeformSession::CaseNextLine(int32 Line)const
{
 const auto* C=Cases.Get(Line);if(!C||!C->bOpen)return FString();
 const auto& D=FS47FreeformCases::Def(Line);const FCaseStep S=CaseStep(Line);
 switch(S.Step)
 {
  case ECaseStep::Conclude:
  {
   int32 Cause=-1;for(int32 I=0;I<FS47FreeformCases::CauseCount;++I)if(!Cases.Excluded(Line,I))Cause=I;
   return TEXT("NEXT > CONCLUDE")+(Cause>=0?TEXT(": ")+FString(D.Causes[Cause]).ToUpper():FString());
  }
  case ECaseStep::File:
   if(HonestWaits(Line))return TEXT("NEXT > ")+S.Short;
   return FString(TEXT("NEXT > FILE YOUR ASSESSMENT"))+(Cases.TrailCold(Line,DayNumber)?TEXT(" / THE TRAIL IS COLD"):TEXT(""));
  case ECaseStep::ChooseTest:
  {
   const FString Late=LateStep(Line,Findings);
   if(!Late.IsEmpty())return TEXT("NEXT > ")+Late.ToUpper();
   return D.Mystery?FString(TEXT("NEXT > PLAN A CONTROL BELOW, OR FILE YOUR ASSESSMENT")):FString::Printf(TEXT("NEXT > PLAN A TEST BELOW / %d OF 3 STILL POSSIBLE"),Cases.Remaining(Line));
  }
  case ECaseStep::RunPlan:
   if(PlannedFieldTest(Line)>=0)return TEXT("NEXT > ")+FieldNextAction(Line).ToUpper();
   if(Work.ContainsByPredicate([&](const FJob& X){return X.Id==C->PlannedJob&&X.CaseLine==Line&&!X.bCaseValid&&X.Stage<=EJobStage::Pointed;})) // CASETEST-20261109
    return FString::Printf(TEXT("NEXT > TEST SPOILED: RECORD JOB %s (%s) AGAIN AT DAILY WORK, NO NEW PLAN"),*C->PlannedJob,*CaseTestName(Line,C->Planned).ToUpper());
   return FString::Printf(TEXT("NEXT > RUN JOB %s (%s) AT DAILY WORK"),*C->PlannedJob,*CaseTestName(Line,C->Planned).ToUpper());
  case ECaseStep::AwaitReply:return C->bReplied?FString(TEXT("NEXT > THE REPLY IS IN: TEAR IT OFF AT THE TELEX")):FString(TEXT("NEXT > THE REPLY COMES BY TELEX AT 08:00"));
  case ECaseStep::Gather:return TEXT("NEXT > ")+S.Short;
  default:break;
 }
 if(!C->bConcluded||C->Conclusion<0)return FString();
 const FString Cause=FString(D.Causes[C->Conclusion]).ToUpper();
 if(D.Mystery)return FString::Printf(TEXT("CLOSED D%02d / FILED: %s%s"),C->ConcludeDay,*Cause,C->bReplied?TEXT(" / REPLY RECEIVED"):TEXT(""));
 return TEXT("CLOSED / CONCLUDED: ")+Cause;
}
FString FS47FreeformSession::CaseSheetHead(int32 Line,int32 MarkTest)const
{
 const auto* C=Cases.Get(Line);if(!C||!C->bOpen)return FString();
 const auto& D=FS47FreeformCases::Def(Line);
 TArray<FString> Out={CaseKind(Line)+TEXT(" / ")+CaseClosesWhen(Line)};
 if(!C->bConcluded)Out.Add(CaseOnClose(Line));
 Out.Add(CaseSource(Line));
 static const TCHAR* const Letter[FS47FreeformCases::CauseCount]={TEXT("A"),TEXT("B"),TEXT("C")};
 for(int32 I=0;I<FS47FreeformCases::CauseCount;++I)
 {
  // The explanation the marked test ruled out (a result sheet just collected) says so.
  const bool bFell=MarkTest>=0&&MarkTest<FS47FreeformCases::TestCount&&C->Results[MarkTest].bDone&&FS47FreeformCases::PresentFor(Line,I,MarkTest)!=C->Results[MarkTest].bPresent&&Cases.Excluded(Line,I);
  Out.Add(FString::Printf(TEXT(" %s  %-26s %s%s"),Letter[I],*FString(D.Causes[I]).ToUpper().Left(26),*CaseStanding(Line,I),bFell?TEXT("  << THIS RESULT"):TEXT("")));
 }
 return FString::Join(Out,TEXT("\n"));
}
void FS47FreeformSession::QueueResultSheet(int32 Line,int32 Test,const FString& Job)
{
 const auto* C=Cases.Get(Line);if(!C||Test<0||Test>=FS47FreeformCases::TestCount||!C->Results[Test].bDone||CaseSheets.Num()>=8)return;
 const auto& D=FS47FreeformCases::Def(Line);const bool bPresent=C->Results[Test].bPresent;
 int32 Fell=0;for(int32 I=0;I<FS47FreeformCases::CauseCount;++I)Fell+=FS47FreeformCases::PresentFor(Line,I,Test)!=bPresent&&Cases.Excluded(Line,I)?1:0;
 FResultSheet Sh;Sh.Line=Line;Sh.Test=Test;Sh.Day=FMath::Max(1,DayNumber);Sh.Job=Job;
 Sh.Stamp=Fell>0?FString::Printf(TEXT("RULED OUT / D%02d"),Sh.Day):FString(TEXT("STILL POSSIBLE"));
 // The sheet as the case stands the moment the result is in; printed later, it does not change.
 Sh.Page=FString::Printf(TEXT("SARO OPS V4.2  CASE TEST RESULT  %s %s\nCASE / %s\nTEST %d / %s%s\nRESULT / %s\nPREDICTION / %s\n\n%s\n\n%s\n\n%s"),
  *TerminalDate(WorldClock),*FS47FreeformCases::Clock(FMath::Fmod(WorldClock,86400.)),D.Title,Test+1,*FString(D.Tests[Test].Name).ToUpper(),Job.IsEmpty()?TEXT(""):*(TEXT(" / ")+Job),
  *FS47FreeformCases::TestResultText(Line,Test,bPresent),*FS47FreeformCases::Prediction(Line,Test),*CaseSheetHead(Line,Test),*CaseNextLine(Line),*Sh.Stamp);
 CaseSheets.Add(Sh);
}
bool FS47FreeformSession::QueueBearingSlip(int32 Day,const FString& Line,const FString& Note,bool bAgain)
{
 if(Line.IsEmpty()||CaseSheets.Num()>=8)return false;
 // D45-20261110 (Tom: "bearing slip er for rart skrevet"): plain words; Note says what a branch is and where the circle is (FS47Places::SlipNote)
 FResultSheet Sh;Sh.Day=FMath::Max(1,Day);Sh.Job=FString::Printf(TEXT("freeform-bearing-d%d%s"),Sh.Day,bAgain?TEXT("-again"):TEXT(""));Sh.Stamp=TEXT("CHECK BEFORE NOON");
 if(CaseSheets.ContainsByPredicate([&](const FResultSheet& X){return X.Job==Sh.Job;}))return false;
 Sh.Page=FString::Printf(TEXT("SARO OPS V4.2  BEARING SLIP  %s %s\n%s\n\nTHE ARRAY PICKED UP SOMETHING AWAY FROM WHERE THE DISHES WERE POINTED.\nIT GIVES A DIRECTION ONLY. IT DOES NOT SAY HOW FAR OUT IT IS OR WHAT IT IS.\n%s"),
  *TerminalDate(WorldClock),*FS47Places::SlipClock(WorldClock),*Line,*Note);
 CaseSheets.Add(Sh);Changed();return true;
}
bool FS47FreeformSession::CollectResultSheet()
{
 if(CaseSheets.IsEmpty()||CaseSheets[0].Feed<PrinterSeconds)return false;
 const FResultSheet Sh=CaseSheets[0];CaseSheets.RemoveAt(0);
 if(IsBearingSlip(Sh))
 {
  // LOOP-1-20261109: the slip off the printer is a paper in the notebook; no case board to open on.
  FS47Doc Doc;Doc.Id=Sh.Job;Doc.Title=FString::Printf(TEXT("Bearing slip, D%02d"),Sh.Day);Doc.Kind=TEXT("printout");Doc.Stamp=Sh.Stamp;Doc.Page=Sh.Page;Doc.Transcript=Sh.Page;
  StopPrinterFeedback();StepPrinter(0);
  if(M&&M->Audio)M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.45f});
  if(M&&M->Story)M->Story->AddDoc(Doc);
  if(M&&M->UI)M->UI->Document(Doc);
  const FString Due=Places?Places->SlipDue(WorldClock):FString(); // R8D-20261117: "by noon tomorrow" for a slip of the afternoon
  Feedback=FString::Printf(TEXT("BEARING SLIP: a new circle on your map (%s). Drive out and look %s."),*S47Keys::MapSaid(),Due.IsEmpty()?TEXT("before noon"):*Due);Changed(Feedback);return true; // D45-20261110
 }
 FS47Doc Doc;Doc.Id=FString::Printf(TEXT("freeform-case%d-sheet%d-d%d"),Sh.Line+1,Sh.Test+1,Sh.Day);Doc.Title=FString::Printf(TEXT("Result sheet: %s, test %d"),FS47FreeformCases::Def(Sh.Line).Title,Sh.Test+1);
 Doc.Kind=TEXT("printout");Doc.Stamp=Sh.Stamp;Doc.Page=Sh.Page;Doc.Transcript=Sh.Page;
 // The next visit to OPS opens CASE BOARD on this case with the explanation that fell marked (Use, OpenCaseBoard).
 BoardLine=FreshLine=Sh.Line;FreshTest=Sh.Test;
 StopPrinterFeedback();StepPrinter(0);
 if(M&&M->Audio)M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.45f});
 if(M&&M->Story)M->Story->AddDoc(Doc);
 if(M&&M->UI)M->UI->Document(Doc);
 Feedback=FString::Printf(TEXT("%s: %s. OPS opens on the case board."),*Sh.Stamp,FS47FreeformCases::Def(Sh.Line).Title);Changed(Feedback);return true;
}
void FS47FreeformSession::IngestObservations()
{
 if(!Director)return;const auto& List=Director->Observations();
 if(IngestedObservations>List.Num())IngestedObservations=0;
 for(;IngestedObservations<List.Num();++IngestedObservations)
 {
  const auto& O=List[IngestedObservations];const int32 Line=FS47FreeformCases::LineForObservation(O.Event);if(Line<0)continue;
  const bool WasOpen=Cases.Get(Line)&&Cases.Get(Line)->bOpen;
  if(Cases.AddLead(Line,O.Id,O.Day,FMath::Fmod(O.Clock,86400.)))
  {
   if(!WasOpen){if(S47Feedback::TierOf(S47Feedback::EEvent::NewCase)==S47Feedback::ETier::Phase)TierSound(S47Feedback::ETier::Phase,true);Changed(CaseNewsLine(Line,TEXT("New case opened: ")+FString(FS47FreeformCases::Def(Line).Title)+TEXT(". Retained observations are leads, not yet one cause. See the OPS case board.")));} // FEEL-TIERS-20261117: the hint, a phase
   else Changed();
   // CASES-WARD-20261124: what was seen or heard out there, where, is a piece brought to the question
   BringPiece(Line,O.Id,FString::Printf(TEXT("%s at %s, day %d."),!O.PhotoId.IsEmpty()?TEXT("A photograph"):O.bHeard?TEXT("Something heard"):TEXT("Something seen"),O.Place.IsEmpty()?TEXT("the station"):*O.Place,O.Day),PieceFromLand(Line,O.Id),
    O.PhotoId.IsEmpty()?S47PhotoLoop::GradeNone:ShotGrade(O.PhotoId)); // CASE-HONEST-20261203: the frame's grade weighs it
  }
 }
}
int32 FS47FreeformSession::PlannedFieldTest(int32 Line)const
{
 const auto* C=Cases.Get(Line);if(!C||!C->bOpen||C->bConcluded||C->Planned<0)return -1;
 return FS47FreeformCases::FieldCondition(CaseCondition(Line,C->Planned))?C->Planned:-1;
}
bool FS47FreeformSession::CaseTestWindow(int32 Line,double& Start,double& End) const
{
 const auto* C=Cases.Get(Line);if(!C||!C->bOpen||C->bConcluded||C->Planned<0)return false;
 const auto Kind=CaseCondition(Line,C->Planned);
 // Only the visitors' field controls have a dated window now: the repeat that had the other one is withdrawn (Tom, 13 November).
 return Kind==ECaseCondition::FieldWork&&Line==2&&CaseField&&CaseField->Window(Start,End);
}
FString FS47FreeformSession::CaseWindowText(int32 Line) const
{
 double Start=0,End=0;if(!CaseTestWindow(Line,Start,End))return FString();
 const auto Stamp=[](double At)
 {
  const int32 Day=FMath::Max(1,int32(FMath::FloorToDouble((At-8*3600.)/SecondsPerDay))+1);
  return FString::Printf(TEXT("SHIFT DAY %02d / %s%s"),Day,*FS47FreeformCases::Clock(At),FMath::Fmod(At,SecondsPerDay)<8*3600.?TEXT(" (after midnight)"):TEXT(""));
 };
 FString Text=TEXT("WINDOW / ")+Stamp(Start)+TEXT(" TO ")+Stamp(End);
 if(Line==2&&CaseField&&!CaseField->Prepared())Text+=TEXT("\nPREVIEW ONLY / Prepare physically first. The window must start at least two hours after preparation; late preparation moves it to the following night.");
 else Text+=WorldClock<Start?TEXT("\nSCHEDULED / Keep this window. Other work is available while you wait."):WorldClock<End?TEXT("\nOPEN NOW / Carry out the required action; waiting does not create a measurement."):TEXT("\nWINDOW ENDED / Inspect the retained field setup for the outcome.");
 return Text;
}
bool FS47FreeformSession::CaseWaitTarget(int32 Line,double& Target) const
{
 double Start=0,End=0;if(!CaseTestWindow(Line,Start,End))return false;
 if(Line==2&&CaseField&&!CaseField->Prepared())return false;
 Target=Start-5*60.;return Target>WorldClock+1.;
}
FString FS47FreeformSession::WaitConsequences(double Target,bool bStation) const
{
 const FStoryRest Planned=StoryRest(Target,bStation?ERest::Station:ERest::Field);
 if(Planned.Refusal)return FString(Planned.Refusal);
 if(Planned.WakeAt>=0)Target=Planned.WakeAt;
 const double Hours=FMath::Max(0.,Target-WorldClock)/3600.;
 const int32 Day=FMath::Max(1,int32(FMath::FloorToDouble((Target-8*3600.)/SecondsPerDay))+1);
 FString Text=FString::Printf(TEXT("WAIT %.2f HOURS / UNTIL SHIFT DAY %02d, %s\nNo observing, listening, printing or physical test work is performed during this interval. Unfinished work and original records stay intact."),Hours,Day,*FS47FreeformCases::Clock(Target));
 if(Planned.WakeAt>=0)Text+=TEXT("\nDale: I'll wake you.");
 if(Fatigue&&RulesLive())Text+=TEXT("\n")+Fatigue->BedLine(Target-WorldClock,FS47Fatigue::EBed::Station); // what kind of sleep it will be (M5 critic 3)
 const bool Recording=Work.ContainsByPredicate([](const FJob& J){return J.Stage==EJobStage::Integrating||(J.bControl&&J.ControlAt<8);});
 if(Recording)Text+=TEXT("\nBLOCKED / Finish the active observation or internal control before waiting.");
 const FString Block=Director?Director->RestBlock():FString();
 if(!Block.IsEmpty())Text+=TEXT("\nBLOCKED / ")+Block;
 else if(Director&&Director->Busy())Text+=TEXT("\nOUTSIDE / Whatever is going on now will be over by then.");
 if(RulesLive()&&Tutorial==0)Text+=FString::Printf(TEXT("\nSTANDBY / Mains and heating with nobody on shift: $%d. Waived if the budget is short."),StandbyFor(Target-WorldClock));
 if(Field)
 {
  const bool Generator=Field->GeneratorRunning();
  const double Burn=Field->GeneratorBurn(),Use=FMath::Min(Hours*Burn,Field->GeneratorHours()); // PT159-GEN-IDLE-20261121: idling on the mains it burns less
  Text+=Generator?FString::Printf(TEXT("\nGENERATOR / Running%s, %.2f hours left. Waiting uses %.2f hours of fuel%s."),Burn<1.?TEXT(" idle on the mains"):TEXT(""),Field->GeneratorHours(),Use,Hours*Burn>=Field->GeneratorHours()?TEXT(" and empties the tank"):TEXT("")):TEXT("\nGENERATOR / Stopped; no generator fuel is used.");
  Text+=PowerFault()?TEXT("\nMAINS / Fault remains. If backup fuel runs out, station power is lost."):TEXT("\nMAINS / Existing supply state is retained.");
  const auto& Logger=Field->FieldLogger();
  Text+=Logger.bRecording?FString::Printf(TEXT("\nFIELD LOGGER / Recording with %.2f battery hours left. The skipped interval is an explicit unsampled gap and consumes battery; it cannot count as a valid continuous comparison."),Logger.Battery/3600.):TEXT("\nFIELD LOGGER / Not recording; no field samples or tape coverage will be created.");
 }
 if(CaseField&&CaseField->Prepared())Text+=TEXT("\nFIELD TEST / A skipped observation window is not measured. Roof listening or gate monitoring cannot be completed by waiting.");
 return Text;
}
// N-30 (N-30-WAKE-SEEDED-20261205): the wake draws on resting are the save's, not FMath's. The key is the game seed, the night, a salt per
// draw and the 30-minute slot the rest starts in (floor(WorldClock/1800); WorldClock is saved), so a save, load and rest again a few seconds
// later gives the same wake, while resting at another hour draws anew. s47.rest.WakeSeeded 0: FMath::FRand as before.
static TAutoConsoleVariable<int32> CVarRestWakeSeeded(TEXT("s47.rest.WakeSeeded"),1,TEXT("N-30: the wake draws on resting (the big night's motel wake, the cot's roust, the night's own wake and its .85 gate) are seeded by the save, the night and the 30-minute slot the rest starts in, so a save and rest again gives the same wake; resting at another hour differs. Default 1; 0 = FMath::FRand."),ECVF_Default);
namespace S47RestWake
{
 constexpr uint32 SaltBigMotel=0x4e333042u,SaltRoust=0x4e333052u,SaltOwn=0x4e33304fu,SaltGate=0x4e333047u;
 constexpr double SlotS=1800.;
 static int64 SlotOf(double Clock){return FMath::IsFinite(Clock)?int64(FMath::FloorToDouble(Clock/SlotS)):0;}
 static float Draw(bool bSeeded,int32 Seed,int32 Night,double StartClock,uint32 Salt)
 {
  if(!bSeeded)return FMath::FRand();
  const int64 C=SlotOf(StartClock);
  const uint32 K=Salt^(uint32(C)*2654435761u)^(uint32(C>>32)*40503u);
  return S47NightTally::DrawWith(Seed,Night,K);
 }
 static bool SelfTest(TArray<FString>& Lines)
 {
  bool OK=true;auto Check=[&](bool B,const TCHAR* Name){OK&=B;Lines.Add(FString(B?TEXT("PASS "):TEXT("FAIL "))+Name);};
  const double T0=1800.*60+100.;
  const float A=Draw(true,470047,3,T0,SaltOwn),B=Draw(true,470047,3,T0,SaltOwn);
  Check(A==B&&A>=0.f&&A<1.f,TEXT("N30 wake: same save, night and rest slot give the same draw"));
  Check(Draw(true,470047,3,T0+7.,SaltOwn)==A,TEXT("N30 wake: a rest a few seconds later in the slot gives the same draw"));
  int32 Differ=0;for(int32 I=1;I<=8;++I){Differ+=Draw(true,470047,3,T0+I*3600.,SaltOwn)!=A;Differ+=Draw(true,470047+I,3,T0,SaltOwn)!=A;}
  Check(Differ>=14,TEXT("N30 wake: another hour, another seed give another draw"));
  Check(Draw(true,470047,3,T0,SaltRoust)!=A&&Draw(true,470047,3,T0,SaltGate)!=A,TEXT("N30 wake: each draw has its own salt"));
  return OK;
 }
}
bool FS47FreeformSession::WakeBefore(double Target,double& Out)
{
 bWokeForFloor=false;
 const double RestStart=WorldClock; // the slot the rest starts in keys the wake draws (S47RestWake)
 const auto RestDraw=[&](int32 Night,uint32 Salt){return S47RestWake::Draw(CVarRestWakeSeeded.GetValueOnGameThread()!=0,S47NightTally::Seed(JobSeed),Night,RestStart,Salt);};
 if(Tutorial>0||!Director||!FarmSite||!M||!M->Flow||(M->Flow->bDevRun&&!bTestWake&&!bTestRules))return false;
 // Behind a motel door nothing does, but the first big night (PT-BIGNIGHT-20261109, Tom): it wakes whoever sleeps anywhere on its
 // night, the motel too, so that it comes while the player is there (FS47Happenings::BigWakes, FS47MotelNight::BigWakeAt). On a cot
 // out on the land, on any night with anything abroad, it will.
 if(RestPlace==ERest::Motel)
 {
  if(!Happenings)return false;
  for(double Midnight=FMath::FloorToDouble(WorldClock/SecondsPerDay)*SecondsPerDay;Midnight<Target;Midnight+=SecondsPerDay)
  {
   const int32 Night=NightOf(Midnight);
   if(Night>=2&&Night!=WokenNight&&Happenings->BigWakes(Night))
   {
    const double At=FS47MotelNight::BigWakeAt(Midnight,Happenings->BigPlan().Hour,WorldClock,Target,RestDraw(Night,S47RestWake::SaltBigMotel));
    if(At>=0)
    {
     WokenNight=Night;RousedNight=Night;Out=At;
     UE_LOG(LogTemp,Display,TEXT("S47: a night at the motel is broken for the big night %d"),Night);
     return true;
    }
   }
   // FLOOR-MOTEL-20261117 (Tom: something noticed every night, the motel too): a night with nothing noticed yet is not slept through
   // here either, as at the station (FloorWakeAt), unless the motel's own night will wake the player before its morning (the door
   // handle, the car idling, the phone: FS47MotelNight::SleepUntil made this rest end at its hour, and AfterRest counts it). Once a
   // night; told as a wake before the night's own hour (AfterRest). The motel's own nights are otherwise left as they are.
   const bool bOwnWake=MotelNight&&FS47MotelNight::OwnWakeEndsRest(MotelNight->OwnWakes(Night),Target,Midnight);
   const double From=FloorWokeNight==Night||bOwnWake?-1.:Happenings->FloorWakeFrom(Night);
   const double FloorAt=FS47Happenings::FloorWakeAt(WorldClock,Target,Midnight,Night,From>=0,JobSeed,From);
   if(FloorAt>=0)
   {
    FloorWokeNight=Night;bWokeForFloor=true;Out=FloorAt;
    UE_LOG(LogTemp,Display,TEXT("S47: a night at the motel is broken for the night's floor, night %d, nothing noticed yet"),Night);
    return true;
   }
  }
  return false;
 }
 // Each night's own start, not a fixed two in the morning. A calm night wakes nobody: its dice are not even thrown.
 for(double Midnight=FMath::FloorToDouble(WorldClock/SecondsPerDay)*SecondsPerDay;Midnight<Target;Midnight+=SecondsPerDay)
 {
  const int32 Night=NightOf(Midnight);
  // FLOOR-SLEEP-20261117 (Tom: something noticed every night): a night with nothing noticed yet, which the floor would open for, is
  // not slept through. Where the night's own wake says no (the night before was broken, nothing drawn), the floor's hour does;
  // CALM-SLEEP-20261117 (Tom: «Rolige netter skal få være i fred»): never on a calm night (FS47Happenings::FloorWakeRule says no);
  // once a night, and only if nothing else wakes the player first.
  const double FloorFromH=FloorWokeNight==Night||!Happenings?-1.:Happenings->FloorWakeFrom(Night);
  const double FloorAt=FS47Happenings::FloorWakeAt(WorldClock,Target,Midnight,Night,FloorFromH>=0,JobSeed,FloorFromH);
  const auto FloorWake=[&]()
  {
   if(FloorAt<0)return false;
   FloorWokeNight=Night;WokenNight=Night;bWokeForFloor=true;Out=FloorAt;
   UE_LOG(LogTemp,Display,TEXT("S47: a rest is broken for the night's floor, night %d, nothing noticed yet"),Night);
   return true;
  };
  // DARK-OUT-20261117: a cot out on the land is in the county: their hours there start as much earlier as its full tier does.
  const double Two=Midnight+(RestPlace==ERest::Field?S47NightTiers::AwayStartHour(BodyStartHour(Night),Night)-24.:BodyStartHour(Night))*3600.;
  if(Two<=WorldClock){if(FloorWake())return true;continue;}
  if(Two>=Target){if(FloorWake())return true;break;}
  if(Night<2||Night==WokenNight||QuietNight(Night)){if(FloorWake())return true;continue;}
  if(RestPlace==ERest::Field)
  {
   // NEAR-CONTACT-20261117 (Tom, 17 November): the cot is roused only for a field visit that may come (FS47Rhythm::May): none while
   // the week's danger is 0 (days 1 to 4; the set roll would otherwise be kept for night 5), and before 22:00 only on a night drawn for it.
   double FieldFrom=Two;
   if(RulesLive()&&M&&M->Rhythm)
   {
    if(!(M->Rhythm->Data().Week(Night).Danger>0.f)){if(FloorWake())return true;continue;}
    if(!S47NightTiers::NearEarlyNight(JobSeed,Night))FieldFrom=FMath::Max(Two,Midnight+(S47NightTiers::NearFreeHour-24.)*3600.);
   }
   // Marked spent only when it wakes: a rest that ends before it (now later, from 22:00) leaves the night's roust for the next rest.
   const double Roust=FieldFrom+FMath::Lerp(60.f,900.f,RestDraw(Night,S47RestWake::SaltRoust));
   if(Roust>=Target){if(FloorWake())return true;continue;}
   WokenNight=Night;RousedNight=Night;Out=Roust;
   FarmSite->TestFieldRoll(0.f); // Whatever it was is still out here: the night's field draw is theirs.
   return true;
  }
  // The night's own dice, thrown here because the scheduler would have slept through them. Spent whatever they say.
  WokenNight=Night;
  // Never two nights running: a night that always ends the same way is no longer a night.
  if(RousedNight>0&&Night-RousedNight<=1){if(FloorWake())return true;continue;}
  const double Wake=Two+FMath::Lerp(300.f,3600.f,RestDraw(Night,S47RestWake::SaltOwn));
  const bool bDue=Director->DrawForNight(Night,Wake,CVarRestWakeSeeded.GetValueOnGameThread()!=0?RestDraw(Night,S47RestWake::SaltGate):-1.f)||FarmSite->WillStandAt(Two);
  if(!bDue){if(FloorWake())return true;continue;}
  Out=Wake;
  if(Out<Target){RousedNight=Night;return true;}
  if(FloorWake())return true;
 }
 return false;
}
bool FS47FreeformSession::BeatWakeBefore(double Target,double& Out,FString& OutId) const
{
 OutId.Empty();Out=-1;
 if(!S47Tension::WakeForBeatOn()||RestPlace!=ERest::Station||!Happenings||!M||!M->Flow||(M->Flow->bDevRun&&!bTestWake&&!bTestRules))return false;
 const double Beat=Happenings->MustFeelBetween(WorldClock,Target,OutId);
 if(Beat<0)return false;
 const int32 Night=NightOf(Beat);
 Out=S47Tension::BeatWakeAt(Beat,WorldClock,Target,BeatWakeNight==Night?BeatWakes:0);
 return Out>=0;
}
void FS47FreeformSession::StepBeatWake(double Dt)
{
 if(BeatMotorsLeft<0)return;
 BeatMotorsLeft-=Dt;
 if(BeatMotorsLeft<0&&M&&IsValid(M->Audio))M->Audio->StopMotors(TEXT("beatWake"));
}
bool FS47FreeformSession::WaitUntil(double Target)
{
 if(!bActive||bDead||bRecovering||!FMath::IsFinite(Target)||Target-WorldClock>2*SecondsPerDay)return false;
 if(Target<=WorldClock){Feedback=TEXT("That waiting time has already passed. Check the current window on CASE BOARD; no time was skipped.");Changed(Feedback);return false;}
 if(Held()&&!TerminalOnGlass())return false;
 // Only what is close or after the player stops this, and it says so. Lights in the distance do not.
 if(const FString Block=Director?Director->RestBlock():FString();!Block.IsEmpty()){Feedback=Block;Changed(Feedback);return false;}
 if(Work.ContainsByPredicate([](const FJob& J){return J.Stage==EJobStage::Integrating;})){Feedback=TEXT("A recording is running at the receiver. Let it finish before you wait.");Changed(Feedback);return false;}
 if(Work.ContainsByPredicate([](const FJob& J){return J.bControl&&J.ControlAt<8;})){Feedback=TEXT("A control is running at the receiver rack. Let it finish before you wait.");Changed(Feedback);return false;}
 const FStoryRest Planned=StoryRest(Target,RestPlace);
 if(Planned.Refusal){Feedback=Planned.Refusal;Changed(Feedback);return false;}
 if(Director)Director->EndForRest();
 // WAKE-FOR-BEAT-20261127: a beat the player must feel ends the rest a little before it, unless the night's own wakes come first (they
 // are asked up to it only, so nothing of a later night is spent)
 const bool bStory=Planned.WakeAt>=0;
 const double Until=bStory?Planned.WakeAt:Target;
 // N-82 (s47.body.WakeAtMinute): the night after a taking, a rest at the station or on the cot ends 150 game-seconds before the minute they were taken;
 // the night's own wakes and a beat that come earlier win (they are asked up to it only)
 const double EchoW=Aftermath.IsValid()&&Tutorial==0&&M&&M->Flow&&(!M->Flow->bDevRun||bTestWake||bTestRules)?S47SaroDisturbed::EchoWakeAt(Aftermath->EchoDue(),WorldClock,Until,RestPlace!=ERest::Motel):-1.;
 const double EchoLim=EchoW>=0?EchoW:Until;
 // N-86 (s47.body.SleepWalk): once per taking, a rest at the station through 02:30 to 04:00 of nights +1 to +3 (from week 2) ends at the
 // hall door. Never in a rest N-82's echo wake falls in (that one wins), only after half an hour asleep, and only when the room's prints
 // may be laid tonight (one thing of the room at a time: FS47SaroMoved). The night's own wakes and a beat that come earlier win, as for N-82.
 double WalkW=-1;
 if(S47SaroDisturbed::SleepWalkOn()&&EchoW<0&&RestPlace==ERest::Station&&Tutorial==0&&M&&M->Flow&&M->Player&&M->World&&M->World->Area==TEXT("saro")
  &&(bDevSleepWalk||!M->Flow->bDevRun||bTestWake||bTestRules)&&FS47SaroMoved::On()&&IndoorDread&&IndoorDread->Moved()&&IndoorDread->Moved()->PlacedKind()==FS47SaroMoved::EKind::None)
 {
  const int32 TakenN=Aftermath.IsValid()?Aftermath->TakenOn():0;
  for(double Midnight=FMath::FloorToDouble(WorldClock/SecondsPerDay)*SecondsPerDay;Midnight<EchoLim&&WalkW<0;Midnight+=SecondsPerDay)
  {
   const int32 Night=NightOf(Midnight+3*3600.);
   // (the F10 line: the same seeded minute, as if a taking had been the night before in week 2)
   const double At=bDevSleepWalk?S47SaroDisturbed::SleepWalkDue(S47NightTally::Seed(JobSeed),Night,Night-1,2,0):S47SaroDisturbed::SleepWalkDue(S47NightTally::Seed(JobSeed),Night,TakenN,FS47SaroMoved::WeekOf(Night),SleepWalkNight);
   if(At>=0&&Midnight+At>=WorldClock+S47SaroDisturbed::SleepWalkMinAsleepS&&Midnight+At<EchoLim)
   {
    // N-91 (s47.body.Budget): no room in the body's budget that night: the walk waits for a later night of the three (on the last it
    // comes whatever, without its words if need be)
    if(!bDevSleepWalk&&Aftermath.IsValid()&&!Aftermath->BodyMay(S47Body::EBeat::Walk,Midnight+At)&&S47Body::CanWait(S47Body::EBeat::Walk,TakenN,Night))
    {UE_LOG(LogTemp,Display,TEXT("S47: body budget: %s waits for a later night (night %d, %d told)"),S47Body::BeatName(S47Body::EBeat::Walk),Night,S47Dread30::Live().BodyOn(Night));}
    else WalkW=Midnight+At;
   }
  }
 }
 const double Lim=WalkW>=0?WalkW:EchoLim;
 double BeatAt=-1;FString BeatId;const bool bBeat=BeatWakeBefore(Lim,BeatAt,BeatId);
 double WokenAt=0;bool bWoken=WakeBefore(bBeat?BeatAt:Lim,WokenAt);
 const bool bForBeat=!bWoken&&bBeat;
 const bool bForEcho=!bWoken&&!bBeat&&EchoW>=0;
 const bool bForWalk=!bWoken&&!bBeat&&!bForEcho&&WalkW>=0;
 const bool bForStory=!bWoken&&!bBeat&&!bForEcho&&!bForWalk&&bStory;
 if(bForBeat||bForEcho||bForWalk||bForStory){bWoken=true;WokenAt=bForBeat?BeatAt:bForEcho?EchoW:bForWalk?WalkW:Planned.WakeAt;}
 // Standby: mains and heating with nobody on shift. What is not there is waived.
 int32 Standby=0;
 if(RulesLive()&&Tutorial==0&&RestPlace==ERest::Station){Standby=FMath::Min(Cash,StandbyFor((bWoken?WokenAt:Target)-WorldClock));Cash-=Standby;StandbyTotal+=Standby;LastStandby=Standby;LastStandbyClock=-1e9;} // the clock is set at the wake, below
 const double SleptFrom=WorldClock;
 S47SaroWallWatch::Mark(M,TEXT("before rest")); // WORLD-04 (N1110)
 FS47FieldTicker::BeforeClockSkip(M,*this,bWoken?WokenAt:Target);
 WorldClock=bWoken?WokenAt:Target;if(LastStandby>0&&LastStandbyClock<-1e8)LastStandbyClock=WorldClock;DayNumber=FMath::Max(1,int32(FMath::FloorToDouble((WorldClock-8*3600.)/SecondsPerDay))+1);AddDay(DayNumber);LapseUntakenCards();Settle=0;bAudioPlaying=false;
 // N-91 (s47.body.Budget): one told body beat a waking, the highest first: the echo's minute (N-82), then the sleepwalk, then the hair,
 // then the thin sleep's words, then the glimpse (each asks in that order, below)
 S47Body::WakeBegin(WorldClock);
 if(bForEcho&&Aftermath.IsValid())Aftermath->BodyTold(S47Body::EBeat::Wake,WorldClock,true);
 // FATIGUE-20261108: the rest was sleep, where it was had (a cot sleeps worst)
 // (N-91: in the echo's or the sleepwalk's waking the fatigue says nothing: that waking has its own words)
 // (N-91: with the budget after the hair, which ranks above the thin sleep's words, and before the glimpse, which ranks below them; the sums do not depend on the order)
 const bool bBudgetWake=S47Body::BudgetOn();
 const auto SleepFatigue=[&]{if(Fatigue)Fatigue->Slept(WorldClock-SleptFrom,RestPlace==ERest::Motel?FS47Fatigue::EBed::Motel:RestPlace==ERest::Field?FS47Fatigue::EBed::Cot:FS47Fatigue::EBed::Station,bBudgetWake&&(bForEcho||bForWalk));};
 if(!bBudgetWake)SleepFatigue();
 // N-86: up and to the hall door before the room's owed things are laid (the prints are this night's one); nothing moved: a plain broken rest
 const bool bWalk=bForWalk&&M&&M->Player&&SleepWalkTo(FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z),WorldClock);
 // N-91: the walk always happens once begun (the place, the lamp, the prints); its words only with room (on its last night it may lack it)
 const bool bWalkSaid=!bWalk||!Aftermath.IsValid()||Aftermath->BodyTell(S47Body::EBeat::Walk,WorldClock,true);
 if(IndoorDread)IndoorDread->Slept(WorldClock-SleptFrom,!bBudgetWake); // HORROR-IDEAS-20261106-10: what a taking left may come in the sleep (FS47TakenGlimpse)
 // N-91 (above): with the budget the waking asks in the doc's order: the hair (rank 4, just above), the thin sleep's words (7), the glimpse (8)
 if(bBudgetWake){SleepFatigue();if(IndoorDread)IndoorDread->SleptGlimpse(WorldClock-SleptFrom);}
 // PT160-DARK-20261121 (playtest d160: the lamp died at 22:43 on night 1 and was still dead in night 2's cut, after hours of rest at the
 // station): a rest of half an hour or more at the station with current leaves the lamp off and full, from the hall dresser's charger
  // N-33 (s47.dread.LampUsed): from week 2, the night of a visit or a taking or the next: someone had it in the night
 bool bLampUsed=false;
 if(!bWalk&&S47SaroDisturbed::LampUsedOn()&&RestPlace==ERest::Station&&WorldClock-SleptFrom>=1800&&HasPower()&&M&&M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bHave&&M->Night->Flashlight->bDrains)
 {
  const int32 RestNight=NightOf(SleptFrom);
  // the night of the visit or of the taking, either one by itself (a visit or a taking on this night or the one before)
  const int32 VisitN=Attention.IsValid()?Attention->LastVisitNightOf():0,TakenN=Aftermath.IsValid()?Aftermath->TakenOn():0;
  const int32 Near=(VisitN>=1&&(VisitN==RestNight||VisitN==RestNight-1))?VisitN:((TakenN>=1&&(TakenN==RestNight||TakenN==RestNight-1))?TakenN:0);
  bLampUsed=S47SaroDisturbed::LampUsedDue(S47NightTally::Seed(JobSeed),RestNight,Near,LampUsedLast,int32(SleptFrom/1800.));
  if(bLampUsed)
  {
   FS47Flashlight& Lamp=*M->Night->Flashlight;Lamp.SetBattery(S47SaroDisturbed::LampUsedLevel);Lamp.bOn=true;Lamp.bChargeLit=true;LampUsedLast=RestNight;
   UE_LOG(LogTemp,Display,TEXT("S47: dread: lamp used in the sleep (on, %.2f)"),S47SaroDisturbed::LampUsedLevel);
  }
 }
 if(!bLampUsed&&RestPlace==ERest::Station&&WorldClock-SleptFrom>=1800&&HasPower()&&M&&M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bHave&&M->Night->Flashlight->BatteryLevel()<1)
 {
  FS47Flashlight& Lamp=*M->Night->Flashlight;Lamp.bOn=false;Lamp.Charge(1);
  UE_LOG(LogTemp,Display,TEXT("S47: flashlight charged on the station's charger through a rest of %.0f min"),(WorldClock-SleptFrom)/60.);
  if(M->UI&&!bWalk)M->UI->Toast(TEXT("The flashlight sat on the hall dresser's charger while you rested: it is full again."),4); // (N-86: the door's words, not the charger's)
 }
 // Settle unsampled time before any save request, even while the confirmation
 // screen is still modal. No large Dt is passed through observing work.
 if(Field)Field->AdvanceUnobservedTo(WorldClock);
 if(CaseField)CaseField->AdvanceUnobservedTo(WorldClock);
 if(M&&M->Story)M->Story->SetClock(FMath::Fmod(WorldClock,SecondsPerDay));
 if(Tape&&RestPlace==ERest::Station)Tape->AfterSleep(SleptFrom,WorldClock); // SLEEP-TAPE-20261205 (N-35, s47.dread.SleepTape): the hall recorder ran while they slept
 if(M&&M->UI)M->UI->Close();
 S47SaroWallWatch::Mark(M,TEXT("after rest")); // WORLD-04 (N1110)
 // INTEG-FIX-20261201 (s47.spine.Weeks24): a rest away from SARO through night 16's window: the relay is taken now, the slip comes
 if(Attention.IsValid())Attention->SpineSabSkipped(SleptFrom,WorldClock);
 if(bWoken)
 {
  WakeClock=WorldClock;
  if(bForBeat)
  {
   // WAKE-FOR-BEAT-20261127: the drives grinding outside, through the wall; the beat itself plays live (its own motors take over)
   const int32 BeatNight=NightOf(WorldClock);
   if(BeatWakeNight!=BeatNight){BeatWakeNight=BeatNight;BeatWakes=0;}
   ++BeatWakes;
   if(Happenings)Happenings->NoteBeatWake(BeatNight);
   if(M&&IsValid(M->Audio)){M->Audio->StartMotors(TEXT("beatWake"),US47Audio::MotorScene*.7);BeatMotorsLeft=S47Tension::BeatMotorsS;}
   Feedback=S47Tension::BeatWakeToast();
   if(M&&M->UI)M->UI->Toast(Feedback,6);
   UE_LOG(LogTemp,Display,TEXT("S47: tension wake for beat %s, night %d, at clock %.0f (%d of %d tonight)"),*BeatId,BeatNight,WorldClock,BeatWakes,S47Tension::BeatWakesPerNight);
   Changed(Feedback);return true;
  }
  if(bForEcho)
  {
   Feedback=TEXT("Awake, all at once. Your heart is going.");
   if(M&&M->UI)M->UI->Toast(Feedback,6);
   const int32 EchoSecs=int32(FMath::Fmod(WorldClock,SecondsPerDay));
   UE_LOG(LogTemp,Display,TEXT("S47: body: woken at the minute (night %d, %02d:%02d)"),NightOf(WorldClock),EchoSecs/3600,((EchoSecs/60)%60)==47?48:(EchoSecs/60)%60);
   Changed(Feedback);return true;
  }
  if(bWalk)
  {
   Feedback=bWalkSaid?FString(TEXT("You are standing at the hall door. Your feet are cold, and you do not remember getting up.")):FString(); // N-91: without words
   if(M&&M->UI&&bWalkSaid)M->UI->Toast(Feedback,7);
   Changed(Feedback);return true;
  }
  if(bForStory)
  {
   Feedback=TEXT("Dale: Up. Check your next lead.");
   if(M&&M->UI)M->UI->Toast(Feedback,6);
   UE_LOG(LogTemp,Display,TEXT("S47: spine wake, night %d, at clock %.0f"),NightOf(WorldClock),WorldClock);
   Changed(Feedback);return true;
  }
  // A call on the set about the marks if there are marks, otherwise only a sound outside that ends the sleep. (At the motel only the
  // big night wakes anyone: no call about the farm's marks there.)
  const bool bCalled=RestPlace!=ERest::Motel&&FarmSite&&FarmSite->WakeCall();
  if(!bCalled&&M&&M->Audio&&M->Player)M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.45f,.Rate=.8f,.At=FVector(M->Player->Pos.X-6,M->Player->FloorY+2,M->Player->Pos.Z-9)});
  const int32 Secs=int32(FMath::Fmod(WorldClock,SecondsPerDay));
  Feedback=RestPlace==ERest::Field?FString::Printf(TEXT("%02d:%02d. Wide awake. Nothing by the truck that you can see."),Secs/3600,(Secs/60)%60):FString::Printf(TEXT("%02d:%02d. Something woke you. Wait again when you are ready to go on."),Secs/3600,(Secs/60)%60);
  // LOOP-DIRECTION-20261120: broken for the floor, the floor asks at once, and what comes names itself as what woke the player (FloorTrace)
  if(bWokeForFloor&&DirectionOn()&&RestPlace!=ERest::Field){FloorWakeNamedFrom=WorldClock;if(Happenings)Happenings->FloorTryNow();}
  UE_LOG(LogTemp,Display,TEXT("S47: rest broken at clock %.0f, day %d, call %d"),WorldClock,DayNumber,bCalled);
  Changed(Feedback);return true;
 }
 Feedback=(Standby>0?FString::Printf(TEXT("Waiting ended. Standby $%d. "),Standby):FString(TEXT("Waiting ended. ")))+TEXT("Unfinished work and originals are retained. ")+NextAction();Changed(Feedback);return true;
}
// N-86 (s47.body.SleepWalk): the player is put down inside SARO's visitor entrance, in the hall, facing out, the lamp off, and their own
// bare prints run from the door back toward where they lay (FS47SaroMoved::LayPrintsAt, the same prints as the room's, put back by the
// next evening). Only onto a known spot on the hall's side of the door (where the restroom visitor walks in, S47SaroToilet's InsideExit,
// or a step further in), inside the hall's own zones and clear of every collider: never through a wall, never into the door's leaf.
// The prints are laid first; if they cannot be (something else of the room stands tonight) nobody moves.
bool FS47FreeformSession::SleepWalkTo(const FVector& Bed,double Clock)
{
 FS47SaroMoved* Moved=IndoorDread?IndoorDread->Moved():nullptr;
 if(!Moved||!M||!M->Player||!M->Web||!M->World||M->World->Area!=TEXT("saro"))return false;
 AS47Web& W=*M->Web;
 const FVector2D DoorMid(-6.05,5.70); // the visitor entrance's leaf (scene metres), the restroom visitor's way in
 const double FloorY=M->Player->FloorY;
 const FS47Area Hall=W.Rect(TEXT("annex.zone.corridor")),Doorway=W.Rect(TEXT("annex.zone.exitDoor"));
 const auto Free=[&](const FVector2D& P,double R)
 {
  if(!Hall.Contains(P.X,P.Y)&&!Doorway.Contains(P.X,P.Y))return false; // inside the hall's own floor, never the yard
  for(const FS47Rect& C:W.Colliders())
  {
   if(!C.bEnabled||FloorY<C.MinY||FloorY>C.MaxY)continue;
   if(P.X+R>C.MinX&&P.X-R<C.MaxX&&P.Y+R>C.MinZ&&P.Y-R<C.MaxZ)return false;
  }
  return true;
 };
 const double Body=M->Player->Radius+.05;
 FVector2D Spot;bool bSpot=false;
 for(const double X:{-5.45,-5.15,-4.85})if(Free(FVector2D(X,5.70),Body)){Spot=FVector2D(X,5.70);bSpot=true;break;}
 if(!bSpot){UE_LOG(LogTemp,Display,TEXT("S47: body: no sleepwalk, no free spot inside the hall door (a plain broken rest)"));return false;}
 // the prints: back toward the bed if that way is open floor for the whole track, else straight in from the door; either way every
 // print of the track (and a step past the spot toward the door) is on the hall's floor and clear of colliders, the straight track
 // shortened until it is (no shorter than .8 m, enough for four prints: else no sleepwalk)
 const auto TrackFree=[&](const FVector2D& Dir,double Len){if(!Free(Spot-Dir*.15,.12))return false;for(double D=.1;D<=Len-.15+.01;D+=.1)if(!Free(Spot+Dir*D,.12))return false;return true;};
 FVector2D In=Spot-DoorMid;if(!In.Normalize())In=FVector2D(1,0);
 FVector2D ToBed(Bed.X-Spot.X,Bed.Z-Spot.Y);
 const bool bBedWay=ToBed.Normalize()&&TrackFree(ToBed,S47SaroDisturbed::SleepWalkPrintsM);
 double TrackM=S47SaroDisturbed::SleepWalkPrintsM;
 if(!bBedWay)while(TrackM>=.8&&!TrackFree(In,TrackM))TrackM-=.2;
 if(TrackM<.8){UE_LOG(LogTemp,Display,TEXT("S47: body: no sleepwalk, no free floor in the hall for the prints (a plain broken rest)"));return false;}
 const FVector2D Dir=bBedWay?ToBed:In;
 const FVector Seat(Spot.X,FloorY,Spot.Y);
 if(!Moved->LayPrintsAt(Seat,Seat+FVector(Dir.X,0,Dir.Y),TrackM,S47SaroDisturbed::SleepWalkPrints,FS47SaroMoved::ERoom::Corridor,true))
 {
  UE_LOG(LogTemp,Display,TEXT("S47: body: no sleepwalk, the room's prints could not be laid tonight (a plain broken rest)"));
  return false;
 }
 const FVector2D Out=DoorMid-Spot;
 M->Player->Place(Spot.X,Spot.Y,FMath::Atan2(-Out.X,-Out.Y));
 const double Pushed=FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),Spot);
 if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->bOn=false;
 const int32 Night=NightOf(Clock),Secs=int32(FMath::Fmod(Clock,SecondsPerDay));
 if(!bDevSleepWalk)SleepWalkNight=Night;
 bDevSleepWalk=false;
 UE_LOG(LogTemp,Display,TEXT("S47: body: sleepwalked to the hall door (night %d, %02d:%02d, prints %d, from the %s%s)"),Night,Secs/3600,((Secs/60)%60)==47?48:(Secs/60)%60,
  Moved->PrintCount(),bBedWay?TEXT("bed's way"):TEXT("door straight in"),Pushed>.05?TEXT(", nudged clear"):TEXT(""));
 M->RequestAutosave();
 return true;
}
void FS47FreeformSession::OpenWaitConfirmation(double Target)
{
 if(!M||!M->UI)return;
 TArray<S47Kit::FW> Rows;
 Rows.Add(SNew(SBox).HeightOverride(300)[SNew(SScrollBox)+SScrollBox::Slot()[T::Paper(WaitConsequences(Target))]]);
 if(!StoryRest(Target,ERest::Station).Refusal)Rows.Add(T::Button(TEXT("Wait until the stated time"),[this,Target]{if(!WaitUntil(Target))OpenOperations();},true));
 Rows.Add(T::Button(TEXT("Keep working / do not advance time"),[this]{OpenOperations();}));
 OpenTerminal(3,TEXT("OPS / CONFIRM WAIT"),OpsShell(0,S47Kit::Col(Rows)));
}

bool FS47FreeformSession::FocusFieldTest(int32 Line)
{return PlannedFieldTest(Line)>=0&&FocusFieldCase(Line);}
bool FS47FreeformSession::FocusFieldCase(int32 Line)
{
 const auto* C=Cases.Get(Line);if(!C||!C->bOpen||C->bConcluded||Tutorial>0||FS47FreeformCases::Def(Line).Observable!=FS47FreeformCases::EObservable::FieldTrace)return false;
 const FJob* J=CurrentJob();
 if(J&&(J->Stage==EJobStage::Integrating||(J->bControl&&J->ControlAt<8)))
 {Changed(TEXT("Finish the active recording or control before following the field case. The plan is retained."));return false;}
 FieldFocus=Line;bGuideFocus=false;bAudioPlaying=false;
 Changed(FieldNextAction(Line));return true;
}
FString FS47FreeformSession::FieldNextAction(int32 Line)const
{
 const int32 Test=PlannedFieldTest(Line);
 if(Test<0)return TEXT("OPS / CASE BOARD: READ THE FIELD RESULTS SO FAR AND PLAN THE NEXT CONTROL. A TEST LEFT HALF DONE SHOWS NOTHING EITHER WAY.");
 const FString Unavailable=FS47FreeformCases::UnavailableReason(Line,Test,HasKit(TEXT("logger2")));
 if(!Unavailable.IsEmpty())return Unavailable+TEXT(" Cancel this retained plan to choose another control.");
 if(Line==2&&CaseField){const FString Actual=CaseField->Objective();if(!Actual.IsEmpty())return Actual;}
 const auto& T=FS47FreeformCases::Def(Line).Tests[Test];
 // D48-20261110 (D46-24): the field map marks where to set the trip camera out
 FVector2D MarkRoad;FString MarkTitle;
 const bool bMarked=Line==FS47FreeformCases::LandLine&&Test==FS47FreeformCases::LandCamera&&TripCamera&&TripCamera->SetOutPlace(MarkRoad,MarkTitle);
 // PLAN-CHECK-5 / P3: a pointed-out control says where, why, and the hour to be out by
 if(const FString Pointed=S47PointOut::PlannedLine(*this);!Pointed.IsEmpty())return TEXT("FIELD TEST / ")+FString(T.Name).ToUpper()+TEXT(": ")+Pointed;
 return TEXT("FIELD TEST / ")+FString(T.Name).ToUpper()+TEXT(": ")+T.Instruction+(bMarked?TEXT(" Marked on your map."):TEXT(""));
}
// ---- LOOP-WHOLE-20261109, step 2: OUT ON THE LAND's controls, with the kit there is (FS47FreeformCases::LandLine) -----------------
FString FS47FreeformSession::LandTestNeeds(int32 Line,int32 Test)const
{
 if(Line!=FS47FreeformCases::LandLine)return FString();
 if(Test==FS47FreeformCases::LandCamera&&!(Field&&Field->Workshop().IsBuilt(TEXT("trip_camera"))))return TEXT("the trip camera, built at the workshop on the east wing bench");
 if(Test==FS47FreeformCases::LandNeedle&&!HasKit(TEXT("magnetometer")))return TEXT("the survey magnetometer, a special order from the Western Surplus catalog at the mailbox");
 return FString();
}
void FS47FreeformSession::LandRecord(const FString& Id)
{
 constexpr int32 Line=FS47FreeformCases::LandLine;const int32 Test=PlannedFieldTest(Line);
 if(Test<0||FS47FreeformCases::IsCaseRecord(Id))return;
 const FString Text=Findings.FindRef(Id);
 if(Test==FS47FreeformCases::LandCamera)
 {
  // Read in the morning (FS47TripCamera::Collect keeps "tripcam_d<night>" while it still knows what it caught). Its frames are the
  // result, not the hidden cause: a light or a shape is yes, nothing or an animal is no. A night before the plan does not count.
  if(!Id.StartsWith(TEXT("tripcam_d")))return;
  const int32 Night=FCString::Atoi(*Id.Mid(9));const auto* C=Cases.Get(Line);
  const int32 Planned=C?FCString::Atoi(*C->PlannedJob.Mid(7)):0; // FIELD-D0012-...
  if(Night<Planned)return;
  const bool bSeen=TripCamera&&TripCamera->CaughtTonight()!=FS47TripCamera::ECatch::None;
  // T16-20: a blank roll only counts when the camera really stood watch; else the test is not answered (not valid), and may be set again.
  const bool bCovered=bSeen||!TripCamera||TripCamera->CoveredEnough();
  ReportFieldTest(Line,Test,bCovered,bSeen,Text);return;
 }
 if(Test==FS47FreeformCases::LandNeedle)
 {
  // A reading at a place out on the land (FS47Places: "place_<id>_needle", kept once, read every time): set against the survey sheet.
  if(!Id.StartsWith(TEXT("place_"))||!Id.EndsWith(TEXT("_needle"))||Id==TEXT("place_motel_needle"))return;
  // PLAN-CHECK-5 / P3 (s47.case.PointOut): a pointed-out control is answered at its place only; a reading elsewhere stays a record
  if(const FString Pointed=S47PointOut::PlannedPlace(*this);!Pointed.IsEmpty()&&!S47PointOut::Answers(Id,Pointed)){Changed(S47PointOut::ElsewhereLine(S47PointOut::TitleFor(Pointed)));return;}
  ReportFieldTest(Line,Test,true,FieldTestExpectsPresent(Line,Test),Text);
 }
}
bool FS47FreeformSession::SetCaseHunch(int32 Line,int32 Cause)
{
 if(!Cases.SetHunch(Line,Cause))return false;
 Changed(TEXT("Hunch noted. It's only a note for you: it doesn't count as a result and doesn't pay."),S47Feedback::TierOf(S47Feedback::EEvent::Hunch));return true; // D45-20261110: plain words
}
void FS47FreeformSession::ClearCompletedSelection()
{
 if(CurrentJob()&&CurrentJob()->Stage==EJobStage::Filed){Selected=-1;bAudioPlaying=false;AudioCursor=0;}
}
FString FS47FreeformSession::StationGoalLine()const
{
 if(!Field||!Field->ArrayWear().bActive)return FString();
 const auto* Next=Field->ArrayWear().NextBranch();if(!Next)return FString();
 const FString Missing=Field->BranchNeeds(*Next);
 FString Parts=(Next->Gives&&*Next->Gives?TEXT("GIVES ")+FString(Next->Gives).ToUpper()+TEXT(". "):FString())+(Missing.IsEmpty()?FString(TEXT("YOU HAVE THE PARTS.")):TEXT("NEEDS ")+Missing.ToUpper()+TEXT("."));
 // QUICK-REPAIR-20261124: a job in hand at its box says how far it is (the parts are spent as they go in)
 if(const FString InHand=S47ArrayWork::QuickRepair()?Field->BranchWorkLine(*Next):FString();!InHand.IsEmpty())Parts=TEXT("IN HAND: ")+InHand.ToUpper()+TEXT(". STAY AT THE BOX."); // LOOP-R4A-20261117: what it gives
 // M7-HUD-20261109: not out to the antennas in the small hours (Dale: "after two... be in the building")
 // D45-20261110: the live count (ArrayUpCount), and what this repair brings back
 if(GoalWaits(WorldClock))return FString::Printf(TEXT("STATION GOAL / ARRAY %d OF 27: THE %s AT ANTENNA %s (+%d ANTENNAS) WAITS FOR DAYLIGHT. %s"),ArrayUpCount(),Next->Title,Next->Junction,Next->Dishes.Num(),*Parts);
 return FString::Printf(TEXT("STATION GOAL / ARRAY %d OF 27: REPAIR THE %s AT ANTENNA %s (+%d ANTENNAS). %s"),ArrayUpCount(),Next->Title,Next->Junction,Next->Dishes.Num(),*Parts);
}
FString FS47FreeformSession::ServiceFaultLineOf(const FString& Dish,bool bKind,const FString& Reads)
{
 if(Dish.IsEmpty())return FString();
 if(bKind)return FString::Printf(TEXT("%s / Off remote, %s. Diagnose at ARRAY (left PC); the dish shows what failed. Fit the part and run the local out-and-back test."),*Dish,*Reads);
 return Dish+TEXT(" / Diagnose at ARRAY (left PC), replace the relay and run the local out-and-back test.");
}
FString FS47FreeformSession::ServiceFaultLine()const
{
 if(!Field||!Field->HasArrayFault())return FString();
 if(const FString Quick=Field->QuickTaskLine();!Quick.IsEmpty())return Quick; // QUICK-REPAIR-20261124: what, where, the part, the next step
 const FString Dish=Field->ServiceDishId();
 const bool bKind=S47ArrayWork::Faults()&&Field->ServiceFaultKind()!=S47ArrayWork::EFault::None;
 return ServiceFaultLineOf(Dish,bKind,bKind?Field->DishStatus(Dish):FString());
}
bool FS47FreeformSession::EveningGated(const FJob& J)const
{
 // From day two every card is the evening's, and one not begun by half past eleven waits for the next evening. Day one is the
 // first shift's. Once begun a card runs out whenever it was begun, and a case test keeps its own window.
 // DAY-WORK-WEEKS-20261203: a day survey of day 1 (s47.loop.DayWorkWeeks) opens at its own hour too, once the first shift's job is done
 // (review: during the first shift too, never the first shift's own job)
 const bool bWeeksSurvey=DaySurveyCard(J)&&FS47FreeformJobs::DayWorkWeeks()&&!TrainingCard(J);
 if(DayThreePair(J)&&J.Stage<=EJobStage::Pointed)return !ReferenceWindow(WorldClock,J.Id==NightReferenceId);
 if(!J.bGenerated||J.Stage!=EJobStage::New||(J.Day<2&&!DaySurveyCard(J))||J.CaseTest>=0||(Tutorial>0&&!bWeeksSurvey))return false;
 if(M&&M->Flow&&M->Flow->bDevRun&&!bTestEvening)return false;
 // LOOP-NIGHT-WATCH-20261113: on the shift's clock, so that the night watch's window (01:15 to 04:00) is one window after midnight
 const double Now=FS47FreeformJobs::ShiftClock(FMath::Fmod(WorldClock,SecondsPerDay));
 return Now<EveningUp(J)||Now>=ShutFor(J); // FIELD-SOURCES-20261114 trinn 2, LATE-CARD: held for field work, later
}
const FS47FreeformSession::FJob* FS47FreeformSession::NextEveningCard(double& Up)const
{
 // the midnight before the shift day began (08:00 to 08:00): its cards' times on the shift's clock count from there
 const FJob* Best=nullptr;Up=0;const double Base=FMath::FloorToDouble((WorldClock-8*3600.)/SecondsPerDay)*SecondsPerDay;
 for(const FJob& J:Work)if(EveningGated(J))
 {
  double At=Base+EveningUp(J);if(At<=WorldClock)At+=SecondsPerDay;
  if(!Best||At<Up){Best=&J;Up=At;}
 }
 return Best;
}
int32 FS47FreeformSession::CardsUp()const
{
 int32 Up=0;
 for(const FJob& J:Work)Up+=J.Stage!=EJobStage::Filed&&!J.bDuplicateRejected&&J.CaseTest<0&&!EveningGated(J)?1:0;
 return Up;
}
// ECON-TUNE21-20261121 (forslag, venter på Tom): one switch for the card base and the station's rising upkeep. 1 new, 0 the R3 numbers.
static TAutoConsoleVariable<int32> CVarEconTune21(TEXT("s47.econ.Tune21"),1,TEXT("ECON-TUNE21-20261121: the careful desk-only week lands near the $0 to $150 target (card base $4, the upkeep rising $25 to $70 on the weekly sheet). 1 on, 0 the R3 numbers."));
bool FS47FreeformSession::Tune21(){return CVarEconTune21.GetValueOnAnyThread()!=0;}
// LOOP-CASH-20261123: week one kept too much (the proof of 0.9.193: +$246 to night 7, +$164 after the first sheet). Two switches, see S47Freeform.h.
static TAutoConsoleVariable<int32> CVarCaseTestsUnpaid(TEXT("s47.econ.CaseTestsUnpaid"),1,TEXT("LOOP-CASH-20261123: 1 (default, Tom 24 Nov: week one inside $0-150): a case test is the case's own work and pays no card pay (its result, the first test's relay, the conclusion's access stand). 0: paid as a routine card (as approved 13 Nov)."));
static TAutoConsoleVariable<int32> CVarFirstSheet40(TEXT("s47.econ.FirstSheet40"),1,TEXT("LOOP-CASH-20261123: 1 (default, Tom 24 Nov: week one inside $0-150): the station's upkeep on the first weekly sheet is $40 (then $55, $70 from week three). 0: $25 (then $40, $55, $70, ECON-TUNE21 as approved 21 Nov). Only with s47.econ.Tune21 1."));
bool FS47FreeformSession::CaseTestsUnpaid(){return CVarCaseTestsUnpaid.GetValueOnAnyThread()!=0;}
int32 FS47FreeformSession::UpkeepFirst(){return CVarFirstSheet40.GetValueOnAnyThread()!=0?40:25;}
// LOOP-SIMPLE-20261124 (Tom 24 Nov: the loop is too advanced; ANALYSE-SPILLET-20261124 section 7, proposals 1, 2, 3 and 5). Each 0 = old.
static TAutoConsoleVariable<int32> CVarEvidenceLeads(TEXT("s47.econ.EvidenceLeads"),1,TEXT("LOOP-SIMPLE-20261124: 1 (default): field evidence leads the income: the field allowance is $120 a week, a photograph at a field source pays by its quality, a card's base is $1 less ($3 on its day). 0 = old ($60 allowance, flat source photographs, $4 base)."));
static TAutoConsoleVariable<int32> CVarDeckDecides(TEXT("s47.loop.DeckDecides"),1,TEXT("LOOP-SIMPLE-20261124: 1 (default): the reel deck decides odd or not; an odd take is kept with its 8 s reference by itself as it ends (no RETAIN TAKE on the receiver), and MARK IN/OUT + RETAIN at the deck registers it and prints the packet with the bearing. 0 = old (RETAIN TAKE on the receiver's RECORD tab first)."));
static TAutoConsoleVariable<int32> CVarAutoFile(TEXT("s47.loop.AutoFile"),1,TEXT("LOOP-SIMPLE-20261124: 1 (default): a routine card keeps its original by itself (no chart to collect at the printer) and is stamped filed in the binder when OPS registers it. Anomaly packets still come off the printer. 0 = old."));
static TAutoConsoleVariable<int32> CVarOneLineBill(TEXT("s47.econ.OneLineBill"),1,TEXT("LOOP-SIMPLE-20261124: 1 (default): the weekly sheet shows one upkeep line plus repairs, and there is no mid-week sheet; the sums charged are the same. 0 = old (the detailed lines and the day-5 sheet)."));
bool FS47FreeformSession::EvidenceLeads(){return CVarEvidenceLeads.GetValueOnAnyThread()!=0;}
bool FS47FreeformSession::DeckDecides(){return CVarDeckDecides.GetValueOnAnyThread()!=0;}
bool FS47FreeformSession::AutoFile(){return CVarAutoFile.GetValueOnAnyThread()!=0;}
static TAutoConsoleVariable<int32> CVarSlipTruth(TEXT("s47.econ.SlipTruth"),1,TEXT("PLAY-1127-C: 1 (default): the pay slip and the morning toast say what came off the cash (standby, supply credit) and what went to cash; the weekly review names the next FUTURE review day and says carried and written off plainly. 0 = old wording. The sums are the same either way."));
bool FS47FreeformSession::SlipTruth(){return CVarSlipTruth.GetValueOnAnyThread()!=0;}
FString FS47FreeformSession::SlipNetLine(int32 Pay,int32 Standby,int32 Held)
{
 // PLAY-1127-C: night 1 showed $43 and $7 but the cash rose $3: $4 standby (mains and heating, FS47FreeformSession::Wait) came off it. Said plainly.
 const int32 ToCash=FMath::Max(0,Pay-Held-Standby);
 FString T;
 if(Held>0)T+=FString::Printf(TEXT("$%d held against supply credit. "),Held);
 if(Standby>0)T+=FString::Printf(TEXT("$%d standby for mains and heating while you waited came off the cash. "),Standby);
 T+=FString::Printf(TEXT("$%d to cash."),ToCash);
 return T;
}
bool FS47FreeformSession::OneLineBill(){return CVarOneLineBill.GetValueOnAnyThread()!=0;}
FS47FreeformSession::FSwitchScope::FSwitchScope(const TCHAR* Name,int32 Value)
{
 Cv=IConsoleManager::Get().FindConsoleVariable(Name);
 S47CasesWard::HoldSet(Cv,Value,Was,WasFlags); // review 24 Nov: at the console's priority, so a console or command-line value cannot refuse it
}
FS47FreeformSession::FSwitchScope::~FSwitchScope(){S47CasesWard::HoldRestore(Cv,Was,WasFlags);}
void FS47FreeformSession::JourneyLadder()
{
 if(FParse::Param(FCommandLine::Get(),TEXT("S47LoopSimple")))return;
 static const TCHAR* const Names[]={TEXT("s47.loop.DeckDecides"),TEXT("s47.loop.AutoFile")};
 for(const TCHAR* Name:Names)if(IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(Name))Cv->Set(0,ECVF_SetByCode);
 UE_LOG(LogTemp,Display,TEXT("S47: journey test on the old ladder (s47.loop.DeckDecides 0, s47.loop.AutoFile 0; -S47LoopSimple keeps them on)"));
}
bool FS47FreeformSession::AutoFiles(const FJob& J)const
{
 return AutoFile()&&!J.bAnomaly&&J.CaseTest<0&&!TrainingCard(J)&&!InTutorial();
}
int32 FS47FreeformSession::JobPay(const FJob& J)const
{
 if(!RulesLive()||TrainingCard(J))return 20;
 if(J.CaseTest>=0&&CaseTestsUnpaid())return 0; // LOOP-CASH-20261123
 if(DaySurveyCard(J))return SurveyPayFor(J); // DAY-PAY-20261125: a day survey's flat pay; the three cards are paid as ever
 const int32 Pay=PayAfterDays(FMath::Max(0,DayNumber-J.Day))+JobBonus(J);
 // docked (the night the player was taken): half of it, never under the latest card's base
 return J.bDocked?FMath::Max(PayAfterDays(4),Pay/2):Pay;
}
bool FS47FreeformSession::DaySurveyCard(const FJob& J)
{
 return J.bGenerated&&J.CaseTest<0&&FS47FreeformJobs::DaySurveySlot(J.Slot);
}
int32 FS47FreeformSession::SurveyPaidInWeek(int32 Week,const FString& Except)const
{
 int32 Paid=0;
 for(const FJob& X:Work)if(X.bPaid&&X.Id!=Except&&DaySurveyCard(X)&&(FMath::Max(1,X.Day)-1)/7==Week)Paid+=FMath::Max(0,X.PaidAmount);
 return Paid;
}
int32 FS47FreeformSession::SurveyPayFor(const FJob& J)const
{
 // DAY-PAY-20261125 (Tom 25 Nov: «Full pay, small extras»): $1 while the card is in its two days (as the cards' full pay), $0 once it has
 // lapsed, never more (a docked one too); at most SurveyWeekCap a week from the day surveys (week one stays inside $0 to $150)
 if(J.bPaid)return FMath::Clamp(J.PaidAmount,0,FS47FreeformJobs::SurveyPay);
 if(DayNumber-J.Day>1)return 0;
 const int32 Left=FS47FreeformJobs::SurveyWeekCapNow()-SurveyPaidInWeek((FMath::Max(1,J.Day)-1)/7,J.Id); // DAY-WORK-WEEKS-20261203: $12 with the switch
 return FMath::Clamp(Left,0,FS47FreeformJobs::SurveyPay);
}
int32 FS47FreeformSession::JobBonus(const FJob& J,FString* Why,TArray<FString>* Parts)const
{
 if(Parts)Parts->Reset();
 if(!RulesLive()||TrainingCard(J)||DaySurveyCard(J)){if(Why)Why->Empty();return 0;} // DAY-PAY-20261125: a day survey's $1 is flat
 TArray<FString> For;int32 B=0;
 const auto Part=[Parts](int32 Amount,const TCHAR* What){if(Parts)Parts->Add(FString::Printf(TEXT("+$%d %s"),Amount,What));};
 if(DayNumber-J.Day<=1){B+=OnTimeBonus;For.Add(TEXT("being on time"));Part(OnTimeBonus,TEXT("on time"));}
 // a recording made with the newer sound (version 2) is judged by its quality; an older one has nothing to judge it by
 // LOOP-CAREFUL-PAYS-20261113 (→ M3, M2): only for a sky fix the operator made himself; one the assist pulled in earns none (CleanBonusFor)
 const bool bClean=J.Stage>=EJobStage::Recorded&&(J.RecordingSoundVersion<2||J.RecordingQuality>=CleanRecordQuality);
 if(bClean&&CleanBonusFor(J)){B+=CleanBonus;For.Add(TEXT("a clean recording"));Part(CleanBonus,TEXT("a clean recording"));}
 const bool bByAssist=bClean&&!CleanBonusFor(J);
 if(J.bAnomaly&&(J.bControl||J.bAudioReviewed)){B+=ControlBonus;For.Add(TEXT("checking the anomaly"));Part(ControlBonus,TEXT("checking the anomaly"));} // GAMEPLAY-LOOP-01: the reel check is the extra-tick take's
 if(const int32 Virgo=S47LoopLedger::VirgoPayFor(J.Slot,J.Source,J.CaseTest);Virgo>0){B+=Virgo;For.Add(TEXT("the Virgo A watch"));Part(Virgo,TEXT("the Virgo A watch"));} // LOOP-LEDGER-20261120: the night card's choice
 if(Why)*Why=B>0?FString::Printf(TEXT(" ($%d of it for %s%s)"),B,*JoinAnd(For),bByAssist?TEXT("; no clean bonus, the sky fix was by assist"):TEXT(""))
  :bByAssist?FString(TEXT(" (no bonus: late, and the sky fix was by assist)")):FString(TEXT(" (no bonus: late, and the recording does not read)"));
 return B;
}
int32 FS47FreeformSession::CardsTonight()const{return DeskNight==NightOf(WorldClock)?DeskCards:0;}
void FS47FreeformSession::DeskWork(const FJob& J)
{
 DeskLine.Empty();PaperLine.Empty();
 if(!RulesLive())return;
 // the card's time: from the start of the acquisition to now, as the night's clock has it (pointing and walking not counted)
 // (CRIT6-20261109: begun on an earlier night, or unknown, it has no minutes of its own: DeskText)
 const bool bKnown=J.ReferenceClock>0&&J.ReferenceClock<=WorldClock;
 const bool bEarlier=bKnown&&NightOf(J.ReferenceClock)!=NightOf(WorldClock);
 const int32 Minutes=bKnown?FMath::Clamp(int32((WorldClock-J.ReferenceClock)/60.),0,6000):0;
 if(DeskNight!=NightOf(WorldClock)){DeskNight=NightOf(WorldClock);DeskCards=0;DeskDayCards=0;}
 const int32 Tonight=++DeskCards;
 // DAY-WORK-MORE-20261125: a day survey is a short write-up of its own, and the evening's cards count their third card without them
 const bool bSurvey=J.bGenerated&&J.CaseTest<0&&FS47FreeformJobs::DaySurveySlot(J.Slot);if(bSurvey)++DeskDayCards;
 const bool bThird=!bSurvey&&Tonight-DeskDayCards>=3;
 const double Hours=(bThird?DeskHoursThirdCard:DeskHoursPerCard)+S47LoopLedger::VirgoHoursFor(J.Slot,J.Source,J.CaseTest); // LOOP-LEDGER-20261120: Virgo A is longer at the screen
 if(Fatigue)Fatigue->Desk(Hours);
 // ECON-FOLLOW-20261122 (s47.econ.FollowCardTime): the write-up at the desk takes its fixed time off the night's clock, besides the take
 // (the card's own minutes above are the take's); never the first shift's card. The hours left are said after it. Never past the next
 // 08:00: the day's turn adds its cards to Work, and J (and the caller's card) are Work's own.
 const double ToTurn=NightOf(WorldClock)*SecondsPerDay+8*3600.-WorldClock-1;
 const double Paper=FMath::Min(S47EconFollow::CardDeskSeconds(S47EconFollow::CardTime(),TrainingCard(J)||InTutorial()),FMath::Max(0.,ToTurn));
 if(Paper>0)SpendTime(Paper);
 const double Hour=FMath::Fmod(WorldClock,SecondsPerDay)/3600.;
 PaperLine=S47EconFollow::CardTimeLine(Paper,WorldClock);
 DeskLine=DeskText(bKnown,bEarlier,Minutes,Tonight,Hour,bThird)+PaperLine;
 UE_LOG(LogTemp,Display,TEXT("S47: card %s filed: %d min, %d tonight, desk %.2f h, write-up %.0f min"),*J.Id,Minutes,Tonight,Hours,Paper/60.);
}
int32 FS47FreeformSession::SideLeftThisWeek()const
{
 const int32 Week=(DayNumber-1)/7+1;return SideWeek==Week?FMath::Max(0,SideCapNow()-SidePaid):SideCapNow();
}
int32 FS47FreeformSession::EarnSide(int32 Amount,const TCHAR* Kind)
{
 if(Amount<=0)return 0;
 if(!RulesLive()){Earn(Amount);return Amount;}
 const int32 Week=(DayNumber-1)/7+1;
 if(SideWeek!=Week){SideWeek=Week;SidePaid=0;}
 const int32 Pay=FMath::Min(Amount,SideCapNow()-SidePaid);
 UE_LOG(LogTemp,Display,TEXT("S47: side money %s: $%d offered, $%d paid, $%d of $%d this week"),Kind?Kind:TEXT("?"),Amount,FMath::Max(0,Pay),SidePaid+FMath::Max(0,Pay),SideCapNow());
 if(Pay<=0)return 0;
 // LOOP-R2A-20261116: field money is counted as such (Dr. Ward's replies apart), and says what is left of the week's allowance
 SidePaid+=Pay;PayAs=Kind&&FCString::Strcmp(Kind,TEXT("sample to Dr. Ward"))==0?EPayAs::Ward:EPayAs::Field;Earn(Pay);PayAs=EPayAs::Desk;
 // ECON-R3-20261117: close work (EarnFieldFor) is said in the same toast
 if(SlipNote(FString::Printf(TEXT("$%d %s"),Pay,Kind?Kind:TEXT("field pay"))))return Pay; // LOOP-LEDGER-20261120: a line on the slip (close work its own)
 if(M&&M->UI)M->UI->Toast(FString::Printf(TEXT("Field pay $%d. "),Pay)+(CloseTail>0?FString::Printf(TEXT("+$%d close work. "),CloseTail):FString())+AllowanceLine(),4);
 return Pay;
}
int32 FS47FreeformSession::EarnOdd(int32 Amount,const TCHAR* Kind)
{
 // ECON-R3-20261117 (foreløpig): the town's small change, outside the field allowance, OddCap a day in all
 if(Amount<=0)return 0;
 if(!RulesLive()){Earn(Amount);return Amount;}
 if(OddDay!=DayNumber){OddDay=DayNumber;OddPaid=0;}
 const int32 Pay=FMath::Min(Amount,OddCap-OddPaid);
 UE_LOG(LogTemp,Display,TEXT("S47: small change %s: $%d offered, $%d paid, $%d of $%d today"),Kind?Kind:TEXT("?"),Amount,FMath::Max(0,Pay),OddPaid+FMath::Max(0,Pay),int32(OddCap));
 if(Pay<=0)return 0;
 OddPaid+=Pay;PayAs=EPayAs::Outside;Earn(Pay);PayAs=EPayAs::Desk;
 return Pay;
}
int32 FS47FreeformSession::TakenRepair(bool bTruck,int32 Week)
{
 // T16-POWER-20261124 (S47TakenBill.h): the light's repair, into the week's repairs under the approved cap; nothing is lost or taken away
 if(!S47TakenBill::On()||!RulesLive())return 0;
 const int32 Fee=FMath::Min(S47TakenBill::Fee(bTruck,Week),int32(RepairCap)-Repairs);
 if(Fee<=0){UE_LOG(LogTemp,Display,TEXT("S47: taken bill: the week's repairs are already at $%d"),Repairs);return 0;}
 Repairs+=Fee;TakenRep=FMath::Min(Repairs,TakenRep+Fee);
 TakenRepWhat=TakenRepWhat.IsEmpty()||TakenRepWhat==S47TakenBill::SheetWhat(bTruck)?FString(S47TakenBill::SheetWhat(bTruck)):FString(TEXT("TRUCK AND GEAR"));
 UE_LOG(LogTemp,Display,TEXT("S47: taken bill: %s, $%d on the sheet (%d due, %d of it from takings)"),S47TakenBill::SheetWhat(bTruck),Fee,Repairs,TakenRep);
 Changed();
 return Fee;
}
void FS47FreeformSession::BreakGear(const FString& What,int32 Fee)
{
 Fee=FMath::Clamp(Fee,0,int32(RepairCap));if(Fee<=0)return;
 Repairs=FMath::Min(int32(RepairCap),Repairs+Fee);
 RecordEvidence(FString::Printf(TEXT("broken-%s-d%d"),*What.Replace(TEXT(" "),TEXT("_")),DayNumber),FString::Printf(TEXT("Day %d: the %s gave out close to something out there. $%d for the repair goes on the next weekly sheet."),DayNumber,*What,Fee));
 UE_LOG(LogTemp,Display,TEXT("S47: gear broken near an event: %s, $%d on the sheet (%d due)"),*What,Fee,Repairs);
 Changed();
}
FString FS47FreeformSession::NextReviewText()const
{
 return FString::Printf(TEXT("DAY %d / $%d SO FAR"),SlipTruth()?NextFutureReviewDay():NextReviewDay(),ProjectedBill());
}
int32 FS47FreeformSession::ProjectedBill()const{return ReviewPowerNow()+ReviewFuel+WeekCosts(ReviewWeek+1).Total()+Carried;}
FString FS47FreeformSession::BillWarnText(int32 Bill,int32 InHand)
{
 if(SlipTruth())return FString::Printf(TEXT("Weekly sheet in two days: $%d due so far, $%d cash on hand. What cash does not cover is carried, up to $%d; anything over that is written off."),Bill,InHand,int32(ArrearsCap));
 return FString::Printf(TEXT("Weekly sheet in two days: $%d so far, $%d in the budget. What is short is carried, up to $%d."),Bill,InHand,int32(ArrearsCap));
}
FString FS47FreeformSession::UpkeepLine(int32 Week)
{
 if(!Tune21())return FString();
 return FString::Printf(TEXT("\nSTATION UPKEEP, WEEK %d: $%d (rises $15 a week, at most $70)"),Week,UpkeepRamp(Week));
}
FString FS47FreeformSession::OneLineSheet(int32 Week,int32 Upkeep,const FString& RepairLines,int32 Charges,int32 Before,int32 Paid,int32 CarriedOn,int32 Forgiven)
{
 return FString::Printf(TEXT("SARO OPERATIONS / WEEKLY REVIEW / WEEK %d\nSTATION UPKEEP: POWER, FUEL, TRUCK, FILM AND TAPE $%d%s\nTOTAL OF THIS WEEK'S CHARGES $%d\nCARRIED FROM LAST REVIEW $%d\nPAID FROM THE BUDGET $%d\nCARRIED TO THE NEXT REVIEW $%d%s\nWHAT IS CARRIED STAYS ON THIS SHEET. IT DOES NOT TOUCH THE REQUISITION AND NOTHING IS CUT OFF."),
  Week,FMath::Max(0,Upkeep),*RepairLines,Charges,Before,Paid,CarriedOn,*ForgivenLine(Forgiven));
}
FString FS47FreeformSession::ForgivenLine(int32 Forgiven)
{
 return Forgiven>0?FString::Printf(TEXT("\nWRITTEN OFF ABOVE THE $%d CARRY LIMIT $%d"),int32(ArrearsCap),Forgiven):FString();
}
bool FS47FreeformSession::StepBillWarning()
{
 if(!RulesLive()||Tutorial>0||BillWarnedDay==DayNumber)return false;
 // Not on top of the morning's new cards (08:00): half an hour into the day.
 if(FMath::Fmod(FMath::Max(0.,WorldClock-8*3600.),SecondsPerDay)<1800.)return false;
 BillWarnedDay=DayNumber;
 const int32 Bill=ProjectedBill();
 if(!BillWarnDue(DayNumber,NextReviewDay(),Bill,Cash))return false;
 if(M&&M->UI)M->UI->Toast(BillWarnText(Bill,Cash),6);
 UE_LOG(LogTemp,Display,TEXT("S47: weekly sheet warning on day %d: $%d so far, $%d in hand (review day %d)"),DayNumber,Bill,Cash,NextReviewDay());
 return true;
}
int32 FS47FreeformSession::WeekPrintsIn(const TArray<FS47AlbumShot>& Shots,int32 Week)
{
 const int32 First=(Week-1)*7+1,Last=Week*7;int32 N=0;
 for(const FS47AlbumShot& P:Shots)
 {
  if(P.LabStage!=3||P.bUnavailable)continue; // developed at the wet bench: the chemicals were used
  if(P.bTownDev&&S47LoopLedger::On())continue; // LOOP-LEDGER-20261120: the town lab's prints were paid at the counter ($3 a roll)
  if(P.bExtraFrame)continue; // HORROR-IDEAS-20261106-10: the frame nobody exposed (FS47TakenGlimpse) is never paid for
  const int32 On=FMath::Max(1,int32(FMath::FloorToDouble((P.Clock-8*3600.)/SecondsPerDay))+1);
  if(On>=First&&On<=Last)++N;
 }
 return N;
}
FString FS47FreeformSession::BenchChemicals(const TArray<FS47AlbumShot>& Shots,const FString& Id,int32 ReviewDay,bool bLive)
{
 if(!S47LoopLedger::On()||!bLive)return FString();
 const FS47AlbumShot* Shot=Shots.FindByPredicate([&Id](const FS47AlbumShot& S){return S.Id==Id;});
 if(!Shot||Shot->bTownDev||Shot->bExtraFrame||Shot->LabStage!=3)return FString(); // HORROR-IDEAS-20261106-10: nor the frame nobody exposed
 const int32 ShotDay=FMath::Max(1,int32(FMath::FloorToDouble((Shot->Clock-8*3600.)/SecondsPerDay))+1),ShotWeek=(ShotDay-1)/7+1;
 if(ShotWeek*7+1<ReviewDay)return FString(); // that week's sheet is already paid
 return S47LoopLedger::ChemicalsLine(WeekPrintsIn(Shots,ShotWeek));
}
FS47FreeformSession::FWeekCosts FS47FreeformSession::WeekCosts(int32 Week)const
{
 FWeekCosts X;
 if(!RulesLive()||Week<1)return X;
 const int32 First=(Week-1)*7+1,Last=Week*7;
 if(Care){X.Km=Care->WeekDriven()/1000.;X.Wear=WearFor(X.Km);}
 if(M&&M->Night&&M->Night->Album)X.Prints=WeekPrintsIn(M->Night->Album->Shots(),Week);
 X.Film=FMath::Min(FilmCap,X.Prints*FilmPerPrint);
 for(const FJob& J:Work)if(J.CaseTest<0&&J.Stage==EJobStage::Filed&&J.Day>=First&&J.Day<=Last&&J.RecordingSoundVersion>=2&&J.RecordingQuality<PoorRecordQuality)++X.Poor;
 X.Fee=FMath::Min(FeeCap,X.Poor*PoorRecordFee);
 if(Tape)for(const auto& T:Tape->Takes())if(T.Day>=First&&T.Day<=Last&&!T.bUnbidden)++X.Tapes; // SLEEP-TAPE-20261205: a take made while asleep is not one bought
 X.Tape=FMath::Min(TapeCap,X.Tapes*TapePerTake);
 X.Repairs=Repairs;
 return X;
}
int32 FS47FreeformSession::WeekPaid(int32 Week) const
{
 // PROOF-W4-20261125: the week's nights by their morning sheets; the last one's sheet is printed after the review, so its pay so far
 if(Week<1)return 0;
 int32 Sum=0;
 for(int32 N=(Week-1)*7+1;N<=Week*7;++N)Sum+=NightPay.Night==N?NightPay.Total():SheetPaid(FindingText(FString::Printf(TEXT("morning-sheet-%d"),N)));
 return Sum;
}
void FS47FreeformSession::StepWeeklyReview()
{
 if(!RulesLive()||Tutorial>0)return;
 const int32 Week=(DayNumber-1)/7;
 while(ReviewWeek<Week)
 {
  ++ReviewWeek;
  const FWeekCosts X=WeekCosts(ReviewWeek);
  const int32 TakenPart=FMath::Min(TakenRep,X.Repairs);const FString TakenWhat=TakenRepWhat; // T16-POWER-20261124
  // PROOF-W4-20261125 (s47.taken.RepairWaive): the lost hours' repairs signed off when the week's nights did not pay for the week
  const int32 WeekCharges=ReviewPowerFor(ReviewWeek,AvailableDishCount())+ReviewFuel+X.Total();
  const int32 Waive=S47TakenBill::Waived(S47TakenBill::WaiveOn()&&RulesLive(),TakenPart,WeekPaid(ReviewWeek),WeekCharges);
  const int32 Before=Carried,Bill=WeekCharges-Waive+Before;
  const int32 Paid=FMath::Min(Cash,Bill);
  Cash-=Paid;Carried=FMath::Min(ArrearsCap,Bill-Paid);
  const int32 Forgiven=Bill-Paid-Carried; // LOOP-R8B-20261117: named on the sheet, no longer dropped without a word
  if(Care)Care->WeekBilled();
  Repairs=0;TakenRep=0;TakenRepWhat.Empty();
  FString Running=FString::Printf(TEXT("\nTRUCK: TIRES, OIL AND WEAR, %.0f KM $%d\nFILM AND DARKROOM CHEMICALS, %d %s $%d"),X.Km,X.Wear,X.Prints,X.Prints==1?TEXT("PRINT"):TEXT("PRINTS"),X.Film);
  Running+=FString::Printf(TEXT("\nFIELD ALLOWANCE FROM THE UNIVERSITY, FIXED AT $%d A WEEK, NOT A DOLLAR MORE. RECEIVED $%d THIS WEEK"),SideCapNow(),SideWeek==ReviewWeek?SidePaid:0); // CHAIN-5-20261109
  if(X.Tapes>0)Running+=FString::Printf(TEXT("\nCASSETTES, %d %s $%d"),X.Tapes,X.Tapes==1?TEXT("TAKE"):TEXT("TAKES"),X.Tape);
  Running+=S47TakenBill::SheetLines(X.Repairs,TakenPart,TakenWhat); // T16-POWER-20261124: the lost hours' own line, the field's as before
  Running+=S47TakenBill::WaivedLine(Waive); // PROOF-W4-20261125
  if(X.Poor>0)Running+=FString::Printf(TEXT("\nDR. WARD: RE-CHECK OF %d %s NOBODY CAN READ $%d. TUNE BEFORE YOU RECORD."),X.Poor,X.Poor==1?TEXT("RECORDING"):TEXT("RECORDINGS"),X.Fee);
  // LOOP-SIMPLE-20261124 (s47.econ.OneLineBill): one upkeep line and the repairs; the same total, carry and payment as the old sheet
  if(OneLineBill())RecordEvidence(FString::Printf(TEXT("week-review-%d"),ReviewWeek),OneLineSheet(ReviewWeek,Bill-Before-X.Repairs+Waive,S47TakenBill::SheetLines(X.Repairs,TakenPart,TakenWhat)+S47TakenBill::WaivedLine(Waive),Bill-Before,Before,Paid,Carried,Forgiven)+(Predecessor?Predecessor->ReviewLine():FString()));
  else RecordEvidence(FString::Printf(TEXT("week-review-%d"),ReviewWeek),FString::Printf(TEXT("SARO OPERATIONS / WEEKLY REVIEW / WEEK %d\nCOUNTY LINE AND FAULT TARIFF, %d ANTENNAS OUT OF SERVICE AT $%d.%02d EACH, TOTAL $%d%s\nFUEL AND STORES ACCOUNT $%d%s\nTOTAL OF THIS WEEK'S CHARGES $%d%s\nCARRIED FROM LAST REVIEW $%d\nPAID FROM THE BUDGET $%d\nCARRIED TO THE NEXT REVIEW $%d%s\nWHAT IS CARRIED STAYS ON THIS SHEET. IT DOES NOT TOUCH THE REQUISITION AND NOTHING IS CUT OFF.%s"),ReviewWeek,27-AvailableDishCount(),UpkeepHalves(ReviewWeek)/2,UpkeepHalves(ReviewWeek)%2*50,ReviewPowerFor(ReviewWeek,AvailableDishCount())-UpkeepRamp(ReviewWeek),*UpkeepLine(ReviewWeek),ReviewFuel,*Running,Bill-Before,Tune21()&&ReviewWeek==1?*FString::Printf(TEXT("\nTHE STATION'S UPKEEP IS A LINE OF ITS OWN FROM THIS SHEET: IT STARTS AT $%d AND RISES $15 A WEEK, AT MOST $70, WHATEVER THE ARRAY DOES."),UpkeepRampFor(1,true)):TEXT(""),Before,Paid,Carried,*ForgivenLine(Forgiven),Predecessor?*Predecessor->ReviewLine():TEXT("")));
  // The statement comes by post as well (FS47Mail): the same figures, on paper.
  if(Mail)Mail->PostWeekStatement(ReviewWeek);
  // FEEL-TIERS-20261117: the first is a milestone; the rest a phase, the printer's sheet for a second and the pay stamp.
  // R8B-20261117: what the $80 carry limit wrote off is said, not dropped silently.
  {const bool bTruth=SlipTruth();
   // PLAY-1127-C: after a time skip the loop bills each missed week in turn; the next review is the next one still ahead, never one already past
   const int32 NextDay=bTruth?(Week+1)*7+1:NextReviewDay();
   const FString Owed=bTruth?FString::Printf(TEXT("%s%s"),Carried>0?*FString::Printf(TEXT(", $%d still owed, carried to the next sheet (most $%d)"),Carried,int32(ArrearsCap)):TEXT(""),Forgiven>0?*FString::Printf(TEXT(", $%d over the carry limit written off this sheet"),Forgiven):TEXT("")):FString::Printf(TEXT("%s%s"),Carried>0?*FString::Printf(TEXT(", $%d carried"),Carried):TEXT(""),Forgiven>0?*FString::Printf(TEXT(", $%d written off"),Forgiven):TEXT(""));
   const FString Said=FString::Printf(TEXT("Weekly review: $%d paid%s. Next one day %d."),Paid,*Owed,NextDay);
   if(ReviewWeek==1)Milestone(TEXT("FIRST WEEKLY REVIEW"),FString::Printf(TEXT("$%d paid%s"),Paid,*Owed),FString::Printf(TEXT("Next one day %d"),NextDay));
   else{if(M&&M->Audio){FS47Sound O{.Gain=.4f,.Dur=1.f};if(M->Web){const FVector P=M->Web->PropLocation(TEXT("printer"));if(!P.IsNearlyZero())O.At=S47Three::ToThree(P);}M->Audio->Sfx(TEXT("printer"),O);} /* LOOP-R7A-20261117: at the printer */ PaySoundAt=-1e9;PaySound();Changed(Said,S47Feedback::TierOf(S47Feedback::EEvent::WeekReview));}
   if(ReviewWeek==1)Changed();}
  UE_LOG(LogTemp,Display,TEXT("S47: weekly review %d: bill %d, paid %d, carried %d, written off %d, cash %d"),ReviewWeek,Bill,Paid,Carried,Forgiven,Cash);
  if(Waive>0)UE_LOG(LogTemp,Display,TEXT("S47: weekly review %d: the lost hours' repairs $%d signed off, the week's nights paid $%d against $%d (s47.taken.RepairWaive)"),ReviewWeek,Waive,WeekPaid(ReviewWeek),WeekCharges);
  S47WeekCurve::WeekTurns(M,*this,ReviewWeek+1); // WEEK-CURVE-20261122: Dr. Ward's telex at the turn into weeks 2 to 4 (s47.loop.WeekCurve)
 }
}
bool FS47FreeformSession::BillTow(int32 Fee)
{
 Fee=FMath::Max(0,Fee);
 // The county's bill follows by post (FS47Mail): what was charged, and how.
 if(Cash>=Fee){Cash-=Fee;if(Mail)Mail->PostTowBill(Fee,true);return true;}
 Carried=FMath::Min(int32(ArrearsCap),Carried+Fee);if(Mail)Mail->PostTowBill(Fee,false);return false;
}
bool FS47FreeformSession::CameraLeftOut()const{return Gear&&Gear->IsLeft(TEXT("camera"));}
FString FS47FreeformSession::TakenCosts(double SafeClock)
{
 if(!RulesLive())return FString();
 const int32 Then=NightOf(SafeClock);int32 Docked=0,Missed=0,Unpointed=0;
 const double Base=FMath::FloorToDouble(SafeClock/SecondsPerDay)*SecondsPerDay;
 for(FJob& J:Work)
 {
  if(J.CaseTest>=0||J.bPaid||J.Stage==EJobStage::Filed)continue;
  if((J.Day==Then||J.Day==DayNumber)&&!J.bDocked){J.bDocked=true;++Docked;}
  // The array stood idle, and the shift must point it again. What was recorded and kept stays.
  if(J.Stage==EJobStage::Pointed){J.Stage=EJobStage::New;J.Elapsed=0;++Unpointed;}
  if(J.bGenerated&&J.Day>=2&&J.Stage==EJobStage::New)for(int32 Offset=-1;Offset<=1;++Offset)
  {
   const double Open=Base+Offset*SecondsPerDay+EveningUp(J),Shut=Base+Offset*SecondsPerDay+ShutFor(J); // trinn 2: a held night watch shuts later
   if(Open<WorldClock&&Shut>SafeClock){++Missed;break;}
  }
 }
 Settle=0;bCrossRunning=false;
 const int32 Lost=FS47FreeformCases::LostLine;
 if(Cases.Open(Lost,DayNumber,FMath::Fmod(WorldClock,SecondsPerDay))){if(S47Feedback::TierOf(S47Feedback::EEvent::NewCase)==S47Feedback::ETier::Phase)TierSound(S47Feedback::ETier::Phase,true);Changed(CaseNewsLine(Lost,TEXT("New case opened: ")+FString(FS47FreeformCases::Def(Lost).Title)+TEXT(". See the OPS case board.")));}
 UE_LOG(LogTemp,Display,TEXT("S47: taken costs: docked %d, windows gone by %d, array let go %d"),Docked,Missed,Unpointed);
 FString Text;
 if(Missed>0)Text+=FString::Printf(TEXT(" %d observation %s went by with nobody at the receiver."),Missed,Missed==1?TEXT("window"):TEXT("windows"));
 if(Docked>0)Text+=TEXT(" The time sheet has a hole in it: the day's unpaid work goes in at half rate.");
 return Text;
}
void FS47FreeformSession::LostTimeTrace(int32 Clue)
{
 if(!RulesLive())return;
 const int32 Lost=FS47FreeformCases::LostLine;const auto* Y=FS47FreeformCases::Def(Lost).Mystery;const auto* C=Cases.Get(Lost);
 if(!Y||!C||!C->bOpen||Clue<0||Clue>=FS47FreeformCases::ClueCount)return;
 RecordEvidence(Y->Clues[Clue].Finding,Cases.ClueText(Lost,Clue));
}
FString FS47FreeformSession::KitWaits(const FString& Id)const
{
 const auto* O=FS47Openings::Def(Id);if(!O)return TEXT("nothing");
 // LOOP-R4A-20261117: the west branch is what opens the spotlight (its station goal says so); one already said open stays open
 const bool bOpen=Id==TEXT("spotlight")?(!Field||!Field->ArrayWear().bActive||Field->ArrayWear().IsRestored(TEXT("west"))||KitOpened.Contains(Id))
  :Id==TEXT("cot")?FindingCount()>0
  // The first field work away from the station opens it; being taken is not the way in (critic, 8 November). An assessment on
  // THE LOST HOURS still opens it, and makes it cheaper (KitPrice).
  :Id==TEXT("magnetometer")?(FieldRecordKept()||Cases.HasAccess(TEXT("access.lostHours")))
  :Id==TEXT("logger2")?(Cases.HasAccess(TEXT("access.fieldlogger"))&&!S47GearEdge::HeldBack(Id,DayNumber)) // GEAR-EDGE-20261124 (s47.loop.KitFromWeek2): not before day 8
  :Id==TEXT("film")?HasFinding(TEXT("body_photo"))
  :Id==TEXT("geiger_tube")?FieldRecordKept()
  // M7 (C): the dearer kit of weeks three and four, once there is money to spend and a reason to
  // LOOP-R4A-20261117: the surplus sale's day is Dr. Ward's word at the middle of the month (KitDay: 15, or 22)
  :Id==TEXT("transfer")?DayNumber>=KitDay(Id)
  :Id==TEXT("array_alarm")?(DayNumber>=KitDay(Id)&&HasKit(TEXT("alarm")))
  :Id==TEXT("alarm")?SheriffTrust()>0
  // M7 (Tom, 9 November): the truck's upgrades and the better field gear from week 2, the direction finder from week 3
  // CHAIN-2-20261109: what the field brings in opens it, money buys it. The truck's from day 8 with a record from out there; the engine
  // with two kinds of night record; the direction finder from day 15 with three, or a field time that matched the array.
  :Id==TEXT("truck_tires")||Id==TEXT("truck_rack")||Id==TEXT("truck_tank")||Id==TEXT("truck_lamps")||Id==TEXT("truck_lightbar")?(DayNumber>=FS47Openings::FirstDay(Id)&&FieldRecordKept()) // JEEP2-LAMPS-20261118: the two lamp sets as the tires
  :Id==TEXT("truck_engine")?(DayNumber>=FS47Openings::FirstDay(Id)&&NightRecordKinds()>=2)
  // ECON-FOLLOW-20261122 (S47EconFollow.h): the work lights as the driving lamps (day 8), the winch at the surplus sale (KitDay), each with a
  // record from out there; neither while its switch is off (then it is not on the list either, and a save that has it keeps it dark)
  :Id==TEXT("truck_worklights")?(S47EconFollow::WorkLights()&&DayNumber>=FS47Openings::FirstDay(Id)&&FieldRecordKept())
  :Id==TEXT("truck_winch")?(S47EconFollow::Winch()&&DayNumber>=KitDay(Id)&&FieldRecordKept())
  :Id==TEXT("field_recorder")?(DayNumber>=FS47Openings::FirstDay(Id)&&Tape&&Tape->Takes().ContainsByPredicate([](const FS47Tape::FTake& T){return T.bOutdoors;}))
  :Id==TEXT("night_camera")?(DayNumber>=FS47Openings::FirstDay(Id)&&HasKit(TEXT("film")))
  // CAMERA-UPGRADES-20261116: the camera's long lens and flash wait for nothing but the money (and the post, or the trip to town)
  :FS47Openings::CameraKit(Id)?true
  // FLASHLIGHT-20261124 (s47.light.Flashlight): the six-volt hand lamp waits for nothing but the money and the trip to town, its pack's parts
  // for the lamp in hand; neither while the switch is off (then neither is on the list)
  :FS47Openings::HandLamp(Id)?(FS47Openings::HandLampsListed()&&(Id==TEXT("lamp_6v")||HasKit(TEXT("lamp_6v"))))
  :Id==TEXT("rdf")?(DayNumber>=KitDay(Id)&&(NightRecordKinds()>=3||[this]{for(const auto& Kept:Findings)if(Kept.Key.StartsWith(TEXT("minute_yes_")))return true;return false;}())):false;
 if(!bOpen&&O->Week>=3&&KitDay(Id)>FS47Openings::FirstDay(Id)&&DayNumber<KitDay(Id))return FString::Printf(TEXT("the county's surplus sale, from day %d on Dr. Ward's word"),KitDay(Id)); // LOOP-R4A-20261117
 if(!bOpen&&S47GearEdge::HeldBack(Id,DayNumber))return FString::Printf(TEXT("a week on the job (day %d), and %s"),S47GearEdge::Week2Day,FS47Openings::WaitsOf(*O)); // GEAR-EDGE-20261124
 return bOpen?FString():FString(FS47Openings::WaitsOf(*O)); // LOOP-WEEK1-20261120: the lamps and the recorder say day 4
}
bool FS47FreeformSession::FieldRecordKept()const
{
 for(const auto& Kept:Findings)if(FieldRecordKey(Kept.Key)&&!Kept.Key.StartsWith(TEXT("minute_")))return true;
 return false;
}
bool FS47FreeformSession::FieldRecordKey(const FString& K)
{
 if((K.StartsWith(TEXT("place_"))&&!K.EndsWith(TEXT("_needle")))||K.StartsWith(TEXT("farm_trace"))||K.StartsWith(TEXT("lights_trace_"))||K.StartsWith(TEXT("field_night")))return true;
 // What the night's events left out on the land: the cattle, the cow, the camper, the pickup, the rig, the ring.
 if(FS47Happenings::IsNightFinding(K))return true;
 // CHAIN-2-20261109: a time from the field set against the array (FS47FreeformMinute: minute_yes_, minute_no_)
 return K.StartsWith(TEXT("minute_yes_"))||K.StartsWith(TEXT("minute_no_"));
}
int32 FS47FreeformSession::NightRecordKinds(int32 FromDay)const
{
 TSet<FString> Sorts;
 for(const auto& Kept:Findings)if(FS47Happenings::IsNightFinding(Kept.Key)&&FindingDays.FindRef(Kept.Key)>=FromDay)Sorts.Add(FS47Happenings::NightFindingKind(Kept.Key));
 return Sorts.Num();
}
int32 FS47FreeformSession::KitPrice(const FString& Id)const
{
 const auto* O=FS47Openings::Def(Id);if(!O)return 0;
 if(Id==TEXT("magnetometer")&&Cases.HasAccess(TEXT("access.lostHours")))return FMath::Max(5,O->Price-LostHoursDiscount);
 return O->Price;
}
bool FS47FreeformSession::ReceiveKit(const FString& Id)
{
 if(!FS47Openings::Def(Id)||Kit.Contains(Id))return false;
 Kit.Add(Id);
 if(Id==TEXT("film")&&M&&M->Night&&M->Night->Album)M->Night->Album->AddFilm();
 UE_LOG(LogTemp,Display,TEXT("S47: opening come by post: %s"),*Id);
 // FEEL-TIERS-20261117: the box set down and the slip signed, and its name said (FS47Mail::LiftParcel's own line says where it went)
 if(M&&M->Audio)M->Audio->Sfx(TEXT("paper1"),FS47Sound{.Gain=.3f,.When=.18f}); // (the box's thudSoft is FS47Mail::LiftParcel's)
 const FString Edge=S47GearEdge::Words(Id); // GEAR-EDGE-20261124: and what it eases, with its number
 Changed(FString::Printf(TEXT("%s, by post. Signed for.%s%s"),FS47Openings::Def(Id)->Title,Edge.IsEmpty()?TEXT(""):TEXT(" "),*Edge),S47Feedback::TierOf(S47Feedback::EEvent::KitByPost));return true;
}
TArray<FString> FS47FreeformSession::FindingIdsFrom(int32 FromDay)const
{
 TArray<FString> Ids;
 for(const auto& Kept:FindingDays)if(Kept.Value>=FromDay)Ids.Add(Kept.Key);
 Ids.Sort([this](const FString& A,const FString& B){const int32 DA=FindingDays.FindRef(A),DB=FindingDays.FindRef(B);return DA==DB?A<B:DA<DB;});
 return Ids;
}
bool FS47FreeformSession::BuyKit(const FString& Id)
{
 const auto* O=FS47Openings::Def(Id);if(!O||Kit.Contains(Id)||!KitWaits(Id).IsEmpty())return false;
 // TOWN-SHOPS-20261114: personal field gear is a special order from the catalog where there is post (FS47Openings::ByMail)
 if(FS47Openings::ByMail(Id)&&Mail&&Mail->Live()){Feedback=FString::Printf(TEXT("%s: OPS no longer issues personal field gear. Order it from the Western Surplus catalog at the mailbox."),O->Title);Changed(Feedback);return false;}
 // CAMERA-UPGRADES-20261116: what Caliche's counters sell is not on the stores list
 if(FS47Openings::InTown(Id)){Feedback=FString::Printf(TEXT("%s: not a station issue. The %s at the Caliche gas station sells it."),O->Title,FS47Openings::HandLamp(Id)?TEXT("register"):TEXT("film counter"));Changed(Feedback);return false;} // FLASHLIGHT-20261124: the hand lamps' counter
 const int32 Price=KitPrice(Id);
 if(Cash<Price){Feedback=FString::Printf(TEXT("%s costs $%d. The budget has $%d."),O->Title,Price,Cash);Changed(Feedback);return false;}
 Cash-=Price;Kit.Add(Id);
 if(Id==TEXT("film")&&M&&M->Night&&M->Night->Album)M->Night->Album->AddFilm();
 Feedback=FString::Printf(TEXT("%s: delivered and signed for, $%d. %s"),O->Title,Price,*S47GearEdge::ShopWords(*O)); // GEAR-EDGE-20261124
 UE_LOG(LogTemp,Display,TEXT("S47: opening bought: %s for $%d, cash %d"),*Id,Price,Cash);
 Changed(Feedback);return true;
}
bool FS47FreeformSession::BuyKitAtCounter(const FString& Id)
{
 const auto* O=FS47Openings::Def(Id);if(!O||!FS47Openings::InTown(Id)||Kit.Contains(Id))return false;
 if(FS47Openings::HandLamp(Id)&&!KitWaits(Id).IsEmpty())return false; // FLASHLIGHT-20261124: the parts after the lamp, and neither with the switch off
 const int32 Price=KitPrice(Id);
 if(Cash<Price){Feedback=FString::Printf(TEXT("%s costs $%d. The budget has $%d."),O->Title,Price,Cash);Changed(Feedback);return false;}
 Cash-=Price;Kit.Add(Id);
 Feedback=FString::Printf(TEXT("%s: paid over the counter, $%d. %s"),O->Title,Price,*S47GearEdge::ShopWords(*O)); // GEAR-EDGE-20261124
 UE_LOG(LogTemp,Display,TEXT("S47: counter kit bought: %s for $%d, cash %d"),*Id,Price,Cash);
 Changed(Feedback);return true;
}
int32 FS47FreeformSession::MotelPrice()const{return Mail?Mail->MotelPrice(MotelRoom):MotelRoom;}
bool FS47FreeformSession::RestAt(double Target,ERest Where,bool bPaid)
{
 // The price is the one at the desk tonight, before the night has gone by and the Ledger's coupon with it.
 const int32 Room=Where==ERest::Motel&&!bPaid?MotelPrice():0;
 if(Where==ERest::Motel&&Cash<Room)return false;
 RestPlace=Where;
 const bool bGood=WaitUntil(Target);
 if(bGood&&Where==ERest::Motel&&Room>0){Cash-=Room;Changed(FString::Printf(TEXT("A night at the Sierra Motor Court, $%d."),Room));}
 UE_LOG(LogTemp,Display,TEXT("S47: rest away from the station, kind %d: %s"),int32(Where),bGood?TEXT("slept"):TEXT("refused"));
 // C4B-20261122: a rest had away from the station shows as the station's cot does (the creak or the room's door, the dark and back; at
 // the motel, out at the room's door on the walk): FS47SaroCot::LieDownAway, by s47.saro.FieldCot and s47.motel.Room. The sleep and its
 // rules are WaitUntil's, unchanged. (At the motel the night's own panel tells the rest: no words after the dark.)
 if(bGood&&Cot&&Where!=ERest::Station)Cot->LieDownAway(Where==ERest::Motel,Where==ERest::Motel?FString():Feedback);
 RestPlace=ERest::Station;return bGood;
}
bool FS47FreeformSession::LiveFlow()const{return M&&M->Flow&&!M->Flow->bDevRun;}
double FS47FreeformSession::BodyStartHour(int32 Night)const{return RulesLive()?FS47NightRhythm::StartHour(JobSeed,Night,TakenCount):2.;}
bool FS47FreeformSession::QuietNight(int32 Night)const{return RulesLive()&&FS47NightRhythm::Quiet(JobSeed,Night);}
bool FS47FreeformSession::NightStarted(double AtClock)const
{
 const double Hour=FMath::Fmod(FMath::Max(0.,AtClock),SecondsPerDay)/3600.;
 return Hour>=BodyStartHour(NightOf(AtClock))&&Hour<FS47NightRhythm::EndHour;
}
bool FS47FreeformSession::TheirHoursNow(double AtClock)const{return !QuietNight(NightOf(AtClock))&&NightStarted(AtClock);}
bool FS47FreeformSession::TheirHoursNow(double AtClock,bool bAwayOutdoors)const
{
 if(!bAwayOutdoors)return TheirHoursNow(AtClock);
 const int32 Night=NightOf(AtClock);
 if(QuietNight(Night))return false;
 const double H=S47NightTiers::NightHour(FMath::Fmod(FMath::Max(0.,AtClock),SecondsPerDay)/3600.);
 return H>=S47NightTiers::AwayStartHour(BodyStartHour(Night),Night)&&H<24.+FS47NightRhythm::EndHour;
}
float FS47FreeformSession::SiteVisitChance()const{return RulesLive()?(S47AlienAgenda::CrewAway(DayNumber)?0.f:FS47NightRhythm::VisitChance(DayNumber)):.6f;} // (ALIEN-AGENDA-20261124: the crew's own visit; none once it has gone)
bool FS47FreeformSession::FaultDueLater()const
{
 const double Hour=FMath::Fmod(WorldClock,SecondsPerDay)/3600.;
 return RulesLive()&&FS47NightRhythm::FaultDay(JobSeed,DayNumber,HasUpgrade(0))&&Hour<FS47NightRhythm::FaultHour(JobSeed,DayNumber);
}
int32 FS47FreeformSession::RecordsOnDay(int32 OnDay)const
{
 int32 Count=0;for(const auto& Kept:FindingDays)Count+=Kept.Value==OnDay?1:0;return Count;
}
bool FS47FreeformSession::FaultDue()const
{
 const double Hour=FMath::Fmod(WorldClock,SecondsPerDay)/3600.;
 if(!RulesLive())return DayNumber>1&&DayNumber%(HasUpgrade(0)?6:3)==2&&Hour>=10;
 return FS47NightRhythm::FaultDay(JobSeed,DayNumber,HasUpgrade(0))&&Hour>=FS47NightRhythm::FaultHour(JobSeed,DayNumber);
}
bool FS47FreeformSession::WindowShut(const FJob& J)const
{
 return EveningGated(J)&&FS47FreeformJobs::ShiftClock(FMath::Fmod(WorldClock,SecondsPerDay))>=ShutFor(J);
}
FString FS47FreeformSession::GateWord(const FJob& J)const
{
 if(!EveningGated(J))return FString();
 // DAY-WORK-20261124: a card that opens by day (s47.jobs.DayWork) is the day's, not the evening's
 return WindowShut(J)?FString(NightWatch(J)?TEXT("CLOSED / NEXT NIGHT"):EveningUp(J)<18*3600.?TEXT("CLOSED / NEXT DAY"):TEXT("CLOSED / NEXT EVENING")):TEXT("OPENS ")+FS47FreeformCases::Clock(EveningUp(J));
}
FString FS47FreeformSession::WorkNow()const
{
 const int32 Next=ContinueJob();
 if(Work.IsValidIndex(Next)&&Next!=Selected)return FString::Printf(TEXT("%s / %s, SELECT IT IN DAILY WORK AT OPS (corner PC)."),*Work[Next].Id,*FString(FS47Observing::Runs()[Work[Next].Source].Source).ToUpper());
 if(Work.IsValidIndex(Next))return FString::Printf(TEXT("%s / %s."),*Work[Next].Id,*FString(FS47Observing::Runs()[Work[Next].Source].Source).ToUpper());
 return TEXT("DAY WORK, REPAIRS, SUPPLIES, OR OUT WITH THE CAMERA.");
}
FString FS47FreeformSession::GateWhy(const FJob& J)const
{
 if(!EveningGated(J))return FString();
 const FString Up=FS47FreeformCases::Clock(EveningUp(J));
 if(WindowShut(J))return FString::Printf(TEXT("WINDOW CLOSED AT %s / NEXT %s FROM %s. WORK NOW: %s"),*FS47FreeformCases::Clock(ShutFor(J)),NightWatch(J)?TEXT("NIGHT"):TEXT("EVENING"),*Up,*WorkNow());
 return FString::Printf(TEXT("OPENS %s. WORK NOW: %s"),*Up,*WorkNow());
}
FString FS47FreeformSession::PointWhy()const
{
 const FJob* J=CurrentJob();
 if(!J)return TEXT("NO JOB SELECTED. OPS (corner PC): pick a card in DAILY WORK.");
 if(Tutorial==1)return TEXT("ACCEPT YOUR FIRST JOB AT OPS (corner PC), DAILY WORK, FIRST.");
 if(EveningGated(*J))return GateWhy(*J);
 if(J->Stage==EJobStage::Integrating)return TEXT("ALREADY POINTED: THIS TAKE IS RECORDING AT THE RECEIVER (centre PC).");
 if(J->Stage>EJobStage::Pointed)return FString::Printf(TEXT("%s IS ALREADY POINTED AND RECORDED. WORK NOW: %s"),*J->Id,*WorkNow());
 // R8A-20261117: where to drag it, in the source's own figures
 // TOM-TRACK-20261117: the figures are found by ear, not read here
 // FIND-ONCE-20261124: with s47.rx.FindOnReceiver the source is found at the receiver, not here
 if(!FindOnReceiver()&&!AimOnTarget())return TrackPeak()?TEXT("FIND THE SOURCE BY EAR: MOVE THE YELLOW + (DRAG, OR AZ / EL KEYS). THE TICK GROWS LOUD AND LOCKS ON IT."):TEXT("FIND THE SOURCE BY EAR: MOVE THE YELLOW + (DRAG, OR AZ / EL KEYS) UNTIL THE TICK RUNS FAST.");
 if(!HasPower())return TEXT("NO POWER: RESTORE THE FEEDER OR START THE STANDBY GENERATOR.");
 return FString();
}
FString FS47FreeformSession::RecordWhy()const
{
 // the receiver's recording key (START RECORDING on TUNE and RECORD): ReceiverReady's conditions in their order, each with its fix
 const FJob* J=CurrentJob();
 if(!J)return TEXT("NO JOB SELECTED: OPS (corner PC), DAILY WORK.");
 if(EveningGated(*J))return GateWhy(*J);
 if(J->Stage==EJobStage::New)return TEXT("NOT POINTED: POINT ARRAY AT TRACKING (right PC) FIRST.");
 if(J->Stage==EJobStage::Integrating)return TEXT("RECORDING: KEEP POINTING, TUNING AND POWER VALID.");
 if(J->Stage>EJobStage::Integrating){const FString Next=TerminalNextLine(JobNextAction(*J),1);return Next.StartsWith(TEXT("NEXT / "))&&Next!=TEXT("NEXT / USE THIS PC")?TEXT("THIS TAKE IS DONE. NEXT: ")+Next.RightChop(7)+TEXT("."):FString(TEXT("THIS TAKE IS DONE."));}
 if(!HasPower())return TEXT("NO POWER: RESTORE THE FEEDER OR START THE STANDBY GENERATOR.");
 if(!PointReady())return TEXT("ARRAY STILL MOVING: WAIT FOR ENCODER AGREEMENT.");
 if(Settle<1)return TEXT("ARRAY SETTLING: ONE SECOND.");
 if(!SkyAcquired())return TEXT("SOURCE NOT FOUND YET: ACQUIRE TAB, STEER THE RETICLE ONTO IT.");
 if(M&&M->Story&&!M->Story->Rx.Pass(EffectiveProfile(*J)))return TEXT("NOT ON THE CARD YET: TUNE FREQUENCY, GAIN AND BANDWIDTH.");
 return FString();
}
FString FS47FreeformSession::PhotoWhy()const
{
 if(CanRegisterPhotoEvidence())return FString();
 if(!HasPower())return TEXT("NO POWER AT OPS: RESTORE THE FEEDER OR START THE STANDBY GENERATOR.");
 return TEXT("REGISTERED AT THE OPS DESK ONLY: STAND AT THE OPS TERMINAL IN THE CONTROL ROOM.");
}
FString FS47FreeformSession::EveningLine(const FJob& J)const
{
 // WHY-GREY-20261115 (Tom, d74 note 31): a card whose window has shut for the night says so, when it opens again and what to work now,
 // instead of «in view from» an hour long past. The first sentence (the NEXT line) is the source and the shut, short enough for the
 // glass's NEXT line with the longest source name (PSR B1133+16).
 if(DayThreePair(J))return TEXT("This day-three reference window has closed. The field investigation is available separately.");
 if(WindowShut(J))return FString::Printf(TEXT("%s / %s CLOSED AT %s. THE WINDOW HAS SHUT FOR TONIGHT. NEXT %s FROM %s. WORK NOW: %s"),NightWatch(J)?TEXT("NIGHT WATCH"):TEXT("EVENING OBSERVATION"),
  *FString(FS47Observing::Runs()[J.Source].Source).ToUpper(),*FS47FreeformCases::Clock(ShutFor(J)),NightWatch(J)?TEXT("NIGHT"):TEXT("EVENING"),*FS47FreeformCases::Clock(EveningUp(J)),*WorkNow());
 // LOOP-NIGHT-WATCH-20261113 (Tom 13 November, after the critics): the hours between the evening's two cards and the night watch are
 // the player's own: the slip an evening anomaly printed, the camera, the town. Never rest before the watch. The first sentence stays
 // short: the workstations' NEXT line (TerminalNextLine) is the place and the time.
 if(NightWatch(J))
 {
  int32 EarlyIn=0;for(const FJob& X:Work)EarlyIn+=X.Day==J.Day&&X.Slot<2&&X.CaseTest<0&&X.bGenerated&&X.Stage>=EJobStage::Registered?1:0;
  const bool bTwoIn=EarlyIn>=2;
  // LOOP-DIRECTION-20261120: the time is his own, and one errand is named in it (ErrandNow); the camera and the town after it
  const FErrand Errand=ErrandNow();
  const FString Own=Errand.IsSet()?FString::Printf(TEXT(". YOUR ERRAND: %s OTHERWISE OUT WITH THE CAMERA, OR INTO TOWN."),*Errand.Full)
   :FString::Printf(TEXT(": %sOUT WITH THE CAMERA, OR INTO TOWN."),SlipToFollow()?TEXT("THE BEARING SLIP'S CIRCLE ON THE MAP, "):TEXT(""));
  return FString::Printf(TEXT("NIGHT WATCH / %s IN VIEW FROM %s. %sTHE WATCH IS WORKED AT SARO INTO THE SMALL HOURS. TILL THEN THE TIME IS YOURS%s BE BACK IN THE CONTROL ROOM BY %s."),
   *FString(FS47Observing::Runs()[J.Source].Source).ToUpper(),*FS47FreeformCases::Clock(EveningUp(J)),bTwoIn?TEXT("TONIGHT'S TWO CARDS ARE IN. "):TEXT(""),
   *Own,*FS47FreeformCases::Clock(EveningUp(J)));
 }
 // FELT-WEEK1-REST-20261114 (4), critics 14 Nov: on a night the big night owns, the night calls the player out after two; the card's advice to
 // stay in would contradict Dale and the night, so then it is left off (the card says nothing of what is coming).
 const bool bBigTonight=Happenings&&Happenings->BigOwns(NightOf(WorldClock));
 return FString::Printf(TEXT("%s / %s IN VIEW FROM %s. TILL THEN: DAY WORK, REPAIRS, SUPPLIES, OR OUT WITH THE CAMERA.%s"),EveningUp(J)<18*3600.?TEXT("DAY OBSERVATION"):TEXT("EVENING OBSERVATION"),*FString(FS47Observing::Runs()[J.Source].Source).ToUpper(),*FS47FreeformCases::Clock(EveningUp(J)),
  bBigTonight?TEXT(""):TEXT(" AFTER 02:00 IT IS BETTER INSIDE: ADVICE, NOT A RULE."));
}
bool FS47FreeformSession::RestSuggestedAt(double AtClock,int32 ShiftDay,bool bLive,bool bWorn)
{
 if(!bLive||ShiftDay<2||bWorn)return true;
 const double Now=FS47FreeformJobs::ShiftClock(FMath::Fmod(FMath::Max(0.,AtClock),SecondsPerDay));
 return Now<EveningOpens||Now>=26.5*3600.;
}
bool FS47FreeformSession::NightBeforeGoal()const
{
 const double Now=FS47FreeformJobs::ShiftClock(FMath::Fmod(FMath::Max(0.,WorldClock),SecondsPerDay));
 // FIELD-SOURCES-20261114 trinn 2: a night watch held for field work keeps the night ahead of the goal until it shuts
 const bool bHeld=Work.ContainsByPredicate([](const FJob& J){return J.bHeldLate&&J.Stage==EJobStage::New;});
 if(Now<EveningOpens||Now>=(bHeld?NightWatchHeldCloses:NightWatchCloses))return false;
 return Work.ContainsByPredicate([](const FJob& J){return J.bGenerated&&J.CaseTest<0&&J.Day>=2&&J.Stage!=EJobStage::Filed&&!J.bDuplicateRejected;});
}
bool FS47FreeformSession::NightWatchOpen(double& UpHours,double& SuggestedHours)const
{
 UpHours=SuggestedHours=0;
 if(!RulesLive()||DayNumber<2)return false;
 for(const FJob& J:Work)if(J.Day==DayNumber&&NightWatch(J)&&J.Stage<EJobStage::Registered&&!J.bDuplicateRejected)
 {UpHours=EveningUp(J)/3600.;SuggestedHours=FS47FreeformJobs::ShiftClock(FS47FreeformJobs::ShownSuggested(J.Card))/3600.;return true;}
 return false;
}
bool FS47FreeformSession::SlipToFollow()const
{
 if(!Places)return false;
 for(const TPair<FString,bool>& Slip:Places->SlipRows(WorldClock))if(!Slip.Value)return true;
 return false;
}
bool FS47FreeformSession::IsStatusLine(const FString& Line)
{
 // TASKS-TEN-20261113 (change 3): lines that say how things stand, or what waits on somebody else, not something to do: the station's
 // standing, the outgoing post with its flag up, a parcel due, the tired state, a file's logged hours, the card count
 return Line.StartsWith(TEXT("SARO under review"))||Line.StartsWith(TEXT("SARO KEPT OPEN"))||Line.StartsWith(TEXT("SARO CLOSES"))||Line.StartsWith(TEXT("MAIL ORDER /"))
  ||(Line.StartsWith(TEXT("MAILBOX / "))&&Line.EndsWith(TEXT("the flag up for the carrier.")))||Line.StartsWith(TEXT("YOU / "))||Line.StartsWith(TEXT("Job cards:"));
}
bool FS47FreeformSession::LetterWaits(const FString& Line)
{
 return Line.StartsWith(TEXT("MAILBOX / "))||Line.StartsWith(TEXT("OPS / There is a letter"))||Line.StartsWith(TEXT("OPS / Dr. Ward's assessment"));
}
FString FS47FreeformSession::AvailableActivities(FString* Card)const
{
 // M7-HUD-20261109: Dr. Ward's letter (why the player is here at all) or her assessment, once the first shift is done: that comes
 // first, and the day's work after it. Not out to the box at the road in the small hours, when it can wait for the morning.
 if(Predecessor&&Tutorial==0)
 {
  const FString Letter=Predecessor->TaskLine();
  // TASKS-TEN-20261113 (change 10, seen running): a pinned matter is the step; the letter is no paper waiting and does not cut in
  FString PinFull,PinShort;
  // D69-20261113 (approved order): under what blocks, a window open now and a paid card up; with the deadlines, not ahead of them
  if(LetterWaits(Letter)&&!(Letter.StartsWith(TEXT("MAILBOX"))&&GoalWaits(WorldClock))&&!PinnedStep(PinFull,PinShort)&&!StepAheadOfLetter())
  {
   const FString Then=WorkActivities(nullptr);
   if(Card)*Card=S47HudGauges::CardLine(Letter);
   PickRow=Letter; // TASKS-TEN-20261113: the letter's own row
   return Letter+TEXT(" THEN: ")+Then;
  }
 }
 return WorkActivities(Card);
}
bool FS47FreeformSession::StepAheadOfLetter()const
{
 // the ladder's steps 1 to 4 as WorkActivities takes them (keep the two together)
 if(!CaseSheets.IsEmpty()&&(!IsBearingSlip(CaseSheets[0])||SheetIndex()==0))return true;
 if(!TelexLine().IsEmpty())return true;
 {FString Open;if(WindowOpenStep(Open))return true;}
 const int32 Urgent=UrgentCase(true);
 if(Urgent>=0&&CaseStep(Urgent).Step==ECaseStep::RunPlan&&PlannedFieldTest(Urgent)<0)return true;
 if(CardsUp()>0)return true;
 return NightBeforeGoal()&&Work.ContainsByPredicate([this](const FJob& J){return J.Stage!=EJobStage::Filed&&!J.bDuplicateRejected&&EveningGated(J);});
}
FString FS47FreeformSession::ObjectiveRow()const
{
 PickRow.Reset();
 Objective();
 return PickRow;
}
bool FS47FreeformSession::FieldWindowWaits(int32 Line)const
{
 double Start=0,End=0;
 if(PlannedFieldTest(Line)<0||!CaseTestWindow(Line,Start,End))return false;
 return Line==2&&CaseField&&CaseField->Prepared()&&WorldClock<Start;
}
bool FS47FreeformSession::WindowOpenStep(FString& Next)const
{
 for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)
 {
  double Start=0,End=0;
  if(PlannedFieldTest(Line)<0||!CaseTestWindow(Line,Start,End))continue;
  if(Line==2&&(!CaseField||!CaseField->Prepared()))continue;
  if(WorldClock>=Start&&WorldClock<End){Next=FieldNextAction(Line);return !Next.IsEmpty();}
 }
 return false;
}
void FS47FreeformSession::DaleSaid(const FString& Words)
{
 if(!bActive||Words.IsEmpty())return;
 // his sentences, as he said them
 TArray<FString> Said;FString Piece;
 for(int32 I=0;I<Words.Len();++I)
 {
  Piece.AppendChar(Words[I]);
  if((Words[I]==TEXT('.')||Words[I]==TEXT('?')||Words[I]==TEXT('!'))&&(I+1==Words.Len()||Words[I+1]==TEXT(' '))){Said.Add(Piece.TrimStartAndEnd());Piece.Reset();}
 }
 if(!Piece.TrimStartAndEnd().IsEmpty())Said.Add(Piece.TrimStartAndEnd());
 const int32 Night=NightOf(WorldClock);
 for(int32 I=0;I<Said.Num();++I)
 {
  const FString Low=Said[I].ToLower();
  FString Kind,Row;
  if(Low.Contains(TEXT("get outside"))||Low.Contains(TEXT("of the station, over "))){Kind=TEXT("look");Row=TEXT("DALE ASKED / OUTSIDE: ")+Said[I];}
  else if(Low.Contains(TEXT("put it on your map")))
  {
   // with where he said it, from the sentence before: "Put it on your map: out at the salt lick, a mile and a half from the station."
   FString Where=I>0?Said[I-1]:FString();Where.RemoveFromEnd(TEXT("."));
   if(!Where.IsEmpty())Where=Where.Left(1).ToLower()+Where.Mid(1);
   Kind=TEXT("map");Row=TEXT("DALE ASKED / MAP: Put it on your map")+(Where.IsEmpty()?FString(TEXT(".")):TEXT(": ")+Where+TEXT("."));
  }
  else if(Low.Contains(TEXT("night log"))){FString Ask=Said[I];Ask.RemoveFromStart(TEXT("And "));Ask=Ask.Left(1).ToUpper()+Ask.Mid(1);Kind=TEXT("log");Row=TEXT("DALE ASKED / NIGHT LOG: ")+Ask;}
  if(Kind.IsEmpty()||!S47Script::LintText(Row).IsEmpty())continue;
  if(DaleAskList.ContainsByPredicate([&](const FDaleAsk& A){return A.Night==Night&&A.Kind==Kind&&!A.bDone;}))continue;
  FDaleAsk A;A.Kind=Kind;A.Row=Row;A.Night=Night;
  A.Base=Kind==TEXT("log")?(NightLog?NightLog->OwnCount():0):Kind==TEXT("map")?int32(S47TonightNote::MapLooks()):0;
  if(DaleAskList.Num()>=12)DaleAskList.RemoveAt(0);
  DaleAskList.Add(A);
  if(NightLog)NightLog->Note(TEXT("Dale asked on the walkie: ")+Said[I]);
  UE_LOG(LogTemp,Display,TEXT("S47: Dale asked (%s): %s"),*Kind,*Row);
 }
}
TArray<FString> FS47FreeformSession::DaleAskRows()const
{
 TArray<FString> Out;
 const int32 Night=NightOf(WorldClock);
 for(const FDaleAsk& A:DaleAskList)if(A.Night==Night&&!A.bDone)Out.Add(A.Row);
 return Out;
}
void FS47FreeformSession::StepDaleAsks()
{
 // gone at 08:00 (the night they were asked in is over); ticked off once done
 const int32 Night=NightOf(WorldClock);
 DaleAskList.RemoveAll([Night](const FDaleAsk& A){return A.Night!=Night;});
 for(FDaleAsk& A:DaleAskList)
 {
  if(A.bDone)continue;
  if(A.Kind==TEXT("look"))A.bDone=M&&M->World&&M->Player&&!M->World->bDriving&&!M->World->Indoors(M->Player->Pos);
  else if(A.Kind==TEXT("map"))A.bDone=int32(S47TonightNote::MapLooks())>A.Base;
  else if(A.Kind==TEXT("log"))A.bDone=NightLog&&NightLog->OwnCount()>A.Base;
  if(A.bDone)Changed();
 }
}
void FS47FreeformSession::PinRow(const FString& Key,const FString& Row)
{
 if(Key.IsEmpty()||Key.Len()>200||Row.Len()>600)return;
 if(PinKey==Key){PinKey.Reset();PinText.Reset();bPinLive=false;}
 else{PinKey=Key;PinText=Row;PinNight=NightOf(WorldClock);bPinLive=true;}
 PinCheckAt=-1;
 UE_LOG(LogTemp,Display,TEXT("S47: pinned row: %s"),PinKey.IsEmpty()?TEXT("(none)"):*PinKey);
 Changed();
 if(M&&M->Flow)M->Flow->RequestAutosave(false);
}
void FS47FreeformSession::StepPin()
{
 if(PinKey.IsEmpty())return;
 // PLAY2-REPAIR-20261124: a chosen repair stands until its dish or branch is back in service, then it goes by itself
 if(PinKey.StartsWith(TEXT("repair:"))){if(RepairRow(PinKey.Mid(7)).IsEmpty()){PinKey.Reset();PinText.Reset();bPinLive=false;Changed();}return;}
 // a new night (08:00) clears it, whatever became of it
 if(PinNight!=NightOf(WorldClock)){PinKey.Reset();PinText.Reset();bPinLive=false;Changed();return;}
 if(PinCheckAt>=0&&WorldClock>=PinCheckAt&&WorldClock<PinCheckAt+60)return; // once a game minute is enough
 PinCheckAt=WorldClock;
 bool bLive=false;
 if(PinKey==TEXT("cards"))bLive=CardsUp()>0;
 else if(PinKey.StartsWith(TEXT("card:"))){const FString Id=PinKey.Mid(5);bLive=Work.ContainsByPredicate([&Id](const FJob& J){return J.Id==Id&&J.Stage!=EJobStage::Filed&&!J.bDuplicateRejected;});}
 else if(PinKey==TEXT("matter:station"))bLive=!StationGoalLine().IsEmpty()||ServiceGuide==1;
 else if(PinKey.StartsWith(TEXT("matter:")))
 {
  // REVIEW-20261113: Ward's: until 08:00, or until the matter is gone (the week's report sent, the assessment made)
  TArray<int32> Unsent;
  if(WardReport)for(const FS47WardReport::FReport& R:WardReport->Reports())if(R.Sent<0)Unsent.Add(R.Week);
  bLive=MatterLive(PinKey,Unsent,Predecessor?Predecessor->TaskLine():FString());
 }
 else{const TArray<FS47Task> Now=Tasks();bLive=Now.ContainsByPredicate([this](const FS47Task& T){return T.Text==PinText&&!T.bDone;});}
 if(bLive!=bPinLive){bPinLive=bLive;Changed();}
}
bool FS47FreeformSession::PinnedStep(FString& Full,FString& Short)const
{
 Full.Reset();Short.Reset();
 if(!bPinLive||PinKey.IsEmpty())return false;
 if(PinKey==TEXT("cards"))
 {
  const int32 Up=CardsUp();if(Up<=0)return false;
  // R8D-20261117: day one with a live slip, the same ordered line as WorkActivities
  if(DayNumber<=1&&Places)if(const FString Due=Places->SlipDue(WorldClock);!Due.IsEmpty()){Full=CardsThenSlip(Up,Due,Short);return true;}
  Full=FString::Printf(TEXT("OPS (corner PC), DAILY WORK: SELECT ONE OF %d UNFINISHED OBSERVATIONS; TRACK, POINT, ACQUIRE, TUNE AND REGISTER THE NEXT RESULT. COMPLETED RESULTS ARE IN EARLIER WORK."),Up);
  Short=FString::Printf(TEXT("OPS // %d JOB CARD%s UP."),Up,Up==1?TEXT(""):TEXT("S"));return true;
 }
 if(PinKey.StartsWith(TEXT("card:")))
 {
  const FString Id=PinKey.Mid(5);const FJob* J=Work.FindByPredicate([&Id](const FJob& X){return X.Id==Id;});
  if(!J||J->Stage==EJobStage::Filed)return false;
  Full=EveningGated(*J)?EveningLine(*J):JobNextAction(*J);
  if(EveningGated(*J))Short=WindowShut(*J)?FString::Printf(TEXT("TRACKING // %s CLOSED, NEXT %s %s."),*FString(FS47Observing::Runs()[J->Source].Source).ToUpper(),NightWatch(*J)?TEXT("NIGHT"):TEXT("EVENING"),*FS47FreeformCases::Clock(EveningUp(*J))) // WHY-GREY-20261115
   :FString::Printf(TEXT("TRACKING // %s AT %s."),*FString(FS47Observing::Runs()[J->Source].Source).ToUpper(),*FS47FreeformCases::Clock(EveningUp(*J)));
  return true;
 }
 if(PinKey==TEXT("matter:station")){Full=ServiceGuide==1?ServiceObjective():StationGoalLine();return !Full.IsEmpty();}
 if(PinKey.StartsWith(TEXT("repair:"))){Full=RepairRow(PinKey.Mid(7));return !Full.IsEmpty();} // PLAY2-REPAIR-20261124: the row as it reads now
 // a case's row: its step as the case board says it
 for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line){const FCaseStep S=CaseStep(Line);if(!S.Task.IsEmpty()&&S.Task==PinText){Full=S.Next;Short=S.Card;return !Full.IsEmpty();}}
 Full=PinText;
 return !Full.IsEmpty();
}
bool FS47FreeformSession::MatterLive(const FString& Key,const TArray<int32>& Unsent,const FString& Standing)
{
 if(Key.StartsWith(TEXT("matter:report-")))return Unsent.Contains(FCString::Atoi(*Key.Mid(14)));
 if(Key==TEXT("matter:assessment"))return Standing.StartsWith(TEXT("SARO under review / "));
 return true;
}
FString FS47FreeformSession::CloseSoonLine()const
{
 // the one line beside a pinned step: something else that shuts within 30 minutes
 const double Now=WorldClock,Base=FMath::FloorToDouble((Now-8*3600.)/SecondsPerDay)*SecondsPerDay;
 const auto Within=[Now](double At){return At>Now&&At-Now<=30*60.;};
 if(PinKey!=TEXT("cards"))for(const FJob& J:Work)
 {
  if(J.Stage!=EJobStage::New||J.bDuplicateRejected||J.CaseTest>=0||(J.Day<2&&!(DaySurveyCard(J)&&FS47FreeformJobs::DayWorkWeeks()))||EveningGated(J))continue; // DAY-WORK-WEEKS-20261203: day 1's surveys too
  if(const double Shut=Base+ShutFor(J);Within(Shut))return FString::Printf(TEXT("CLOSES %s // A JOB CARD AT OPS."),*FS47FreeformCases::Clock(Shut));
 }
 for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)
 {
  double Start=0,End=0;
  if(PlannedFieldTest(Line)<0||!CaseTestWindow(Line,Start,End)||Now<Start||(Line==2&&(!CaseField||!CaseField->Prepared())))continue;
  if(Within(End)&&CaseStep(Line).Task!=PinText)return FString::Printf(TEXT("CLOSES %s // THE CASE WINDOW."),*FS47FreeformCases::Clock(End));
 }
 if(SlipToFollow()&&!PinText.StartsWith(TEXT("BEARING SLIP /")))
 {
  double Noon=FMath::FloorToDouble(Now/SecondsPerDay)*SecondsPerDay+12*3600.;if(Noon<=Now)Noon+=SecondsPerDay;
  if(Within(Noon))return TEXT("CLOSES 12:00 // THE BEARING SLIP.");
 }
 return FString();
}
void FS47FreeformSession::LoadNotePlan(const S47J::FObj& Saved)
{
 DaleAskList.Reset();PinKey.Reset();PinText.Reset();PinNight=0;bPinLive=false;PinCheckAt=-1;
 const S47J::FObj Plan=S47J::Obj(Saved,TEXT("notePlan"));if(!Plan.IsValid())return;
 {const FString K=S47J::Str(Plan,TEXT("pin")),T=S47J::Str(Plan,TEXT("pinRow"));if(!K.IsEmpty()&&K.Len()<=200&&T.Len()<=600){PinKey=K;PinText=T;PinNight=S47J::Int(Plan,TEXT("pinNight"));bPinLive=true;}}
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(Plan,TEXT("daleAsked")))
 {
  const TSharedPtr<FJsonObject>* O=nullptr;if(!V||!V->TryGetObject(O)||!O)continue;
  FDaleAsk A;A.Kind=S47J::Str(*O,TEXT("kind"));A.Row=S47J::Str(*O,TEXT("row"));A.Night=S47J::Int(*O,TEXT("night"));A.Base=S47J::Int(*O,TEXT("base"));A.bDone=S47J::Bool(*O,TEXT("done"));
  if((A.Kind==TEXT("look")||A.Kind==TEXT("map")||A.Kind==TEXT("log"))&&A.Row.StartsWith(TEXT("DALE ASKED / "))&&A.Row.Len()<=400&&DaleAskList.Num()<12)DaleAskList.Add(A);
 }
}
void FS47FreeformSession::SaveNotePlan(const S47J::FObj& Out)const
{
 // nothing kept writes nothing: an older save reads the same
 if(DaleAskList.IsEmpty()&&PinKey.IsEmpty())return;
 const S47J::FObj Plan=S47J::New();
 if(!PinKey.IsEmpty()){S47J::Set(Plan,TEXT("pin"),PinKey);S47J::Set(Plan,TEXT("pinRow"),PinText);S47J::Set(Plan,TEXT("pinNight"),PinNight);}
 TArray<TSharedPtr<FJsonValue>> Asks;
 for(const FDaleAsk& A:DaleAskList){const S47J::FObj O=S47J::New();S47J::Set(O,TEXT("kind"),A.Kind);S47J::Set(O,TEXT("row"),A.Row);S47J::Set(O,TEXT("night"),A.Night);S47J::Set(O,TEXT("base"),A.Base);S47J::Set(O,TEXT("done"),A.bDone);Asks.Add(MakeShared<FJsonValueObject>(O));}
 Plan->SetArrayField(TEXT("daleAsked"),Asks);
 S47J::Set(Out,TEXT("notePlan"),Plan);
}
FString FS47FreeformSession::DeadlineLine()const
{
 // (in the list's own words, so that the note marks that row: FS47FreeformSession::Tasks)
 if(const FErrand Lead=MainFieldLead();Lead.IsSet())return Lead.Full;
 if(Places)for(const TPair<FString,bool>& Slip:Places->SlipRows(WorldClock))if(!Slip.Value)return Slip.Key;
 const bool bShackWaits=LineShackWaitsForLanding();
 if(Director)for(const TPair<FString,bool>& Row:Director->MissionRows())
  if(!Row.Value&&!(bShackWaits&&FS47MissionMine::IsLineShackRow(Row.Key)))return Row.Key;
 if(Director){const FString Reported=Director->ReportedLine();if(!Reported.IsEmpty()&&!Director->ReportDone())return Reported;}
 if(Director)for(const TPair<FString,bool>& Trail:Director->MysteryTrailRows())if(!Trail.Value)return Trail.Key;
 const TArray<FString> Asks=DaleAskRows(); // TASKS-TEN-20261113 (change 7)
 return Asks.IsEmpty()?FString():Asks[0];
}
FString FS47FreeformSession::WorkActivities(FString* Card)const
{
 // TASKS-TEN-20261113 (change 4): the cards up now, one count everywhere (CardsUp); a case test is the case's own row (step 3 below)
 const int32 Pending=CardsUp();const FJob* Evening=nullptr;
 for(const FJob& J:Work)if(J.Stage!=EJobStage::Filed&&!J.bDuplicateRejected&&EveningGated(J)&&!Evening)Evening=&J;
 // LOOP-NIGHT-WATCH-20261113: the one coming up soonest (with two early cards and the night watch, the first in the list is not it)
 if(Evening){double Soon=0;const FJob* Soonest=NextEveningCard(Soon);if(Soonest&&!Soonest->bDuplicateRejected)Evening=Soonest;}
 // The array is what the whole station is working toward: whatever else is on the line, it stays in sight.
 const FString Goal=StationGoalLine();
 const auto* Next=Field&&Field->ArrayWear().bActive?Field->ArrayWear().NextBranch():nullptr;
 // D45-20261110 (Tom: the same number everywhere reads as static text): the count stands once, on the STATION GOAL line of the note and
 // the notebook (StationGoalLine), not after every other task and on every card as well.
 // M7-WALKIE-20261109: once the first shift is done, the field radio on the control room desk is Dale's way to the player and the
 // night's rules; until it is taken every line says where it is. (Out in the field where the player was taken, it is not on the desk.)
 const bool bOnDesk=Tutorial==0&&M&&M->FieldRadio&&M->FieldRadio->Ready()&&!M->FieldRadio->Owned()&&!M->FieldRadio->LeftOut();
 const bool bHall=bOnDesk&&M->FieldRadio->InHall(); // FIX-20261110: on the hall dresser
 const FString Radio=bOnDesk?FString(bHall?TEXT(" HALL DRESSER: TAKE THE FIELD RADIO (DALE, CHANNEL 1)."):TEXT(" CONTROL ROOM DESK: TAKE THE FIELD RADIO (DALE, CHANNEL 1).")):FString();
 // The card: the task in a line it has room for, then the walkie while there is room.
 const FString RadioCard=bOnDesk?FString(bHall?TEXT(" WALKIE: ON THE HALL DRESSER."):TEXT(" WALKIE: ON THE DESK.")):FString();
 const bool bDark=GoalWaits(WorldClock);
 // TASKS-TEN-20261113 (change 2): each answer says which of the night's rows it is (PickRow, ObjectiveRow): by default its own words
 auto Say=[this,Card,&Radio,&RadioCard](const FString& Full,const FString& Short=FString(),const FString& Row=FString())
 {
  if(Card)*Card=S47HudGauges::CardWith(Short.IsEmpty()?Full:Short,{RadioCard});
  PickRow=Row.IsEmpty()?Full:Row;
  return Full+Radio;
 };
 auto SayGoal=[&]()
 {
  const FString Missing=Field->BranchNeeds(*Next);
  const FString Short=Missing.IsEmpty()?FString::Printf(TEXT("ANTENNA %s // REPAIR THE %s: PARTS IN HAND."),Next->Junction,Next->Title)
   :FString::Printf(TEXT("ANTENNA %s // THE %s NEEDS %s."),Next->Junction,Next->Title,*Missing.ToUpper());
  return Say(Goal,Short);
 };
 // 1. BLOCKING NOW. CASES-OPS-20261109: a case's result sheet on the printer: it says what the test showed. LOOP-1-20261109: a bearing
 // slip once it is the printer's turn (a job's paper first). (The power, a take under way and RETAIN are the Objective's and the
 // receiver's own steps, before this ladder: Objective, NextAction.)
 if(!CaseSheets.IsEmpty()&&IsBearingSlip(CaseSheets[0])){if(SheetIndex()==0)return Say(FString(TEXT("PRINTER: COLLECT THE BEARING SLIP.")),TEXT("PRINTER // BEARING SLIP."));}
 else if(!CaseSheets.IsEmpty())return Say(FString::Printf(TEXT("PRINTER: COLLECT THE RESULT SHEET FOR %s."),FS47FreeformCases::Def(CaseSheets[0].Line).Title),TEXT("PRINTER // CASE RESULT SHEET."));
 // TELEX-20261109 (Tom's words on the HUD, "TELEX: A reply is waiting"): once the HUD's second line, now (TASKS-TEN-20261113, change 5)
 // a paper waiting like the printer's
 if(const FString Telex=TelexLine();!Telex.IsEmpty())return Say(TEXT("TELEX (control room): ")+Telex.Mid(7)+TEXT(". TEAR IT OFF AT THE TELEX."),TEXT("TELEX // ")+Telex.Mid(7).ToUpper()+TEXT("."));
 // TASKS-TEN-20261113 (change 10): the pinned matter's next step, once nothing blocks
 {FString PinFull,PinShort;if(PinnedStep(PinFull,PinShort))return Say(PinFull,PinShort,PinKey.StartsWith(TEXT("card"))||PinKey.StartsWith(TEXT("matter:"))?PinKey:PinKey.StartsWith(TEXT("repair:"))?PinFull:PinText);} // PLAY2-REPAIR-20261124: a repair's row as Tasks has it now
 // 2. A WINDOW OPEN NOW (TASKS-TEN-20261113): be there for it.
 {FString Open;if(WindowOpenStep(Open))return Say(Open);}
 const int32 Urgent=UrgentCase(true);const FCaseStep Step=Urgent>=0?CaseStep(Urgent):FCaseStep();
 // 3. A PAID CARD THAT IS UP: a planned case test's job, then the cards at OPS.
 if(Step.Step==ECaseStep::RunPlan&&PlannedFieldTest(Urgent)<0)return Say(Step.Next,Step.Card,Step.Task);
 // R8D-20261117 (first-hour critic 4: the desk and the slip pulled opposite ways): on day one with a live slip, one ordered line
 if(Pending>0&&DayNumber<=1&&Places)if(const FString Due=Places->SlipDue(WorldClock);!Due.IsEmpty()){FString Short;const FString Full=CardsThenSlip(Pending,Due,Short);return Say(Full,Short,TEXT("cards"));}
 if(Pending>0)return Say(FString::Printf(TEXT("OPS (corner PC), DAILY WORK: SELECT ONE OF %d UNFINISHED OBSERVATIONS; TRACK, POINT, ACQUIRE, TUNE AND REGISTER THE NEXT RESULT. COMPLETED RESULTS ARE IN EARLIER WORK."),Pending),
  FString::Printf(TEXT("OPS // %d JOB CARD%s UP."),Pending,Pending==1?TEXT(""):TEXT("S")),TEXT("cards"));
 // LOOP-R7B-20261116: night 1 from 02:00 with nothing up and no card ahead tonight: the night is over, said as the next step
 if(FirstNightRest()&&(!Evening||WindowShut(*Evening)))return Say(FString(FirstNightRestRow()),TEXT("REST UNTIL MORNING // THE NIGHT IS QUIET FROM HERE."));
 // 4. THE NIGHT WATCH OR THE EVENING'S CARD WITH ITS TIME. LOOP-NIGHT-WATCH-20261113 (Tom 13 November: «nattevakta gå foran»): from
 // 19:00 the night's cards and the night watch's notice lead (NightBeforeGoal), and the goal is said after them.
 const bool bNightFirst=NightBeforeGoal();
 const FString CardRow=Evening?TEXT("card:")+Evening->Id:FString();
 auto SayEvening=[&]()
 {
  // LOOP-DIRECTION-20261120: the card names the errand where it fits (ErrandCard); else as before
  const FString ErrandShort=NightWatch(*Evening)?ErrandCard(FS47FreeformCases::Clock(EveningUp(*Evening)),ErrandNow().Short):FString();
  if(NightWatch(*Evening)&&!ErrandShort.IsEmpty())return Say(Goal.IsEmpty()?EveningLine(*Evening):EveningLine(*Evening)+TEXT(" ")+Goal,ErrandShort,CardRow);
  if(NightWatch(*Evening))return Say(Goal.IsEmpty()?EveningLine(*Evening):EveningLine(*Evening)+TEXT(" ")+Goal,
   FString::Printf(TEXT("NIGHT WATCH // %s AT %s. TILL THEN%s"),*FString(FS47Observing::Runs()[Evening->Source].Source).ToUpper(),*FS47FreeformCases::Clock(EveningUp(*Evening)),
    SlipToFollow()?TEXT(": THE SLIP ON THE MAP."):TEXT(", YOUR OWN TIME.")),CardRow);
  return Say(Goal.IsEmpty()?EveningLine(*Evening):EveningLine(*Evening)+TEXT(" ")+Goal,
   WindowShut(*Evening)?FString::Printf(TEXT("TRACKING // %s CLOSED, NEXT EVENING %s."),*FString(FS47Observing::Runs()[Evening->Source].Source).ToUpper(),*FS47FreeformCases::Clock(EveningUp(*Evening))) // WHY-GREY-20261115
   :FString::Printf(TEXT("TRACKING // %s IN VIEW FROM %s. TILL THEN, DAY WORK."),*FString(FS47Observing::Runs()[Evening->Source].Source).ToUpper(),*FS47FreeformCases::Clock(EveningUp(*Evening))),CardRow);
 };
 if(Evening&&bNightFirst)return SayEvening();
 // 5. A DEADLINE BEFORE NOON: the slip's circle, a report, worth a look, what Dale asked.
 if(const FString Due=DeadlineLine();!Due.IsEmpty())return Say(Due);
 // 6. FREE TIME. With the parts in hand the station's own goal comes first of it, in daylight (today's rule).
 if(Next&&Field->BranchNeeds(*Next).IsEmpty()&&!bDark&&!bNightFirst)return SayGoal();
 // a case's step (a field test made ready waits for its window: it is named with its time on the note, and is no next step before)
 if(Urgent>=0&&!FieldWindowWaits(Urgent))return Say(Step.Next,Step.Card,Step.Task.IsEmpty()?Step.Next:Step.Task);
 if(M&&M->Night&&M->Night->Album&&M->Night->Album->PendingLabPhoto())return Say(FString(TEXT("PHOTO LAB: DEVELOP, FIX AND COLLECT YOUR EXPOSED PHOTOGRAPH AT THE WET BENCH.")),TEXT("PHOTO LAB // DEVELOP YOUR EXPOSED FILM AT THE WET BENCH."));
 if(ServiceGuide==1)return Say(ServiceObjective());
 if(Gear&&Gear->AnyLeft())return Say(Gear->TaskLine(),Gear->TaskLine());
 // An idle loan logger is an option, not the next thing to do: it never again stands in front of the goal (T16-17, 10).
 if(Field&&Field->LoggerAccess()&&(Field->FieldLogger().Pressing()||(Goal.IsEmpty()&&!Evening)))return Say(Field->FieldLogger().NextAction());
 if(Evening)return SayEvening();
 // Said only when it is true: what stops a rest says so itself. LOOP-NIGHT-WATCH-20261113: and not from 19:00 until 02:30 of a shift
 // from day 2 (RestSuggestedAt), unless he is worn out: the small hours are the night's, and the night watch keeps him in them.
 const bool bWorn=Fatigue&&Fatigue->Level()>=S47Thoughts::ExhaustedFrom;
 const bool bCanRest=(!Director||Director->RestBlock().IsEmpty())&&RestSuggestedAt(WorldClock,DayNumber,RulesLive(),bWorn);
 // The reference check pays nothing: a player short of money needs to hear where paid work comes from.
 if(Cash<5||Loan>0)return Say(bCanRest?TEXT("OPS: TODAY'S PAID WORK IS DONE. REST UNTIL MORNING FOR NEW PAID OBSERVATIONS; THEIR PAY GOES FIRST TO WHAT YOU OWE STORES (REQ ON OPS)."):TEXT("OPS: TODAY'S PAID WORK IS DONE. NEW PAID OBSERVATIONS COME WITH THE MORNING; THEIR PAY GOES FIRST TO WHAT YOU OWE STORES (REQ ON OPS)."),
  bCanRest?TEXT("OPS // TODAY'S PAID WORK IS DONE. REST UNTIL MORNING FOR MORE."):TEXT("OPS // TODAY'S PAID WORK IS DONE. MORE COMES WITH THE MORNING."));
 // TASKS-TEN-20261113 (change 3): a goal that only waits for daylight is no task: never the line itself, only the half-line said after
 // the night's last line (as LOOP-NIGHT-WATCH-20261113 had it from day 2; now always).
 if(!Goal.IsEmpty()&&!bDark)return SayGoal();
 // FIX10-3 (M3): the loop from here is out and back: the camera, then the photo lab's wet bench.
 const FString DoneLine=bCanRest?TEXT("OPS: TODAY'S PAID WORK IS DONE. GO OUT WITH THE CAMERA: PHOTOGRAPHS AND SAMPLES ARE YOUR EVIDENCE. DEVELOP FILM AT THE WET BENCH IN THE PHOTO LAB. ARRAY REPAIRS: ARRAY (left PC). OPTIONAL: A REFERENCE CHECK AT DAILY WORK, NO PAY. OR REST."):TEXT("OPS: TODAY'S PAID WORK IS DONE. GO OUT WITH THE CAMERA: PHOTOGRAPHS AND SAMPLES ARE YOUR EVIDENCE. DEVELOP FILM AT THE WET BENCH IN THE PHOTO LAB. ARRAY REPAIRS: ARRAY (left PC). OPTIONAL: A REFERENCE CHECK AT DAILY WORK, NO PAY.");
 return Say(Goal.IsEmpty()?DoneLine:DoneLine+TEXT(" ")+Goal,
  bCanRest?TEXT("OPS // PAID WORK DONE. GO OUT WITH THE CAMERA, OR REST."):TEXT("OPS // PAID WORK DONE. GO OUT WITH THE CAMERA."),DoneLine);
}
const FS47FreeformSession::FJob* FS47FreeformSession::DayThreeReference(bool bNight)const
{
 const FJob* Job=Work.FindByPredicate([bNight](const FJob& Card){return Card.Id==(bNight?NightReferenceId:DayReferenceId);});
 if(!Job||Job->Stage<EJobStage::Registered||!Job->bPrinted||Job->OriginalPage.IsEmpty())return nullptr;
 if(Job->ReferenceEndedAt<Job->ReferenceClock||!ReferenceWindow(Job->ReferenceClock,bNight)||!ReferenceWindow(Job->ReferenceEndedAt,bNight))return nullptr;
 return Job;
}
double FS47FreeformSession::DayThreeReferenceOpens()const
{
 if(!bActive||Tutorial>0||DayNumber!=3)return 0;
 if(const FJob* Current=CurrentJob();Current&&(Current->Stage==EJobStage::Integrating||(Current->bControl&&Current->ControlAt<8)))return 0;
 const bool bNight=WorldClock>=2.*SecondsInDay+19*3600.;
 if(Work.ContainsByPredicate([bNight](const FJob& Job){return Job.Id==(bNight?NightReferenceId:DayReferenceId);}))return 0;
 if(bNight)
 {
  if(!DayThreeReference()||!ReferenceWindow(WorldClock,true))return 0;
  return 2.*SecondsInDay+19*3600.;
 }
 if(!Work.ContainsByPredicate([](const FJob& Job)
 {
  return Job.Day==3&&Job.bGenerated&&Job.CaseTest<0&&!ReferenceCheck(Job)&&!Job.bDuplicateRejected&&Job.bPaid&&Job.Stage>=EJobStage::Registered;
 }))return 0;
 const double Rise=FS47FreeformJobs::DayWorkUp(3,0,0,19*3600.);
 return Rise>=0?2.*SecondsInDay+Rise:0;
}
bool FS47FreeformSession::CanStartDayThreeReference()const
{
 const double Opens=DayThreeReferenceOpens();
 return Opens>0&&WorldClock>=Opens&&ReferenceWindow(WorldClock,WorldClock>=2.*SecondsInDay+19*3600.);
}
bool FS47FreeformSession::StartReferenceCheck()
{
 if(!bActive||Tutorial>0||!RequirePower())return false;
 const bool bPaired=CanStartDayThreeReference();
 if(!bPaired&&Work.ContainsByPredicate([this](const FJob& J){return J.Stage!=EJobStage::Filed&&!J.bDuplicateRejected&&!EveningGated(J);}))return false;
 FJob J;J.Day=DayNumber;J.Slot=0;J.Source=0;
 const bool bNight=bPaired&&DayThreeReference()!=nullptr;
 J.Id=bPaired?FString(bNight?NightReferenceId:DayReferenceId):FString::Printf(TEXT("FF-D%04d-REFERENCE-%04d"),DayNumber,Work.Num());
 J.Card=FS47FreeformJobs::Make(JobSeed,DayNumber,0,0);J.bGenerated=true;J.bPaid=true;
 if(bPaired)
 {
  J.Card.Receiver.Card.ReplaceInline(TEXT("FULL PAY FOR TWO DAYS"),TEXT("UNPAID STATION CHECK"));
  FString Purpose=TEXT("DAY 3 / Keep a five-point cross on 3C 286 as a baseline for tonight.");
  if(const FJob* Day=DayThreeReference())
   Purpose=FString::Printf(TEXT("NIGHT 3 / Repeat the daylight cross on 3C 286. Set %.3f MHz, gain %.2f, bandwidth %.2f kHz as on the daylight original."),Day->ReferenceTunedMHz,Day->RecordingGain,Day->RecordingBandwidth);
  J.Card.Receiver.Card=Purpose+TEXT("\n\n")+J.Card.Receiver.Card;
 }
 else J.Card.Receiver.Card=TEXT("OPTIONAL REFERENCE CHECK / NO PAYMENT\nRetain a fresh instrument baseline using the usual tracking cross and receiver. This check creates no incident or cause by itself.\n\n")+J.Card.Receiver.Card;
 Work.Add(J);
 SelectJob(Work.Num()-1);
 Changed(bNight?TEXT("TRACKING (right PC): repeat the 3C 286 cross for the night log."):TEXT("TRACKING (right PC): POINT TO 3C 286 FOR THE REFERENCE CHECK. ITS ORIGINAL IS KEPT AS A BASELINE; NO PAY."));return true;
}
bool FS47FreeformSession::CancelFieldTest(int32 Line)
{
 const int32 Test=PlannedFieldTest(Line);const auto* C=Cases.Get(Line);
 if(Test<0||!C||C->PlannedJob.IsEmpty()||C->Results[Test].bDone)return false;
 Cases.CancelPlan(Line);if(Line==2&&CaseField)CaseField->ResetPlan();if(FieldFocus==Line)FieldFocus=-1;
 Changed(TEXT("OPS / CASE BOARD: Field plan cleared, no result recorded. You may plan another field test."));return true;
}
bool FS47FreeformSession::CancelCaseJob(int32 Line)
{
 // A receiver test that cannot be met (no fuel, no relay, window gone) must not lock the case. Only before anything is pointed or recorded.
 const auto* C=Cases.Get(Line);if(!C||C->Planned<0||PlannedFieldTest(Line)>=0||C->PlannedJob.IsEmpty())return false;
 const int32 I=Work.IndexOfByPredicate([&](const FJob& J){return J.Id==C->PlannedJob&&J.CaseLine==Line&&!J.bCaseRecorded;});
 // CASETEST-20261109: pointed (or stopped by a spoil) is still before the recording: it can go. Not while it records.
 if(Work.IsValidIndex(I)&&Work[I].Stage>EJobStage::Pointed){Feedback=S47TextCritic::T(TEXT("Recording now: let it finish and register it. Cancel on the case board only before START RECORDING."),TEXT("That test is recording now: let it finish and register it. Cancel it on the case board only before START RECORDING."));Changed(Feedback);return false;}
 if(Work.IsValidIndex(I)){if(Selected==I){Settle=0;bCrossRunning=false;}Work.RemoveAt(I);if(Selected>I)--Selected;else if(Selected==I)Selected=FMath::Max(0,Work.IndexOfByPredicate([](const FJob& J){return J.Stage!=EJobStage::Filed;}));}
 Cases.CancelPlan(Line);
 Changed(TEXT("OPS / CASE BOARD: Test plan cleared, no result recorded. You may plan another test."));return true;
}
bool FS47FreeformSession::FieldTestExpectsPresent(int32 Line,int32 Test)const
{
 // Only the planned field test is answered, so world code cannot read the hidden cause freely.
 const auto* C=Cases.Get(Line);return C&&PlannedFieldTest(Line)==Test&&FS47FreeformCases::PresentFor(Line,C->Truth,Test);
}
bool FS47FreeformSession::ReportFieldTest(int32 Line,int32 Test,bool bValid,bool bPresent,const FString& Evidence)
{
 if(PlannedFieldTest(Line)!=Test)return false;bool First=false;
 const FString Plan=Cases.Get(Line)?Cases.Get(Line)->PlannedJob:FString();
 if(!Cases.Record(Line,Test,DayNumber,bValid,bPresent,First))return false;
 const auto& D=FS47FreeformCases::Def(Line);
 if(!bValid)
 {
  // CASETEST-20261109: an invalid control stays planned, so it is taken again with no new plan. A fresh plan ID all the same: the
  // Visitors' field state is reset so nothing of the failed run is borrowed.
  // PLAN-CHECK-5 / P3: a pointed-out control keeps its place on the fresh id
  const FString Again=S47PointOut::Tag(FString::Printf(TEXT("FIELD-D%04d-CASE%d-T%d"),DayNumber,Line+1,Test+1),S47PointOut::PickOf(Plan));
  const bool bAgain=!Cases.TrailCold(Line,DayNumber)&&Cases.Plan(Line,Test,Again);
  if(bAgain&&Line==2&&CaseField)CaseField->ResetPlan();
  Feedback=TEXT("Field test INVALID: ")+Evidence.Left(200)+(bAgain?TEXT(" It stays planned: prepare it again and take it once more, no new plan needed."):TEXT(" Plan it again on the case board."));Changed(Feedback);return true;
 }
 TArray<FString> Out;for(int32 I=0;I<FS47FreeformCases::CauseCount;++I)if(FS47FreeformCases::PresentFor(Line,I,Test)!=bPresent&&Cases.Excluded(Line,I))Out.Add(D.Causes[I]);
 const FString Result=FS47FreeformCases::TestResultText(Line,Test,bPresent);
 QueueResultSheet(Line,Test,S47PointOut::Shown(Plan)); // CASES-OPS-20261109: printed at SARO as the record comes in (PLAN-CHECK-5: the id as shown)
 RecordEvidence(FString::Printf(TEXT("case%d-test%d"),Line+1,Test+1),FString::Printf(TEXT("CASE / %s\nFIELD TEST / %s / DAY %d\nRESULT / %s\nPREDICTION / %s\nRULES OUT / %s\nRECORD / %s"),D.Title,*FString(D.Tests[Test].Name).ToUpper(),DayNumber,*Result,*FS47FreeformCases::Prediction(Line,Test),*FString::Join(Out,TEXT(", ")),*Evidence.Left(400)));
 FString Text=Out.IsEmpty()?FString::Printf(TEXT("Field test retained. %s: the records disagree, and rule nothing out."),*Result):FString::Printf(TEXT("Field test retained. %s: rules out %s."),*Result,*FString::Join(Out,TEXT(" and ")));
 if(First){AddItem(TEXT("relay"),1);Text+=TEXT(" Station management credits one service relay to the depot for documented test work.");}
 if(Cases.Remaining(Line)==1)Text+=TEXT(" Only one explanation survives: register the conclusion on the case board.");
 Changed(Text+TEXT(" Its result sheet is at the SARO printer."));return true;
}
void FS47FreeformSession::OpenCaseFor(const FString& FindingId)
{
 const int32 Line=FS47FreeformCases::LineForFinding(FindingId);
 // Whether the case is new or not, the wind no longer covers it.
 const bool bBeyondWind=FindingId.StartsWith(TEXT("taken-"))||FindingId.StartsWith(TEXT("flood-room-"));
 if(bBeyondWind)Cases.RuleOutWind(Line);
 // A night's record out on the land is a lead in the case it belongs to (FS47Happenings), and opens it if it is the first.
 if(Line>=0&&(FS47Happenings::IsNightFinding(FindingId)||Line==FS47FreeformCases::LandLine))
 {
  const auto* Was=Cases.Get(Line);const bool bNew=!(Was&&Was->bOpen);
  if(Line==FS47FreeformCases::LandLine&&Was&&Was->bConcluded&&Was->bByPieces&&!Was->bHive&&PieceFromHive(Line,FindingId))return;
  Cases.AddLead(Line,FindingId,DayNumber,FMath::Fmod(WorldClock,86400.));
  const auto* CaseNow=Cases.Get(Line);
  if(!bNew||!(CaseNow&&CaseNow->bOpen))return;
 }
 // Tom, 9 November: the interval case waits for its comparison's registration at OPS (FirstCaseHeld, OpenFirstCase).
 else if(Line<0||(Line==0&&FirstCaseHeld())||!Cases.Open(Line,DayNumber,FMath::Fmod(WorldClock,86400.)))return;
 // The reel deck's review says it in its own one message, with the job's next step (CASES-OPS-20261109).
 if(FindingId==TEXT("pulse-review")){Changed();return;}
 // A late line (M7) has no test to choose until there is something to compare: its other place first.
 if(S47Feedback::TierOf(S47Feedback::EEvent::NewCase)==S47Feedback::ETier::Phase)TierSound(S47Feedback::ETier::Phase,true);Changed(CaseNewsLine(Line,TEXT("New case opened: ")+FString(FS47FreeformCases::Def(Line).Title)+(bBeyondWind?TEXT(". Wind is ruled out. Two explanations are left. Choose a test on the OPS case board."):Line==FS47FreeformCases::LandLine?TEXT(". Three explanations fit. A control uses the kit you have; see the OPS case board."):Line>=FS47FreeformCases::LateFirst?TEXT(". Three explanations fit. The OPS case board says where else to look."):TEXT(". Three explanations fit. Choose a test on the OPS case board."))));
}
bool FS47FreeformSession::FirstCaseHeld()const
{
 if(const auto* C=Cases.Get(0);!C||C->bOpen)return false;
 // D45-20261110: a comparison retained before its chart was collected (Chart) waits for its registration the same way
 return Work.ContainsByPredicate([](const FJob& J){return J.bAnomaly&&J.bAudioReviewed&&J.CaseTest<0&&!Specialized(J.Phenomenon)&&(J.Stage==EJobStage::Chart||J.Stage==EJobStage::Recorded)&&!J.bDuplicateRejected;});
}
// FIRSTHOUR-20261122: the first morning opens the first case on what the first night left (S47FirstDay.cpp, StepFirstMorning)
bool FS47FreeformSession::OpenFirstHourCase(double RefClock,const FString& Lead)
{
 if(!Cases.Open(0,DayNumber,FMath::Fmod(WorldClock,86400.)))return false;
 if(RefClock>0&&FMath::IsFinite(RefClock))Cases.SetReference(0,NightOf(RefClock),FMath::Fmod(RefClock,86400.));
 if(!Lead.IsEmpty())Cases.AddLead(0,Lead,DayNumber,FMath::Fmod(WorldClock,86400.));
 UpdateMysteries();
 TierSound(S47Feedback::ETier::Phase,true);
 Changed(CaseNewsLine(0,TEXT("New case opened: ")+FString(FS47FreeformCases::Def(0).Title)+TEXT(". The first night's signal is filed with it. Three explanations fit. Choose a test on the OPS case board.")));
 UE_LOG(LogTemp,Display,TEXT("S47: first hour: case %s opened, source %s%s"),FS47FreeformCases::Def(0).Title,*FS47FreeformCases::Clock(FMath::Fmod(FMath::Max(0.,RefClock),86400.)),Lead.IsEmpty()?TEXT(""):*(TEXT(", lead ")+Lead));
 return true;
}
bool FS47FreeformSession::FirstHourCaseRows(TArray<FS47Task>& Result) const
{
 if(!FS47Happenings::FirstHourOn()||!HasFinding(TEXT("firsthour-morning")))return false;
 if(SimpleCasesOn()||CasesHeld())return false; // CASES-WARD-20261124: no tests to choose
 const auto* C=Cases.Get(0);
 if(!C||!C->bOpen||C->bConcluded||C->Planned>=0||Cases.Remaining(0)<=1)return false;
 int32 N=0;
 for(int32 T=0;T<FS47FreeformCases::TestCount;++T)if(FS47FreeformCases::Offered(0,T)&&!C->Results[T].bDone){const FString Row=FS47Happenings::FirstHourCaseRow(T);if(!Row.IsEmpty()){Result.Add({Row,false});++N;}}
 return N>0;
}
bool FS47FreeformSession::OpenFirstCase(const FJob& J)
{
 // Opened now, the day and clock of the registration; the SOURCE line keeps the original's own clock (SetReference).
 if(!Cases.Open(0,DayNumber,FMath::Fmod(WorldClock,86400.)))return false;
 if(J.ReferenceClock>0)Cases.SetReference(0,NightOf(J.ReferenceClock),FMath::Fmod(J.ReferenceClock,86400.));
 UpdateMysteries();return true;
}
bool FS47FreeformSession::PlanCaseTest(int32 Line,int32 Test)
{
 if(Tutorial>0){Feedback=TEXT("Finish the FIRST SHIFT observation before planning a separate case test.");Changed(Feedback);return false;}
 const auto* C=Cases.Get(Line);
 if(!C||!C->bOpen||C->bConcluded||Test<0||Test>=FS47FreeformCases::TestCount){Feedback=TEXT("No open case can take that test.");return false;}
 if(C->Planned>=0){Feedback=TEXT("A test for this case is already planned: ")+S47PointOut::Shown(C->PlannedJob)+TEXT(". Run it before planning another.");return false;}
 if(C->Results[Test].bDone){Feedback=TEXT("That test is already retained. Its result does not change by repeating it.");return false;}
 {
  const auto& Def=FS47FreeformCases::Def(Line).Tests[Test];
  if(Def.Access&&!Cases.HasAccess(Def.Access)){Feedback=TEXT("This test needs the field logger on loan. Conclude THE REPEATED INTERVAL to have one approved.");return false;}
  const FString Unavailable=FS47FreeformCases::UnavailableReason(Line,Test,HasKit(TEXT("logger2")));
  if(!Unavailable.IsEmpty()){Feedback=Unavailable;return false;}
  if(Cases.Remaining(Line)<=1){Feedback=FS47FreeformCases::Def(Line).Mystery?TEXT("Only one explanation is left: file your assessment on the case board."):TEXT("Only one explanation is left: register the supported conclusion on the case board.");Changed(Feedback);return false;}
  if(Cases.TrailCold(Line,DayNumber)){Feedback=S47TextCritic::T(TEXT("The trail is cold: a new control would show nothing. You can still file your assessment."),TEXT("The trail has gone cold: a fresh control would no longer show anything about that night. You can still file your assessment."));Changed(Feedback);return false;}
  if(const FString Need=LandTestNeeds(Line,Test);!Need.IsEmpty()){Feedback=TEXT("This control needs ")+Need+TEXT(".");Changed(Feedback);return false;}
  if(FS47FreeformCases::FieldCondition(Def.Condition))
  {
   FString Id=FString::Printf(TEXT("FIELD-D%04d-CASE%d-T%d"),DayNumber,Line+1,Test+1);
   // PLAN-CHECK-5 / P3 (S47PointOut.h): a pointed-out control takes its one place now, on its plan id, and on the map
   FString Pointed;
   if(Def.Condition==ECaseCondition::PointedOut&&S47PointOut::On()){const S47PointOut::FPick P=S47PointOut::PickFor(*this);Pointed=P.Place;if(!Pointed.IsEmpty())Id=S47PointOut::Tag(Id,P);}
   if(!Cases.Plan(Line,Test,Id))return false;
   if(!Pointed.IsEmpty()&&Places&&!Places->Found(Pointed))Places->Hear(Pointed);
   if(!Pointed.IsEmpty())UE_LOG(LogTemp,Display,TEXT("S47: case %d test %d points out %s (%s)"),Line+1,Test+1,*Pointed,*Id);
   if(Line==2&&CaseField)CaseField->ResetPlan();
   const bool Focused=FocusFieldTest(Line);
   Feedback=Focused?TEXT("Field test planned. ")+FieldNextAction(Line):TEXT("Field plan retained. Finish the active recording or control, then choose Follow this field test on CASE BOARD.");Changed(Feedback);return true;
  }
 }
 FJob J;J.Id=FString::Printf(TEXT("FF-D%04d-CT%d-%d"),DayNumber,Test+1,Work.Num());J.Day=DayNumber;J.Slot=1;J.Source=1; // Tom 13 Nov: no case number in the job id shown at DAILY WORK; the job keeps CaseLine
 J.Card=FS47FreeformJobs::Make(JobSeed,DayNumber,1,1);J.bGenerated=true;J.CaseLine=Line;J.CaseTest=Test;
 const auto& T=FS47FreeformCases::Def(Line).Tests[Test];
 J.Card.Receiver.Card=TEXT("CASE TEST / ")+FString(T.Name).ToUpper()+TEXT("\n")+T.Instruction+TEXT("\n\n")+FS47FreeformJobs::Restamp(J.Card.Receiver.Card,J.Card.SuggestedClock); // DAY-WORK-20261124: a case test keeps its own hour
 if(!Cases.Plan(Line,Test,J.Id))return false;
 FieldFocus=-1;bGuideFocus=false;
 Work.Add(J);
 const FJob* Current=CurrentJob();if(!Current||Current->Stage==EJobStage::New||Current->Stage==EJobStage::Filed)Selected=Work.Num()-1;
 Feedback=TEXT("Case test planned: ")+FString(T.Name)+TEXT(". Job ")+J.Id+(Selected==Work.Num()-1?TEXT(" is selected: carry it out at TRACKING (right PC) and receiver."):TEXT(" is on the OPS list, but another job is still selected. Finish that job, or select the CASE row in DAILY WORK, before recording."));Changed(Feedback);return true;
}
FString FS47FreeformSession::CasePaidWords(const TCHAR* What,int32 Paid)
{
 // LOOP-CASH-20261123: with s47.econ.CaseTestsUnpaid a case test credits the case, not money; the old words with the switch off
 return Paid>0?FString::Printf(TEXT("%s, $%d credited."),What,Paid):FString::Printf(TEXT("%s for the case; a case test is the case's own work, not a paid card."),What);
}
void FS47FreeformSession::RecordCaseResult(FJob& J)
{
 J.bCaseRecorded=true;const int32 Line=J.CaseLine,Test=J.CaseTest;const bool bPresent=CaseObserved(J);bool First=false;
 if(!Cases.Record(Line,Test,DayNumber,J.bCaseValid,bPresent,First)){Changed(FString::Printf(TEXT("%s It was NOT counted as a case test: the case no longer has this test planned. Open OPS / CASE BOARD to see what the case needs."),*CasePaidWords(TEXT("Recording registered"),LastPay)));return;}
 if(!J.bCaseValid)
 {
  // CASETEST-20261109: only a recording spoiled before SpoilCaseTest stopped them (an older save) gets here. Planned again at once, as
  // a new job (this one is paid and filed); J is not used after PlanCaseTest, which adds to Work.
  const bool bAgain=PlanCaseTest(Line,Test);
  Feedback=FString::Printf(TEXT("%s The case test was spoiled during the recording and counts for nothing. %s"),*CasePaidWords(TEXT("Observation registered"),LastPay),bAgain?*(TEXT("It is planned again as job ")+Work.Last().Id+TEXT(": record it once more.")):TEXT("Plan it again on the case board."));Changed(Feedback);return;
 }
 const auto& D=FS47FreeformCases::Def(Line);
 TArray<FString> Out;for(int32 I=0;I<FS47FreeformCases::CauseCount;++I)if(FS47FreeformCases::PresentFor(Line,I,Test)!=bPresent)Out.Add(D.Causes[I]);
 const FString Result=FS47FreeformCases::ResultText(Line,bPresent);
 QueueResultSheet(Line,Test,J.Id); // CASES-OPS-20261109: the result on paper, at the printer
 RecordEvidence(FString::Printf(TEXT("case%d-test%d"),Line+1,Test+1),FString::Printf(TEXT("CASE / %s\nTEST / %s / DAY %d / ORIGINAL %s-original\nRESULT / %s\nPREDICTION / %s\nRULES OUT / %s"),D.Title,*FString(D.Tests[Test].Name).ToUpper(),DayNumber,*J.Id,*Result,*FS47FreeformCases::Prediction(Line,Test),*FString::Join(Out,TEXT(", "))));
 FString Text=FString::Printf(TEXT("%s %s: rules out %s."),*CasePaidWords(TEXT("Case test registered"),LastPay),*Result,*FString::Join(Out,TEXT(" and ")));
 if(First){AddItem(TEXT("relay"),1);Text+=TEXT(" Station management credits one service relay to the depot for documented test work.");}
 if(Cases.Remaining(Line)==1)Text+=TEXT(" Only one explanation survives: register the conclusion on the case board.");
 Changed(Text+TEXT(" The result sheet is printing: collect it at the printer."));
}
void FS47FreeformSession::StepCaseReplies()
{
 for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)
 {
  if(!Cases.ReplyDue(Line,DayNumber))continue;
  const auto* Answer=Cases.Reply(Line);const auto* Y=FS47FreeformCases::Def(Line).Mystery;
  // Spent first: what follows happens once, and a Continue finds it done.
  Cases.MarkReplied(Line);if(!Answer||!Y)continue;
  // CASE-TOKENS-20261202 (s47.case.Tokens): the reply says what the filing's access opens, and where
  const FString Token=FS47FreeformCases::Def(Line).Access?FString(FS47FreeformCases::Def(Line).Access):FString();
  // CASE-HONEST-20261203 (s47.case.Honest): a report on what the Hive left is only received; nobody acts on it, Dr. Ward answers Monday
  const bool bReceivedOnly=Line==FS47FreeformCases::HiveFollowupLine||(S47CaseHonest::On()&&Cases.Get(Line)->bHive);
  const FString TokenLine=S47CaseTokens::On()&&!bReceivedOnly?S47CaseTokens::TelexLine(Token):FString();
  const FString Page=bReceivedOnly?FString(S47CaseHonest::FiledTelex()):TokenLine.IsEmpty()?FString(Answer->Text):FString(Answer->Text)+TEXT("\n\n")+TokenLine;
  RecordEvidence(FString::Printf(TEXT("case%d-reply"),Line+1),Page);
  // TELEX-20261109: it prints on the telex, and is a paper only once it is torn off there (TearOffTelex). A full machine (or no room
  // for it) files it as before, so that nothing is lost.
  const FString DocId=FString::Printf(TEXT("freeform-case%d-reply"),Line+1),Stamp=FString::Printf(TEXT("SARO TELEX / DAY %d"),DayNumber);
  const bool bOnMachine=QueueTelex(DocId,Y->ReplyTitle,Stamp,Page);
  if(!bOnMachine&&M&&M->Story)
  {
   FS47Doc Doc;Doc.Id=DocId;Doc.Title=Y->ReplyTitle;Doc.Kind=TEXT("telex");Doc.Stamp=Stamp;
   Doc.Page=Page;Doc.Transcript=Page;M->Story->AddDoc(Doc);
  }
  FString Note=bOnMachine?FString(TEXT("The telex in the control room is printing: "))+Y->ReplyTitle+TEXT(". Tear it off at the machine."):FString(Y->ReplyTitle)+TEXT(" has come in on the telex. It is in the tray at OPS.");
  switch(bReceivedOnly?FS47FreeformCases::EReply::None:Answer->Effect)
  {
   case FS47FreeformCases::EReply::Spare:AddItem(TEXT("fuse"),1);break;
   case FS47FreeformCases::EReply::CallOut:
   {
    // Never into debt over this: what is there goes, and that is the end of it.
    const int32 Charge=FMath::Min(Cash,int32(FS47FreeformCases::CallOutCharge));
    if(Charge>0&&Spend(Charge))Note+=FString::Printf(TEXT(" $%d charged."),Charge);
    break;
   }
   case FS47FreeformCases::EReply::FeederFault:SetPowerFault(true);break;
   default:break;
  }
  if(!TokenLine.IsEmpty())Note+=TEXT(" ")+S47CaseTokens::ToastLine(Token);
  Changed(Note);
 }
}
int32 FS47FreeformSession::SheriffTrust() const
{
 // Follows from what has been filed, so an older save has it too. Nothing is stored. Any case carried to a conclusion and filed
 // counts, whatever it concluded: the county trusts a station that finishes what it starts, not one that says what it wants to hear.
 int32 Trust=0;
 for(int32 Line=0;Line<FS47FreeformCases::HiveFollowupLine;++Line)if(const auto* C=Cases.Get(Line);C&&C->bConcluded)++Trust;
 // And a missing man's truck called in (FS47Happenings): the county remembers who rang.
 for(const auto& Kept:Findings)Trust+=Kept.Key.StartsWith(TEXT("missing_reported_"))?1:0;
 return Trust;
}
bool FS47FreeformSession::DeputyOnRoute() const{return SheriffTrust()>0;}
int32 FS47FreeformSession::TownTrust() const
{
 // Places seen, and kinds of thing seen out on the land at night (FS47Happenings): somebody who is out there and says what is there.
 int32 Seen=0;for(const auto& Kept:Findings)Seen+=Kept.Key.StartsWith(TEXT("place_"))&&!Kept.Key.EndsWith(TEXT("_needle"))?1:0;
 // PLAN-CHECK-5 / P3 (s47.case.PointOut): Earl has said on 1420 that the station's photograph backed up a call: the same one value, one up
 const int32 Confirmed=S47PointOut::On()&&Tips&&Tips->Confirmed()>0?1:0;
 return SheriffTrust()+(Seen+NightRecordKinds()>=4?1:0)+Confirmed;
}
bool FS47FreeformSession::CaseSupported(int32 Line) const
{
 if(Line==FS47FreeformCases::HiveFollowupLine)return Cases.Supported(Line,nullptr);
 bool Kept[FS47FreeformCases::ClueCount]={};
 if(Line==FS47FreeformCases::LandLine)
 {
  // LOOP-WHOLE-20261109: OUT ON THE LAND opens on one record; a filing has something behind it with a record from another night too
  // (folded ones were many), or with a control.
  if(const auto* C=Cases.Get(Line))
  {
   TSet<int32> Nights;
   for(const FString& Lead:C->Leads)
   {
    if(!FindingDays.Contains(Lead))continue;
    if(FS47FreeformCases::IsLoggerComparison(Lead))
    {
     // A tape read on a later shift still belongs to the night it measured.
     const auto* LoggerTape=Field?Field->FieldLogger().Tapes.FindByPredicate([&Lead](const FS47FieldLogger::FTape& T){return T.Id==Lead;}):nullptr;
     if(LoggerTape&&LoggerTape->bCompared&&FS47FieldLogger::CompleteWindow(*LoggerTape,LoggerTape->ComparedJob))
      Nights.Add(NightOf(LoggerTape->Start));
    }
    else Nights.Add(FindingDays.FindRef(Lead));
   }
   Kept[0]=!C->Leads.IsEmpty()||C->FoldedLeads>0;Kept[1]=Nights.Num()>=2||C->FoldedLeads>0;
  }
  return Cases.Supported(Line,Kept);
 }
 if(const auto* Y=FS47FreeformCases::Def(Line).Mystery)for(int32 I=0;I<FS47FreeformCases::ClueCount;++I)Kept[I]=HasFinding(Y->Clues[I].Finding);
 return Cases.Supported(Line,Kept);
}
bool FS47FreeformSession::CaseFromField(int32 Line) const
{
 // CHAIN-2-20261109: Ward's rule, the station is not kept on desk work alone.
 const auto* C=Cases.Get(Line);
 if(!C||!C->bConcluded||!CaseSupported(Line))return false;
 if(Line==FS47FreeformCases::LandLine)return true;
 if(C->LandPieces>0)return true; // CASES-WARD-20261124: a piece brought in from out on the land
 const auto& D=FS47FreeformCases::Def(Line);
 for(int32 T=0;T<FS47FreeformCases::TestCount;++T)if(C->Results[T].bDone&&FS47FreeformCases::FieldCondition(D.Tests[T].Condition))return true;
 if(D.Mystery)for(const auto& Clue:D.Mystery->Clues)
 {
  const FString Where=Clue.Place;
  if(HasFinding(Clue.Finding)&&!Where.StartsWith(TEXT("SARO"))&&!Where.StartsWith(TEXT("The OPS")))return true;
 }
 for(const FString& L:C->Leads)if(FieldRecordKey(L))return true;
 return false;
}
bool FS47FreeformSession::ConcludeCase(int32 Line,int32 Cause,bool bByPieces)
{
 const bool bFieldPlan=PlannedFieldTest(Line)>=0;
 FString Why;
 if(bByPieces){if(!Cases.ConcludeByPieces(Line,DayNumber))return false;Cause=Cases.Get(Line)->Conclusion;} // CASES-WARD-20261124
 else if(!Cases.Conclude(Line,Cause,Why,DayNumber)){Feedback=Why;Changed(Why);return false;}
 if(FieldFocus==Line)FieldFocus=-1;
 const auto& D=FS47FreeformCases::Def(Line);const FString Name=D.Causes[Cause];
 // A test recording not yet started no longer tests anything: it goes back to being a day's ordinary paid work. One already under
 // way runs out as routine, since the case no longer has a plan for it to report to (FS47FreeformCases::Record refuses it). The same
 // for a trial case as for a filing (CASES-OPS-20261109); a field plan is put away with it.
 bool bFreed=false;
 for(FJob& J:Work)if(J.CaseLine==Line&&!J.bCaseRecorded&&J.Stage<=EJobStage::Pointed)
 {J.CaseLine=-1;J.CaseTest=-1;J.Stage=EJobStage::New;J.Elapsed=0;J.Card=FS47FreeformJobs::Make(JobSeed,J.Day,J.Slot,J.Source);bFreed=true;}
 if(bFreed)Settle=0;
 if(bFieldPlan&&Line==2&&CaseField)CaseField->ResetPlan();
 if(D.Mystery)
 {
  RecordEvidence(FString::Printf(TEXT("case%d-conclusion"),Line+1),FString::Printf(TEXT("ASSESSMENT FILED / %s\nYOUR ASSESSMENT / %s\nDAY %d. It rests on the retained traces and tests and has not been checked."),D.Title,*Name,DayNumber));
  if(M&&M->Story)
  {
   FS47Doc Doc;Doc.Id=FString::Printf(TEXT("freeform-case%d-records"),Line+1);Doc.Title=D.TelexTitle;Doc.Kind=TEXT("telex");Doc.Stamp=FString::Printf(TEXT("SARO STATION LOG / DAY %d"),DayNumber);
   Doc.Page=Cases.ConclusionText(Line);Doc.Transcript=Doc.Page;M->Story->AddDoc(Doc);
  }
  Feedback=TEXT("Assessment filed: ")+Name+TEXT(". The reply comes in the morning.");Changed(Feedback);return true;
 }
 // What the reply says has been done, is done. Once: a case concludes once. The patrol follows from the case itself (DeputyOnRoute).
 if(Line==0&&Cause==0)AddItem(TEXT("fuse"),1);
 if(Line==1&&Cause==0)AddItem(TEXT("relay"),2);
 RecordEvidence(FString::Printf(TEXT("case%d-conclusion"),Line+1),FString::Printf(TEXT("CASE CONCLUDED / %s\nSUPPORTED EXPLANATION / %s\nThe retained tests exclude the other explanations. Interpretation beyond this remains open."),D.Title,*Name));
 const FString DocId=FString::Printf(TEXT("freeform-case%d-records"),Line+1);
 const FString Stamp=FString::Printf(TEXT("SARO TELEX / DAY %d"),DayNumber);
 // CASE-TOKENS-20261202 (s47.case.Tokens): the records reply says what the case's access opens, and where
 const FString TokenLine=S47CaseTokens::On()&&D.Access?S47CaseTokens::TelexLine(D.Access):FString();
 const FString Page=TokenLine.IsEmpty()?Cases.ConclusionText(Line):Cases.ConclusionText(Line)+TEXT("\n\n")+TokenLine;
 const bool bOnMachine=QueueTelex(DocId,D.TelexTitle,Stamp,Page)||OnTelex(DocId);
 if(!bOnMachine&&!InTelexTray(DocId)&&M&&M->Story)
 {
  FS47Doc Doc;Doc.Id=DocId;Doc.Title=D.TelexTitle;Doc.Kind=TEXT("telex");Doc.Stamp=Stamp;
  Doc.Page=Page;Doc.Transcript=Page;M->Story->AddDoc(Doc);
 }
 Feedback=TEXT("Case concluded: ")+Name+(bOnMachine?TEXT(". The records reply is printing. Tear it off at the telex."):TEXT(". The records reply is filed at OPS."));
 if(!TokenLine.IsEmpty())Feedback+=TEXT(" ")+S47CaseTokens::ToastLine(D.Access);
 Changed(Feedback);return true;
}
FString FS47FreeformSession::TonightPlan()const
{
 TArray<FString> Out;
 // TELEX-20261109: what waits on the telex comes first; it is only a paper once it is torn off.
 if(!TelexSheets.IsEmpty())
 {
  TArray<FString> Titles;for(const FTelexSheet& T:TelexSheets)Titles.Add(T.Title);
  const FString Head=TelexSheets.Num()==1?FString(TEXT("A REPLY IS WAITING")):FString::Printf(TEXT("%d PAPERS ARE WAITING"),TelexSheets.Num());
  Out.Add(FString::Printf(TEXT("TELEX / %s\nIn the control room: %s. Tear it off at the machine; then it is in your notebook and in the tray at OPS."),*Head,*FString::Join(Titles,TEXT("; "))));
 }
 for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)
 {
  const auto* C=Cases.Get(Line);if(!C||!C->bOpen||C->bConcluded)continue;const auto& D=FS47FreeformCases::Def(Line);
  // CASES-WARD-20261124: shut in week one; under SimpleCases one line, what is in and what it wants
  if(CasesHeld())continue;
  const FCaseStep Next=CaseStep(Line);
  if(Next.Step==ECaseStep::Gather||HonestWaits(Line))
  {
   Out.Add(FString::Printf(TEXT("CASE / %s\n%s"),D.Title,*CaseNextLine(Line)));
   continue;
  }
  if(C->Planned<0)
  {
   // CASES-OPS-20261109: what is next, as CaseStep has it: a test to choose, a conclusion to register, an assessment to file.
   const ECaseStep Step=CaseStep(Line).Step;
   const FString Hint=Step==ECaseStep::Conclude?FString(TEXT("Only one explanation is left: register the supported conclusion on the case board."))
    :Step==ECaseStep::File?FString(Cases.TrailCold(Line,DayNumber)?TEXT("The trail has gone cold: file your assessment on the case board."):TEXT("Nothing is left to test: file your assessment on the case board."))
    :!LateStep(Line,Findings).IsEmpty()?TEXT("Next: ")+LateStep(Line,Findings)+TEXT("."):D.Mystery?FString(TEXT("Open the case board: choose a control or file your assessment.")):FString(TEXT("Open the case board and choose the next test."));
   Out.Add(FString::Printf(TEXT("CASE / %s / NO TEST PLANNED\n%d of 3 explanations still possible. %s"),D.Title,Cases.Remaining(Line),*Hint));continue;
  }
  const auto& T=D.Tests[C->Planned];
  FString Plan=TEXT("TONIGHT'S PLAN / ")+FString(D.Title)+TEXT(" / CASE TEST: ")+FString(T.Name).ToUpper()+TEXT(" / JOB ")+S47PointOut::Shown(C->PlannedJob)+TEXT("\n")+T.Instruction;
  switch(T.Condition)
  {
   case ECaseCondition::Generator:
   {
    const bool Running=Field&&Field->GeneratorRunning();const double Tank=Field?Field->GeneratorHours():0;const int32 Cans=InventoryCount(TEXT("fuel"));
    Plan+=FString::Printf(TEXT("\nREADINESS / generator %s / tank %.1f h / fuel cans in depot %d"),Running?TEXT("RUNNING"):TEXT("STOPPED"),Tank,Cans);
    if(!Running&&Tank<=0&&Cans<=0)Plan+=TEXT("\nMISSING / one fuel can. Buy it at Caliche and carry it back.");break;
   }
   case ECaseCondition::RelaySwap:
    Plan+=FString::Printf(TEXT("\nREADINESS / spare relays in depot %d"),InventoryCount(TEXT("relay")));if(InventoryCount(TEXT("relay"))<=0)Plan+=TEXT("\nMISSING / one relay. Buy it at Caliche.");break;
   case ECaseCondition::DoorsSealed:Plan+=TEXT("\nREADINESS / shut the south and east doors before you start; do not open them until the original prints.");break;
   case ECaseCondition::FieldWork:case ECaseCondition::PointedOut:Plan+=TEXT("\n")+FieldNextAction(Line);break;
   default:Plan+=TEXT("\nREADINESS / no extra equipment. TRACKING (right PC) applies the offset.");break;
  }
  if(const FString Window=CaseWindowText(Line);!Window.IsEmpty())Plan+=TEXT("\n")+Window;
  Out.Add(Plan);
 }
 return FString::Join(Out,TEXT("\n\n"));
}
void FS47FreeformSession::OpenCaseBoard(int32 Line,bool bNotes)
{
 if(!RequirePower()||!M||!M->UI)return;
 if(SimpleCasesOn()||CasesHeld()||Line==FS47FreeformCases::HiveFollowupLine){OpenSimpleCaseBoard(Line);return;} // CASES-WARD-20261124
 if(Line<0){Line=CaseAwaitingChoice();if(Line<0)Line=UrgentCase();if(Line<0)for(int32 I=0;I<FS47FreeformCases::CaseCount;++I)if(Cases.Get(I)&&Cases.Get(I)->bOpen&&!Cases.Get(I)->bConcluded){Line=I;break;}if(Line<0)Line=0;}
 // D48-20261110 (Tom: a better design and a logical layout): one glass, no page scroll. Left, the cases and what belongs to the case
 // itself: where it came from, its notes, and the filing. Right, the work: the amber NEXT line, the three explanations with their
 // standing, the tests as rows with one selected, that test's words and predictions, and the one amber key. The rules in a footer.
 // Behaviour, data, keys and hooks are those of CASES-OPS-20261109 (Docs/Research/Gameplay/SAKER_OPS_2026-11-09.md).
 if(bNotes)bCaseDetails=true;
 if(BoardPickLine!=Line){BoardPick=-1;BoardPickLine=Line;}
 static const TCHAR* const Letter[FS47FreeformCases::CauseCount]={TEXT("A"),TEXT("B"),TEXT("C")};
 // Words folded to a column's width, at the spaces (a Table cell does not wrap by itself).
 auto Wrap=[](const FString& Text,int32 Width)
 {
  TArray<FString> Words;Text.ParseIntoArray(Words,TEXT(" "),true);FString Out,Row;
  for(const FString& W:Words){if(!Row.IsEmpty()&&Row.Len()+1+W.Len()>Width){Out+=Row+TEXT("\n");Row.Empty();}if(!Row.IsEmpty())Row+=TEXT(" ");Row+=W;}
  return Out+Row;
 };
 TArray<S47Kit::FW> Rows,Left,Right;const auto* C=Cases.Get(Line);const auto& D=FS47FreeformCases::Def(Line);
 // ---- Left: the cases, each with its standing; the one open here filled amber. Five cases per page. ----
 {
  auto StateOf=[this](int32 I){const auto* X=Cases.Get(I);return !X||!X->bConcluded?0:CaseStep(I).Step==ECaseStep::AwaitReply?1:2;};
  TArray<int32> Order;for(int32 I=0;I<FS47FreeformCases::CaseCount;++I)if(const auto* X=Cases.Get(I);X&&X->bOpen)Order.Add(I);
  Order.StableSort([&StateOf](int32 A,int32 B){return StateOf(A)<StateOf(B);});
  constexpr int32 Cap=5;
  const int32 Index=Order.Find(Line),Start=Index==INDEX_NONE?0:(Index/Cap)*Cap;
  const int32 End=FMath::Min(Start+Cap,Order.Num());
  static const TCHAR* const StateWord[3]={TEXT("OPEN"),TEXT("WAITING FOR REPLY"),TEXT("CLOSED")};
  TArray<T::FRow> CaseRows;
  for(int32 Row=Start;Row<End;++Row)
  {
   const int32 I=Order[Row];
   T::FRow R;R.Cells={FString::Printf(TEXT("%d %s\n%s"),I+1,*Wrap(FS47FreeformCases::Def(I).Title,17),StateWord[StateOf(I)])};R.bSelected=I==Line;
   R.Action=[this,I]{Feedback.Empty();OpenCaseBoard(I);};
   if(CaseStepRank(CaseStep(I).Step)>=3&&CaseStep(I).Step!=ECaseStep::RunPlan)R.Badge=TEXT("*"); // something to do here (as the nav's star)
   CaseRows.Add(R);
  }
  if(!CaseRows.IsEmpty())Left.Add(T::Table({TEXT("CASES")},{1.f},CaseRows,19));
  if(Order.Num()>Cap)
  {
   TArray<S47Kit::FW> Nav;
   if(Start>0){const int32 Prev=Order[Start-Cap];Nav.Add(T::Button(TEXT("Previous"),[this,Prev]{OpenCaseBoard(Prev);}));}
   if(End<Order.Num()){const int32 Next=Order[End];Nav.Add(T::Button(TEXT("Next"),[this,Next]{OpenCaseBoard(Next);}));}
   Left.Add(T::Small(FString::Printf(TEXT("CASES %d–%d / %d"),Start+1,End,Order.Num())));
   Left.Add(S47Kit::Row(Nav));
  }
  Left.Add(T::Small(CaseTotalLine(CasesConcluded(),DayNumber))); // LOOP-R4A-20261117
 }
 if(!C||!C->bOpen)
 {
  Rows.Add(T::Paper(TEXT("OPS / CASE BOARD\nNO OPEN CASE. A COMPARISON REGISTERED AT DAILY WORK, OR A FIELD TRACE, OPENS ONE HERE.")));
  if(!Left.IsEmpty())Rows.Add(T::Columns({{.27f,S47Kit::Col(Left,6)},{.73f,S47Kit::FW(SNullWidget::NullWidget)}},14));
  if(!Feedback.IsEmpty())Rows.Add(T::Small(Feedback));
  OpenTerminal(3,TEXT("OPS / CASE BOARD"),OpsShell(2,S47Kit::Col(Rows,4)));return;
 }
 // A result sheet just collected marks the test and the explanation it ruled out, this once.
 const int32 Mark=FreshLine==Line?FreshTest:-1;if(FreshLine==Line)FreshLine=FreshTest=-1;
 const bool bCold=Cases.TrailCold(Line,DayNumber);const int32 Remaining=Cases.Remaining(Line);
 const bool bHaveLogger2=HasKit(TEXT("logger2"));const int32 FieldPlan=PlannedFieldTest(Line);
 // The question's first sentence, where it came from, and the notes folded behind one key.
 {
  FString Question=Cases.QuestionText(Line);int32 Stop=INDEX_NONE;
  for(int32 I=0;I<Question.Len();++I)if(Question[I]==TEXT('?')||Question[I]==TEXT('.')){Stop=I;break;}
  if(Stop>0)Question=Question.Left(Stop+1);
  Left.Add(T::Small(Question));
  Left.Add(T::Small(CaseSource(Line)));
 }
 // Traces, leads and field records: the notes (shown on the right in place of the tests when unfolded).
 TArray<FString> Notes;int32 NoteCount=0;
 {
  // (OUT ON THE LAND has no places of its own: its traces are its field records, below)
  if(const auto* Y=Line==FS47FreeformCases::LandLine?nullptr:D.Mystery)
  {
   FString Trail=TEXT("TRACES / what each place showed. One of them tells it straight; where they disagree, a control tells them apart."); // CHAIN-3-20261109
   for(int32 Index=0;Index<FS47FreeformCases::ClueCount;++Index)
   {
    const auto& Clue=Y->Clues[Index];
    const bool bKept=Findings.Contains(Clue.Finding);
    // The feeder has nothing to show before midnight (Director, MysteryClueHere); the chart is there as soon as it is there.
    const bool bLost=Line==FS47FreeformCases::LostLine;
    // M7's late lines say where their own places are (FClueDef::Hint).
    const TCHAR* Open=Clue.Hint?Clue.Hint:bLost?(Index==0?TEXT("not looked at yet. Log on at OPS: it still shows the hour you lost."):TEXT("not looked at yet. Go back to where it happened.")):Index==1?TEXT("not looked at yet. Worth a look after midnight; whatever is there will not last past noon."):TEXT("not looked at yet. Whatever is there will not last past noon.");
    Trail+=FString::Printf(TEXT("\n%s: %s"),Clue.Place,bKept?*Findings.FindRef(Clue.Finding):Clue.Hint||bLost||(Director&&Director->MysteryTrailOpen())?Open:TEXT("nothing retained."));
    ++NoteCount;
   }
   Notes.Add(Trail);
  }
  if(!C->Leads.IsEmpty()&&Director)
  {
   FString Leads=TEXT("LEADS / retained observations, not yet one cause");int32 Shown=0;
   for(const auto& O:Director->Observations())if(C->Leads.Contains(O.Id)){++Shown;Leads+=FString::Printf(TEXT("\nD%d %s / %s / bearing %s / %s%s"),O.Day,*FS47FreeformCases::Clock(O.Clock),*O.Place,*O.Bearing,O.bHeard?TEXT("heard"):TEXT("seen"),O.PhotoId.IsEmpty()?TEXT(""):TEXT(" / photographed"));}
   // LOOP-WHOLE-20261109: leads folded at the cap are said, not dropped (the land's are counted with its field records, below).
   if(C->FoldedLeads>0&&Line!=FS47FreeformCases::LandLine){Leads+=FString::Printf(TEXT("\nEARLIER / %d OLDER LEAD%s FOLDED"),C->FoldedLeads,C->FoldedLeads==1?TEXT(""):TEXT("S"));++Shown;}
   if(Shown>0){Notes.Add(Leads);NoteCount+=Shown;}
  }
  {
   // What the night's events left out on the land, as the field records have it: its first sentence and its day.
   FString Land=TEXT("FIELD RECORDS / out on the land, night by night");int32 Shown=0;
   // LOOP-WHOLE-20261109: the newest dozen; the rest, and any folded at the cap, are counted here and kept in the notebook.
   TArray<FString> Kept;for(const FString& L:C->Leads)if(Findings.Contains(L))Kept.Add(L);
   const int32 Earlier=FMath::Max(0,Kept.Num()-CaseBoardRecords)+C->FoldedLeads;
   if(Earlier>0)Land+=FString::Printf(TEXT("\nEARLIER / %d OLDER RECORD%s, EACH STILL IN YOUR NOTEBOOK"),Earlier,Earlier==1?TEXT(""):TEXT("S"));
   for(int32 I=FMath::Max(0,Kept.Num()-CaseBoardRecords);I<Kept.Num();++I)
   {
    const FString& L=Kept[I];FString First=Findings.FindRef(L);int32 Stop=INDEX_NONE;
    if(First.FindChar(TEXT('.'),Stop)&&Stop>0)First=First.Left(Stop+1);
    Land+=FString::Printf(TEXT("\nD%d %s"),FindingDays.FindRef(L),*First.Left(150));++Shown;
   }
   if(Shown>0){Notes.Add(Land);NoteCount+=Shown;}
  }
  {
   // N1110 CASEBOARD-20261108: the trace book fills itself. Bearings, photographs, field records and witness statements that belong to
   // this case (by its leads, its places and its nights), newest first, each with day, time, place and kind. Eight lines; the rest are counted.
   struct FTrace{double Key=0;int32 Day=0;double Clock=-1;FString Place,Kind,Text;};
   TArray<FTrace> Trace;TSet<FString> Here;
   if(const auto* Y=Line==FS47FreeformCases::LandLine?nullptr:D.Mystery)for(int32 Index=0;Index<FS47FreeformCases::ClueCount;++Index)Here.Add(FString(Y->Clues[Index].Place).ToLower());
   if(Director)for(const auto& O:Director->Observations())if(C->Leads.Contains(O.Id))
   {
    Here.Add(O.Place.ToLower());
    FTrace Row;Row.Key=O.Clock;Row.Day=O.Day;Row.Clock=O.Clock;Row.Place=O.Place;
    Row.Kind=O.Bearing.IsEmpty()?(O.bHeard?TEXT("HEARD"):TEXT("SEEN")):TEXT("BEARING");
    Row.Text=O.Bearing.IsEmpty()?FString(TEXT("noted")):FString::Printf(TEXT("%s, %s"),*O.Bearing,O.bHeard?TEXT("heard"):TEXT("seen"));
    Trace.Add(Row);
    if(!O.PhotoId.IsEmpty())
    {
     const auto* Claim=Director->PhotoClaims().FindByPredicate([&](const FS47FreeformDirector::FPhotoClaim& P){return P.PhotoId==O.PhotoId;});
     FTrace Pic=Row;Pic.Key=O.Clock+1;Pic.Kind=TEXT("PHOTO");Pic.Text=Claim?Claim->Title+(Claim->bPaid?TEXT(", registered"):TEXT(", not yet registered")):FString(TEXT("exposed"));Trace.Add(Pic);
    }
   }
   for(const FString& L:C->Leads)if(Findings.Contains(L))
   {
    FTrace Row;Row.Day=FindingDays.FindRef(L);Row.Key=8*3600.+Row.Day*86400.-1;Row.Kind=TEXT("RECORD");
    FString First=Findings.FindRef(L);int32 Stop=INDEX_NONE;if(First.FindChar(TEXT('.'),Stop)&&Stop>0)First=First.Left(Stop+1);
    Row.Text=First;Trace.Add(Row);
   }
   if(Tips)for(const FS47Witness::FRec& R:Tips->Witness().Records())
   {
    const FS47Places::FDef* Def=FS47Places::Def(R.PlaceId);
    if(!Def||!(Here.Contains(FString(Def->Title).ToLower())||Here.Contains(R.PlaceId.ToLower())))continue;
    FTrace Row;Row.Key=R.Clock;Row.Clock=R.Clock;Row.Day=FMath::Max(1,int32(FMath::FloorToDouble((R.Clock-8*3600)/SecondsPerDay))+1);Row.Place=Def->Title;Row.Kind=TEXT("STATEMENT");Row.Text=FS47Witness::NoteText(R);Trace.Add(Row);
   }
   if(!Trace.IsEmpty())
   {
    Trace.StableSort([](const FTrace& A,const FTrace& B){return A.Key>B.Key;});
    FString Book=TEXT("TRACE BOOK / what you gathered here, newest first");const int32 Shown=FMath::Min(8,Trace.Num());
    for(int32 Index=0;Index<Shown;++Index)Book+=TEXT("\n")+TraceBookLine(Trace[Index].Day,Trace[Index].Clock,Trace[Index].Place,*Trace[Index].Kind,Trace[Index].Text);
    if(Trace.Num()>Shown)Book+=FString::Printf(TEXT("\nEARLIER / %d MORE, EACH STILL IN YOUR NOTEBOOK"),Trace.Num()-Shown);
    Notes.Insert(Book,0);NoteCount+=Shown;
   }
  }
  if(!Notes.IsEmpty())Left.Add(T::Button(FString::Printf(TEXT("%s CASE NOTES (%d)\nTRACES / LEADS / RECORDS"),bCaseDetails?TEXT("[-]"):TEXT("[+]"),NoteCount),[this,Line]{bCaseDetails=!bCaseDetails;OpenCaseBoard(Line);},false));
  else bCaseDetails=false;
 }
 // ---- Right: NEXT, the explanations, the tests, the selected test, the key. ----
 Right.Add(T::Small(FString::Printf(TEXT("CASE / %s / %s"),D.Title,*CaseKind(Line))));
 Right.Add(T::Heading(CaseNextLine(Line),22));
 {
  TArray<T::FRow> Ex;
  for(int32 Cause=0;Cause<FS47FreeformCases::CauseCount;++Cause)
  {
   // The first retained result that rules it out names its test; the sheet just collected is marked (as CaseSheetHead).
   int32 By=-1;for(int32 Test=0;Test<FS47FreeformCases::TestCount;++Test)if(C->Results[Test].bDone&&FS47FreeformCases::PresentFor(Line,Cause,Test)!=C->Results[Test].bPresent&&(By<0||C->Results[Test].Day<C->Results[By].Day))By=Test;
   const bool bOut=Cases.Excluded(Line,Cause);
   const bool bFell=Mark>=0&&Mark<FS47FreeformCases::TestCount&&C->Results[Mark].bDone&&FS47FreeformCases::PresentFor(Line,Cause,Mark)!=C->Results[Mark].bPresent&&bOut;
   FString Named=Wrap(FString(D.Causes[Cause]).ToUpper(),25);Named.ReplaceInline(TEXT("\n"),TEXT("\n   ")); // the letter before the first line only
   T::FRow R;R.Cells={FString(Letter[Cause])+TEXT("  ")+Named,Wrap(CaseStanding(Line,Cause),20)};
   TArray<FString> Marks;if(bFell)Marks.Add(TEXT("THIS SHEET"));else if(bOut&&By>=0)Marks.Add(FString::Printf(TEXT("TEST %d"),By+1));
   if(C->Hunch==Cause&&!C->bConcluded)Marks.Add(TEXT("HUNCH"));
   R.Badge=FString::Join(Marks,TEXT(" / "));
   // Clicking an explanation notes it as the working hunch: a note, never evidence (CHAIN-3-20261109).
   if(!C->bConcluded&&!bOut)R.Action=[this,Line,Cause]{SetCaseHunch(Line,Cause);OpenCaseBoard(Line);};
   Ex.Add(R);
  }
  Right.Add(T::Table({},{.60f,.40f},Ex,19));
  if(!C->bConcluded)Right.Add(T::Small(!D.Mystery&&C->Hunch<0?TEXT("YOUR WORKING HUNCH (OPTIONAL) / click an explanation to note it. Then each test says what it would show if you're right."):TEXT("YOUR WORKING HUNCH (OPTIONAL) / click an explanation to note it; just a note for yourself"))); // D45-20261110: plain words, no "not evidence"
 }
 TArray<S47Kit::FW> Acts;
 if(bCaseDetails&&!Notes.IsEmpty())
 {
  // The notes unfolded, in place of the tests: the whole question first. Only this box scrolls; the glass does not.
  TSharedRef<SScrollBox> List=SNew(SScrollBox);
  List->AddSlot()[T::Small(Cases.QuestionText(Line))];
  for(const FString& N:Notes)List->AddSlot()[T::Small(N)];
  Right.Add(T::Panel(TEXT("CASE NOTES"),SNew(SBox).HeightOverride(330)[List]));
 }
 else
 {
  struct FCard{int32 Test=-1;bool bDone=false,bCanPlan=false,bAccess=true;FString State,Unavailable,Need;};
  TArray<FCard> Cards;
  for(int32 Test=0;Test<FS47FreeformCases::TestCount;++Test)
  {
   const auto& Res=C->Results[Test];FCard K;K.Test=Test;K.bDone=Res.bDone;
   K.Unavailable=FS47FreeformCases::UnavailableReason(Line,Test,bHaveLogger2);
   // A control the station cannot carry out is not offered at all. A result or a retained plan from an older save still shows.
   if(!K.Unavailable.IsEmpty()&&!Res.bDone&&C->Planned!=Test)continue;
   K.bAccess=!(D.Tests[Test].Access&&!Cases.HasAccess(D.Tests[Test].Access));
   K.Need=LandTestNeeds(Line,Test); // LOOP-WHOLE-20261109
   K.bCanPlan=!bCold&&K.Unavailable.IsEmpty()&&!Res.bDone&&!C->bConcluded&&C->Planned<0&&Remaining>1&&K.bAccess&&K.Need.IsEmpty();
   K.State=Res.bDone?FString::Printf(TEXT("RESULT DAY %d"),Res.Day):FString(!K.Unavailable.IsEmpty()?TEXT("NOT HERE"):!K.bAccess?TEXT("NO ACCESS YET"):!K.Need.IsEmpty()&&C->Planned!=Test?TEXT("NEEDS KIT")
    :C->Planned==Test?TEXT("PLANNED"):C->bConcluded?TEXT("NOT RUN"):bCold?TEXT("TRAIL COLD"):Remaining<=1?TEXT("NOT NEEDED"):TEXT("OPEN"));
   Cards.Add(K);
  }
  // The selected card: the one picked, else the plan, the sheet just collected, the first that can be planned, the first.
  int32 Pick=-1;
  auto Index=[&Cards](int32 Test){return Test<0?INDEX_NONE:Cards.IndexOfByPredicate([Test](const FCard& K){return K.Test==Test;});};
  if(Index(BoardPick)!=INDEX_NONE)Pick=BoardPick;
  else if(Index(C->Planned)!=INDEX_NONE)Pick=C->Planned;
  else if(Index(Mark)!=INDEX_NONE)Pick=Mark;
  else if(const FCard* First=Cards.FindByPredicate([](const FCard& K){return K.bCanPlan;}))Pick=First->Test;
  else if(!Cards.IsEmpty())Pick=Cards[0].Test;
  BoardPick=Pick;BoardPickLine=Line;
  if(!Cards.IsEmpty())
  {
   TArray<T::FRow> TestRows;
   for(const FCard& K:Cards)
   {
    T::FRow R;R.Cells={FString(D.Tests[K.Test].Name),K.State};R.bSelected=K.Test==Pick;if(K.Test==Mark)R.Badge=TEXT("THIS SHEET");
    const int32 Test=K.Test;R.Action=[this,Line,Test]{BoardPick=Test;BoardPickLine=Line;OpenCaseBoard(Line);};
    TestRows.Add(R);
   }
   Right.Add(T::Table({TEXT("TESTS"),TEXT("STATE")},{.58f,.42f},TestRows,19));
  }
  if(const FCard* K=Cards.FindByPredicate([Pick](const FCard& X){return X.Test==Pick;}))
  {
   const auto& Res=C->Results[K->Test];const auto& TD=D.Tests[K->Test];
   FString Words=FString::Printf(TEXT("TEST %d / %s%s%s"),K->Test+1,*FString(TD.Name).ToUpper(),TD.Instruction[0]?TEXT(": "):TEXT(""),TD.Instruction);
   if(Res.bDone)Words+=FString::Printf(TEXT("\nRESULT DAY %d / %s%s"),Res.Day,*FS47FreeformCases::TestResultText(Line,K->Test,Res.bPresent),K->Test==Mark?TEXT("  << THIS SHEET"):TEXT(""));
   else if(!K->Unavailable.IsEmpty())Words+=TEXT("\nUNAVAILABLE / ")+K->Unavailable+(C->Planned==K->Test?TEXT(" Cancel this retained plan to choose another control."):TEXT(""));
   else if(!K->bAccess)Words+=TEXT("\nNEEDS / the loan field logger (conclude THE REPEATED INTERVAL) / NOT YET");
   else if(!K->Need.IsEmpty()&&C->Planned!=K->Test)Words+=TEXT("\nNEEDS / ")+K->Need+TEXT(" / NOT YET");
   else if(Line==FS47FreeformCases::LandLine)Words+=FString(TEXT("\nNEEDS / "))+(K->Test==FS47FreeformCases::LandCamera?TEXT("the trip camera"):K->Test==FS47FreeformCases::LandNeedle?TEXT("the survey magnetometer"):TEXT("the loan field logger"))+TEXT(" / HAVE");
   if(!Res.bDone&&K->Unavailable.IsEmpty())
   {
    if(C->Planned==K->Test)Words+=TEXT("\nPLANNED / ")+S47PointOut::Shown(C->PlannedJob)+TEXT("\n")+CaseWindowText(Line);
    // PLAN-CHECK-5 / P3: where the case points this control, on the card before it is planned and once it is
    if(C->Planned==K->Test){if(const FString Pointed=S47PointOut::PlannedLine(*this);!Pointed.IsEmpty())Words+=TEXT("\n")+Pointed;}
    else if(K->bCanPlan&&TD.Condition==ECaseCondition::PointedOut&&S47PointOut::On())
    {const S47PointOut::FPick P=S47PointOut::PickFor(*this);if(!P.Place.IsEmpty())Words+=TEXT("\n")+S47PointOut::CardLine(P,S47PointOut::TitleFor(P.Place),-1,true);}
    else if(bCold&&!C->bConcluded)Words+=TEXT("\nTRAIL COLD / too long since that night for a fresh control to show anything");
   }
   Right.Add(T::Small(Words));
   // CHAIN-3-20261109: a tested case says what each explanation predicts once a working hunch is noted, or the result is in.
   const bool bShowPrediction=D.Mystery||C->Hunch>=0||C->bConcluded||Res.bDone;
   if(bShowPrediction)
   {
    TArray<FString> Ifs;for(int32 Cause=0;Cause<FS47FreeformCases::CauseCount;++Cause)Ifs.Add(FString::Printf(TEXT("IF %s %s: %s"),Letter[Cause],*FString(D.Short[Cause]).ToUpper(),*FS47FreeformCases::PredictionFor(Line,K->Test,Cause)));
    Right.Add(T::Small(FString::Join(Ifs,TEXT(" / "))));
   }
   else Right.Add(T::Small(TEXT("NOTE YOUR WORKING HUNCH FIRST: CLICK AN EXPLANATION ABOVE. THEN THE BOARD SHOWS WHAT EACH ONE PREDICTS HERE.")));
   if(K->bCanPlan){const int32 Test=K->Test;Acts.Add(T::Button(TEXT("Plan this test: ")+FString(TD.Name),[this,Line,Test]{PlanCaseTest(Line,Test);OpenCaseBoard(Line);},true));}
  }
 }
 if(FieldPlan>=0)
 {
  Acts.Add(T::Button(FieldFocus==Line?TEXT("FOLLOWING THIS FIELD TEST"):TEXT("Follow this field test / retain observing job"),[this,Line]{FocusFieldTest(Line);OpenCaseBoard(Line);},FieldFocus==Line));
  Acts.Add(T::Button(TEXT("Cancel this field plan"),[this,Line]{CancelFieldTest(Line);OpenCaseBoard(Line);},false));
 }
 else if(C->Planned>=0&&!C->bConcluded)Acts.Add(T::Button(TEXT("Cancel this planned test / no result, no reward"),[this,Line]{CancelCaseJob(Line);OpenCaseBoard(Line);},false));
 double WaitTarget=0;if(CaseWaitTarget(Line,WaitTarget))Acts.Add(T::Button(TEXT("Wait until five minutes before this window / review consequences"),[this,WaitTarget]{OpenWaitConfirmation(WaitTarget);},true));
 // A trial case concludes here, once the tests leave one explanation.
 if(!D.Mystery&&!C->bConcluded&&Remaining==1)for(int32 I=0;I<FS47FreeformCases::CauseCount;++I)if(!Cases.Excluded(Line,I))Acts.Add(T::Button(FString(TEXT("Register supported conclusion: "))+D.Causes[I],[this,Line,I]{ConcludeCase(Line,I);OpenCaseBoard(Line);},true));
 if(!Acts.IsEmpty())Right.Add(S47Kit::Row(Acts));
 if(FieldPlan>=0)Right.Add(T::Small(TEXT("CANCEL / CLEARS THIS FIELD PLAN ONLY / NO RESULT, NO REWARD / RETAINED EVIDENCE UNCHANGED")));
 // ---- The filing (left, under the case), and what a closed case says. ----
 if(!C->bConcluded&&D.Mystery)
 {
  // Critic round 5: a filing with nothing behind it yet (one trace, no control) is said to be one before it goes in, and asked
  // again: Dr. Ward does not count it (FS47Predecessor::Count), and the line is closed for good once filed.
  const bool bBacked=CaseSupported(Line);const bool bFileNext=CaseStep(Line).Step==ECaseStep::File;
  if(!bBacked&&FileAskLine==Line&&FileAskCause>=0&&FileAskCause<FS47FreeformCases::CauseCount&&!Cases.Excluded(Line,FileAskCause))
  {
   const int32 Cause=FileAskCause;
   Left.Add(T::Small(FString::Printf(TEXT("FILE ANYWAY? / %s, on what you have now. It cannot be %s, and it will not count in the review."),D.Causes[Cause],S47TextCritic::T(TEXT("undone"),TEXT("taken back")))));
   Left.Add(T::Button(FString(TEXT("File anyway: "))+D.Short[Cause],[this,Line,Cause]{FileAskLine=FileAskCause=-1;ConcludeCase(Line,Cause);OpenCaseBoard(Line);},false));
   Left.Add(T::Button(TEXT("Not yet"),[this,Line]{FileAskLine=FileAskCause=-1;OpenCaseBoard(Line);},true));
  }
  else
  {
   Left.Add(T::Small(bBacked?TEXT("FILE YOUR ASSESSMENT / acted on as filed; not checked first"):Line==FS47FreeformCases::LandLine?TEXT("FILE YOUR ASSESSMENT / one night only: Dr. Ward will not count it yet"):TEXT("FILE YOUR ASSESSMENT / one trace only: Dr. Ward will not count it yet")));
   for(int32 I=0;I<FS47FreeformCases::CauseCount;++I)if(!Cases.Excluded(Line,I))Left.Add(T::Button(FString(TEXT("File assessment: "))+D.Short[I],[this,Line,I]
   {
    if(!CaseSupported(Line)){FileAskLine=Line;FileAskCause=I;OpenCaseBoard(Line);return;}
    FileAskLine=FileAskCause=-1;ConcludeCase(Line,I);OpenCaseBoard(Line);
   },bFileNext));
  }
 }
 else if(C->bConcluded&&D.Mystery)Left.Add(T::Small(C->bReplied?TEXT("ASSESSMENT FILED / The reply is in your documents."):TEXT("ASSESSMENT FILED / The reply comes in the morning.")));
 else if(C->bConcluded)Left.Add(T::Small(TEXT("CASE CLOSED / The records reply is in your documents.")));
 if(!Feedback.IsEmpty())Left.Add(T::Small(Feedback));
 Rows.Add(T::Columns({{.27f,S47Kit::Col(Left,6)},{.73f,S47Kit::Col(Right,4)}},14));
 // The rules, once, small: how it closes and what closing brings (Tom, 9 November, DECISIONS).
 {
  FString Rules=C->bConcluded?CaseClosesWhen(Line):FString(D.Mystery?TEXT("CLOSES WHEN YOU FILE, ON ANY EVIDENCE"):TEXT("CLOSES WHEN YOUR TESTS RULE OUT ALL BUT ONE"));
  if(!C->bConcluded){FString On=CaseOnClose(Line);On.RemoveFromStart(TEXT("ON CLOSE: "));Rules+=TEXT(" / ")+On;if(D.Mystery)Rules+=TEXT(" / A FILING IS FINAL");}
  Rows.Add(T::Small(Rules));
 }
 OpenTerminal(3,TEXT("OPS / CASE BOARD"),OpsShell(2,S47Kit::Col(Rows,4)));
}
bool FS47FreeformSession::Use(const FString& Id)
{
 if(!bActive)return false;
 if(RefuseLocked(Id))return true; // FIX-20261110: the station's doors, before the keys are out of the mailbox
 const bool bLoopLive=DoorLoop&&DoorLoop->Active(); // TOM-LOCKS-20261117: the loop has the doors while it lasts
 if(DoorLoop&&DoorLoop->Use(Id))return true; // N1110 (N1110-6): an outer door of SARO that lets the player in at the other
 // TOM-LOCKS-20261117: a locked door: its handle rattles, from either side; only the keyhole (S47SaroLocks) turns the lock
 if(bLoopLive||(DoorLoop&&DoorLoop->Active()))S47SaroLocks::LoopReleases(M,Id); // live before or after the call: its way out is not held
 if(S47SaroLocks::RefuseHandle(M,Id))return true;
 if(Fatigue&&Id==TEXT("diner:waitress"))Fatigue->AtDiner(true); // the cup she pours is drunk (M5 critic 3; FS47Fatigue checks she is there), 35 cents (FATIGUE-COFFEE-20261114)
 if(Townsfolk&&Townsfolk->Use(Id))return true; // the Mesa's waitress (TOWNSFOLK-20261108)
 if(AudioDesk&&AudioDesk->Use(Id))return true;
 if(Field&&Field->Use(Id))return true;
 if(Id==TEXT("crtCenter")){OpenReceiver();return true;}
 if(Id==TEXT("crtLeft")){OpenStatus();return true;}
 if(Id==TEXT("crtRight")){OpenTracking();return true;}
 // TELEX-20261109: a printed paper is torn off by hand, power or not; one still printing is waited for.
 if(Id==TEXT("telex")&&TelexReady()){TearOffTelex();return true;}
 if(Id==TEXT("telex")&&!TelexSheets.IsEmpty()&&HasPower()){Feedback=TelexLine()+TEXT(". The telex is still printing.");Changed(Feedback);return true;}
 if(Id==TEXT("opsTerminal")||Id==TEXT("telex")||Id==TEXT("logbook")||Id==TEXT("workOrder")||Id==TEXT("anomaly:shiftlog"))
 {
  if(!HasPower()&&(Id==TEXT("logbook")||Id==TEXT("workOrder")||Id==TEXT("anomaly:shiftlog"))){OpenArchive(false);return true;}
  if(!RequirePower())return true;
  if(Id==TEXT("telex")&&Director&&Director->Use(TEXT("ff:telex")))return true;
  // CASES-OPS-20261109: a result sheet just collected: OPS comes up on its case, the explanation that fell marked (OpenCaseBoard).
  if(Id==TEXT("opsTerminal")&&BoardLine>=0){const int32 Line=BoardLine;BoardLine=-1;Feedback.Empty();OpenCaseBoard(Line);return true;}
  OpsSection=0;OpenOperations();return true;
 }
 if(Id==TEXT("decoder")||Id==TEXT("signalProcessor")||Id==TEXT("decoderDesk")){OpenTapePanel();return true;}
 if(Id==TEXT("rack"))
 {
  if(CurrentJob()&&CurrentJob()->Phenomenon==TEXT("wrong_source"))Changed(NextAction());
  else if(!StartControl())Changed(NextAction());return true;
 }
 if(Id==TEXT("printer")){Feedback.Empty();if(!CollectChart()){if(S47UiQuiet::Enabled()&&!(M&&M->Midnight)&&!FS47DevWaves::On(M)){if(const FS47Doc* Strip=FirstTurnStripDoc()){bFirstTurnStripRead=true;if(M&&M->Audio&&M->Web)M->Audio->Play(TEXT("paper0"),.5f,M->Web->PropLocation(TEXT("printer")));if(M&&M->UI)M->UI->Document(*Strip);return true;}}Changed(Feedback.IsEmpty()?TEXT("No paper waiting. ")+NextAction():Feedback);}return true;}
 if(Id==TEXT("binder")){OpenArchive();return true;}
 if(Id==TEXT("excBinder")||Id==TEXT("serviceRecord")){OpenArchive(false);return true;}
 if(Id==TEXT("phone")||Id==TEXT("recPhone")){if(Director&&Director->Use(TEXT("ff:phone")))return true;if(!(Predecessor&&Predecessor->Ringing())&&S47SmallHints::PhoneScareLift(M))return true;if(Predecessor&&Predecessor->UsePhone())return true;Changed(TEXT("SARO operations line. No scheduled call. Incoming messages are retained at the telex."));return true;}
 if(Fatigue&&Fatigue->Use(Id))return true; // the coffee (FATIGUE-20261108)
 return Director&&Director->Use(Id);
}
const FS47Doc* FS47FreeformSession::FirstTurnStripDoc() const
{
 if(bFirstTurnStripRead||PrinterIndex()!=INDEX_NONE||SheetIndex()==0||!M||!M->Story)return nullptr;
 return M->Story->Docs().FindByPredicate([](const FS47Doc& D){return D.Id==TEXT("first-array-turn-strip");});
}
FString FS47FreeformSession::Label(const FString& Id)const
{
 if(!bActive)return FString();
 {const FString Locked=S47SaroLocks::HandleLabel(M,Id);if(!Locked.IsEmpty())return Locked;} // TOM-LOCKS-20261117
 // TELEX-20261109
 if(Id==TEXT("telex")&&TelexReady())return TEXT("Tear off the telex");
 if(Id==TEXT("telex")&&!TelexSheets.IsEmpty()&&HasPower())return TEXT("The telex is printing");
 if(!HasPower()&&(Id==TEXT("crtCenter")||Id==TEXT("crtLeft")||Id==TEXT("crtRight")||Id==TEXT("opsTerminal")||Id==TEXT("telex")||Id==TEXT("decoder")||Id==TEXT("signalProcessor")||Id==TEXT("decoderDesk")))return TEXT("Instrument unpowered / restore feeder or generator");
 if(AudioDesk){const FString L=AudioDesk->Label(Id);if(!L.IsEmpty())return L;}
 if(Field){const FString L=Field->Label(Id);if(!L.IsEmpty())return L;}
 if(Id==TEXT("crtCenter"))return TEXT("Use the receiver / selected daily observation");
 if(Id==TEXT("crtLeft"))return TEXT("Inspect array status and individual drives");
 if(Id==TEXT("crtRight"))return TEXT("Command tracking for the selected source");
 if(Id==TEXT("opsTerminal"))return TEXT("Daily work, registration and operating budget");
 if(Id==TEXT("telex")||Id==TEXT("logbook")||Id==TEXT("workOrder")||Id==TEXT("anomaly:shiftlog"))return TEXT("Read the daily work order and incoming messages");
 if(Id==TEXT("phone")||Id==TEXT("recPhone"))return Predecessor&&Predecessor->Ringing()?TEXT("Answer the phone"):S47SmallHints::PhoneScareLive()?TEXT("Pick up the phone"):TEXT("Check the operations line");
 if(Id==TEXT("decoder")||Id==TEXT("signalProcessor")||Id==TEXT("decoderDesk"))return TEXT("Reel deck / compare recordings");
 if(Id==TEXT("rack")){const FJob* RJ=CurrentJob();return RJ&&PlainAnomaly(*RJ)?TEXT("Receiver rack / the take's 8-second reference (also kept by RETAIN TAKE on the receiver)"):TEXT("Record an independent receiver control");}
 if(Id==TEXT("printer")){if(S47UiQuiet::Enabled()&&!(M&&M->Midnight)&&!FS47DevWaves::On(M)&&FirstTurnStripDoc())return TEXT("Read printout");return PrinterHint();}
 if(Id==TEXT("binder")||Id==TEXT("excBinder")||Id==TEXT("serviceRecord"))return TEXT("File originals and read the station's records");
 if(Fatigue){const FString L=Fatigue->Label(Id);if(!L.IsEmpty())return L;}
 return Director?Director->Label(Id):FString();
}
// ---- First shift tutorial ----------------------------------------------------------------------
// One real routine job end to end, at the real stations: accept at OPS, point, record, collect the
// original and register (paid), exactly like later routine work. Older training packets remain fileable.
void FS47FreeformSession::AcceptTutorialJob()
{
 if(Tutorial!=1||!CurrentJob()||CurrentJob()->Id!=TutorialJobId)return;
 Tutorial=2;
 // R8D-20261117 (first-hour critic 7): the training rate is said as one, and what regular cards pay (the same numbers as JobPay)
 Changed(TutorialAcceptLine(CurrentJob()->Id,JobPay(*CurrentJob()),PayAfterDays(0),SkyRuleLive(),!FindOnReceiver())); // TRACK-REQUIRED-20261124
}
void FS47FreeformSession::StepTutorial()
{
 if(Tutorial<=1)return;
 const FJob* J=Work.FindByPredicate([this](const FJob& X){return X.Id==TutorialJobId;});if(!J)return;
 const int32 Step=J->Stage==EJobStage::New?2:J->Stage==EJobStage::Pointed?3:J->Stage<=EJobStage::Chart?4:J->Stage==EJobStage::Recorded?5:J->Stage<EJobStage::Filed?6:7;
 if(Step==Tutorial)return;
 if(Step==7)
 {
  Tutorial=0;RecordEvidence(TEXT("first-shift"),J->PacketFeed>0?TEXT("FIRST SHIFT / legacy training observation: pointed, recorded, original retained, registered and its training packet filed."):TEXT("FIRST SHIFT / one normal routine observation: pointed, recorded, original retained and registered for payment at OPS. Physical case filing is introduced when an unusual result needs controls."));
  if(M&&M->UI)M->UI->ClearToasts();
  // M7-HUD-20261109: the whole next step stays on the OPS screen; the toast says the shift is done, and the HUD's card comes in with
  // what is next (Ward's letter in the box at the road, then the day's work).
  // PLAY2-20261124 (Tom: «first shift done after one job??»): the milestone is the training card, not the night; the shift runs to 08:00
  Feedback=TEXT("TRAINING CARD DONE / Your first card is registered and paid. The shift runs on until 08:00. ")+AvailableActivities();Changed(FString::Printf(TEXT("TRAINING CARD DONE / Your first card is registered and paid. / The shift runs on until 08:00; more cards wait at OPS. SARO, day %d"),DayNumber),S47Feedback::TierOf(S47Feedback::EEvent::FirstShiftComplete));
  return;
 }
 static const TCHAR* Why[]={nullptr,nullptr,nullptr,
  TEXT("Pointed. The dishes now follow the source across the sky."),
  TEXT("Recording. Keep the receiver tuned; the chart prints when it finishes."),
  TEXT("Original retained. Registering it at OPS pays the job. Routine results stay in EARLIER WORK; unusual results go in the records-room binder."), // R8D-20261117
  TEXT("Registered and paid. The printed packet goes in the binder to close the job. Unusual results go in the binder; this one is practice.")};
 if(Step>Tutorial&&Step<UE_ARRAY_COUNT(Why)&&Why[Step])Changed(FString(TEXT("FIRST SHIFT / "))+Why[Step]);
 Tutorial=Step;
}
// FIX-20261110 (Tom, points 4 and 8): the ways into the station. Every one is shut at a new game (US47Flow), so a locked latch on
// each keeps the operator out until the letter and its keys are in hand. Closing is never refused.
bool FS47FreeformSession::StationDoor(const FString& Id)
{
 return Id==TEXT("exitDoor")||Id==TEXT("doorEast")||Id==TEXT("labDoor")||Id==TEXT("eastwing:personnel-door")||Id==TEXT("eastwing:service-door")||Id.StartsWith(TEXT("eastwing:garage-door-"));
}
bool FS47FreeformSession::StationLocked()
{
 if(!bStationLocked)return false;
 // No letter left to find the keys with (a box emptied some other way, or no post in this run): the latch is simply open.
 if(!Mail||!Mail->Holds(TEXT("ward:letter"))){bStationLocked=false;bDarkTold=true;UE_LOG(LogTemp,Display,TEXT("S47: station unlocked: no letter in the box to hold its keys"));}
 return bStationLocked;
}
void FS47FreeformSession::LockStation()
{
 if(!bActive||!Mail||!Mail->Holds(TEXT("ward:letter")))return;
 bStationLocked=true;bDarkTold=false;
 UE_LOG(LogTemp,Display,TEXT("S47: station locked: the keys are in the mailbox with Dr. Ward's letter"));
}
void FS47FreeformSession::StationKeyFound()
{
 if(!bStationLocked)return;
 bStationLocked=false;
 if(M&&M->Audio)
 {
  // A ring of keys tipped out of an envelope into the hand: a handful of small bright strikes, none of them a tone.
  const float Ring[]={3100.f,4350.f,3720.f,5200.f,2890.f,4680.f};const float At[]={.42f,.47f,.55f,.60f,.71f,.78f};
  for(int32 I=0;I<UE_ARRAY_COUNT(Ring);++I)M->Audio->Beep(Ring[I],.035f,.022f,At[I],TEXT("triangle"));
  M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.22f,.Rate=1.9f,.When=.5f});
 }
 if(M&&M->UI)M->UI->Toast(S47Manus1(TEXT("A ring of keys slides out of the envelope with the letter, on a paper tag: SARO. The letter says what they open."),TEXT("A ring of keys slides out of the envelope with the letter: SARO, every outside door. The station is yours to open.")),7); // MANUS-20261129: the letter, opened at once, says what they open
 UE_LOG(LogTemp,Display,TEXT("S47: station keys taken out of the mailbox, day %d"),DayNumber);
 if(M)M->RequestAutosave();
}
bool FS47FreeformSession::RefuseLocked(const FString& DoorId)
{
 if(!bStationLocked||!StationDoor(DoorId)||!StationLocked())return false;
 if(M&&M->Audio)M->Audio->Sfx(M->Audio->Or(TEXT("door_latch"),TEXT("switch")),FS47Sound{.Gain=.5f,.Rate=.85f});
 if(M&&M->UI)M->UI->Toast(TEXT("LOCKED. Nobody is in, and nobody gave you a key. Dr. Ward's office said there would be a letter in the box at the road."),5);
 UE_LOG(LogTemp,Display,TEXT("S47: station door %s refused: locked, keys still in the mailbox"),*DoorId);
 return true;
}

FString FS47FreeformSession::TutorialObjective()const
{
 // LOOP-R3A-20261116: the deadline is on the step itself (StepFirstShiftDeadline closes it at 19:00), not only on NOW from 16:00
 // R8D-20261117 (review): the words never follow the player (a pin holds by them); the way in is the HUD card's (HudObjective)
 if(Tutorial==1)return FirstShiftLine(1,TEXT("OPS (corner PC): OPEN DAILY WORK AND ACCEPT YOUR FIRST JOB"),0); // whole on the HUD's card (critic round 5)
 const FJob* J=CurrentJob();if(!J)return FString();
 // R8D-20261117 (first-hour critic 8): an older save's practice packet says what the binder is for
 const FString Next=J->Stage==EJobStage::Packet?JobNextAction(*J)+TEXT(". UNUSUAL RESULTS GO IN THE BINDER; THIS ONE IS PRACTICE."):JobNextAction(*J);
 return FirstShiftLine(Tutorial,Next,0);
}
// CONTROL-DOOR-20261204 (critic d256: the OPS key on the dresser opens the small Operations office, and the player took it for the control
// room): the first step's card names the door the player must go through, the one marked CONTROL, never "control room" alone.
// ENTRANCE-USABLE-20261204 (critic d255: the slip said "Control room." in the hall and jumped back to "Visitor entrance, then the
// control room." as soon as the player stepped out again): once the player has been inside the station, outdoors at SARO the first
// step's card says the control room, as it does in the hall. 0 = as before (outdoors it is always the way in).
static TAutoConsoleVariable<int32> CVarSlipSteady(TEXT("s47.ff.SlipSteady"),1,TEXT("ENTRANCE-USABLE-20261204: 1 once the player has been inside SARO, the first shift's card outdoors says the control room (as in the hall) instead of going back to the visitor entrance. 0 = as before."),ECVF_Default);
int32 FS47FreeformSession::FirstShiftWhere()const
{
 if(!M||!M->World||!M->Player||!M->Web||M->World->Area!=TEXT("saro"))return 0;
 const FVector P=M->Player->Pos;
 const FS47Area Room=M->Web->Rect(TEXT("room.bounds"));
 if(!Room.bValid||Room.Contains(P)){if(Room.bValid)bFirstShiftInside=true;return 0;}
 if(M->Web->Rect(TEXT("annex.zone.corridor")).Contains(P)||M->Web->Rect(TEXT("annex.zone.southDoor")).Contains(P)){bFirstShiftInside=true;return 2;}
 if(M->World->Indoors(P)){bFirstShiftInside=true;return CVarSlipSteady.GetValueOnGameThread()!=0?2:0;} // CONTROL-DOOR-20261204 (critic d256: in the Operations office the card said OPS and nothing more): elsewhere in the building it names the door
 // outdoors: the way in, until the player has been in (or carries the walkie from the hall dresser)
 const bool bBeenIn=bFirstShiftInside||(M->FieldRadio&&M->FieldRadio->Owned());
 return CVarSlipSteady.GetValueOnGameThread()!=0&&bBeenIn?2:1;
}
FString FS47FreeformSession::FirstShiftLine(int32 Step,const FString& Next,int32 Where)
{
 // R8D-20261117 (first-hour critic 2): one count from the first step to the last; (6) the way in, in the letter's words, at the first step
 const int32 At=FMath::Clamp(Step,1,FirstShiftSteps);
 const TCHAR* const Way=At!=1?TEXT(""):Where==1?TEXT("VISITOR ENTRANCE, THEN THE DOOR MARKED CONTROL: "):Where==2?TEXT("THE DOOR MARKED CONTROL: "):TEXT(""); // CONTROL-DOOR-20261204
 return FString::Printf(TEXT("FIRST SHIFT %d/%d (by 19:00) / %s%s"),At,FirstShiftSteps,Way,*Next);
}
FString FS47FreeformSession::FirstShiftCard(const FString& Full,int32 Step,int32 Where,bool bWalkieInHall)
{
 // R8D-20261117 (first-hour critic 3, 6): out of the control room at the first step the card is the way in; in the hall the walkie
 // on the dresser comes after it, as the day's card says it once the shift is done (WorkActivities)
 const TCHAR* const Walkie=TEXT(" WALKIE: ON THE HALL DRESSER.");
 const FString Tail=Where==2&&bWalkieInHall?FString(Walkie):FString();
 if(FMath::Clamp(Step,1,FirstShiftSteps)==1&&Where==1)return FString::Printf(TEXT("OPS 1/%d (by 19:00) // VISITOR ENTRANCE, THEN THE CONTROL DOOR."),FirstShiftSteps);
 if(FMath::Clamp(Step,1,FirstShiftSteps)==1&&Where==2)return S47HudGauges::CardWith(FString::Printf(TEXT("OPS 1/%d (by 19:00) // THE CONTROL DOOR."),FirstShiftSteps),{Tail});
 return S47HudGauges::CardWith(Full,{Tail});
}
FString FS47FreeformSession::SlewLine(bool bOnTarget,double ErrorDeg,bool bThenAcquire)
{
 // R8D-20261117 (first-hour critic 5: a dead wait after POINT ARRAY): where to go next, with the slew counting down (as SLEW PROGRESS)
 // FIND-ONCE-20261124: the next step after the settle is the sky chart while the fix is still to be found
 if(bOnTarget)return bThenAcquire?TEXT("RECEIVER (centre PC): ARRAY ON TARGET, SETTLING; THEN ACQUIRE"):TEXT("RECEIVER (centre PC): ARRAY ON TARGET, SETTLING; THEN TUNE");
 const double Err=FMath::IsFinite(ErrorDeg)?FMath::Max(0.,ErrorDeg):0.;
 if(Err<.5)return TEXT("RECEIVER (centre PC): ARRAY SLEWING ONTO THE SOURCE");
 if(Err<1.5)return TEXT("RECEIVER (centre PC): ARRAY SLEWING, 1 DEGREE TO GO");
 return FString::Printf(TEXT("RECEIVER (centre PC): ARRAY SLEWING, %s DEGREES TO GO"),*S47RxLook::Num(Err));
}
uint32 FS47FreeformSession::TuneSeed(const FJob& J)const
{
 // TUNE-VARIETY-20261124: the job's id and night and the game's seed, all saved: the same after a Continue, different for every job
 return HashCombine(HashCombine(GetTypeHash(J.Id),GetTypeHash(J.Day)),GetTypeHash(JobSeed));
}
FString FS47FreeformSession::JobSteps(bool bTrack,bool bAcquire)
{
 // TRACK-REQUIRED-20261124 (Tom 24 Nov: TRACKING, POINT ARRAY, ACQUIRE, TUNE, each one required, in that order)
 const FString One=bTrack?TEXT("1 TRACKING: FIND THE SOURCE BY EAR / 2 POINT ARRAY"):TEXT("1 TRACKING: POINT ARRAY");
 const int32 Next=bTrack?3:2;
 if(!bAcquire)return FString::Printf(TEXT("%s / %d RECEIVER: TUNE AND RECORD"),*One,Next);
 return FString::Printf(TEXT("%s / %d RECEIVER: ACQUIRE ON THE SKY CHART / %d TUNE AND RECORD"),*One,Next,Next+1);
}
FString FS47FreeformSession::TutorialAcceptLine(const FString& Id,int32 Training,int32 Regular,bool bAcquire,bool bTrack)
{
 // TRACK-REQUIRED-20261124: the find by ear on TRACKING first, where it is asked for
 if(bTrack&&bAcquire)return FString::Printf(TEXT("FIRST SHIFT / Job %s accepted. Find the source by ear at TRACKING, point the array, find it again on the receiver's sky chart (ACQUIRE), tune and record, collect the original at the printer, then register it here at OPS. $%d training rate; regular cards pay $%d, more for good work."),*Id,Training,Regular);
 if(bTrack)return FString::Printf(TEXT("FIRST SHIFT / Job %s accepted. Find the source by ear at TRACKING, point the array, tune and record, collect the original at the printer, then register it here at OPS. $%d training rate; regular cards pay $%d, more for good work."),*Id,Training,Regular);
 // FIND-ONCE-20261124: where the receiver asks for the fix, the steps name it
 if(bAcquire)return FString::Printf(TEXT("FIRST SHIFT / Job %s accepted. Point the array, find the source on the receiver's sky chart (ACQUIRE), tune and record, collect the original at the printer, then register it here at OPS. $%d training rate; regular cards pay $%d, more for good work."),*Id,Training,Regular);
 return FString::Printf(TEXT("FIRST SHIFT / Job %s accepted. Point the array, record, collect the original at the printer, then register it here at OPS. $%d training rate; regular cards pay $%d, more for good work."),*Id,Training,Regular);
}
FString FS47FreeformSession::CardsThenSlip(int32 Up,const FString& Due,FString& Short)
{
 const FString When=Due.ToUpper();
 Short=FString::Printf(TEXT("OPS // %d CARD%s, THEN THE SLIP'S CIRCLE (%s)."),Up,Up==1?TEXT(""):TEXT("S"),*When);
 return FString::Printf(TEXT("OPS (corner PC), DAILY WORK: %d UNFINISHED OBSERVATION%s FIRST; TRACK, POINT, ACQUIRE, TUNE AND REGISTER EACH. THEN DRIVE TO THE SLIP'S CIRCLE ON YOUR MAP (%s)."),Up,Up==1?TEXT(""):TEXT("S"),*When);
}

FString FS47FreeformSession::Objective()const
{
 PickRow.Reset(); // TASKS-TEN-20261113: set again by the ladder, when the step is one of the night's rows
 if(bDead)return TEXT("PAUSE MENU: LOAD A SAVED CASE TO CONTINUE AFTER CONTACT");
 // Stranded away from SARO: the only thing that matters is the way back. An empty tank at SARO stays a task below.
 if(Field&&!Field->HasVehicleFuel()&&M&&M->World&&M->World->Area!=TEXT("saro"))return TEXT("SERVICE TRUCK: TANK EMPTY. GET OUT AND USE THE TRUCK TO CALL ROADSIDE RETURN; IT COSTS MONEY AND A LONG WAIT");
 // TASKS-TEN-20261113 (change 2): a field test followed is the step, except while it only waits for its window (FieldWindowWaits)
 if(FieldFocus>=0&&!FieldWindowWaits(FieldFocus)){PickRow=CaseStep(FieldFocus).Task;return FieldNextAction(FieldFocus);}
 if(!HasPower()&&PrinterProgress()>=1)return PrinterHint();
 // PT160-DARK-20261121 (s47.gen.CutGuide): a passage's mains out is a cut too, and the step names the generator and the way to it
 const bool bCutGuide=FS47FreeformWorld::CutGuideOn();
 if((bPowerFault||(bCutGuide&&SkyMainsOut()))&&!HasPower()&&(!CurrentJob()||(CurrentJob()->Stage!=EJobStage::Chart&&CurrentJob()->Stage!=EJobStage::Packet)))
 {
  if(Field&&Field->EmergencyFuseAvailable()&&Field->InventoryCount(TEXT("fuel"))<=0&&Field->GeneratorHours()<=0)return TEXT("NO POWER, NO SPARE FUSE: THE CALICHE STORE COUNTER ISSUES ONE FEEDER-REPAIR FUSE ON CREDIT, DAY OR NIGHT");
  if(bCutGuide){PickRow=FS47FreeformWorld::PowerCutRow();return TEXT("POWER CUT: START THE STANDBY GENERATOR. OUT THE CONTROL ROOM'S SERVICE DOOR, ACROSS THE TRUCK PAD AND DOWN ITS WEST STEPS: ITS CONTROL BOX BLINKS RED. OR MEND THE REMOTE FEEDER.");}
  return TEXT("SERVICE BAY: MEASURE THE FEEDER, OR START THE FUELLED STANDBY GENERATOR OUTSIDE");
 }
 if(ServiceGuide==1&&bGuideFocus){const FString Guide=ServiceObjective();if(!Guide.IsEmpty())return Guide;}
 // SPAWN-MAILBOX-20261109 (Tom): a new game starts at the box at the road; Dr. Ward's letter in it comes first, then the HUD's card
 // points in to OPS in the control room (the first shift's first step), as before. Once inside, the shift's step whatever the box.
 if(bStationLocked&&Mail&&Mail->Holds(TEXT("ward:letter")))return TEXT("MAILBOX / The keys to the station are in the box.");
 if(bMailboxStart&&Tutorial==1&&Mail&&Mail->Holds(TEXT("ward:letter"))&&M&&M->World&&M->Player&&M->World->Area==TEXT("saro")&&!M->World->Indoors(M->Player->Pos))
  return TEXT("MAILBOX / A letter from Dr. Ward's office is in the box at the road.");
 if(Tutorial>0){const FString T=TutorialObjective();if(!T.IsEmpty())return T;}
 // A tip is only worth the top line when it is not in the way of the way home, the power or a recording under way.
 // It stands in the task list all the same.
 if(Director&&!Director->TipLine().IsEmpty()&&(!CurrentJob()||CurrentJob()->Stage==EJobStage::New||CurrentJob()->Stage==EJobStage::Filed))return Director->TipLine();
 return NextAction();
}
FString FS47FreeformSession::HudObjective()const
{
 const FString Full=Objective();
 FString Card;
 if(!Full.IsEmpty()&&Full==AvailableActivities(&Card)&&!Card.IsEmpty())return Card;
 // R8D-20261117: the first shift's card says the way in, and the walkie while the player passes its dresser
 if(Tutorial>0&&!Full.IsEmpty()&&Full==TutorialObjective())
 {
  const bool bWalkie=M&&M->FieldRadio&&M->FieldRadio->Ready()&&!M->FieldRadio->Owned()&&!M->FieldRadio->LeftOut()&&M->FieldRadio->InHall();
  return FirstShiftCard(Full,Tutorial,FirstShiftWhere(),bWalkie);
 }
 // Stranded with an empty tank: what to do, in the card's words.
 if(Full.StartsWith(TEXT("SERVICE TRUCK: TANK EMPTY")))return TEXT("TRUCK // TANK EMPTY. GET OUT; USE THE TRUCK TO CALL ROADSIDE RETURN.");
 return S47HudGauges::CardLine(Full);
}
FString FS47FreeformSession::HudCard()const
{
 // TOM-1127-14: what the HUD's note shows. A SARO screen's task says where and when first; the card the notebook is matched with (HudObjective) stays as it was.
 const FString Card=HudObjective();
 const FString Full=Objective();
 // HOOK-WAITS-20261203 (s47.hive.HookWaits): out on the land with tonight's lure's place still waiting, a SARO screen's task gives the
 // note over to that place (the step at the screen stays in the notebook and the pause menu)
 FString Out;
 if(!Full.IsEmpty()&&Card==S47HudGauges::CardLine(Full)&&S47Crosstalk::HookWaitsOn()&&!AtSaroNow())
 {
  FString Head,Body;FName LureHook;FString LurePlace;bool bLureCaught=false,bLureOpen=false;
  if(S47HudGauges::WhereFirst(Full,Head,Body)&&CrosstalkLureTonight(NightOf(Clock()),LureHook,LurePlace,bLureCaught,bLureOpen)&&bLureOpen)
   Out=S47Crosstalk::NoteOut(LurePlace.IsEmpty()||!EventPlaces?FString():EventPlaces->TitleOf(LurePlace));
 }
 if(Out.IsEmpty())Out=!Full.IsEmpty()&&Card==S47HudGauges::CardLine(Full)?S47HudGauges::CardWhere(Full):Card;
 if(S47UiQuiet::Enabled()&&M&&M->IsFreeform()&&!M->Midnight&&!FS47DevWaves::On(M)&&!Out.IsEmpty())
 {
  if(Full.Contains(TEXT("ARCHIVE BENCH"))||Full.Contains(TEXT("Collect the field camera"))||Out.Contains(TEXT("Get the camera")))return TEXT("PHOTO LAB // Get camera");
  if(Full.Contains(TEXT("the light is up"))||Full.Contains(TEXT("Photograph it with the barn")))return TEXT("ALDERETE // Frame barn and light");
  if(Full.StartsWith(TEXT("Alderete place"))||(Full.StartsWith(TEXT("Alderete barn"))&&!Full.Contains(TEXT("tomorrow"))))return TEXT("ALDERETE // Check the barn");
  if(Full.StartsWith(TEXT("Baca windmill")))return TEXT("BACA WINDMILL // Listen for pulses");
  if(Full.Contains(TEXT("Alderete field report")))return TEXT("SARO // File Alderete report");
  if(Full.Contains(TEXT("wet bench"))||Full.Contains(TEXT("PHOTO LAB: Develop"))||Full.Contains(TEXT("develop the exposure"))||Full.Contains(TEXT("PHOTO DESK")))return TEXT("PHOTO LAB // Develop film");
  if(Full.Contains(TEXT("00:40"))&&(Full.Contains(TEXT("window"),ESearchCase::IgnoreCase)||Full.Contains(TEXT("SARO"))||Out.Contains(TEXT("WINDOW 00:40"))))return TEXT("SARO // Window 00:40");
  FString H,B;
  if(Out.Split(TEXT(" // "),&H,&B))
  {
   const int32 Dot=B.Find(TEXT(". "),ESearchCase::CaseSensitive);
   if(Dot!=INDEX_NONE)Out=H+TEXT(" // ")+B.Left(Dot+1);
  }
 }
 return Out;
}
FString FS47FreeformSession::NextAction()const
{
 if(ServiceGuide==1&&bGuideFocus)return ServiceObjective();
 if(Tutorial>0)return TutorialObjective();
 if(FieldFocus>=0&&!FieldWindowWaits(FieldFocus)){PickRow=CaseStep(FieldFocus).Task;return FieldNextAction(FieldFocus);}
 if(!CurrentJob()||CurrentJob()->Stage==EJobStage::Filed)return AvailableActivities();
 // TASKS-TEN-20261113 (change 2): a window open now comes before a card only selected (not begun, or still waiting for its source);
 // work under way keeps its place (blocking now)
 {const FJob* J=CurrentJob();FString Open;if((J->Stage==EJobStage::New||EveningGated(*J))&&(WindowOpenStep(Open)||!TelexLine().IsEmpty()||(bPinLive&&!PinKey.IsEmpty())))return AvailableActivities();}
 if(const FJob* J=CurrentJob())PickRow=J->CaseTest>=0?CaseStep(J->CaseLine).Task:EveningGated(*J)?TEXT("card:")+J->Id:FString(TEXT("cards"));
 return ReceiverNextAction();
}
// RX-ANOMALY-FLOW-20261113 (Tom 13 November): after the take, RECORD on the receiver (retain it with its reference), the reel deck
// (play both, mark the extra ticks, RETAIN), then OPS.
FString FS47FreeformSession::PlainAnomalyNext(const FJob& J)
{
 if(J.bAudioReviewed)return TEXT("OPS (corner PC): CONFIRM THE ANOMALY IN DAILY WORK");
 if(RetainWaits(J))return TEXT("RECEIVER (centre PC): RECORD TAB, RETAIN THE TAKE WITH ITS 8 s REFERENCE");
 return TEXT("REEL DECK (wall table): PLAY TAKE AND REFERENCE, MARK THE TICKS, PRESS RETAIN");
}
FString FS47FreeformSession::JobNextAction(const FJob& JobValue)const
{
 const FJob* J=&JobValue;
 if(EveningGated(JobValue))return EveningLine(JobValue);
 if(J->CaseTest>=0&&J->Stage<=EJobStage::Pointed){const FString Missing=CasePrecondition(*J);if(!Missing.IsEmpty())return Missing;}
 if(M&&M->Web&&ArrayBlocked()&&(J->Stage<=EJobStage::Integrating||(J->Stage==EJobStage::Recorded&&J->Phenomenon==TEXT("wrong_source")&&(!J->bControl||J->ControlAt<8))))return ArrayMeasurementStatus();
 switch(J->Stage)
 {
  case EJobStage::New:
  {
   // TRACK-REQUIRED-20261124 (Tom 24 Nov): where TRACKING is required, the find by ear comes first and is named first
   const FString Name=FS47Observing::Runs().IsValidIndex(J->Source)?FString(FS47Observing::Runs()[J->Source].Source).ToUpper():FString(TEXT("THE SELECTED SOURCE"));
   const bool bFound=FindOnReceiver()||FoundJobs.Contains(J->Id)||(CurrentJob()&&CurrentJob()->Id==J->Id&&AimOnTarget());
   if(!bFound)return FString::Printf(TEXT("TRACKING (right PC): FIND %s BY EAR, THEN POINT THE ARRAY"),*Name);
   return FindOnReceiver()?TEXT("TRACKING (right PC): POINT THE ARRAY AT ")+Name:TEXT("TRACKING (right PC): ON THE SOURCE. POINT THE ARRAY AT ")+Name;
  }
  case EJobStage::Pointed:if(&JobValue!=CurrentJob())return TEXT("TRACKING (right PC): FOLLOW THIS JOB AND VERIFY ITS ACTUAL POINTING BEFORE RECORDING");return PointReady()&&Settle>=1?(ReceiverReady()&&AnomalyAhead()&&AnomalyShow()>=EAnomalyShow::BlinkOn?TEXT("RECEIVER (centre PC): ANOMALY DETECTED. RECORD TAB: PRESS START RECORDING"):!SkyAcquired()?TEXT("RECEIVER (centre PC): ACQUIRE THE SOURCE ON THE SKY CHART, THEN TUNE"):TEXT("RECEIVER (centre PC): TUNE THE CARD AND PRESS START RECORDING")):SlewLine(PointReady(),ArrayErrorDeg(),!SkyAcquired()); // TRACK-REQUIRED-20261124: ACQUIRE comes next at either switch value
  case EJobStage::Integrating:return PlainAnomaly(*J)?(AnomalyShow()>=EAnomalyShow::BlinkOn?(DeckDecides()?TEXT("RECEIVER (centre PC): ANOMALY DETECTED. RECORDING; THEN THE REEL DECK"):TEXT("RECEIVER (centre PC): ANOMALY DETECTED. RECORDING; THEN RETAIN IT ON RECORD")):TEXT("RECEIVER (centre PC): RECORDING. LET THE TAKE RUN TO THE END")):AutoFiles(*J)?TEXT("RECEIVER (centre PC): KEEP TUNING; THEN REGISTER IT AT OPS"):TEXT("RECEIVER (centre PC): KEEP TUNING; THEN THE ORIGINAL IS AT THE PRINTER"); // LOOP-SIMPLE-20261124 // the printer stays on the card (critic round 5)
  case EJobStage::Chart:
   // GAMEPLAY-LOOP-01 (Tom, 12 November): ANOMALY DETECTED, record, reel deck, OPS, printer, binder. An extra-tick take has no chart
   // to fetch (an older save's waits here until OPS keeps it).
   if(PlainAnomaly(*J))return PlainAnomalyNext(*J);
   return J->ChartFeed<PrinterSeconds?PrinterHint():FString(TEXT("PRINTER: RETAIN THE ORIGINAL OBSERVATION CHART"));
  case EJobStage::Recorded:
   if(PlainAnomaly(*J))return PlainAnomalyNext(*J);
   if(J->bDuplicateRejected)return TEXT("OPS / DAILY WORK: SELECT ANOTHER OBSERVATION. THE OLD ORIGINAL IS KEPT; ITS UNCHECKED DUPLICATE WAS DROPPED, NO PAY.");
   if(!J->bAnomaly)return J->CaseTest>=0&&!J->bCaseRecorded?TEXT("OPS (corner PC): REGISTER THE ROUTINE RESULT AND ITS CASE TEST"):TEXT("OPS (corner PC): REGISTER THE ROUTINE RESULT");
   if(!J->bControl)return J->Phenomenon==TEXT("wrong_source")?TEXT("TRACKING (right PC): MEASURE WEST, EAST AND CENTRE OF THE SOURCE"):TEXT("RECEIVER (centre PC), RECORD TAB: RECORD THE INTERNAL CONTROL");
   if(J->ControlAt<8)
   {
    if(J->Phenomenon==TEXT("wrong_source"))return TEXT("TRACKING (right PC): WAIT FOR AUTOMATIC WEST, EAST AND CENTRE READINGS; THEN COMPARE AT OPS (corner PC), DAILY WORK");
    if(J->Phenomenon==TEXT("time_disagreement"))return TEXT("RECEIVER RACK: WAIT FOR THE AUTOMATIC INTERNAL CONTROL; THEN COMPARE CLOCK READINGS AT OPS (corner PC), DAILY WORK");
    if(J->Phenomenon==TEXT("duplicate_print"))return TEXT("RECEIVER RACK: WAIT FOR THE AUTOMATIC REGISTER CHECK; THEN WAIT FOR THE DUPLICATE TO FINISH AT THE PRINTER");
    return TEXT("RECEIVER RACK: WAIT FOR THE AUTOMATIC INTERNAL CONTROL");
   }
   if(J->Phenomenon==TEXT("duplicate_print")&&!J->bDuplicateCollected)return J->DuplicateFeed<PrinterSeconds?PrinterHint():FString(TEXT("PRINTER: COLLECT THE SEPARATE DUPLICATE WITHOUT ALTERING THE ORIGINAL; THEN COMPARE AT OPS (corner PC), DAILY WORK"));
   if(Specialized(J->Phenomenon))return J->bAudioReviewed?TEXT("OPS (corner PC): REGISTER THE SUPPORTED INSTRUMENTAL FINDING"):TEXT("OPS (corner PC): DAILY WORK / SELECT THIS JOB AND PRESS COMPARE AND REGISTER");
   return J->bAudioReviewed?TEXT("OPS (corner PC): REGISTER THE COMPARISON: SOURCE UNRESOLVED"):TEXT("REEL DECK (wall table): PLAY THE TAKE ONCE TO CONFIRM IT");
  // REVIEW-20261113: a packet that holds tonight's bearing says so (it is off the map until it is fetched)
  case EJobStage::Registered:return J->PacketFeed<PrinterSeconds?PrinterHint():FString(PlainAnomaly(*J)?TEXT("PRINTER: COLLECT THE ANOMALY PACKET"):TEXT("PRINTER: COLLECT THE LABELLED REGISTERED PACKET"))+(Places&&Places->HeldFor(J->Id)?(FMath::Fmod(FMath::Max(0.,WorldClock),SecondsPerDay)>=6*3600.&&FMath::Fmod(FMath::Max(0.,WorldClock),SecondsPerDay)<19*3600.?TEXT(": ITS LAST PAGE IS THE DAY'S BEARING"):TEXT(": ITS LAST PAGE IS TONIGHT'S BEARING")):TEXT("")); // R8D-20261117: by daylight (06 to 19) the day's
  case EJobStage::Packet:return TEXT("RECORDS ROOM: PLACE THE ORIGINAL PACKET IN THE BINDER");
  default:return TEXT("OPS (corner PC): SELECT DAILY WORK OR RECORDS");
 }
}
FString FS47FreeformSession::JobLocation(const FJob& J)const
{
 if(J.CaseTest>=0&&J.Stage<=EJobStage::Pointed&&!CasePrecondition(J).IsEmpty())
 {
  switch(CaseCondition(J.CaseLine,J.CaseTest))
  {
   case ECaseCondition::Generator:return TEXT("Behind the control room / standby generator");
   case ECaseCondition::RelaySwap:return TEXT("Caliche gas station / replacement relay counter");
   case ECaseCondition::DoorsSealed:return TEXT("SARO / south and east outside doors");
   default:break;
  }
 }

 if(M&&M->Web&&ArrayBlocked()&&(J.Stage<=EJobStage::Integrating||(J.Stage==EJobStage::Recorded&&J.Phenomenon==TEXT("wrong_source")&&(!J.bControl||J.ControlAt<8))))return TEXT("ARRAY / left PC / inspect isolated antennas");
 if(EveningGated(J))return TEXT("TRACKING / right PC, from ")+FS47FreeformCases::Clock(EveningUp(J));
 if(J.Stage==EJobStage::New)return TEXT("TRACKING / right PC");
 if(J.Stage==EJobStage::Pointed)return &J==CurrentJob()&&PointReady()&&Settle>=1?TEXT("RECEIVER / centre PC"):TEXT("TRACKING / right PC");
 if(J.Stage==EJobStage::Integrating)return TEXT("RECEIVER / centre PC");
 // GAMEPLAY-LOOP-01: the extra-tick take goes from the receiver to the reel deck, then OPS; it has no chart to fetch
 if((J.Stage==EJobStage::Chart||J.Stage==EJobStage::Recorded)&&PlainAnomaly(J))return J.bAudioReviewed?TEXT("OPS / corner PC / DAILY WORK"):RetainWaits(J)?TEXT("RECEIVER / centre PC / RECORD tab"):TEXT("Reel deck / wall table"); // RX-ANOMALY-FLOW-20261113
 if(J.Stage==EJobStage::Chart||J.Stage==EJobStage::Registered)return TEXT("Printer / table by SERVICE YARD door, beneath the binder shelf");
 if(J.Stage==EJobStage::Packet)return TEXT("Binder / records room");
 if(J.bDuplicateRejected)return TEXT("OPS / DAILY WORK: retained legacy observation; select another job");
 if(J.Stage==EJobStage::Recorded&&J.bAnomaly&&!J.bAudioReviewed)
 {
  if(!J.bControl&&J.Phenomenon!=TEXT("wrong_source"))return TEXT("RECEIVER / centre PC, RECORD tab");
  if(!J.bControl||J.ControlAt<8)return J.Phenomenon==TEXT("wrong_source")?TEXT("TRACKING / right PC"):TEXT("Receiver rack / internal reference controls");
  if(J.Phenomenon==TEXT("duplicate_print")&&!J.bDuplicateCollected)return TEXT("Printer / table by SERVICE YARD door, beneath the binder shelf");
  if(!Specialized(J.Phenomenon))return TEXT("Reel deck / wall table");
 }
 return TEXT("OPS / corner PC / DAILY WORK");
}

// CRIT9: a chore open now is remembered by its kind; gone from the list since (done), its last line (or DoneLine) is added ticked
// off for the rest of the night, so that the note keeps it struck (S47TonightNote::FDone) as it does the cards filed.
void FS47FreeformSession::NoteChore(TArray<FS47Task>& Result,const TCHAR* Kind,const FString& OpenLine,const FString& DoneLine) const
{
 if(!OpenLine.IsEmpty()){ChoresOpen.Add(Kind,OpenLine);ChoresDone.Remove(Kind);return;}
 if(const FString* Was=ChoresOpen.Find(Kind)){ChoresDone.Add(Kind,DoneLine.IsEmpty()?*Was:DoneLine);ChoresOpen.Remove(Kind);}
 if(const FString* Done=ChoresDone.Find(Kind))Result.Add({*Done,true});
}
TArray<FS47Task> FS47FreeformSession::Tasks()const
{
 TArray<FS47Task> Result;
 const FErrand Lead=MainFieldLead();
 FString TonightWhat; // LOOP-R3A-20261116: the row TONIGHT names is not said again under it
 {const FString Tonight=TonightRow(&TonightWhat);if(!Tonight.IsEmpty())Result.Add({Tonight,false});} // LOOP-R2A-20261116: tonight's one goal, the cards below
 // TOM-SLIP-20261117 (Tom, d98: the slip twice on NOW, under WORK as «TONIGHT: BEARING SLIP…» and under FOLLOW-UP): a slip is the land's
 // follow-up until noon, so it stands once, as its own row (where the deadline, the pin and the note's mark find it), not as TONIGHT's
 if(Places&&!TonightWhat.IsEmpty()&&Places->SlipRows(Clock()).ContainsByPredicate([&TonightWhat](const TPair<FString,bool>& Slip){return Slip.Key==TonightWhat;}))
  Result.RemoveAt(Result.Num()-1);
 // LOOP-DIRECTION-20261120: in the errand's hours, the one errand (a slip has its own row below)
 // PT160-LOOPS-20261121: with a card still up, the row says it comes after the cards (it waited for them before, all evening)
 if(TonightWhat.IsEmpty()&&ErrandHours(Clock(),true)){const FErrand Errand=ErrandNow();if(Errand.IsSet()&&Errand.Kind!=TEXT("slip")&&Errand.Kind!=TEXT("mission"))Result.Add({TEXT("ERRAND / ")+(ErrandHours(Clock())?Errand.Full:ErrandAfterCards(Errand.Full)),false});}
 if(FirstNightRest())Result.Add({FirstNightRestRow(),false}); // LOOP-R7B-20261116: night 1 from 02:00, after the night's last word
 {const FString Shift=FirstShiftRow();if(!Shift.IsEmpty())Result.Add({Shift,false});} // LOOP-R1-20261116: from 16:00 the first shift holds the night
 if(Director&&Director->Mission()&&Director->Mission()->FirstOut())for(const TPair<FString,bool>& Row:Director->Mission()->FirstOut()->Rows())Result.Add({Row.Key,Row.Value}); // LOOP-R6B-20261116: BEFORE YOU GO OUT, ticked as done
 const auto Again=[&TonightWhat](const FString& Row){return !TonightWhat.IsEmpty()&&Row==TonightWhat;};
 const bool bShackWaits=LineShackWaitsForLanding();
 if(Director)for(const TPair<FString,bool>& Row:Director->MissionRows())
 {
  if(Again(Row.Key))continue;
  const bool bShack=FS47MissionMine::IsLineShackRow(Row.Key);
  if(!Row.Value&&bShack&&Lead.Kind==TEXT("shack"))continue;
  Result.Add({!Row.Value&&(Lead.IsSet()||(bShack&&bShackWaits))?TEXT("SIDE LEAD / ")+Row.Key:Row.Key,Row.Value});
 }
 if(Happenings&&Lead.Kind!=TEXT("landing"))
 {
  if(const FString Where=Happenings->LandingRumorLead(Clock());!Where.IsEmpty())
   Result.Add({FString::Printf(TEXT("SIDE LEAD / Landing report near %s. Its bearing is on the field map."),*Where),false});
 }
 if(Director){const FString Reported=Director->ReportedLine();if(!Reported.IsEmpty())Result.Add({Reported,Director->ReportDone()});} // PT-FEEDER-20261109
 if(Director){const FString Watch=Director->EveningLightsLine();if(!Watch.IsEmpty())Result.Add({Watch,false});} // D45-20261110: the first evening's appointment
 if(Places)for(const TPair<FString,bool>& Slip:Places->SlipRows(Clock()))Result.Add({Slip.Key,Slip.Value}); // D45-20261110: the slip's circle to look at, ticked once stood in
 if(SaroKnows){const FString Plot=SaroKnows->TaskLine();if(!Plot.IsEmpty())Result.Add({Plot,false});} // LOOP-R5A-20261117: April's figure, not plotted yet
 if(Happenings&&Happenings->ExposedNow())Result.Insert(FS47Task{FS47Exposed::NowRow(),false},0); // SCEN-CE5-20261121: the exposed night, on top until dawn
 if(Happenings){bool bDone=false;const FString Burst=Happenings->BurstRow(Clock(),bDone);if(!Burst.IsEmpty())Result.Add({Burst,bDone});} // BURST-FOLLOW-20261115: the burst's place, until noon
 {const FString Ward=WardDueRow();if(!Ward.IsEmpty())Result.Add({Ward,false});} // LOOP-R1-20261116: a jar read, its pay at 08:00
 if(Balloon){const FString Sonde=Balloon->TaskLine();if(!Sonde.IsEmpty())Result.Add({Sonde,false});} // D48-20261110: the balloon's instrument box and what to do with it
 if(Director){bool Ready=false;const FString Hint=Director->PhotoControlFieldHint(Ready);if(!Hint.IsEmpty())Result.Add({Hint,false});}
 if(Gear&&Gear->AnyLeft())Result.Add({Gear->TaskLine(),false});
 // TASKS-TEN-20261113 (change 3): what the station is ("SARO under review", "KEPT OPEN", "CLOSES") is no task: only her papers waiting
 if(Predecessor){const FString Line=Predecessor->TaskLine();if(!Line.IsEmpty()&&!IsStatusLine(Line))Result.Add({Line,false});}
 DossierTasks(Result); // LOOP-DOSSIER-GIVES-20261113: MARKS's extra bearing while it can come tonight, HABITS's hours (S47FreeformDossier.cpp)
 // CRIT9: a new night (or a clock gone back, a load) forgets the chores done; those that stop when done stay ticked off tonight.
 {const double C=Clock();const int32 N=NightOf(C);if(N!=ChoresNight||C+60<ChoresClock){ChoresOpen.Reset();ChoresDone.Reset();ChoresNight=N;}ChoresClock=C;}
 // TASKS-TEN-20261113 (change 3): the flag up for the carrier and a parcel due are no tasks: the map's mail flag and the kit say them
 if(Mail){const FString Post=Mail->TaskLine();const bool bPost=!Post.IsEmpty()&&!IsStatusLine(Post);if(bPost)Result.Add({Post,false});NoteChore(Result,TEXT("post"),bPost?Post:FString(),FString());}
 if(Round){const FString Rounds=Round->TaskLine();if(!Rounds.IsEmpty())Result.Add({Rounds,false});}
 if(Care&&!Care->StatusLine().IsEmpty()){const FString Steps=Care->Steps(InventoryCount(TEXT("spare")),InventoryCount(TEXT("water")));Result.Add({TEXT("TRUCK / ")+(Steps.IsEmpty()?Care->StatusLine():Steps),false});}
 if(Care)NoteChore(Result,TEXT("truck"),Care->StatusLine().IsEmpty()?FString():TEXT("TRUCK / ")+Care->StatusLine(),FString());
 // PT160-DARK-20261121 (s47.gen.CutGuide): in a cut with the generator standing, the row is the generator and the way to it (a passage's
 // mains out too); once it carries the station, the feeder's row as before
 const bool bCutRow=FS47FreeformWorld::CutGuideOn()&&!HasPower()&&(bPowerFault||SkyMainsOut())&&!(Predecessor&&Predecessor->StationClosed());
 const FString Feeder=bCutRow?FString(FS47FreeformWorld::PowerCutRow()):FString(TEXT("FEEDER / Measure, isolate and replace the control fuse; restore SARO power."));
 if(bPowerFault||bCutRow)Result.Add({Feeder,false});
 NoteChore(Result,TEXT("feeder"),bPowerFault||bCutRow?Feeder:FString(),FString());
 const FString Tank=TEXT("SERVICE TRUCK / Tank empty: use the truck for a stock fuel can, or the county's roadside return: a charge on the budget or the weekly sheet, and a long wait.");
 if(Field&&!Field->HasVehicleFuel())Result.Add({Tank,false});
 if(Field)NoteChore(Result,TEXT("tank"),Field->HasVehicleFuel()?FString():Tank,TEXT("SERVICE TRUCK / Tank filled."));
 // PT160 (playtest d160, 421): the plain fault's line by its kind (ServiceFaultLine); it goes with the fault
 // PLAY2-REPAIR-20261124 (s47.loop.RepairRow): the repair chosen on the ARRAY PC is the fault's row, with the part, where it comes from
 // and the next step; a chosen branch has its row here as well (the goal's row is not said twice)
 const FString RepairId=RepairPicked();
 const FString FaultRow=RepairId==TEXT("relay")?RepairRow(RepairId):ServiceFaultLine();
 if(Field&&Field->HasArrayFault()&&(ServiceGuide!=1||RepairId==TEXT("relay")))Result.Add({FaultRow,false});
 // The relay under the service guide is the guide's own line (ServiceGuide==2 is ticked off below): only the plain fault here.
 if(Field&&ServiceGuide!=1)NoteChore(Result,TEXT("relay"),Field->HasArrayFault()?FaultRow:FString(),FString());
 if(!RepairId.IsEmpty()&&RepairId!=TEXT("relay"))Result.Add({RepairRow(RepairId),false});
 for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)
 {
  if(Line==0&&FirstHourCaseRows(Result))continue; // FIRSTHOUR-20261122: the first case's tests, a row each, until one is chosen
  if(const FString Step=CaseStep(Line).Task;!Step.IsEmpty())Result.Add({Step,false}); // CASES-OPS-20261109
 }
 if(Director)for(const TPair<FString,bool>& Trail:Director->MysteryTrailRows())Result.Add({Trail.Key,Trail.Value}); // PT-NOTEBOOK-20261109: ticked off, not dropped
 if(M&&M->HighwayUfo){FString Row;bool bLooked=false;if(M->HighwayUfo->LookRow(Clock(),Row,bLooked))Result.Add({Row,bLooked});} // SHERIFF-AFTER-20261115: where the patrol sat, until noon
 for(const FDaleAsk& Ask:DaleAskList)if(Ask.Night==NightOf(Clock()))Result.Add({Ask.Row,Ask.bDone}); // TASKS-TEN-20261113 (change 7): ticked off once done, gone at 08:00
 // LOOP-NIGHT-WATCH-20261113: in the night the night's cards first, the station goal after them (NightBeforeGoal)
 // TASKS-TEN-20261113 (change 3): a goal that only waits for daylight is no task at night (it is the half-line after the night's last line)
 const bool bNightFirst=NightBeforeGoal();
 const auto* GoalBranch=Field&&Field->ArrayWear().bActive?Field->ArrayWear().NextBranch():nullptr;
 const FString Goal=GoalWaits(WorldClock)||(GoalBranch&&RepairId==GoalBranch->Id)?FString():StationGoalLine(); // (PLAY2-REPAIR: the chosen branch's row says it)
 if(!Goal.IsEmpty()&&!bNightFirst)Result.Add({Goal,false});
 if(ServiceGuide>0)Result.Add({ServiceGuide==2?FString(TEXT("Service work order / verified and archived")):ServiceObjective(),ServiceGuide==2});
 for(const FJob& J:Work)if(J.Day==DayNumber||J.Stage!=EJobStage::Filed)Result.Add({JobLine(J),J.Stage==EJobStage::Filed});
 if(!Goal.IsEmpty()&&bNightFirst)Result.Add({Goal,false});
 {const FString Read=NightReadRow();if(!Read.IsEmpty())Result.Add({Read,false});} // LOOP-DIRECTION-20261120: Dale's read of the night, last
 // TASKS-TEN-20261113 (change 3): "YOU / Tired" is no task: the tired state has its own signs (the eyelids, the kit's line, the yawns)
 return Result;
}
// SAVE-SAFETY-20261117: every name Save and its helpers (SaveNotePlan, SaveBinder, SaveDossier, SaveFieldEvidence, SaveMinutes, SaveTelex,
// FS47Handling::SaveInto, S47LocationCards::Save) can write at the top of "freeform". A new field goes on this list (the self test
// fails when Save writes one that is not); what is not on it and not written in this run is a newer build's and is carried over.
const TSet<FString>& FS47FreeformSession::ListedSaveKeys()
{
 static const TSet<FString> Listed={
 TEXT("aftermath"),TEXT("agendaAnswered"),TEXT("agendaPullNight"),TEXT("agendaTrail"),TEXT("alarm"),TEXT("anomaly"),TEXT("arrayJob"),TEXT("audioCursor"),TEXT("audioSource"),TEXT("balloon"),TEXT("brokenTubes"),
 TEXT("calendar"),TEXT("camFlash"),TEXT("care"),TEXT("carried"),TEXT("cases"),TEXT("caseSheets"),TEXT("cash"),TEXT("clock"),TEXT("cross"),
 TEXT("crossRunning"),TEXT("crossSample"),TEXT("darkroom"),TEXT("dead"),TEXT("decor"),TEXT("deputy"),TEXT("director"),TEXT("discovered"),TEXT("doorLocks"),
 TEXT("driveCheck"),TEXT("economyRevision"),TEXT("eventPlaces"),TEXT("farmSite"),TEXT("fatigue"),TEXT("field"),TEXT("fieldFocus"),TEXT("fieldTests"),TEXT("fieldTicker"),
 TEXT("findingDays"),TEXT("findings"),TEXT("floorWokeNight"),TEXT("gear"),TEXT("guideFocus"),TEXT("guideServiceBaseline"),TEXT("guideSupply"),TEXT("guideSupplyBaseline"),
 TEXT("happenings"),TEXT("hive"),TEXT("hiveManifest"),TEXT("houseDoors"),TEXT("indoorDread"),TEXT("jobs"),TEXT("jobSeed"),TEXT("journal"),TEXT("kit"),TEXT("lethal"),TEXT("loan"),
 TEXT("mail"),TEXT("mailboxStart"),TEXT("motelNight"),TEXT("mysteries"),TEXT("nightLog"),TEXT("oddDay"),TEXT("oddPaid"),TEXT("outfit"),
 TEXT("pauseEased"),TEXT("phenomenon"),TEXT("pinBoard"),TEXT("places"),TEXT("powerFault"),TEXT("predecessor"),TEXT("repairs"),TEXT("reviewWeek"),
 TEXT("roadCar"),TEXT("round"),TEXT("rousedNight"),TEXT("saroKnows"),TEXT("scripts"),TEXT("selected"),TEXT("serviceGuide"),TEXT("settle"),
 TEXT("sidePaid"),TEXT("sideWeek"),TEXT("skyFaultUntil"),TEXT("sources"),TEXT("standbyPaid"),TEXT("stationFilesSeen"),TEXT("stationLocked"),
 TEXT("strike"),TEXT("takenRepairWhat"),TEXT("takenRepairs"),TEXT("tape"),TEXT("tips"),TEXT("townsfolk"),TEXT("townUse"),TEXT("tripCamera"),TEXT("tubeRemarkDay"),TEXT("tubeWornDay"),
 TEXT("tutorial"),TEXT("tutorialJobId"),TEXT("upgrades"),TEXT("v"),TEXT("visitors"),TEXT("wardReport"),TEXT("weekCase"),TEXT("weekChurch"),TEXT("weekField"),TEXT("weekPost"),TEXT("wokenNight"),TEXT("lampUsedNight"),
 TEXT("wornTubes"),TEXT("notePlan"),TEXT("binderFiled"),TEXT("dossier"),TEXT("habitCame"),TEXT("casts"),TEXT("fieldPay"),TEXT("fogged"),
 TEXT("greyTraces"),TEXT("kitOpen"),TEXT("nightPay"),TEXT("samples"),TEXT("minutes"),TEXT("telex"),TEXT("mugAt"),TEXT("mugPoured"),TEXT("ashtray"),
 TEXT("locationCards"),TEXT("dayCard"),TEXT("angles"),TEXT("attention"),TEXT("answer"),TEXT("floorTraces"),TEXT("errandRows"),TEXT("standing"),TEXT("opsConsole")};
 return Listed;
}
TSet<FString>& FS47FreeformSession::KnownSaveKeys(){static TSet<FString> Known=ListedSaveKeys();return Known;}
S47J::FObj FS47FreeformSession::Save()const
{
 auto O=S47J::New();if(bStationLocked)S47J::Set(O,TEXT("stationLocked"),true);if(bFirstShiftInside)S47J::Set(O,TEXT("firstShiftInside"),true);if(bMailboxStart)S47J::Set(O,TEXT("mailboxStart"),true);if(DriveCheckDay>0&&DriveCheckAt<0){auto Drive=S47J::New();S47J::Set(Drive,TEXT("day"),DriveCheckDay);S47J::Set(Drive,TEXT("tone"),DriveCheckTone);S47J::Set(Drive,TEXT("result"),DriveCheckResult);S47J::Set(O,TEXT("driveCheck"),Drive);}S47J::Set(O,TEXT("fieldFocus"),FieldFocus);S47J::Set(O,TEXT("tutorial"),Tutorial);S47J::Set(O,TEXT("tutorialJobId"),TutorialJobId);S47J::Set(O,TEXT("jobSeed"),JobSeed);if(S47AlienAgenda::On())S47J::Set(O,TEXT("agendaTrail"),FString(S47AlienAgenda::TrailName(S47AlienAgenda::TrailOf(JobSeed))));S47J::Set(O,TEXT("serviceGuide"),ServiceGuide);S47J::Set(O,TEXT("guideServiceBaseline"),GuideServiceBaseline);S47J::Set(O,TEXT("guideSupplyBaseline"),GuideSupplyBaseline);S47J::Set(O,TEXT("guideSupply"),bGuideSupply);S47J::Set(O,TEXT("guideFocus"),bGuideFocus);S47J::Set(O,TEXT("v"),1);S47J::Set(O,TEXT("clock"),WorldClock);if(WokenNight>0)S47J::Set(O,TEXT("wokenNight"),WokenNight);if(RousedNight>0)S47J::Set(O,TEXT("rousedNight"),RousedNight);if(LampUsedLast>0)S47J::Set(O,TEXT("lampUsedNight"),LampUsedLast);if(SleepWalkNight>0)S47J::Set(O,TEXT("walkNight"),SleepWalkNight);if(FloorWokeNight>0)S47J::Set(O,TEXT("floorWokeNight"),FloorWokeNight);if(RulesLive()||ReviewWeek>0)S47J::Set(O,TEXT("reviewWeek"),ReviewWeek);if(Carried>0)S47J::Set(O,TEXT("carried"),Carried);if(StandbyTotal>0)S47J::Set(O,TEXT("standbyPaid"),StandbyTotal);if(SideWeek>0)S47J::Set(O,TEXT("sideWeek"),SideWeek);if(SidePaid>0)S47J::Set(O,TEXT("sidePaid"),SidePaid);if(OddDay>0)S47J::Set(O,TEXT("oddDay"),OddDay);if(OddPaid>0)S47J::Set(O,TEXT("oddPaid"),OddPaid);if(Repairs>0)S47J::Set(O,TEXT("repairs"),Repairs);if(TakenRep>0){S47J::Set(O,TEXT("takenRepairs"),TakenRep);S47J::Set(O,TEXT("takenRepairWhat"),TakenRepWhat);}S47J::Set(O,TEXT("cash"),Cash);S47J::Set(O,TEXT("loan"),Loan);S47J::Set(O,TEXT("lethal"),bDeadly);S47J::Set(O,TEXT("dead"),bDead);S47J::Set(O,TEXT("powerFault"),bPowerFault);if(bPowerFault&&SkyFaultUntil>0)S47J::Set(O,TEXT("skyFaultUntil"),SkyFaultUntil);{TArray<FString> Seen;for(int32 I=0;I<S47StationFiles::Count()&&I<32;++I)if(StationFilesSeen&(1u<<I))Seen.Add(S47StationFiles::Get(I).Key);S47J::Set(O,TEXT("stationFilesSeen"),Seen);}if(!OpsConsoleLines.IsEmpty())S47J::Set(O,TEXT("opsConsole"),S47FreeformOpsLog::Save(OpsConsoleLines));S47J::Set(O,TEXT("anomaly"),bAnomaly);S47J::Set(O,TEXT("phenomenon"),PhenomenonId);
 S47J::Set(O,TEXT("journal"),Journal.Save());SaveNotePlan(O);S47J::Set(O,TEXT("economyRevision"),2);
 SaveBinder(O); // RECORDS-BINDER: "binderFiled", only when a packet has gone in
 SaveStanding(O); // STANDING-20261124: "standing", with the switch on or marks kept
 SaveDossier(O); // EVIDENCE-DOSSIER: "dossier", only once something is tagged
 SaveDirection(O); // LOOP-DIRECTION-20261120: "floorTraces", only once the floor has left one
 if(const S47J::FObj Src=FieldSources.Save();Src.IsValid())S47J::Set(O,TEXT("sources"),Src); // FIELD-SOURCES-20261114 trinn 1, only once there is one
 if(M)S47SaroLocks::Save(O); // TOM-LOCKS-20261117: "doorLocks", only while one is locked
 S47LocationCards::Save(this,DayNumber,O); // critic 12 Nov: "locationCards", today's only
 S47J::Set(O,TEXT("selected"),Selected);S47J::Set(O,TEXT("audioSource"),AudioSourceIndex);S47J::Set(O,TEXT("audioCursor"),AudioCursor);S47J::Set(O,TEXT("settle"),Settle);if(!ArrayJob.IsEmpty())S47J::Set(O,TEXT("arrayJob"),ArrayJob);S47J::Set(O,TEXT("cross"),CrossPoint);S47J::Set(O,TEXT("crossSample"),CrossSample);S47J::Set(O,TEXT("crossRunning"),bCrossRunning);
 TArray<TSharedPtr<FJsonValue>> Jobs;
 for(const FJob& J:Work)
 {
  auto A=S47J::New();S47J::Set(A,TEXT("chartFeed"),J.ChartFeed);S47J::Set(A,TEXT("packetFeed"),J.PacketFeed);S47J::Set(A,TEXT("duplicateFeed"),J.DuplicateFeed);S47J::Set(A,TEXT("id"),J.Id);S47J::Set(A,TEXT("day"),J.Day);S47J::Set(A,TEXT("slot"),J.Slot);S47J::Set(A,TEXT("source"),J.Source);S47J::Set(A,TEXT("phenomenon"),J.Phenomenon);S47J::Set(A,TEXT("stage"),int32(J.Stage));S47J::Set(A,TEXT("elapsed"),J.Elapsed);S47J::Set(A,TEXT("quality"),J.Quality);S47J::Set(A,TEXT("receivedLevel"),J.ReceivedLevel);S47J::Set(A,TEXT("anomaly"),J.bAnomaly);S47J::Set(A,TEXT("control"),J.bControl);S47J::Set(A,TEXT("reviewed"),J.bAudioReviewed);S47J::Set(A,TEXT("printed"),J.bPrinted);S47J::Set(A,TEXT("paid"),J.bPaid);S47J::Set(A,TEXT("controlAt"),J.ControlAt);S47J::Set(A,TEXT("originalCovered"),J.OriginalCovered);S47J::Set(A,TEXT("controlCovered"),J.ControlCovered);S47J::Set(A,TEXT("markStart"),J.MarkStart);S47J::Set(A,TEXT("markEnd"),J.MarkEnd);S47J::Set(A,TEXT("receiverClock"),J.ReceiverClock);S47J::Set(A,TEXT("referenceClock"),J.ReferenceClock);S47J::Set(A,TEXT("controlReceiverClock"),J.ControlReceiverClock);S47J::Set(A,TEXT("controlReferenceClock"),J.ControlReferenceClock);S47J::Set(A,TEXT("duplicateClock"),J.DuplicateClock);S47J::Set(A,TEXT("duplicateInterval"),J.DuplicateInterval);
  if(J.ReferenceTunedMHz>0)S47J::Set(A,TEXT("referenceTunedMHz"),J.ReferenceTunedMHz);
  if(J.ReferenceEndedAt>0)S47J::Set(A,TEXT("referenceEndedAt"),J.ReferenceEndedAt);
  S47J::Set(A,TEXT("traceTicks"),J.TraceTicks);S47J::Set(A,TEXT("legacyTrace"),J.bLegacyTrace);
  if(J.Stage==EJobStage::Pointed&&J.bSky)S47J::Set(A,TEXT("sky"),true); // RX-ACQUIRE-SKY-20261113 (optional)
  if(J.Stage==EJobStage::Pointed&&J.TakeDecided>=0){auto Take=S47J::New();S47J::Set(Take,TEXT("odd"),J.TakeDecided);S47J::Set(Take,TEXT("out"),J.bTakeOut);S47J::Set(Take,TEXT("phen"),J.TakePhen);S47J::Set(A,TEXT("takeDecided"),Take);} // critic 12 Nov (optional)
  // LOOP-CAREFUL-PAYS-20261113, LOOP-SLIP-IN-PACKET-20261113 (optional): how the fix was made, the operator's own marks, and a take odd
  // because of what is out tonight, kept past the pointing for the packet's bearing
  if(J.Stage!=EJobStage::New&&J.SkyBy>0)S47J::Set(A,TEXT("skyBy"),J.SkyBy);
  if(J.bOwnMarks)S47J::Set(A,TEXT("ownMarks"),true);
  if(J.Stage>EJobStage::Pointed&&J.bTakeOut)S47J::Set(A,TEXT("takeOut"),true);
  if(J.Stage!=EJobStage::New&&!J.SourceId.IsEmpty())S47J::Set(A,TEXT("src"),J.SourceId); // FIELD-SOURCES-20261114 trinn 1 and 2 (optional)
  if(J.Routed>0)S47J::Set(A,TEXT("routed"),J.Routed); // CASES-WARD-20261124
  if(J.OutNight>0){S47J::Set(A,TEXT("outNight"),J.OutNight);if(J.bOutSeen)S47J::Set(A,TEXT("outSeen"),true);} // AGENDA-W3W4-20261125 (optional)
  if(J.GoneNight>0){S47J::Set(A,TEXT("goneNight"),J.GoneNight);if(J.bGoneSeen)S47J::Set(A,TEXT("goneSeen"),true);}
  if(J.BackNight>0&&J.GoneNight<=0){S47J::Set(A,TEXT("backNight"),J.BackNight);if(J.bBackSeen)S47J::Set(A,TEXT("backSeen"),true);} // ORIGINALS-BACK-20261125 (optional)
  if(J.Stage==EJobStage::New&&J.bHeldLate)S47J::Set(A,TEXT("heldLate"),true); // trinn 2, LATE-CARD (optional)
  if(J.DayCards>FS47FreeformJobs::DailyCount)S47J::Set(A,TEXT("dayCards"),J.DayCards); // DAY-WORK-MORE-20261125 (optional)
  if(J.DeskCounted>0)S47J::Set(A,TEXT("deskHold"),TArray<double>{J.DeskHeld,J.DeskCounted}); // LOOP-DESK-20261120 (optional)
  if(J.CaptureOriginal.Enabled())S47J::Set(A,TEXT("captureOriginal"),J.CaptureOriginal.Save());
  if(J.CaptureControl.Enabled())S47J::Set(A,TEXT("captureControl"),J.CaptureControl.Save());
  if(J.RecordingSoundVersion==1||J.RecordingSoundVersion==2)
  {
   auto Sound=S47J::New();S47J::Set(Sound,TEXT("v"),J.RecordingSoundVersion);S47J::Set(Sound,TEXT("gain"),J.RecordingGain);
   S47J::Set(Sound,TEXT("bandwidth"),J.RecordingBandwidth);S47J::Set(Sound,TEXT("quality"),J.RecordingQuality);S47J::Set(A,TEXT("recordingSound"),Sound);
  }
  if(J.Stage>=EJobStage::Integrating&&J.AsHeard.Kept())S47J::Set(A,TEXT("asHeard"),J.AsHeard.Save()); // SIGNAL-EXT-04 (optional): the take as it was heard
  S47J::Set(A,TEXT("beamPoint"),J.BeamPoint);S47J::Set(A,TEXT("beamSettle"),J.BeamSettle);S47J::Set(A,TEXT("beamSample"),J.BeamSample);S47J::Set(A,TEXT("beamAz"),J.BeamAz);S47J::Set(A,TEXT("beamEl"),J.BeamEl);S47J::Set(A,TEXT("beamAmplitude"),J.BeamAmplitude);S47J::Set(A,TEXT("beamVerified"),J.bBeamVerified);S47J::Set(A,TEXT("clockMeasured"),J.bClockMeasured);S47J::Set(A,TEXT("duplicateCollected"),J.bDuplicateCollected);S47J::Set(A,TEXT("duplicateRejected"),J.bDuplicateRejected);S47J::Set(A,TEXT("originalPage"),J.OriginalPage);S47J::Set(A,TEXT("originalStamp"),J.OriginalStamp);S47J::Set(A,TEXT("duplicatePage"),J.DuplicatePage);S47J::Set(A,TEXT("duplicateStamp"),J.DuplicateStamp);S47J::Set(A,TEXT("caseLine"),J.CaseLine);S47J::Set(A,TEXT("caseTest"),J.CaseTest);S47J::Set(A,TEXT("caseValid"),J.bCaseValid);S47J::Set(A,TEXT("caseRecorded"),J.bCaseRecorded);if(J.bDocked)S47J::Set(A,TEXT("docked"),true);if(J.PaidAmount>=0)S47J::Set(A,TEXT("paidAmt"),J.PaidAmount);if(J.bGenerated)
  {
   auto C=S47J::New();const auto& P=J.Card.Receiver;S47J::Set(C,TEXT("v"),1);S47J::Set(C,TEXT("f"),P.F);S47J::Set(C,TEXT("ftol"),P.FTol);S47J::Set(C,TEXT("g0"),P.Gain[0]);S47J::Set(C,TEXT("g1"),P.Gain[1]);S47J::Set(C,TEXT("bw0"),P.Bw[0]);S47J::Set(C,TEXT("bw1"),P.Bw[1]);S47J::Set(C,TEXT("az0"),P.Az[0]);S47J::Set(C,TEXT("az1"),P.Az[1]);S47J::Set(C,TEXT("el"),J.Card.El);S47J::Set(C,TEXT("seconds"),J.Card.Seconds);S47J::Set(C,TEXT("suggested"),J.Card.SuggestedClock);S47J::Set(C,TEXT("text"),P.Card);S47J::Set(A,TEXT("card"),C);
  }
  Jobs.Add(MakeShared<FJsonValueObject>(A));
 }
 O->SetArrayField(TEXT("jobs"),Jobs);
 auto F=S47J::New(),D=S47J::New();for(const auto& P:Findings){S47J::Set(F,*P.Key,P.Value);S47J::Set(D,*P.Key,FindingDays.FindRef(P.Key));}S47J::Set(O,TEXT("findings"),F);S47J::Set(O,TEXT("findingDays"),D);
 TArray<double> U,Q;for(bool V:Upgrades)U.Add(V?1:0);for(int32 V:MysterySteps)Q.Add(V);S47J::Set(O,TEXT("upgrades"),U);S47J::Set(O,TEXT("mysteries"),Q);
 TArray<double> Angles=SavedAngles;
 if(!bRestoreAngles&&M&&M->Web&&M->Web->IsLoaded())
 {
  Angles.Reset();
  for(int32 I=0;I<M->Web->DishCount();++I)
  {
   // The run up after KEPT OPEN (critic round 5): saved as where the dish was pointed, so that a Continue does not leave it at the zenith.
   double Az=M->Web->DishAz(I),El=M->Web->DishEl(I),ToAz=M->Web->DishTargetAz(I),ToEl=M->Web->DishTargetEl(I),WasAz=0,WasEl=0;
   if(Predecessor&&Predecessor->SaluteTarget(I,WasAz,WasEl)){Az=ToAz=WasAz;El=ToEl=WasEl;}
   Angles.Append({Az,El,ToAz,ToEl});
  }
 }
 S47J::Set(O,TEXT("angles"),Angles);
 S47J::Set(O,TEXT("cases"),Cases.Save());
 if(!CaseSheets.IsEmpty())
 {
  TArray<TSharedPtr<FJsonValue>> Waiting;
  for(const FResultSheet& Sh:CaseSheets){auto X=S47J::New();S47J::Set(X,TEXT("line"),Sh.Line);S47J::Set(X,TEXT("test"),Sh.Test);S47J::Set(X,TEXT("day"),Sh.Day);S47J::Set(X,TEXT("feed"),Sh.Feed);S47J::Set(X,TEXT("job"),Sh.Job);S47J::Set(X,TEXT("stamp"),Sh.Stamp);S47J::Set(X,TEXT("page"),Sh.Page);Waiting.Add(MakeShared<FJsonValueObject>(X));}
  O->SetArrayField(TEXT("caseSheets"),Waiting);
 }
 SaveTelex(O); // TELEX-20261109
 SaveMinutes(O); // LOOP-3-20261109
 if(!bOldCalendar)S47J::Set(O,TEXT("calendar"),2);
 if(Happenings){const auto Nights=Happenings->Save();if(Nights->Values.Num()>0)S47J::Set(O,TEXT("happenings"),Nights);}
 if(WeekCase){const S47J::FObj Week=WeekCase->Save();if(Week.IsValid())S47J::Set(O,TEXT("weekCase"),Week);}
 if(WeekPost){const S47J::FObj Week=WeekPost->Save();if(Week.IsValid())S47J::Set(O,TEXT("weekPost"),Week);}
 if(WeekChurch){const S47J::FObj Week=WeekChurch->Save();if(Week.IsValid())S47J::Set(O,TEXT("weekChurch"),Week);}
 if(WeekField){const S47J::FObj Week=WeekField->Save();if(Week.IsValid())S47J::Set(O,TEXT("weekField"),Week);}
 if(Scripts){const auto Played=Scripts->Save();if(Played->Values.Num()>0)S47J::Set(O,TEXT("scripts"),Played);}
 if(NightLog){const auto Sheets=NightLog->Save();if(Sheets->Values.Num()>0)S47J::Set(O,TEXT("nightLog"),Sheets);}
 if(Tape){const auto Cassettes=Tape->Save();if(Cassettes->Values.Num()>0)S47J::Set(O,TEXT("tape"),Cassettes);}
 if(Fatigue)S47J::Set(O,TEXT("fatigue"),S47J::FObj(Fatigue->Save()));
 if(Handling)Handling->SaveInto(O); // VISIBLE-GEAR-20261114: optional "mugAt", "mugPoured", "ashtray"
 if(!BrokenTubes.IsEmpty())S47J::Set(O,TEXT("brokenTubes"),TubesToSave(BrokenTubes)); // N1110: optional, absent = none
 if(bFlashArmed)S47J::Set(O,TEXT("camFlash"),true); // CAMERA-UPGRADES-20261116: optional, absent = off
 if(!WornTubes.IsEmpty()){S47J::Set(O,TEXT("wornTubes"),TubesToSave(WornTubes));S47J::Set(O,TEXT("tubeWornDay"),TubeWornDay);} // PLAY-31-34 (14 Nov): optional
 if(TubeRemarkDay>0)S47J::Set(O,TEXT("tubeRemarkDay"),TubeRemarkDay);
 if(!DiscoveredSaid.IsEmpty()){TArray<FString> Said=DiscoveredSaid.Array();Said.Sort();S47J::Set(O,TEXT("discovered"),Said);} // DISCOVER-20261114: optional
 if(PauseEasedNight>0)S47J::Set(O,TEXT("pauseEased"),PauseEasedNight); // DISCOVER-20261114: optional
 if(const S47J::FObj Hive=S47Hive::Save();Hive.IsValid()&&S47Hive::GameSeed()==JobSeed)S47J::Set(O,TEXT("hive"),Hive); // HIVE-20261125: optional, absent = a fresh mind from the seed (never written with s47.alien.Hive 0)
 if(M){TArray<double> Answered;for(const int32 A:S47AlienAgenda::AnsweredList())Answered.Add(A);if(!Answered.IsEmpty())S47J::Set(O,TEXT("agendaAnswered"),Answered);} // REVIEW5-20261125: optional, the Cosmic one's answered nights (a Continue draws the same)
 if(AgPullNight>0)S47J::Set(O,TEXT("agendaPullNight"),AgPullNight); // REVIEW4-20261125: optional, absent = 0 (a put-back, a save and Continue the same night: no second pull)
 if(Attention){const S47J::FObj Heed=Attention->Save();if(Heed->Values.Num()>0)S47J::Set(O,TEXT("attention"),Heed);} // N1110: optional, absent = nothing yet
 if(PinBoard){const auto Pinned=PinBoard->Save();if(Pinned->Values.Num()>0)S47J::Set(O,TEXT("pinBoard"),Pinned);}
 if(Darkroom){const auto Dark=Darkroom->Save();if(Dark->Values.Num()>0)S47J::Set(O,TEXT("darkroom"),Dark);} // D45-20261110: optional, absent = white
 if(WardReport){const auto Weekly=WardReport->Save();if(Weekly->Values.Num()>0)S47J::Set(O,TEXT("wardReport"),Weekly);}
 if(SkyAnswer){const auto Calls=SkyAnswer->Save();if(Calls->Values.Num()>0)S47J::Set(O,TEXT("answer"),Calls);}
 if(Predecessor)S47J::Set(O,TEXT("predecessor"),Predecessor->Save());
 if(Mail)S47J::Set(O,TEXT("mail"),Mail->Save());
 if(SaroKnows&&!SaroKnows->State().Fired.IsEmpty())S47J::Set(O,TEXT("saroKnows"),SaroKnows->Save()); // SARO-KNOWS-20261114: optional, absent = none yet
 if(CaseField)S47J::Set(O,TEXT("fieldTests"),CaseField->Save());
 if(Field)S47J::Set(O,TEXT("field"),Field->Save());if(Decor)S47J::Set(O,TEXT("decor"),Decor->Save());if(FarmSite)S47J::Set(O,TEXT("farmSite"),FarmSite->Save());if(Deputy){const auto DeputyState=Deputy->Save();if(DeputyState->Values.Num()>0)S47J::Set(O,TEXT("deputy"),DeputyState);}if(Gear){const auto Lying=Gear->Save();if(Lying->Values.Num()>0)S47J::Set(O,TEXT("gear"),Lying);}if(!Kit.IsEmpty()){TArray<FString> KitList=Kit.Array();KitList.Sort();S47J::Set(O,TEXT("kit"),KitList);}if(Places){const auto Known=Places->Save();if(Known->Values.Num()>0)S47J::Set(O,TEXT("places"),Known);}if(StrikeField){const auto Struck=StrikeField->Save();if(Struck->Values.Num()>0)S47J::Set(O,TEXT("strike"),Struck);}if(Balloon){const auto Sonde=Balloon->Save();if(Sonde->Values.Num()>0)S47J::Set(O,TEXT("balloon"),Sonde);}if(EventPlaces){const auto Where=EventPlaces->Save();if(Where->Values.Num()>0)S47J::Set(O,TEXT("eventPlaces"),Where);}if(Tips){const auto Said=Tips->Save();if(Said->Values.Num()>0)S47J::Set(O,TEXT("tips"),Said);}if(YardAlarm){const auto Horn=YardAlarm->Save();if(Horn->Values.Num()>0)S47J::Set(O,TEXT("alarm"),Horn);}if(Care){const auto Truck=Care->Save();if(Truck->Values.Num()>0)S47J::Set(O,TEXT("care"),Truck);}if(TripCamera){const auto Trip=TripCamera->Save();if(Trip->Values.Num()>0)S47J::Set(O,TEXT("tripCamera"),Trip);}if(TrailCamera){const auto Trail=TrailCamera->Save();if(Trail->Values.Num()>0)S47J::Set(O,TEXT("trailCamera"),Trail);}if(Outfit){const auto Rolled=Outfit->Save();if(Rolled->Values.Num()>0)S47J::Set(O,TEXT("outfit"),Rolled);}if(Round){const auto Sheet=Round->Save();if(Sheet->Values.Num()>0)S47J::Set(O,TEXT("round"),Sheet);}if(RoadCar){const auto Pickup=RoadCar->Save();if(Pickup->Values.Num()>0)S47J::Set(O,TEXT("roadCar"),Pickup);}if(HouseDoors)S47J::Set(O,TEXT("houseDoors"),HouseDoors->Save());if(IndoorDread){const auto Dread=IndoorDread->Save();if(Dread->Values.Num()>0)S47J::Set(O,TEXT("indoorDread"),Dread);}if(Aftermath){const auto After=Aftermath->Save();if(After->Values.Num()>0)S47J::Set(O,TEXT("aftermath"),After);}if(TownUse){const auto Town=TownUse->Save();if(Town->Values.Num()>0)S47J::Set(O,TEXT("townUse"),Town);}if(Townsfolk){const auto Folk=Townsfolk->Save();if(Folk->Values.Num()>0)S47J::Set(O,TEXT("townsfolk"),Folk);}if(Visitors){const auto Out=Visitors->Save();if(Out->Values.Num()>0)S47J::Set(O,TEXT("visitors"),Out);}if(MotelNight){const auto Motel=MotelNight->Save();if(Motel->Values.Num()>0)S47J::Set(O,TEXT("motelNight"),Motel);}if(Director)S47J::Set(O,TEXT("director"),Director->Save());if(const S47J::FObj Ft=FS47FieldTicker::Save();Ft.IsValid()&&Ft->Values.Num()>0)S47J::Set(O,TEXT("fieldTicker"),Ft);if(const S47J::FObj Hm=FS47HiveFieldManifest::Save();Hm.IsValid()&&Hm->Values.Num()>0)S47J::Set(O,TEXT("hiveManifest"),Hm);for(const auto& KV:O->Values)KnownSaveKeys().Add(FString(*KV.Key)); /* SAVE-SAFETY-20261117: written by this build: known */ for(auto It=UnknownSaved.CreateIterator();It;++It)if(O->HasField(It->Key))It.RemoveCurrent(); S47Saves::KeepUnknown(O,UnknownSaved);return O;
}
TSet<int32> FS47FreeformSession::TubesFrom(const TArray<double>& Saved)
{
 TSet<int32> Out;
 for(const double D:Saved)if(FMath::IsFinite(D)&&D>=2&&D<=7)Out.Add(int32(D)); // N1110: nonsense in a save is dropped
 return Out;
}
TArray<double> FS47FreeformSession::TubesToSave(const TSet<int32>& Broken)
{
 TArray<int32> Sorted=Broken.Array();Sorted.Sort();
 TArray<double> Out;
 for(const int32 K:Sorted)Out.Add(K);
 return Out;
}
FString FS47FreeformSession::TraceBookLine(int32 Day,double Clock,const FString& Place,const TCHAR* Kind,const FString& Text)
{
 // N1110 CASEBOARD-20261108: "D2 22:10 / ARRAY SERVICE AREA / BEARING / NE, heard"; no time if Clock<0, no place if empty.
 FString Out=FString::Printf(TEXT("D%d"),FMath::Max(1,Day));
 if(Clock>=0)Out+=TEXT(" ")+FS47FreeformCases::Clock(Clock);
 if(!Place.IsEmpty())Out+=TEXT(" / ")+Place.ToUpper();
 return Out+FString::Printf(TEXT(" / %s / %s"),Kind,*Text.Left(150));
}
// The self-test is one 1400-line function; optimising it in packaged builds took clang to ~24 GB and starved d89 packaging.
UE_DISABLE_OPTIMIZATION_SHIP
bool FS47FreeformSession::SelfTest(TArray<FString>& Lines)
{
 bool OK=S47CaptureSound::SelfTest(Lines);auto Check=[&](bool B,const TCHAR* Name){OK&=B;Lines.Add(FString(B?TEXT("PASS "):TEXT("FAIL "))+Name);};
 { // N1110 CASEBOARD-20261108: the trace book's line carries day, time, place and kind; no time or place when there is none
  const FString A=TraceBookLine(2,22*3600.+600,TEXT("array service area"),TEXT("BEARING"),TEXT("NE, heard"));
  const FString B2=TraceBookLine(0,-1,FString(),TEXT("RECORD"),TEXT("A light over the ridge."));
  Check(A==TEXT("D2 22:10 / ARRAY SERVICE AREA / BEARING / NE, heard"),TEXT("trace book line: day, time, place, kind"));
  Check(B2==TEXT("D1 / RECORD / A light over the ridge."),TEXT("trace book line: no time or place"));
 }
 { // PLAY2-REPAIR-20261124: the chosen repair's place in words, and nothing chosen where nothing is open to repair
  FS47FreeformSession Rp(nullptr);Rp.Begin(nullptr);
  Check(RepairPlace(47,-89)==TEXT("north-northeast of the station")&&RepairPlace(-60,60)==TEXT("southwest of the station")&&RepairPlace(5,-5)==TEXT("beside the station")
   &&!Rp.ChooseRepair(TEXT("relay"))&&!Rp.ChooseRepair(TEXT("west"))&&Rp.RepairPicked().IsEmpty()&&Rp.PinnedKey().IsEmpty(),
   TEXT("PLAY2-REPAIR: a chosen repair's dish is placed from the station by compass (S-05 north-northeast); with no fault open nothing is chosen or pinned (s47.loop.RepairRow)"));
  Rp.Stop();
 }
 { // FIX10-10: the drive check's result of the day and the mailbox start survive a Continue; a record from before has neither
  FS47FreeformSession Old(nullptr);Old.Begin(nullptr);auto OldState=Old.Save();Old.Stop();
  FS47FreeformSession Fresh(nullptr);Fresh.Begin(OldState);
  Check(!Fresh.bMailboxStart&&!Fresh.DriveCheckedToday()&&!OldState->HasField(TEXT("mailboxStart"))&&!OldState->HasField(TEXT("driveCheck")),TEXT("FIX10-10: a record without the drive check or the mailbox start reads as before, and writes none"));
  Fresh.Stop();
  S47J::Set(OldState,TEXT("mailboxStart"),true);auto Drive=S47J::New();S47J::Set(Drive,TEXT("day"),1);S47J::Set(Drive,TEXT("tone"),2);S47J::Set(Drive,TEXT("result"),TEXT("TEST RESULT"));S47J::Set(OldState,TEXT("driveCheck"),Drive);
  FS47FreeformSession Kept(nullptr);Kept.Begin(S47J::Read(S47J::Write(OldState)));auto KeptState=Kept.Save();
  Check(Kept.bMailboxStart&&Kept.DriveCheckedToday()&&Kept.DriveCheckResultText()==TEXT("TEST RESULT")&&S47J::Bool(KeptState,TEXT("mailboxStart"))&&S47J::Obj(KeptState,TEXT("driveCheck")).IsValid(),TEXT("FIX10-10: the mailbox start and today's drive check survive a Continue"));
  Kept.Stop();
 }
 OK&=SS47TapeScope::SelfTest(Lines); // D45-20261110: each take's own look on the reel deck's displays
 OK&=S47SignalBasis::SelfTest(Lines); // SIGNAL-EXT-02: each card source's own rhythm, sound and deviation in all three views; poor reception hides it
 OK&=S47SignalInstrument::SelfTest(Lines); // SIGNAL-EXT-03: the dials and the array heard, the card's own setting unchanged
 OK&=S47SignalKept::SelfTest(Lines); // SIGNAL-EXT-04: each take kept as it was heard, played and drawn so, never rewritten
 { // SIGNAL-EXT-04: a take kept as heard survives the session's Save and Continue exactly, whatever the receiver says later; an older
  // save's take (no record) and the switch off play as before; the marks kept say what their stretch held as it was heard
  FS47FreeformSession Ks(nullptr);Ks.Begin(nullptr);
  bool bSaved=false,bOld=false,bOff=false,bWords=false;
  const bool bLive=S47SignalKept::On()&&S47SignalBasis::On(); // (the switches as the build runs: the record is read only with both on)
  if(Ks.Work.Num()>0)
  {
   FJob& KJ=Ks.Work[0];KJ.Source=2;KJ.Stage=EJobStage::Recorded;KJ.RecordingSoundVersion=2;KJ.RecordingQuality=.9;KJ.RecordingGain=50;KJ.RecordingBandwidth=40;KJ.Elapsed=18;
   KJ.bAnomaly=true;KJ.TraceTicks={9.30,9.48,9.66,9.84,11.40,11.60,11.80,12.00,12.20,12.40,12.60};KJ.MarkStart=9.;KJ.MarkEnd=12.9;
   S47SignalInstrument::FHeard Hot;Hot.Overload=.7f;Hot.Noise=1.4f;Hot.Signal=.8f;S47SignalInstrument::FHeard Calm;
   KJ.AsHeard.Begin(2,18.);
   for(int32 F=0;F<1080;++F){const double T=F/60.;const bool bHot=T>=9.&&T<10.5;KJ.AsHeard.Add(T,FMath::Min(18.,T+1./60.),bHot?.6f:1.f,.9,bHot?66.:50.,40.,bHot?Hot:Calm);}
   const FString Before=S47J::Write(KJ.AsHeard.Save());const TArray<double> TicksBefore=KJ.TraceTicks;
   const S47J::FObj Saved=Ks.Save();
   FS47FreeformSession Back(nullptr);Back.Begin(Saved);
   const FJob* BJ=Back.Work.FindByPredicate([&](const FJob& X){return X.Id==KJ.Id;});
   bSaved=BJ&&BJ->AsHeard.Kept()&&S47J::Write(BJ->AsHeard.Save())==Before&&BJ->TraceTicks==TicksBefore&&KeptOf(BJ)==(bLive?&BJ->AsHeard:nullptr)&&KeptOf(BJ,true)==nullptr
    &&S47SignalKept::Stretch(BJ->AsHeard,BJ->MarkStart,BJ->MarkEnd)==S47SignalKept::Stretch(KJ.AsHeard,KJ.MarkStart,KJ.MarkEnd);
   bWords=bLive?MarkedAsHeard(KJ).StartsWith(TEXT("MARKED STRETCH AS HEARD / THE LEVEL CLIPPED 9.0 TO 10.5 SECONDS"))&&MarkedAsHeard(KJ).EndsWith(TEXT("\n"))&&S47RxLook::TextFault(MarkedAsHeard(KJ)).IsEmpty():MarkedAsHeard(KJ).IsEmpty();
   // an older save: the same take without its record plays as before (its saved quality, unshaped)
   const S47J::FObj Older=S47J::Clone(Saved);
   for(const auto& V:S47J::Arr(Older,TEXT("jobs")))if(V.IsValid()&&V->Type==EJson::Object&&V->AsObject().IsValid())V->AsObject()->RemoveField(TEXT("asHeard"));
   FS47FreeformSession Prior(nullptr);Prior.Begin(Older);
   const FJob* PJ=Prior.Work.FindByPredicate([&](const FJob& X){return X.Id==KJ.Id;});
   bOld=PJ&&!PJ->AsHeard.Kept()&&KeptOf(PJ)==nullptr&&TakeClarity(*PJ)==TakeClarity(KJ)&&PJ->TraceTicks==TicksBefore&&MarkedAsHeard(*PJ).IsEmpty();
   // the switch off: nothing of the record is read (and it stays in the save)
   IConsoleVariable* KeptCv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.signal.KeptAsHeard"));const int32 KeptWas=KeptCv?KeptCv->GetInt():1;
   if(KeptCv)KeptCv->Set(0,ECVF_SetByCode);
   bOff=KeptCv&&KeptOf(BJ)==nullptr&&MarkedAsHeard(KJ).IsEmpty()&&Back.Save().IsValid()&&BJ&&BJ->AsHeard.Kept();
   if(KeptCv)KeptCv->Set(KeptWas,ECVF_SetByCode);
   Back.Stop();Prior.Stop();
  }
  Ks.Stop();
  Check(bSaved,TEXT("SIGNAL-EXT-04: a take kept as heard survives the session's Save and Continue exactly (its stretches, ticks and marks' words); the control tape carries none"));
  Check(bOld&&bOff,TEXT("SIGNAL-EXT-04: an older save's take (no record) and s47.signal.KeptAsHeard 0 play and print as before; the record stays in the save"));
  Check(bWords,TEXT("SIGNAL-EXT-04: the packet's line for the kept marks says what their stretch held as it was heard (THE LEVEL CLIPPED 9.0 TO 10.5 SECONDS)"));
 }
 { // SIGNAL-EXT-03: the source's own bearing for the takes that have one of their own; every other take is pointed at its source
  FJob Plain;Plain.Source=1;Plain.Stage=EJobStage::Integrating;
  FJob Wrong=Plain;Wrong.Phenomenon=TEXT("wrong_source");
  FJob Decided=Plain;Decided.Stage=EJobStage::Pointed;Decided.TakeDecided=1;Decided.TakePhen=TEXT("wrong_source");
  FJob Undecided=Decided;Undecided.TakeDecided=-1;
  int32 OffLine=-1,OffTest=-1;
  for(int32 Ln=0;Ln<FS47FreeformCases::CaseCount&&OffLine<0;++Ln)for(int32 Ts=0;Ts<FS47FreeformCases::TestCount;++Ts)if(FS47FreeformCases::Def(Ln).Tests[Ts].Condition==FS47FreeformCases::ECondition::OffSource){OffLine=Ln;OffTest=Ts;break;}
  FJob OffSource=Plain;OffSource.CaseLine=FMath::Max(0,OffLine);OffSource.CaseTest=OffTest;
  Check(TrueOffDeg(Plain)==0.&&TrueOffDeg(Wrong)==.5&&TrueOffDeg(Decided)==.5&&TrueOffDeg(Undecided)==0.&&(OffTest<0||TrueOffDeg(OffSource)==-FS47FreeformCases::OffSourceDegrees)&&&CardOf(Plain)==&FS47Observing::Runs()[1].P,
   TEXT("SIGNAL-EXT-03: a wrong_source take's source half a degree east of the card's bearing (from its decided take on), an off-source control's at the card's own; every other take's where the array is sent"));
  // SIGNAL-EXT-05: the tape agrees: an off-source control's retained take shows little of its source's own pattern, a take on its source
  // as before, a legacy one whole (switch on); the switch off, every take as before
  FJob TakeOn=Plain;TakeOn.Stage=EJobStage::Recorded;TakeOn.RecordingSoundVersion=2;TakeOn.RecordingQuality=.95;
  FJob TakeOff=TakeOn;TakeOff.CaseLine=OffSource.CaseLine;TakeOff.CaseTest=OffSource.CaseTest;
  FJob TakeOld=TakeOff;TakeOld.RecordingSoundVersion=0;
  const bool bOn=S47SignalInstrument::On();
  Check(TakeClarity(TakeOn)==1.f&&TakeClarity(TakeOld)==1.f&&(OffTest<0||(TakeClarity(TakeOff)==0.f)==bOn)&&(bOn||TakeClarity(TakeOff)==1.f),
   TEXT("SIGNAL-EXT-05: an off-source control's retained take keeps little of its source's pattern (its ticks stay); a take on its source and a legacy take as before"));
 }
 { // SIGNAL-EXT-02: a take's clarity is its saved quality's, never today's tuning; the control tape and the cvar off carry no source
  FJob Take;Take.Source=3;Take.RecordingSoundVersion=2;Take.RecordingQuality=.95;
  FJob Thin=Take;Thin.RecordingQuality=.2;FJob Legacy=Take;Legacy.RecordingSoundVersion=0;Legacy.RecordingQuality=0;
  Check(TakeClarity(Take)==1.f&&TakeClarity(Thin)==0.f&&TakeClarity(Legacy)==1.f&&TapeSource(&Take,true)==-1&&TapeSource(nullptr,false)==-1&&(TapeSource(&Take,false)==3)==S47SignalBasis::On(),
   TEXT("SIGNAL-EXT-02: a clean take shows its source's pattern on tape, a thin one (under .3) hides it, a legacy one shows it whole; the control carries none"));
 }
 { // SIGNAL-EXT-08: integrated player acceptance across all four card sources (OPS -> tracking -> receiver -> original/control -> archive/binder),
   // graph vs audio tuning agreement, control comparison, retained immutability across later tuning & Continue, legacy v0 fallback, and clean pause/switch/power stop
  const bool bLiveBasis=S47SignalBasis::On(),bLiveInst=S47SignalInstrument::On(),bLiveKept=S47SignalKept::On();
  FS47FreeformSession Acc(nullptr);Acc.Begin(nullptr);
  const auto& RunList=FS47Observing::Runs();
  bool bJobs=RunList.Num()>=4&&Acc.Work.Num()>0,bFlow=true,bTuningAgree=true,bImmutable=true,bLegacyV0=true,bCleanup=true;
  const int32 BaseCash=Acc.Cash,BaseLoan=Acc.Loan;
  if(bJobs)
  {
   Acc.Work.SetNum(4);
   FString ExpectedStretch[4];
   for(int32 S=0;S<4;++S)
   {
    FJob& J=Acc.Work[S];
    J.Id=FString::Printf(TEXT("ext08-job-%d"),S);J.Day=1;J.Slot=S%3;J.Source=S;J.bGenerated=false;
    J.Card.Source=S;J.Card.Receiver=RunList[S].P;J.Card.El=RunList[S].El;J.Card.Seconds=RunList[S].Seconds;
    J.Stage=EJobStage::Recorded;J.Elapsed=18.;J.bAnomaly=S==1||S==2;J.Phenomenon.Empty();
    if(J.bAnomaly){for(double At:Ticks)J.TraceTicks.Add(At);J.MarkStart=9.;J.MarkEnd=12.9;}
    J.bControl=true;J.ControlAt=8.;J.bAudioReviewed=J.bAnomaly;J.bPrinted=true;
    J.RecordingSoundVersion=2;J.RecordingGain=55.;J.RecordingBandwidth=40.;J.RecordingQuality=.92;
    J.OriginalPage=FString::Printf(TEXT("SOURCE / %s\nRETAINED / %s"),RunList[S].Source,*J.Id);
    J.AsHeard.Begin(S,18.);
    for(int32 F=0;F<1080;++F)
    {
     const double T=F/60.;
     S47SignalInstrument::FHeard Dial;float C=1.f;
     if(S==1&&T>=6.&&T<9.){Dial.Overload=.7f;Dial.Noise=1.4f;Dial.Signal=.8f;Dial.Bandwidth=70.;C=.6f;}
     J.AsHeard.Add(T,FMath::Min(18.,T+1./60.),C,.92,55.,Dial.Bandwidth>=0?Dial.Bandwidth:40.,Dial);
    }
    ExpectedStretch[S]=S47SignalKept::Stretch(J.AsHeard,0.,18.);
    if(S%2==0){J.Stage=EJobStage::Filed;Acc.BinderFiled.Add(J.Id,{1,1800.});}
    // Check OPS -> tracking -> receiver -> archive/binder source identity & control link for all 4 sources
    const S47SignalKept::FTake* KeptTake=KeptOf(&J,false);
    bFlow&=TapeSource(&J,false)==(bLiveBasis?S:-1)&&TapeSource(&J,true)==-1
     &&KeptTake==(bLiveBasis&&bLiveKept?&J.AsHeard:nullptr)&&KeptOf(&J,true)==nullptr
     &&(KeptTake?S47SignalKept::Level(*KeptTake,1.2,TakeClarity(J))>=0.f:true);
    // Check tuning (frequency, bandwidth, gain) drives both instrument word/shape (audio) and trace/spectro clarity (graph) cleanly
    const FS47Profile& Prof=CardOf(J);
    FS47Rx CleanRx;CleanRx.bPowered=true;CleanRx.Frequency=Prof.F;CleanRx.Gain=.5*(Prof.Gain[0]+Prof.Gain[1]);CleanRx.Bandwidth=.5*(Prof.Bw[0]+Prof.Bw[1]);
    FS47Rx HotRx=CleanRx;HotRx.Gain=FMath::Min(100.,Prof.Gain[1]+30.);
    FS47Rx LowRx=CleanRx;LowRx.Gain=FMath::Max(0.,Prof.Gain[0]-30.);
    FS47Rx WideRx=CleanRx;WideRx.Bandwidth=FMath::Min(100.,Prof.Bw[1]+30.);
    const S47SignalInstrument::FHeard HD0=S47SignalInstrument::Dials(CleanRx,Prof);
    const S47SignalInstrument::FHeard HDHot=S47SignalInstrument::Dials(HotRx,Prof);
    const S47SignalInstrument::FHeard HDLow=S47SignalInstrument::Dials(LowRx,Prof);
    const S47SignalInstrument::FHeard HDWide=S47SignalInstrument::Dials(WideRx,Prof);
    const float C0=S47SignalInstrument::Clear(1.f,HD0,S47SignalInstrument::FMotion());
    const float CHot=S47SignalInstrument::Clear(1.f,HDHot,S47SignalInstrument::FMotion());
    bTuningAgree&=C0>.8f&&CHot<C0&&HDHot.Noise>HD0.Noise&&HDLow.Level<HD0.Level&&HDWide.Smear>=0.f
     &&S47SignalBasis::Trace(S,3.6,18.,C0)>=0.f&&S47SignalBasis::Spectro(S,3.6,18.,.4f,C0,.16)>=0.f
     &&(!bLiveInst||S47SignalInstrument::Word(S47SignalInstrument::Fault(HDHot),true)!=nullptr);
   }
   // Control pulse period and VU level kick on PulsarPeriod apply across all 4 sources
   Acc.bAudioPlaying=true;Acc.AudioSourceIndex=1;Acc.AudioCursor=PulsarPeriod;
   for(int32 S=0;S<4;++S)
   {
    Acc.Selected=S;
    bFlow&=Acc.AudioLevel()>.9&&S47SignalBasis::PulsarPeriod==PulsarPeriod&&TapeSource(&Acc.Work[S],true)==-1;
   }
   Acc.bAudioPlaying=false;Acc.AudioSourceIndex=0;Acc.AudioCursor=0.;Acc.Selected=0;
   const S47Binder::FSource BinderOut=Acc.BinderSource();
   bFlow&=BinderOut.Jobs.Num()==4&&Acc.Cash==BaseCash&&Acc.Loan==BaseLoan;
   for(int32 S=0;S<4&&S<BinderOut.Jobs.Num();++S)
    bFlow&=BinderOut.Jobs[S].Source==FString(RunList[S].Source)&&BinderOut.Jobs[S].bControl&&BinderOut.Jobs[S].ControlAt==8.;
   // Later receiver tuning changes + Save/Continue do not mutate any of the 4 retained takes
   const S47J::FObj SavedAcc=Acc.Save();
   FS47FreeformSession Reloaded(nullptr);Reloaded.Begin(S47J::Read(S47J::Write(SavedAcc)));
   bImmutable&=Reloaded.Work.Num()==4;
   for(int32 S=0;S<4&&S<Reloaded.Work.Num();++S)
   {
    const FJob& R=Reloaded.Work[S];
    bImmutable&=R.Source==S&&R.RecordingSoundVersion==2&&FMath::IsNearlyEqual(R.RecordingQuality,.92,1e-6)
     &&FMath::IsNearlyEqual(R.RecordingGain,55.,1e-6)&&FMath::IsNearlyEqual(R.RecordingBandwidth,40.,1e-6)
     &&R.AsHeard.Kept()&&S47SignalKept::Stretch(R.AsHeard,0.,18.)==ExpectedStretch[S];
   }
   // Legacy v0 fallback preservation across all 4 sources
   const S47J::FObj LegacySave=S47J::Clone(SavedAcc);
   for(const auto& JV:S47J::Arr(LegacySave,TEXT("jobs")))if(JV.IsValid()&&JV->Type==EJson::Object&&JV->AsObject().IsValid())
   {
    JV->AsObject()->RemoveField(TEXT("asHeard"));
    JV->AsObject()->RemoveField(TEXT("recordingSound"));
   }
   FS47FreeformSession LegSess(nullptr);LegSess.Begin(LegacySave);
   bLegacyV0&=LegSess.Work.Num()==4;
   for(int32 S=0;S<4&&S<LegSess.Work.Num();++S)
    bLegacyV0&=LegSess.Work[S].RecordingSoundVersion==0&&TakeClarity(LegSess.Work[S])==1.f&&KeptOf(&LegSess.Work[S])==nullptr;
   LegSess.Stop();
   Reloaded.Stop();
   // Clean cleanup of monitor, kept tape, and playback state on Stop() / silence
   BasisEar.Session=&Acc;BasisEar.Was=3.2;BasisEar.AudioWas=4.1;BasisEar.FaultWas=1;BasisEar.FaultFor=.5;
   KeptEar.Session=&Acc;KeptEar.Told=TEXT("ext08-job-1");
   S47SignalInstrument::Heard(1,3.2,.9f,4.1,1420.1);
   S47SignalInstrument::FMonitor Mon;Mon.bSet=true;Mon.SignalMul=1.2;S47SignalInstrument::SetMonitor(Mon);
   S47SignalKept::SetTape(1.1,.6);
   Acc.bAudioPlaying=true;Acc.CaptureStartStage=2;
   Acc.Stop();
   S47SignalInstrument::FNow AfterNow;double SigOut=0.,NoiseOut=0.;
   bCleanup&=BasisEar.Session==nullptr&&KeptEar.Session==nullptr&&!Acc.bAudioPlaying&&Acc.CaptureStartStage==0
    &&!S47SignalInstrument::HeardNow(AfterNow)&&!S47SignalInstrument::TakeMonitor().bSet&&!S47SignalKept::TakeTape(SigOut,NoiseOut);
  }
  else Acc.Stop();
  Check(bJobs&&bFlow,TEXT("SIGNAL-EXT-08: all four card sources preserve shared identity, control link, economy, and archive/binder records"));
  Check(bTuningAgree&&bImmutable&&bLegacyV0,TEXT("SIGNAL-EXT-08: dial tuning agrees with graph/instrument outputs, retained takes stay immutable across Save/Continue, and legacy v0 saves keep fallback"));
  Check(bCleanup,TEXT("SIGNAL-EXT-08: session stop cleanly releases monitor, tape, and ear state without leftover audio frames"));
 }
 OK&=FS47Attention::SelfTest(Lines); // N1110: the attention curve, its thresholds, sabotage and the visit
 OK&=S47SaroLocks::SelfTest(Lines); // TOM-LOCKS-20261117: the locks turn at the keyhole only, the key outside, the thumb-turn inside, saved per door
 OK&=FS47DoorLoop::SelfTest(Lines); // N1110 (N1110-6): the door loop's steps, cap, reset and words
 OK&=FS47SaroKnows::SelfTest(Lines); // SARO-KNOWS-20261114: the order, the gates, once, the save and the words
 OK&=S47RestWake::SelfTest(Lines); // N-30: the rest's wake draws are the save's
 OK&=S47GoalLine::SelfTest(Lines); // N1110 (N1110-9): the three goal lines on NOW
 OK&=HorizonsSelfTest(Lines); // LOOP-R4A-20261117
 OK&=TempoSelfTest(Lines); // LOOP-R7B-20261116
 OK&=DirectionSelfTest(Lines); // LOOP-DIRECTION-20261120
 OK&=DeskSelfTest(Lines); // LOOP-DESK-20261120
 OK&=PhotoLoopSelfTest(Lines); // PHOTO-LOOP-20261122 (S47PhotoLoop.h)
 OK&=FS47RuleBreak::SelfTest(Lines); // N1110 (N1110-6): the rule taught, and broken once
 OK&=FS47IdleLure::SelfTest(Lines); // IDLE-LURE-20261112 (Tom): a visit drawn to the truck left idling: its touch, its strike, and what ends it
 { // N1110 (PLAY-31-34): broken ceiling tubes keep through a save; nonsense is dropped; 0 and 1 (the working light) never break
  FS47FreeformSession Tubes(nullptr);
  const bool bFirst=Tubes.BreakTube(3),bAgain=Tubes.BreakTube(3),bWork=Tubes.BreakTube(0)||Tubes.BreakTube(1)||Tubes.BreakTube(8);
  const TSet<int32> Back=TubesFrom(TubesToSave(Tubes.BrokenTubes));
  Check(bFirst&&!bAgain&&!bWork&&Tubes.TubeBroken(3)&&!Tubes.TubeBroken(2)&&!Tubes.TubeBroken(0)&&!Tubes.TubeBroken(1),TEXT("Tubes: a ceiling tube breaks once; the working light never does"));
  { // N1110: every sabotage takes the next two working tubes of 2 to 7, lowest first, until only the working light is left; a pair from the store puts back the last two
   FS47FreeformSession Dark(nullptr);bool bOrder=true;
   for(int32 Round=0;Round<3;++Round){const TArray<int32> Hit=Dark.NextTubes(2);bOrder&=Hit.Num()==2&&Hit[0]==2+Round*2&&Hit[1]==3+Round*2;for(const int32 K:Hit){Dark.BreakTube(K);}}
   const bool bNone=Dark.NextTubes(2).IsEmpty()&&!Dark.TubeBroken(0)&&!Dark.TubeBroken(1)&&Dark.BrokenTubes.Num()==6;
   const int32 Back2=Dark.MendTubes(2);
   Check(bOrder&&bNone&&Back2==2&&!Dark.TubeBroken(6)&&!Dark.TubeBroken(7)&&Dark.TubeBroken(5)&&Dark.NextTubes(2).Num()==2&&Dark.MendTubes(9)==4&&Dark.BrokenTubes.IsEmpty(),TEXT("Tubes: each sabotage puts out the next two working ones until the room is dark but for the working light; a pair from the store puts the last two back"));
  }
  Check(Back.Num()==1&&Back.Contains(3)&&TubesFrom({0.,1.,2.,9.,-1.,NAN}).Num()==1&&TubesFrom({}).IsEmpty(),TEXT("Tubes: the break is saved and read back; an older save has none; nonsense is dropped"));
  { // PLAY-31-34 (14 Nov): a tube burned out of age stays dark through power cuts/returns, area travel/return before 08:00, and
   // multiple JSON Save/Continue rounds, comes back at the next 08:00 (not the same shift day, never while watched), and Dale's word is
   // due that evening only; a sabotaged tube is not the day shift's to replace, and manual store spares (MendTubes) also clear it.
   FS47FreeformSession Old(nullptr);Old.Begin(nullptr);Old.TestAdvance(8*SecondsPerDay+14*3600.); // shift day 9, 22:00
   const bool bWore=Old.WearTube(2,Old.Day()),bWorkLight=Old.WearTube(1,Old.Day()),bWoreAgain=Old.WearTube(2,Old.Day());Old.BreakTube(3);
   Old.SetPowerFault(true);
   const bool bCutKept=Old.Day()==9&&Old.PowerFault()&&!Old.HasPower()&&Old.TubeBroken(2)&&Old.TubeWorn(2)&&Old.TubeBroken(3)&&!Old.TubeWorn(3);
   Old.SetPowerFault(false);
   Old.TestAdvance(9*3600.); // 07:00 before 08:00, still shift day 9
   const bool bPreEightKept=!Old.PowerFault()&&Old.HasPower()&&Old.Day()==9&&Old.DayShiftTubes(9)==0&&Old.TubeBroken(2)&&Old.TubeWorn(2)&&Old.TubeBroken(3)&&!Old.TubeRemarkDue(9);
   const S47J::FObj Loaded1=S47J::Read(S47J::Write(Old.Save()));
   const bool bJsonKept=Loaded1.IsValid()&&S47J::Nums(Loaded1,TEXT("brokenTubes")).Contains(2.)&&S47J::Nums(Loaded1,TEXT("brokenTubes")).Contains(3.)
    &&S47J::Nums(Loaded1,TEXT("wornTubes")).Contains(2.)&&!S47J::Nums(Loaded1,TEXT("wornTubes")).Contains(3.)&&S47J::Int(Loaded1,TEXT("tubeWornDay"))==9;
   FS47FreeformSession Kept(nullptr);Kept.Begin(Loaded1,false);
   const bool bContinueKept=Kept.Day()==9&&Kept.TubeBroken(2)&&Kept.TubeWorn(2)&&Kept.TubeBroken(3)&&!Kept.TubeWorn(3)&&Kept.WornTubeCount()==1&&Kept.TubeWornDay==9;
   // Away from SARO (!watched) and back inside before 08:00 + another power cycle and second JSON Save/Continue do not relight it
   const bool bAwayReturnKept=Kept.DayShiftTubes(9,false)==0&&Kept.TestAdvance(1800.)&&Kept.Day()==9&&Kept.DayShiftTubes(9,true)==0&&Kept.TubeBroken(2)&&Kept.TubeWorn(2)&&Kept.TubeBroken(3);
   Kept.SetPowerFault(true);Kept.SetPowerFault(false);
   const bool bReturnPowerKept=!Kept.PowerFault()&&Kept.TubeBroken(2)&&Kept.TubeWorn(2)&&Kept.TubeBroken(3)&&Kept.TubeWornDay==9;
   FS47FreeformSession Kept2(nullptr);Kept2.Begin(S47J::Read(S47J::Write(Kept.Save())),false);
   const bool bSecondContinue=Kept2.Day()==9&&Kept2.TubeBroken(2)&&Kept2.TubeWorn(2)&&Kept2.TubeBroken(3)&&Kept2.TubeWornDay==9;
   const bool bWatchedHold=Kept2.DayShiftTubes(10,true)==0&&Kept2.TubeBroken(2)&&Kept2.TubeWorn(2)&&!Kept2.TubeRemarkDue(10); // (REVIEW 14 Nov: never while he watches; it waits)
   Kept2.WorldClock+=2400.;Kept2.DayNumber=10; // 08:10 on day 10, saved while still in the control room watching
   FS47FreeformSession KeptWatched(nullptr);KeptWatched.Begin(S47J::Read(S47J::Write(Kept2.Save())),false);
   const bool bDay10WatchedContinue=KeptWatched.Day()==10&&KeptWatched.TubeBroken(2)&&KeptWatched.TubeWorn(2)&&KeptWatched.TubeBroken(3)&&KeptWatched.TubeWornDay==9;
   const bool bNextDay=KeptWatched.DayShiftTubes(10)==1&&!KeptWatched.TubeBroken(2)&&KeptWatched.TubeBroken(3)&&!KeptWatched.TubeWorn(2)&&KeptWatched.TubeRemarkDue(10)&&!KeptWatched.TubeRemarkDue(11);
   KeptWatched.TubeRemarkSaid();
   const bool bRemarkDone=!KeptWatched.TubeRemarkDue(10)&&KeptWatched.DayShiftTubes(11)==0;
   KeptWatched.WearTube(4,10);
   FS47FreeformSession Kept3(nullptr);Kept3.Begin(S47J::Read(S47J::Write(KeptWatched.Save())),false);
   const bool bMultiNight=Kept3.TubeBroken(3)&&!Kept3.TubeWorn(3)&&Kept3.TubeBroken(4)&&Kept3.TubeWorn(4)&&Kept3.TubeWornDay==10
    &&Kept3.DayShiftTubes(11)==1&&!Kept3.TubeBroken(4)&&!Kept3.TubeWorn(4)&&Kept3.TubeBroken(3);
   FS47FreeformSession Mend(nullptr);Mend.Begin(nullptr);Mend.WearTube(2,4);
   const bool bMendCleared=Mend.MendTubes(1)==1&&Mend.WornTubeCount()==0&&!Mend.TubeBroken(2)&&!Mend.TubeWorn(2);
   Old.Stop();Kept.Stop();Kept2.Stop();KeptWatched.Stop();Kept3.Stop();Mend.Stop();
   Check(bWore&&!bWorkLight&&!bWoreAgain&&bCutKept&&bPreEightKept&&bJsonKept&&bContinueKept&&bAwayReturnKept&&bReturnPowerKept
    &&bSecondContinue&&bWatchedHold&&bDay10WatchedContinue&&bNextDay&&bRemarkDone&&bMultiNight&&bMendCleared,
    TEXT("Tubes: one burned out of age stays dark through power cut/return, area travel before 08:00 and multiple JSON Save/Continue loads, is replaced at 08:00 once unwatched (or by MendTubes), Dale's word is due once; sabotage's stays out"));
  }
 }
 S47CaptureSound::FTrack SoundPolicy;SoundPolicy.Begin(TEXT("sound-policy-original"),false,{});
 for(int I=0;I<360;++I)SoundPolicy.Append(I*.05,(I+1)*.05,.05,1,1420.11,50,50,1);SoundPolicy.Complete=true;
 const FString RetainedSound=S47J::Write(SoundPolicy.Save());
 Check(UseCapturedSound(&SoundPolicy,false)&&!UseCapturedSound(&SoundPolicy,true)&&!UseCapturedSound(nullptr,false),TEXT("Captured transport requires retained playable sound and is disabled by explicit NoSound"));
 Check(S47J::Write(SoundPolicy.Save())==RetainedSound,TEXT("NoSound playback policy does not mutate retained capture recipe"));
 SoundPolicy.Complete=false;SoundPolicy.Interrupt(TEXT("test interrupted capture"));
 Check(!UseCapturedSound(&SoundPolicy,false),TEXT("Interrupted capture uses compatible transport without captured drift guard"));
 Check(!EncoderChanged({10,20},{10,20})&&EncoderChanged({10,20},{10.01,20})&&EncoderChanged({10,20},{10,20.01}),TEXT("Equipment sound follows actual azimuth or elevation delta, not a pending command"));
 Check(!EncoderChanged({0,20},{360,20}),TEXT("Equivalent wrapped encoder bearings do not invent motor movement"));
 {
  // PT-DISHMOTOR-20261117: the drive motor placed as the generator is, and below it. RMS measured: the made motor (58 Hz saw, 240 Hz
  // low-pass) 0.0845 at its 0.16; the recorded generator0.wav 0.0663 at its loop level .5. Before: 0.0845 everywhere, 2D (8 dB over the generator).
  // One dish: under the generator as placed, to 40 m. The whole array: never over the generator heard close to.
  constexpr double MotorRms=.0845,GenRms=.0663*.5;bool bUnder=true;
  for(double D=0;D<=70;D+=.5){if(D<=40)bUnder&=MotorHeard(D,1)*MotorRms<=FS47FreeformWorld::GenHeard(D,false)*GenRms;bUnder&=MotorHeard(D,27)*MotorRms<=GenRms;}
  Check(FMath::IsNearlyEqual(MotorHeard(0,1),MotorNear)&&FMath::IsNearlyEqual(MotorHeard(4,1),MotorNear)&&FMath::IsNearlyEqual(MotorHeard(20,0),MotorNear*.2,1e-6)&&MotorHeard(40,1)>0&&MotorHeard(55,0)==0&&MotorHeard(240,0)==0
   &&FMath::IsNearlyEqual(MotorHeard(55,27),MotorFloor)&&FMath::IsNearlyEqual(MotorHeard(240,10),MotorFloor)&&FMath::IsNearlyEqual(MotorHeard(240,5),MotorFloor*.5)&&bUnder,
   *FString::Printf(TEXT("PT-DISHMOTOR: the drive motor is full within 4 m of the turning dish (%.3f), %.3f at 20 m and %.3f at 40 m; past 55 m only the array's floor (%.3f with 27 turning, 0 with none); never over the generator"),MotorHeard(0,1),MotorHeard(20,0),MotorHeard(40,0),MotorHeard(55,27)));
  // one voice, many who want it: the loudest is heard, and only a change worth hearing is scheduled
  TMap<FString,double> Want;const double None=US47Audio::MotorWanted(Want);Want.Add(TEXT("bigNight"),US47Audio::MotorScene);Want.Add(TEXT("freeform"),.004);
  const double Both=US47Audio::MotorWanted(Want);Want.Remove(TEXT("bigNight"));
  Check(None==0&&FMath::IsNearlyEqual(Both,US47Audio::MotorScene)&&FMath::IsNearlyEqual(US47Audio::MotorWanted(Want),.004)&&US47Audio::MotorStepWorth(-1,0)&&!US47Audio::MotorStepWorth(.3,.305)&&US47Audio::MotorStepWorth(.3,.32)&&US47Audio::MotorScene*MotorRms<=GenRms,
   TEXT("PT-DISHMOTOR: Freeform's motor level does not pull down the big night's; the voice holds the loudest wanted, steps under 0.01 are not scheduled, the scenes' level is under the generator"));
 }
 auto Close=[](double A,double B){return FMath::Abs(A-B)<.00001;};
 Check(Close(AdvanceClock(6*3600.,1800),19*3600.),TEXT("Freeform daylight lasts thirty active minutes"));
 Check(Close(AdvanceClock(19*3600.,2700),30*3600.),TEXT("Freeform night lasts forty-five active minutes across midnight"));
 Check(Close(AdvanceClock(8*3600.,4500),32*3600.)&&Close(AdvanceClock(23*3600.,9000),71*3600.),TEXT("Freeform cycles retain seventy-five minutes from any starting phase"));
 Check(Close(AdvanceClock(19*3600.-13,1),19*3600.+11*3600./2700./2),TEXT("Freeform clock frame splits precisely at dusk"));
 Check(Close(AdvanceClock(8*3600.,0),8*3600.),TEXT("Freeform no active time leaves the clock unchanged"));
 FS47FreeformSession S(nullptr);S.Begin(nullptr,false);
 const FString SavedCard=S.ConsoleProfile()->Card;const auto Generated=S.Save();FS47FreeformSession Replay(nullptr);Replay.Begin(S47J::Read(S47J::Write(Generated)),false);
 Check(Replay.JobSeed==S.JobSeed&&Replay.Jobs().Num()==3&&Replay.Jobs()[0].bGenerated&&Replay.ConsoleProfile()->Card==SavedCard,TEXT("Freeform retains the actual generated observing card and seed through JSON save/Continue"));
 auto Legacy=S47J::Clone(Generated);Legacy->RemoveField(TEXT("jobSeed"));for(const auto& V:S47J::Arr(Legacy,TEXT("jobs")))if(V&&V->Type==EJson::Object)V->AsObject()->RemoveField(TEXT("card"));
 FS47FreeformSession Old(nullptr);Old.Begin(Legacy,false);Check(!Old.Jobs()[0].bGenerated&&Old.ConsoleProfile()->F==Profile(0).F,TEXT("Older Freeform cards retain their original fixed receiver profile rather than rerolling"));
 Check(S.Active()&&S.Day()==1&&S.Clock()==8*3600&&S.Budget()==StartCash&&S.Jobs().Num()==3,TEXT("Freeform starts a separate day with three jobs and operating budget"));
 S.Spend(StartCash);Check(!S.Spend(5)&&S.Spend(5,true)&&S.Debt()==5&&!S.Spend(5,true),TEXT("Freeform emergency requisition is bounded and cannot repeatedly mint stock"));
 S.Earn(20);Check(S.Budget()==15&&S.Debt()==0,TEXT("Freeform job income repays emergency credit before cash"));
 {FS47FreeformSession P(nullptr);P.Begin(nullptr,false);P.Carried=30;P.Earn(20);Check(P.Arrears()==10&&P.Budget()==StartCash,TEXT("M7: pay clears what is carried on the weekly sheet before the budget"));P.Earn(20);Check(P.Arrears()==0&&P.Budget()==StartCash+10,TEXT("M7: and the rest goes into the budget"));P.Stop();}
 S.RecordEvidence(TEXT("extra_pulse"),TEXT("retained"));S.RecordEvidence(TEXT("extra_pulse"),TEXT("changed"));Check(S.Findings.FindRef(TEXT("extra_pulse"))==TEXT("retained"),TEXT("Freeform retained original facts are not overwritten by repeats"));
 S.TestAdvance(86400);Check(S.Day()==2&&S.Jobs().Num()==6,TEXT("Freeform new days retain unfinished work and create distinct daily job identities"));
 {
  // CHAIN-5-20261109: at the turn of the day cards nobody began fall away; work begun stays, and so does a planned case test.
  FS47FreeformSession Lp(nullptr);Lp.Begin(nullptr);Lp.Tutorial=0;Lp.TestLiveRules();Lp.Work[0].Stage=EJobStage::Recorded;
  FJob CaseJob;CaseJob.Id=TEXT("FF-D0001-CASE1-T1-9");CaseJob.Day=1;CaseJob.bGenerated=true;CaseJob.CaseLine=0;CaseJob.CaseTest=0;Lp.Work.Add(CaseJob);
  Lp.TestAdvance(86400);Check(Lp.Jobs().Num()==7,TEXT("Lapse: TestAdvance alone drops nothing"));
  Lp.LapseUntakenCards();bool bBegun=true;for(const FJob& J:Lp.Work)if(J.Day==1&&J.CaseTest<0)bBegun&=J.Stage!=EJobStage::New;
  Check(Lp.Jobs().Num()==5&&bBegun&&Lp.Work.ContainsByPredicate([](const FJob& J){return J.CaseTest==0;}),TEXT("Lapse: cards nobody began fall away at the new day; the begun card and the planned case test stay"));
  // REVIEW-20261113: an evening's card missed (day 2) waits for the next night, as OPS and the HUD say; it lapses a day later
  Lp.TestAdvance(86400);Lp.LapseUntakenCards();
  const bool bWaits=Lp.Work.ContainsByPredicate([](const FJob& J){return J.Day==2&&J.CaseTest<0&&J.Stage==EJobStage::New;});
  Lp.TestAdvance(86400);Lp.LapseUntakenCards();
  const bool bGoneLater=!Lp.Work.ContainsByPredicate([](const FJob& J){return J.Day==2&&J.CaseTest<0&&J.Stage==EJobStage::New;})&&Lp.Work.ContainsByPredicate([](const FJob& J){return J.Day==3&&J.Stage==EJobStage::New;});
  Check(bWaits&&bGoneLater,TEXT("Lapse (REVIEW): a day-2 card nobody began waits for the next night (kept at the day-3 turn), then lapses at the day-4 turn"));
  Lp.Stop();
 }
 auto Saved=S.Save();FS47FreeformSession R(nullptr);R.Begin(S47J::Read(S47J::Write(Saved)));Check(R.Day()==2&&R.Budget()==15&&R.HasFinding(TEXT("extra_pulse"))&&R.Jobs().Num()==6&&!R.AudioPlaying(),TEXT("Freeform disk JSON restore retains economy, days, evidence and paused audio"));
 R.RecordEvidence(TEXT("feeder_fault"),TEXT("control"));R.RecordEvidence(TEXT("wrong_source"),TEXT("adjacent beam"));Check(R.MysterySteps[0]==3,TEXT("Freeform mystery comparison requires independent records across days"));
 FS47FreeformSession Followup(nullptr);Followup.Begin(nullptr);
 Followup.RecordEvidence(TEXT("extra_pulse"),TEXT("first-day original pulse"));Followup.RecordEvidence(TEXT("feeder_fault"),TEXT("first-day feeder control"));Followup.RecordEvidence(TEXT("wrong_source"),TEXT("first-day adjacent sample"));
 Check(Followup.MysterySteps[0]==1,TEXT("all three mystery sources on one day remain an initial finding, not cross-day proof"));
 Followup.TestAdvance(86400);Followup.RecordEvidence(TEXT("extra_pulse.daylight"),TEXT("unrelated label"));
 Check(Followup.MysterySteps[0]==1,TEXT("a similarly prefixed label is not mistaken for a dated mystery follow-up"));
 Followup.RecordEvidence(TEXT("extra_pulse.day2"),TEXT("independent second-day repeat"));
 Check(Followup.MysterySteps[0]==3&&Followup.Findings.FindRef(TEXT("extra_pulse"))==TEXT("first-day original pulse")&&Followup.FindingDays.FindRef(TEXT("extra_pulse"))==1&&Followup.FindingDays.FindRef(TEXT("extra_pulse.day2"))==2,TEXT("retained later-day follow-up completes a same-day mystery set without rewriting its first source"));
 auto FollowupSave=S47J::Read(S47J::Write(Followup.Save()));FS47FreeformSession FollowupRead(nullptr);FollowupRead.Begin(FollowupSave);
 Check(FollowupRead.MysterySteps[0]==3&&FollowupRead.Findings.FindRef(TEXT("extra_pulse.day2"))==TEXT("independent second-day repeat"),TEXT("cross-day follow-up provenance and completed comparison survive JSON restore"));
 Followup.Stop();FollowupRead.Stop();
 FS47FreeformSession Instrument(nullptr);Instrument.Begin(nullptr);Instrument.Selected=1;
 auto* I=Instrument.Job();I->Stage=EJobStage::Recorded;I->bAnomaly=I->bControl=true;I->ControlAt=8;I->Phenomenon=TEXT("wrong_source");
 Check(!Instrument.CompareInstrument(),TEXT("off-source comparison cannot be granted by elapsed time without three settled beam samples"));
 I->BeamAz={99.5,100.5,100};I->BeamEl={30,30,30};I->BeamAmplitude={.08,1,.2};I->bBeamVerified=true;I->OriginalPage=TEXT("retained original bytes");
 Check(Instrument.CompareInstrument()&&Instrument.HasFinding(TEXT("wrong_source")),TEXT("three verified beam samples retain an off-centre comparison, not an alien-origin claim"));
 auto InstrumentSaved=S47J::Read(S47J::Write(Instrument.Save()));FS47FreeformSession Readback(nullptr);Readback.Begin(InstrumentSaved);
 Check(Readback.CurrentJob()&&Readback.CurrentJob()->BeamAz.Num()==3&&Readback.CurrentJob()->BeamAz[1]==100.5&&Readback.CurrentJob()->OriginalPage==TEXT("retained original bytes"),TEXT("measured encoders and immutable original snapshot survive JSON restore"));
 I=Instrument.Job();I->bAudioReviewed=false;I->Phenomenon=TEXT("time_disagreement");I->ReceiverClock=103.2;I->ReferenceClock=100;I->ControlReceiverClock=203.2;I->ControlReferenceClock=200;
 Check(!Instrument.CompareInstrument(),TEXT("clock numbers alone do not substitute for the timed independent-control readback"));
 I->bClockMeasured=true;Check(Instrument.CompareInstrument(),TEXT("simultaneous original and control device readings establish a repeated timing-path discrepancy"));
 I->bAudioReviewed=false;I->Phenomenon=TEXT("duplicate_print");I->bDuplicateCollected=true;I->DuplicatePage=TEXT("different copy");
 Check(!Instrument.CompareInstrument(),TEXT("duplicate metadata cannot grant comparison without two actual retained document originals"));
 Instrument.Stop();Readback.Stop();
 Check(MeasurementRateForCount(27)==1.&&FMath::IsNearlyEqual(MeasurementRateForCount(26),650./702.,1e-12)&&FMath::IsNearlyEqual(MeasurementRateForCount(24),552./702.,1e-12),TEXT("Array measurement rate follows available-pair gameplay balance at 27, 26 and 24 antennas"));
 Check(MeasurementRateForCount(23)==0.&&MeasurementRateForCount(0)==0.&&MeasurementRateForCount(-1)==0.&&MeasurementRateForCount(99)==1.,TEXT("Array measurement rate blocks fewer than 24 and cannot exceed full capacity"));
 // Printer state is separate from receiver selection and from already retained documents.
 FS47FreeformSession Printer(nullptr);Printer.Begin(nullptr);
 Check(Printer.PrinterProgress()<0&&!Printer.PrinterFeedbackActive(),TEXT("Idle Freeform has no printer paper or loop"));
 Printer.Work[0].Stage=EJobStage::Chart;Printer.Work[0].ChartFeed=2.1;Printer.Selected=1;
 const FString PrintId=Printer.Work[0].Id;const int32 PrintCash=Printer.Budget();
 Check(Printer.PrinterJobId()==PrintId&&!Printer.CollectChart()&&Printer.FeedbackText().Contains(TEXT("Wait for the printer"))&&!Printer.Work[0].bPrinted&&Printer.Selected==1&&Printer.Budget()==PrintCash,TEXT("Partial printer feed rejects collection independently of selected work without granting a document or payment"));
 FS47FreeformSession PrinterRead(nullptr);PrinterRead.Begin(S47J::Read(S47J::Write(Printer.Save())));
 Check(PrinterRead.PrinterJobId()==PrintId&&FMath::Abs(PrinterRead.Work[0].ChartFeed-2.1)<1e-9&&!PrinterRead.PrinterFeedbackActive(),TEXT("Continue preserves printer job identity and partial seconds without restoring a stale audio handle"));
 PrinterRead.SetPowerFault(true);PrinterRead.StepPrinter(3);
 Check(PrinterRead.Work[0].ChartFeed==2.1&&!PrinterRead.CollectChart()&&PrinterRead.FeedbackText().Contains(TEXT("Restore power")),TEXT("Power loss preserves feed progress and explains why the incomplete sheet cannot be collected"));
 PrinterRead.Work[0].ChartFeed=PrinterSeconds;
 Check(PrinterRead.CollectChart()&&PrinterRead.Work[0].Stage==EJobStage::Recorded&&PrinterRead.Work[0].bPrinted&&PrinterRead.Budget()==PrintCash,TEXT("Completed original remains collectible without power and cannot pay twice"));
 // D48-20261110: the job that last held the array is kept across a save; an older save has none and starts with a free array
 {
  FS47FreeformSession Held(nullptr);Held.Begin(nullptr);Held.ArrayJob=TEXT("FF-D0001-HELD");
  FS47FreeformSession HeldRead(nullptr);HeldRead.Begin(S47J::Read(S47J::Write(Held.Save())));
  auto HeldOld=Held.Save();HeldOld->RemoveField(TEXT("arrayJob"));FS47FreeformSession HeldOldRead(nullptr);HeldOldRead.Begin(S47J::Read(S47J::Write(HeldOld)));
  Check(HeldRead.ArrayJob==TEXT("FF-D0001-HELD")&&HeldOldRead.ArrayJob.IsEmpty(),TEXT("The job that held the array survives a save; an older save has none"));
  // without a station there is nothing to release: selecting a second job leaves the session as it was and never throws
  Held.Work.Reset();FJob HeldA,HeldB;HeldA.Id=TEXT("FF-D0001-HELD");HeldB.Id=TEXT("FF-D0001-NEXT");Held.Work.Add(HeldA);Held.Work.Add(HeldB);Held.Selected=0;
  Check(Held.SelectJob(1)&&Held.ArrayJob==TEXT("FF-D0001-HELD")&&Held.CurrentJob()&&Held.CurrentJob()->Id==TEXT("FF-D0001-NEXT"),TEXT("Without a station a new job selection keeps the record of the last holder and selects normally"));
 }
 auto OldPrinter=Printer.Save();for(const auto& V:S47J::Arr(OldPrinter,TEXT("jobs"))){const auto O=V->AsObject();O->RemoveField(TEXT("chartFeed"));O->RemoveField(TEXT("packetFeed"));O->RemoveField(TEXT("duplicateFeed"));}
 FS47FreeformSession LegacyPrinter(nullptr);LegacyPrinter.Begin(OldPrinter);
 Check(LegacyPrinter.PrinterProgress()==1&&LegacyPrinter.Work[0].PacketFeed==0&&LegacyPrinter.Work[0].DuplicateFeed==0,TEXT("Legacy pending original stays ready while future packet and duplicate still require feed"));
 Printer.Stop();PrinterRead.Stop();LegacyPrinter.Stop();
 FS47FreeformSession Unpowered(nullptr);Unpowered.Begin(nullptr);Unpowered.Selected=1;auto* UJ=Unpowered.Job();UJ->Stage=EJobStage::Recorded;UJ->bAnomaly=UJ->bControl=true;UJ->ControlAt=8;UJ->OriginalCovered=18;UJ->ControlCovered=8;UJ->MarkStart=9.1;UJ->MarkEnd=13;
 Unpowered.SetPowerFault(true);Check(!Unpowered.AudioAction(TEXT("confirm"))&&!UJ->bAudioReviewed&&!Unpowered.RegisterComparison(TEXT("unresolved")),TEXT("unpowered instruments cannot grant audio review or computer registration"));
 UJ->Stage=EJobStage::Registered;Check(!Unpowered.CollectChart()&&UJ->Stage==EJobStage::Registered,TEXT("a dead printer cannot create a new registered packet"));
 UJ->Stage=EJobStage::Packet;const int32 BeforeRemoteFiling=Unpowered.Budget();
 Check(!Unpowered.FilePacket()&&UJ->Stage==EJobStage::Packet&&Unpowered.Budget()==BeforeRemoteFiling,TEXT("remote archive access cannot file a packet or grant its payment without the actual binder and nearby player"));
 auto Corrupt=S.Save();TArray<double> InvalidAngles;InvalidAngles.Init(20,108);for(int32 A=1;A<108;A+=2)InvalidAngles[A]=30;InvalidAngles[5]=500;S47J::Set(Corrupt,TEXT("angles"),InvalidAngles);
 auto BadDays=S47J::Obj(Corrupt,TEXT("findingDays"));S47J::Set(BadDays,TEXT("extra_pulse"),1e100);FS47FreeformSession Guarded(nullptr);Guarded.Begin(Corrupt);
 Check(!Guarded.bRestoreAngles&&Guarded.SavedAngles.IsEmpty()&&!Guarded.FindingDays.Contains(TEXT("extra_pulse")),TEXT("out-of-range saved encoders and overflowing finding days are discarded before native transforms or integer casts"));
 Unpowered.Stop();Guarded.Stop();
 // Guidance follows the retained workflow state, including a resumed automatic control.
 FS47FreeformSession Guidance(nullptr);Guidance.Begin(nullptr);auto* GJ=Guidance.Job();
 Check(Guidance.NextAction().StartsWith(TEXT("TRACKING (right PC):")),TEXT("New observing job names the actual tracking workstation"));
 GJ->Stage=EJobStage::Recorded;GJ->bAnomaly=true;GJ->Phenomenon=TEXT("wrong_source");
 Check(Guidance.NextAction().StartsWith(TEXT("TRACKING (right PC):"))&&Guidance.NextAction().Contains(TEXT("WEST, EAST AND CENTRE")),TEXT("Off-source discrepancy directs the player to physical tracking controls"));
 GJ->bControl=true;GJ->ControlAt=3;
 FS47FreeformSession GuidanceRestored(nullptr);GuidanceRestored.Begin(Guidance.Save());
 Check(GuidanceRestored.NextAction().Contains(TEXT("WAIT FOR AUTOMATIC"))&&GuidanceRestored.NextAction().Contains(TEXT("THEN COMPARE AT OPS")),TEXT("Continue during beam control preserves the automatic-wait and next-workstation instruction"));
 GJ=GuidanceRestored.Job();GJ->ControlAt=8;
 Check(GuidanceRestored.NextAction().StartsWith(TEXT("OPS (corner PC):"))&&GuidanceRestored.NextAction().Contains(TEXT("COMPARE")),TEXT("Completed beam control directs comparison to OPS without repeating the measurement"));
 GJ->bAudioReviewed=true;
 Check(GuidanceRestored.NextAction().StartsWith(TEXT("OPS (corner PC):"))&&GuidanceRestored.NextAction().Contains(TEXT("REGISTER")),TEXT("Reviewed beam measurements direct registration to the same OPS workstation"));
 Guidance.Stop();GuidanceRestored.Stop();
 FS47FreeformSession Workflow(nullptr);Workflow.Begin(nullptr);auto* WJ=Workflow.Job();
 WJ->Stage=EJobStage::Recorded;WJ->bPrinted=true;
 Check(Workflow.NextAction().Contains(TEXT("REGISTER THE ROUTINE"))&&!Workflow.NextAction().Contains(TEXT("PRINTER")),TEXT("Collected routine original directs to OPS, never back to printer"));
 Check(TerminalNextLine(Workflow.NextAction(),3)==TEXT("NEXT / USE THIS PC")&&TerminalNextLine(Workflow.NextAction(),2)==TEXT("NEXT / OPS (CORNER PC)"),TEXT("A workstation's NEXT line is the HUD's own step: this PC on the one that owns it, the place on the others"));
 {
  bool NextFits=true;const EJobStage NextWas=WJ->Stage;
  for(const EJobStage NextStage:{EJobStage::New,EJobStage::Pointed,EJobStage::Integrating,EJobStage::Chart,EJobStage::Recorded,EJobStage::Registered,EJobStage::Packet})
  {
   WJ->Stage=NextStage;
   for(int32 NextScreen=0;NextScreen<4;++NextScreen){const FString NextShown=TerminalNextLine(Workflow.JobNextAction(*WJ),NextScreen);NextFits&=NextShown.StartsWith(TEXT("NEXT / "))&&NextShown.Len()<=38;}
  }
  WJ->Stage=NextWas;
  Check(NextFits,TEXT("Every stage of a job gives every workstation a NEXT line that fits the glass"));
 }
 {
  // GAMEPLAY-LOOP-01 (Tom, 12 November): an unusual take goes ANOMALY DETECTED, record, reel deck, OPS, printer, binder. After the take
  // the reel deck is next (no control, no chart to fetch), one listen confirms it, OPS's one button registers it and the packet prints;
  // a save from the old chart step lands on the reel deck, and the instrument discrepancies keep their printer-first order.
  // (the old chart step is a take whose original is not collected yet: the routine check above left this card collected, bPrinted)
  const bool D45Anomaly=WJ->bAnomaly,D45Printed=WJ->bPrinted;const EJobStage D45Stage=WJ->Stage;bool D45Order=true;
  WJ->bAnomaly=true;WJ->Stage=EJobStage::Chart;WJ->ChartFeed=PrinterSeconds;WJ->bPrinted=false;WJ->bControl=WJ->bAudioReviewed=false;WJ->ControlAt=0;
  {
   // the old chart step, saved: on Continue it waits on the receiver's RECORD tab to be retained (RX-ANOMALY-FLOW-20261113), then the deck
   FS47FreeformSession D45Again(nullptr);D45Again.Begin(Workflow.Save());const FJob* D45J=D45Again.CurrentJob();
   D45Order&=D45J&&D45J->Stage==EJobStage::Recorded&&D45J->bAnomaly&&!D45J->bControl&&RetainWaits(*D45J)&&TerminalNextLine(D45Again.JobNextAction(*D45J),3)==TEXT("NEXT / RECEIVER (CENTRE PC)")
    &&D45Again.JobNextAction(*D45J).Contains(TEXT("RECORD TAB"))&&D45Again.JobLocation(*D45J).Contains(TEXT("RECORD tab"))&&!D45Again.CanRecordControl()&&D45Again.PrinterProgress()<0;D45Again.Stop();
  }
  WJ->Phenomenon=TEXT("time_disagreement");
  D45Order&=!Workflow.CanRecordControl()&&!Workflow.StartControl()&&Workflow.JobNextAction(*WJ).StartsWith(TEXT("PRINTER"))&&StatusWord(*WJ,true)==TEXT("AT PRINTER");
  WJ->Phenomenon.Empty();WJ->bAnomaly=D45Anomaly;WJ->bPrinted=D45Printed;WJ->Stage=D45Stage;WJ->ChartFeed=0;Workflow.Feedback.Empty();
  Check(D45Order,TEXT("GAMEPLAY-LOOP-01: an old save's extra-tick take at the printer waits on the receiver's RECORD tab on Continue; the instrument discrepancies keep their chart"));
  FS47FreeformSession Loop(nullptr);Loop.Begin(nullptr);Loop.Tutorial=0;
  const int32 LoopI=Loop.Work.IndexOfByPredicate([](const FJob& X){return X.Source==1&&X.CaseTest<0;});
  bool LoopOrder=LoopI!=INDEX_NONE;
  if(LoopOrder)
  {
   Loop.Selected=LoopI;FJob& LJ=Loop.Work[LoopI];
   LJ.Stage=EJobStage::Integrating;LJ.bAnomaly=true;LJ.Phenomenon=TEXT("extra_pulse");for(double At:Ticks)LJ.TraceTicks.Add(At);
   // Tom 15 Nov: the hint keeps ANOMALY DETECTED back while the receiver is ANALYSING; the reveal's clock is run past it (3 to 5 s, the blink)
   Loop.StepAnomalyReveal(0);LoopOrder&=Loop.AnomalyShow()==EAnomalyShow::Analysing&&!Loop.JobNextAction(LJ).Contains(TEXT("ANOMALY DETECTED"));
   Loop.StepAnomalyReveal(AnomalyDelay(LJ.Id)+AnomalyBlinkSpan+.5);LoopOrder&=Loop.AnomalyShow()==EAnomalyShow::Steady;
   LoopOrder&=Loop.JobNextAction(LJ).Contains(TEXT("ANOMALY DETECTED"))&&TerminalNextLine(Loop.JobNextAction(LJ),1)==TEXT("NEXT / USE THIS PC");
   // RX-ANOMALY-FLOW-20261113: the take ended waits on the receiver's RECORD tab; the deck and OPS refuse it, each saying where
   LJ.Stage=EJobStage::Recorded;LJ.Elapsed=18;LJ.ChartFeed=PrinterSeconds;
   LoopOrder&=RetainWaits(LJ)&&TerminalNextLine(Loop.JobNextAction(LJ),3)==TEXT("NEXT / RECEIVER (CENTRE PC)")&&Loop.JobNextAction(LJ).Contains(TEXT("RECORD TAB, RETAIN THE TAKE"))
    &&TerminalNextLine(Loop.JobNextAction(LJ),1)==TEXT("NEXT / USE THIS PC")&&Loop.JobLocation(LJ).Contains(TEXT("RECORD tab"))&&!Loop.TapeWaits(LJ);
   LJ.OriginalCovered=18;LoopOrder&=!Loop.AudioAction(TEXT("play"))&&Loop.FeedbackText().Contains(TEXT("RETAIN TAKE"))&&!Loop.AudioAction(TEXT("confirm"))&&!LJ.bAudioReviewed
    &&!Loop.MarkAudioAt(10.)&&LJ.MarkStart<0&&!Loop.RegisterComparison(TEXT("unresolved"))&&Loop.FeedbackText().Contains(TEXT("RECORD tab"));
   LJ.OriginalCovered=0;LJ.bPrinted=true; // retained (RetainTake itself, with the reference, is walked in the native test S47InternalControlTest)
   LoopOrder&=!RetainWaits(LJ)&&Loop.TapeWaits(LJ)&&TerminalNextLine(Loop.JobNextAction(LJ),3)==TEXT("NEXT / REEL DECK (WALL TABLE)")&&Loop.JobNextAction(LJ).Contains(TEXT("PRESS RETAIN"))&&Loop.JobLocation(LJ).StartsWith(TEXT("Reel deck"))&&!Loop.CanRecordControl()
    &&StatusWord(LJ,true)==TEXT("ANOMALY")&&Loop.PrinterProgress()<0;
   LoopOrder&=!Loop.RegisterComparison(TEXT("unresolved"))&&Loop.FeedbackText().StartsWith(TEXT("REEL DECK"))&&LJ.Stage==EJobStage::Recorded;
   LJ.OriginalCovered=8;LoopOrder&=!Loop.AudioAction(TEXT("confirm"))&&!LJ.bAudioReviewed; // the ticks are not heard yet
   // RX-ANOMALY-FLOW-20261113: marks set by hand are the operator's: missing the ticks, RETAIN refuses and says where they are
   LJ.OriginalCovered=13;LJ.MarkStart=10.;LJ.MarkEnd=11.;LoopOrder&=!Loop.AudioAction(TEXT("confirm"))&&!LJ.bAudioReviewed&&Loop.FeedbackText().Contains(TEXT("miss the extra ticks"))&&LJ.MarkStart==10.;
   LJ.MarkStart=9.1;LJ.MarkEnd=-1;LoopOrder&=Loop.AudioAction(TEXT("confirm"))&&LJ.bAudioReviewed&&FMath::IsNearlyEqual(LJ.MarkStart,9.1)&&LJ.MarkEnd>=12.6&&LJ.ControlCovered==0&&MarkCoversTicks(LJ.MarkStart,LJ.MarkEnd)&&Loop.HasFinding(TEXT("pulse-review"))
    &&Loop.FeedbackText().Contains(TEXT("Registered"))&&!Loop.FeedbackText().Contains(TEXT("Confirm anomaly"));
   // REEL-DIRECT-20261114: RETAIN at the deck registered it; no walk to OPS
   LoopOrder&=LJ.Stage==EJobStage::Registered&&TerminalNextLine(Loop.JobNextAction(LJ),3)==TEXT("NEXT / PRINTER")&&!Loop.RegisterComparison(TEXT("unresolved"));
   LJ.PacketFeed=PrinterSeconds;LoopOrder&=Loop.JobNextAction(LJ).Contains(TEXT("COLLECT THE ANOMALY PACKET"));
   LJ.Stage=EJobStage::Packet;LoopOrder&=Loop.JobNextAction(LJ).Contains(TEXT("BINDER"));
  }
  Check(LoopOrder,TEXT("GAMEPLAY-LOOP-01, RX-ANOMALY-FLOW-20261113: ANOMALY DETECTED, the take retained on the receiver's RECORD tab, the reel deck (heard, marked, RETAIN), OPS's one button, the packet, the binder"));
  Loop.Stop();
  {
   // RX-ANOMALY-FLOW-20261113 (Tom 13 November): the reel deck's marks by its keys and by a click on the trace, every refusal with its
   // reason; the take's 8-second reference on its own key; RETAIN only by the operator's press.
   FS47FreeformSession Mk(nullptr);Mk.Begin(nullptr);Mk.Tutorial=0;
   const int32 MkI=Mk.Work.IndexOfByPredicate([](const FJob& X){return X.Source==1&&X.CaseTest<0;});
   bool Keys=MkI!=INDEX_NONE,Clicks=Keys,Ref=Keys,Retain=Keys;
   if(Keys)
   {
    Mk.Selected=MkI;FJob& MJ=Mk.Work[MkI];MJ.bAnomaly=true;MJ.Phenomenon=TEXT("extra_pulse");for(double At:Ticks)MJ.TraceTicks.Add(At);
    MJ.Stage=EJobStage::Recorded;MJ.Elapsed=18;MJ.ChartFeed=PrinterSeconds;
    Retain&=RetainWaits(MJ)&&!Mk.RetainTake()&&Mk.FeedbackText().Contains(TEXT("could not be written")); // no notebook here: refused, with why
    MJ.bPrinted=true;MJ.bControl=true;MJ.ControlAt=8;Mk.bAudioOpen=true;
    Retain&=!RetainWaits(MJ)&&!Mk.RetainTake()&&Mk.FeedbackText().Contains(TEXT("already retained"));
    Mk.AudioCursor=9.1;Keys&=Mk.AudioAction(TEXT("mark_start"))&&FMath::IsNearlyEqual(MJ.MarkStart,9.1)&&MJ.MarkEnd<0&&Mk.FeedbackText().StartsWith(TEXT("MARK IN 9.1"));
    Mk.AudioCursor=8.;Keys&=!Mk.AudioAction(TEXT("mark_end"))&&MJ.MarkEnd<0&&Mk.FeedbackText().Contains(TEXT("must come after MARK IN"));
    Mk.AudioCursor=13.;Keys&=Mk.AudioAction(TEXT("mark_end"))&&FMath::IsNearlyEqual(MJ.MarkEnd,13.)&&Mk.FeedbackText().Contains(TEXT("covers the extra ticks"));
    Mk.AudioCursor=14.;Keys&=Mk.AudioAction(TEXT("mark_start"))&&MJ.MarkEnd<0&&FMath::IsNearlyEqual(MJ.MarkStart,14.); // MARK IN after MARK OUT starts the mark again
    MJ.MarkStart=MJ.MarkEnd=-1.;
    Clicks&=Mk.MarkAudioAt(13.)&&MJ.MarkEnd<0&&Mk.MarkAudioAt(9.)&&FMath::IsNearlyEqual(MJ.MarkStart,9.)&&FMath::IsNearlyEqual(MJ.MarkEnd,13.)&&MarkCoversTicks(MJ.MarkStart,MJ.MarkEnd)
     &&Mk.FeedbackText().Contains(TEXT("covers the extra ticks"))&&FMath::IsNearlyEqual(Mk.AudioCursor,14.); // two clicks, right to left; on a first review the tape stays put (R8C-REEL-20261117)
    Ref&=Mk.AudioAction(TEXT("control"))&&Mk.AudioSourceIndex==1&&Mk.AudioAction(TEXT("play"))&&!Mk.MarkAudioAt(10.)&&Mk.FeedbackText().Contains(TEXT("reference is loaded"))&&FMath::IsNearlyEqual(MJ.MarkStart,9.);
    Mk.bAudioPlaying=false;MJ.ControlAt=4;Ref&=!Mk.AudioAction(TEXT("control"))&&Mk.FeedbackText().Contains(TEXT("still recording"));MJ.ControlAt=8;
    Ref&=Mk.AudioAction(TEXT("original"))&&Mk.AudioSourceIndex==0;
    MJ.OriginalCovered=18.;Retain&=!MJ.bAudioReviewed; // heard: nothing confirms itself
    MJ.MarkStart=10.;MJ.MarkEnd=11.;Retain&=!Mk.AudioAction(TEXT("confirm"))&&!MJ.bAudioReviewed&&Mk.FeedbackText().Contains(TEXT("miss the extra ticks"));
    MJ.MarkStart=9.;MJ.MarkEnd=13.;Retain&=Mk.AudioAction(TEXT("confirm"))&&MJ.bAudioReviewed&&FMath::IsNearlyEqual(MJ.MarkStart,9.)&&FMath::IsNearlyEqual(MJ.MarkEnd,13.)
     &&MJ.Stage==EJobStage::Registered&&!Mk.MarkAudioAt(5.)&&Mk.FeedbackText().Contains(TEXT("sealed"))&&Mk.JobNextAction(MJ).Contains(TEXT("PRINTER")); // REEL-DIRECT-20261114: registered at the deck
   }
   Check(Keys,TEXT("RX-ANOMALY-FLOW-20261113: reel deck marks by MARK IN / MARK OUT at the tape head, in order, each saying what it set or why not"));
   Check(Clicks,TEXT("RX-ANOMALY-FLOW-20261113: reel deck marks by two clicks on the trace, in either order, without moving the tape on a first review"));
   Check(Ref,TEXT("RX-ANOMALY-FLOW-20261113: the take's 8-second reference plays on its own key; it cannot be marked, and a reference still recording says so"));
   Check(Retain,TEXT("RX-ANOMALY-FLOW-20261113: RETAIN TAKE refuses with its reason; hearing confirms nothing; RETAIN refuses marks that miss the ticks and keeps marks that cover them"));
   Mk.Stop();
  }
  {
   // R8C-REEL-20261117 (critics: the fifth full replay is a chore), played through AdvanceHeard in 0.1 s steps as StepAudio does: the
   // first review in a save needs the take heard from the start, and a click there marks without moving the head; once one is reviewed
   // (pulse-review), a later take is heard when one unbroken stretch from before the first tick runs past 12.9 s, a click cues the head
   // (a rolling tape rolls on) and grants no listen, a rolling MARK OUT click back into the stretch keeps it, and so does REFERENCE ->
   // ORIGINAL after it; the own marks still count.
   FS47FreeformSession Rv(nullptr);Rv.Begin(nullptr);Rv.Tutorial=0;
   const int32 RvI=Rv.Work.IndexOfByPredicate([](const FJob& X){return X.Source==1&&X.CaseTest<0;});
   const int32 RvK=RvI==INDEX_NONE?INDEX_NONE:Rv.Work.IndexOfByPredicate([&Rv,RvI](const FJob& X){return X.CaseTest<0&&&X!=&Rv.Work[RvI];});
   bool First=RvK!=INDEX_NONE,Later=First,Cue=First;
   auto PlayTo=[&Rv](FJob& PJ,double To){while(Rv.AudioCursor<To-1e-9){const double PWas=Rv.AudioCursor;Rv.AudioCursor=FMath::Min(To,PWas+.1);AdvanceHeard(PJ,PWas,Rv.AudioCursor,Rv.AudioSourceIndex==0);}};
   auto Odd=[](FJob& OJ){OJ.bAnomaly=true;OJ.Phenomenon=TEXT("extra_pulse");OJ.TraceTicks.Reset();for(double At:Ticks)OJ.TraceTicks.Add(At);OJ.Stage=EJobStage::Recorded;OJ.Elapsed=18;OJ.ChartFeed=PrinterSeconds;OJ.bPrinted=true;};
   if(First)
   {
    Rv.Selected=RvI;Odd(Rv.Work[RvI]);Rv.bAudioOpen=true;
    {
     FJob& RJ=Rv.Work[RvI];Rv.AudioCursor=0;PlayTo(RJ,5.);Rv.bAudioPlaying=true;
     First&=!Rv.RepeatReview()&&Rv.MarkAudioAt(9.)&&FMath::IsNearlyEqual(Rv.AudioCursor,5.)&&Rv.bAudioPlaying&&FMath::IsNearlyEqual(RJ.MarkStart,9.); // no cue past the heard edge
     Rv.bAudioPlaying=false;Rv.SeekAudio(9.);PlayTo(RJ,13.5);Rv.SeekAudio(5.); // the ticks alone, skipping 5 to 9 s
     First&=Rv.MarkAudioAt(13.2)&&FMath::IsNearlyEqual(Rv.AudioCursor,5.)&&TicksHeard(RJ)&&!Rv.ReviewHeard(RJ)&&FMath::IsNearlyEqual(RJ.OriginalCovered,5.)
      &&!Rv.AudioAction(TEXT("confirm"))&&!RJ.bAudioReviewed&&Rv.FeedbackText().Contains(TEXT("from the start"));
     PlayTo(RJ,13.);First&=RJ.OriginalCovered>=12.9&&TapeHeard(RJ)&&Rv.AudioAction(TEXT("confirm"))&&RJ.bAudioReviewed&&Rv.HasFinding(TEXT("pulse-review"));
    }
    Rv.Selected=RvK;Odd(Rv.Work[RvK]);Rv.AudioSourceIndex=0;Rv.AudioCursor=0;Rv.bAudioPlaying=false;Rv.CaptureStartStage=0;
    FJob& KJ=Rv.Work[RvK];
    Rv.SeekAudio(9.3);PlayTo(KJ,13.5); // from the first tick itself: it never sounds
    Later&=Rv.RepeatReview()&&!TicksHeard(KJ)&&!Rv.ReviewHeard(KJ)&&!Rv.AudioAction(TEXT("confirm"))&&!KJ.bAudioReviewed&&Rv.FeedbackText().Contains(TEXT("Cue to the extra ticks"));
    Rv.bAudioPlaying=true;
    Cue&=Rv.MarkAudioAt(9.)&&FMath::IsNearlyEqual(Rv.AudioCursor,9.)&&(Rv.bAudioPlaying||Rv.CaptureStartStage!=0)&&FMath::IsNearlyEqual(KJ.MarkStart,9.)&&!TicksHeard(KJ);
    PlayTo(KJ,13.5);Later&=TicksHeard(KJ)&&!TapeHeard(KJ)&&KJ.OriginalCovered<9.;
    Cue&=Rv.MarkAudioAt(13.)&&FMath::IsNearlyEqual(Rv.AudioCursor,13.)&&(Rv.bAudioPlaying||Rv.CaptureStartStage!=0)&&FMath::IsNearlyEqual(KJ.MarkEnd,13.);
    PlayTo(KJ,13.6);Later&=TicksHeard(KJ)&&FMath::IsNearlyEqual(KJ.HeardFrom,9.); // the rolling MARK OUT click kept the stretch
    Rv.bAudioPlaying=false;Rv.CaptureStartStage=0;KJ.bControl=true;KJ.ControlAt=8;
    Later&=Rv.AudioAction(TEXT("control"))&&Rv.AudioAction(TEXT("original"))&&Rv.AudioSourceIndex==0;PlayTo(KJ,1.);
    Later&=TicksHeard(KJ)&&Rv.ReviewHeard(KJ)&&Rv.AudioAction(TEXT("confirm"))&&KJ.bAudioReviewed&&KJ.bOwnMarks&&KJ.Stage==EJobStage::Registered; // latched past a new stretch
   }
   Check(First,TEXT("R8C-REEL-20261117: the first review in a save still needs the take heard from the start past the ticks; a click there does not move the head"));
   Check(Later,TEXT("R8C-REEL-20261117: a later review accepts one unbroken stretch from before the first tick past 12.9 s, kept through a rolling click and REFERENCE -> ORIGINAL"));
   Check(Cue,TEXT("R8C-REEL-20261117: in a later review a click on the trace marks and cues the tape head there; a rolling tape rolls on; a cue grants no listen"));
   Rv.Stop();
  }
  { // RX-TABS-DUE-20261113: the receiver tab that holds the next step (state to due tab), and the OPS line after the take
   using E=EJobStage;
   auto Due=[](E Stage,int32 Open,TFunction<void(FRxDueIn&)> Set){FRxDueIn In;In.bJob=true;In.Stage=Stage;In.Open=Open;if(Set)Set(In);return RxDueTab(In);};
   bool Rule=RxDueTab(FRxDueIn())==-1; // no job: nothing
   Rule&=Due(E::New,RxAcquire,nullptr)==-1&&Due(E::New,RxTune,nullptr)==-1&&Due(E::New,RxArray,nullptr)==-1; // TRACKING next: no receiver tab pulses before the pointing
   Rule&=Due(E::New,RxTune,[](FRxDueIn& X){X.bArrayBlocked=true;})==-1; // nor ARRAY for isolated antennas before it
   Rule&=Due(E::Pointed,RxTune,[](FRxDueIn& X){X.bArrayBlocked=X.bPointReady=X.bSettled=true;})==RxArray; // pointed: too few antennas is ARRAY again
   Rule&=Due(E::Pointed,RxAcquire,nullptr)==RxArray; // slewing
   Rule&=Due(E::Pointed,RxTune,[](FRxDueIn& X){X.bPointReady=true;})==RxAcquire; // settling, then the sky chart
   Rule&=Due(E::Pointed,RxTune,[](FRxDueIn& X){X.bPointReady=X.bSettled=true;})==RxAcquire; // on the card: find it on the chart
   Rule&=Due(E::Pointed,RxAcquire,[](FRxDueIn& X){X.bPointReady=X.bSettled=X.bSky=true;})==RxTune; // after the fix: TUNE
   Rule&=Due(E::Pointed,RxTune,[](FRxDueIn& X){X.bPointReady=X.bSettled=X.bSky=X.bTuned=true;})==-1; // tuned on TUNE: START RECORDING (its key carries the cue)
   Rule&=Due(E::Pointed,RxData,[](FRxDueIn& X){X.bPointReady=X.bSettled=X.bSky=X.bTuned=true;})==RxTune; // ANOMALY DETECTED / START RECORDING lives on TUNE
   Rule&=Due(E::Pointed,RxTune,[](FRxDueIn& X){X.bPower=false;})==-1&&Due(E::New,RxTune,[](FRxDueIn& X){X.bGated=true;})==-1
    &&Due(E::Pointed,RxTune,[](FRxDueIn& X){X.bCaseWaits=true;})==-1&&Due(E::New,RxTune,[](FRxDueIn& X){X.bTutorialGate=true;})==-1; // power, evening, case test, first shift: elsewhere
   Rule&=Due(E::Pointed,RxTune,[](FRxDueIn& X){X.bArrayBlocked=true;})==RxArray; // isolated antennas
   Rule&=Due(E::Integrating,RxTune,[](FRxDueIn& X){X.bPointReady=X.bSettled=X.bSky=X.bTuned=true;})==-1; // recording: nothing to do
   Rule&=Due(E::Integrating,RxArray,[](FRxDueIn& X){X.bPointReady=X.bSettled=X.bSky=true;})==RxTune; // tuning lost
   Rule&=Due(E::Integrating,RxTune,[](FRxDueIn& X){X.bTuned=X.bSky=true;})==RxArray&&Due(E::Integrating,RxTune,[](FRxDueIn& X){X.bTuned=X.bSky=X.bCrossRunning=true;})==-1; // pointing lost; the reference scan waits
   Rule&=Due(E::Recorded,RxTune,[](FRxDueIn& X){X.bCanControl=true;})==RxRecord&&Due(E::Recorded,RxRecord,[](FRxDueIn& X){X.bCanControl=true;})==-1; // the internal control
   Rule&=Due(E::Chart,RxTune,nullptr)==-1&&Due(E::Registered,RxTune,[](FRxDueIn& X){X.bDataAsk=true;})==RxData&&Due(E::Registered,RxData,[](FRxDueIn& X){X.bDataAsk=true;})==-1;
   Check(Rule,TEXT("RX-TABS-DUE-20261113: the due receiver tab: nothing before TRACKING has pointed the job, then ARRAY for too few antennas or slewing, ACQUIRE until the fix, TUNE to tune and record, RECORD for the control, DATA to compare; never the open tab, nothing while waiting"));
   // RX-ANOMALY-FLOW-20261113 (Tom 13 November): an anomalous take is RECORD's from ANOMALY DETECTED until it is retained there
   bool AnomalyRule=Due(E::Pointed,RxTune,[](FRxDueIn& X){X.bPointReady=X.bSettled=X.bSky=X.bTuned=X.bAnomalyAhead=true;})==RxRecord
    &&Due(E::Pointed,RxRecord,[](FRxDueIn& X){X.bPointReady=X.bSettled=X.bSky=X.bTuned=X.bAnomalyAhead=true;})==-1;
   AnomalyRule&=Due(E::Integrating,RxTune,[](FRxDueIn& X){X.bPointReady=X.bSettled=X.bSky=X.bTuned=X.bPlainTake=true;})==RxRecord
    &&Due(E::Integrating,RxArray,[](FRxDueIn& X){X.bPointReady=X.bSettled=X.bSky=X.bPlainTake=true;})==RxTune; // tuning lost still goes first
   AnomalyRule&=Due(E::Recorded,RxTune,[](FRxDueIn& X){X.bRetain=true;})==RxRecord&&Due(E::Recorded,RxRecord,[](FRxDueIn& X){X.bRetain=true;})==-1
    &&Due(E::Recorded,RxTune,nullptr)==-1; // retained: the reel deck, no receiver tab
   Check(AnomalyRule,TEXT("RX-ANOMALY-FLOW-20261113: anomalous take, RECORD is due: at ANOMALY DETECTED, while it records and until RETAIN TAKE; then no receiver tab"));
   { // Tom 15 Nov: ANOMALY DETECTED comes after 3 to 5 s of ANALYSING, blinks, then holds
    using S=FS47FreeformSession::EAnomalyShow;bool Rev=true;double Lo=99,Hi=0;
    for(int32 K=0;K<40;++K){const double Dl=FS47FreeformSession::AnomalyDelay(FString::Printf(TEXT("JOB-%d"),K));Lo=FMath::Min(Lo,Dl);Hi=FMath::Max(Hi,Dl);}
    Rev&=Lo>=3.&&Hi<=5.&&Hi-Lo>.5&&FS47FreeformSession::AnomalyDelay(TEXT("JOB-7"))==FS47FreeformSession::AnomalyDelay(TEXT("JOB-7"));
    const double Dl=4.;
    Rev&=FS47FreeformSession::AnomalyShowAt(0,Dl)==S::Analysing&&FS47FreeformSession::AnomalyShowAt(Dl-.01,Dl)==S::Analysing; // not before the time
    Rev&=FS47FreeformSession::AnomalyShowAt(Dl+.1,Dl)==S::BlinkOn&&FS47FreeformSession::AnomalyShowAt(Dl+.6,Dl)==S::BlinkOff&&FS47FreeformSession::AnomalyShowAt(Dl+1.1,Dl)==S::BlinkOn; // the blink, 0.5 s
    // (3.5 s of 0.5 s halves is seven: on, off, on, off, on, off, on; the last half is on and runs into steady)
    Rev&=FS47FreeformSession::AnomalyShowAt(Dl+2.9,Dl)==S::BlinkOff&&FS47FreeformSession::AnomalyShowAt(Dl+3.4,Dl)==S::BlinkOn&&FS47FreeformSession::AnomalyShowAt(Dl+3.6,Dl)==S::Steady&&FS47FreeformSession::AnomalyShowAt(Dl+60,Dl)==S::Steady;
    Check(Rev,TEXT("ANOMALY DETECTED reveal: ANALYSING for 3 to 5 s (per take), then blinking 0.5 s on/off for 3.5 s, then steady; never earlier"));
   }
   FS47FreeformSession Flow(nullptr);Flow.Begin(nullptr);Flow.Tutorial=0;
   const int32 FI=Flow.Work.IndexOfByPredicate([](const FJob& X){return X.Source==1&&X.CaseTest<0;});
   bool Chain=FI!=INDEX_NONE;
   if(Chain)
   {
    Flow.Selected=FI;FJob& FJ=Flow.Work[FI];Flow.ReceiverTab=RxTune;
    auto Rx=[&Flow]{Flow.RxDueFrame=~0ull;return Flow.ReceiverDueTab();};
    // ANOMALY DETECTED on a tuned, settled, fixed receiver: TUNE has START RECORDING
    Chain&=Due(E::Pointed,RxAcquire,[](FRxDueIn& X){X.bPointReady=X.bSettled=X.bSky=X.bTuned=true;})==RxTune;
    FJ.bAnomaly=true;FJ.Phenomenon=TEXT("extra_pulse");for(double At:Ticks)FJ.TraceTicks.Add(At);
    FJ.Stage=E::Recorded;FJ.Elapsed=18;FJ.ChartFeed=PrinterSeconds;
    // (DATA only while the take's case is open with comparisons left and its page unseen: RxDataAsk; a fresh station has no case open)
    auto Data=[&Flow,&FJ]{return Flow.RxDataAsk(FJ)?int32(RxData):-1;};
    Chain&=Rx()==RxRecord&&!Flow.OpsWorkDue(); // RX-ANOMALY-FLOW-20261113: on tape, not retained: RECORD, for RETAIN TAKE
    FJ.bPrinted=true;
    Chain&=Rx()==Data()&&!Flow.OpsWorkDue(); // on tape: the reel deck, no receiver tab to do, not OPS yet
    FJ.bAudioReviewed=true;
    Chain&=Rx()==Data()&&Flow.OpsWorkDue(); // heard: OPS, DAILY WORK
    FJ.Stage=E::Registered;Chain&=!Flow.OpsWorkDue()&&Rx()==Data(); // the printer
    FJ.Stage=E::Packet;Chain&=!Flow.OpsWorkDue()&&Rx()==Data(); // the binder
    Flow.RxDataSeenJob=FJ.Id;Chain&=Rx()==-1; // its DATA page seen: no more
    // a routine take waiting to be registered marks DAILY WORK; one still at the printer does not
    FJ.bAnomaly=false;FJ.Phenomenon.Empty();FJ.TraceTicks.Reset();FJ.bAudioReviewed=false;FJ.Stage=E::Recorded;Chain&=Flow.OpsWorkDue()&&Rx()==-1;
    FJ.Stage=E::Chart;FJ.ChartFeed=0;Chain&=!Flow.OpsWorkDue();
   }
   Check(Chain,TEXT("RX-TABS-DUE-20261113: the anomaly chain: TUNE for START RECORDING, no receiver tab at the reel deck, DAILY WORK marked at OPS once heard, none at the printer or binder"));
   Flow.Stop();
   Check(OpsWorkDueFor(E::Recorded,TEXT("OPS (corner PC): CONFIRM THE ANOMALY IN DAILY WORK"))&&!OpsWorkDueFor(E::Filed,TEXT("OPS (corner PC): SELECT DAILY WORK OR RECORDS"))&&!OpsWorkDueFor(E::Recorded,TEXT("REEL DECK (wall table): PLAY THE TAKE ONCE TO CONFIRM IT")),
    TEXT("RX-TABS-DUE-20261113: OPS marks DAILY WORK only for an OPS step after the take (confirm, register, compare)"));
  }
  Check(Workflow.ReceiverApproach()==0&&Workflow.ArrayErrorDeg()==0,TEXT("D45: with no array loaded the receiver shows nothing of the source and no slew"));
 }
 Check(TerminalNextLine(TEXT("FIRST SHIFT 1/5 / OPS (corner PC): OPEN DAILY WORK AND ACCEPT YOUR FIRST JOB"),3)==TEXT("NEXT / USE THIS PC"),TEXT("NEXT line reads past the first-shift counter"));
 // LOOP-R3A-20261116: the deadline on the step does not cut the NEXT line; each PC has one name (the header's, and where it stands)
 {
  const FString Tut=TEXT("FIRST SHIFT 1/5 (by 19:00) / OPS (corner PC): OPEN DAILY WORK AND ACCEPT YOUR FIRST JOB");
  bool bOneName=TerminalNextLine(Tut,3)==TEXT("NEXT / USE THIS PC")&&TerminalNextLine(TEXT("TRACKING (right PC): POINT THE ARRAY AT 3C 286"),2)==TEXT("NEXT / USE THIS PC")
   &&TerminalNextLine(TEXT("ARRAY (left PC) / MAINTENANCE: SEE THE OPEN WORK ORDER"),0)==TEXT("NEXT / USE THIS PC");
  FS47FreeformSession N(nullptr);N.Begin(nullptr);N.Tutorial=1;
  TArray<FString> Said={N.Objective(),N.TutorialObjective(),Tut};for(const FS47Task& T:N.Tasks())Said.Add(T.Text);
  for(const FJob& J:N.Work){Said.Add(N.JobLine(J));Said.Add(N.JobNextAction(J));}
  for(const FString& Line:Said)for(const TCHAR* Gone:{TEXT("left-hand"),TEXT("right-hand PC"),TEXT("status PC"),TEXT("STATUS PC"),TEXT("array PC"),TEXT("ARRAY PC"),TEXT("TRACKING PC"),TEXT("RECEIVER PC"),TEXT("ARRAY STATUS ("),TEXT("centre screen"),TEXT("right-hand screen")})bOneName&=!Line.Contains(Gone);
  Check(bOneName&&N.TutorialObjective().Contains(TEXT("(by 19:00)")),TEXT("LOOP-R3A: OPS (corner PC), ARRAY (left PC), RECEIVER (centre PC), TRACKING (right PC), one name each; the first shift says by 19:00"));
  // R8D-20261117 (first-hour critic): one count at every step, the way in, the walkie in the hall, the slew, the pay, the binder
  {
   const FString First=TEXT("OPS (corner PC): OPEN DAILY WORK AND ACCEPT YOUR FIRST JOB");
   bool bCount=N.TutorialObjective()==Tut;
   const int32 Was=N.Selected;const bool bJob=N.Work.IsValidIndex(Was);
   FString PacketLine;
   if(bJob)for(const EJobStage Stage:{EJobStage::New,EJobStage::Pointed,EJobStage::Integrating,EJobStage::Chart,EJobStage::Recorded,EJobStage::Registered,EJobStage::Packet})
   {
    FJob& J=N.Work[Was];const EJobStage Before=J.Stage;J.Stage=Stage;
    N.Tutorial=Stage==EJobStage::New?2:Stage==EJobStage::Pointed?3:Stage<=EJobStage::Chart?4:Stage==EJobStage::Recorded?5:6;
    const FString Line=N.TutorialObjective();bCount&=Line.StartsWith(FString::Printf(TEXT("FIRST SHIFT %d/5 (by 19:00) / "),FMath::Min(N.Tutorial,5)))&&!Line.Contains(TEXT("/6"));
    if(Stage==EJobStage::Packet)PacketLine=Line;
    J.Stage=Before;
   }
   N.Tutorial=1;
   for(int32 Step=1;Step<=7;++Step)bCount&=FirstShiftLine(Step,TEXT("X"),0).Contains(TEXT("/5 (by 19:00) / X"));
   Check(bJob&&bCount,TEXT("R8D 2: the first shift counts to 5 from its first step to its last, an older save's packet steps too (never 5/5 then 6/6)"));
   const FString Out=FirstShiftLine(1,First,1),Hall=FirstShiftLine(1,First,2);
   const FString OutCard=FirstShiftCard(Out,1,1,true),HallCard=FirstShiftCard(Hall,1,2,true),RoomCard=FirstShiftCard(Tut,1,0,true);
   Check(Out==TEXT("FIRST SHIFT 1/5 (by 19:00) / VISITOR ENTRANCE, THEN THE DOOR MARKED CONTROL: ")+First&&FirstShiftLine(1,First,0)==Tut&&!FirstShiftLine(2,TEXT("TRACKING (right PC): POINT"),1).Contains(TEXT("VISITOR"))
    &&OutCard.Contains(TEXT("VISITOR ENTRANCE, THEN THE CONTROL DOOR"))&&OutCard.StartsWith(TEXT("OPS 1/5"))&&OutCard.Len()<=S47HudGauges::CardMost&&RoomCard==S47HudGauges::CardLine(Tut),
    TEXT("R8D 6: out at SARO the first step says the visitor entrance, then the control room (the letter's words); in the control room as before"));
   const FString StepTwo=FirstShiftLine(2,TEXT("TRACKING (right PC): POINT THE ARRAY AT 3C 286"),2);
   // The walkie line comes after the step only where the card has room for it (CardWith); a long step keeps its own words whole.
   const FString TwoCard=FirstShiftCard(StepTwo,2,2,true),TwoBare=S47HudGauges::CardLine(StepTwo);
   const bool bTwoFits=TwoBare.Len()+FCString::Strlen(TEXT(" WALKIE: ON THE HALL DRESSER."))<=S47HudGauges::CardMost;
   Check(HallCard.Contains(TEXT("THE CONTROL DOOR"))&&HallCard.EndsWith(TEXT(" WALKIE: ON THE HALL DRESSER."))&&HallCard.Len()<=S47HudGauges::CardMost
    &&(bTwoFits?TwoCard.EndsWith(TEXT(" WALKIE: ON THE HALL DRESSER.")):TwoCard==TwoBare)&&TwoCard.Len()<=S47HudGauges::CardMost&&!FirstShiftCard(StepTwo,2,0,true).Contains(TEXT("WALKIE"))&&!FirstShiftCard(StepTwo,2,2,false).Contains(TEXT("WALKIE"))
    &&!FirstShiftCard(Out,1,1,true).Contains(TEXT("WALKIE")),
    TEXT("R8D 3: in the hall during the first shift the card says WALKIE: ON THE HALL DRESSER. (only there, only while it lies there)"));
   const FString Slew=SlewLine(false,30.2),Card30=S47HudGauges::CardLine(FirstShiftLine(3,Slew,0));
   Check(Slew==TEXT("RECEIVER (centre PC): ARRAY SLEWING, 30 DEGREES TO GO")&&!SlewLine(false,47.).Contains(TEXT("47"))&&SlewLine(false,1.).Contains(TEXT("1 DEGREE TO GO"))
    &&SlewLine(true,0).StartsWith(TEXT("RECEIVER (centre PC): ARRAY ON TARGET, SETTLING"))&&Card30.StartsWith(TEXT("RECEIVER 3/5"))&&Card30.Contains(TEXT("30 DEGREES TO GO"))&&!Card30.EndsWith(TEXT("...")),
    TEXT("R8D 5: after POINT ARRAY the line names the receiver first, with the degrees the array still has to slew (never a 47)"));
   FString Short;const FString Ordered=CardsThenSlip(2,TEXT("by noon tomorrow"),Short);
   Check(Short==TEXT("OPS // 2 CARDS, THEN THE SLIP'S CIRCLE (BY NOON TOMORROW).")&&Short.Len()<=S47HudGauges::CardMost&&!Ordered.Contains(TEXT("EARLIER WORK"))&&Ordered.StartsWith(TEXT("OPS (corner PC), DAILY WORK: 2 "))
    &&Ordered.Contains(TEXT("THEN DRIVE TO THE SLIP'S CIRCLE"))&&Ordered.Contains(TEXT("(BY NOON TOMORROW)")),
    TEXT("R8D 4: day one with cards up and a live slip: one ordered line, the cards, then the slip's circle by noon tomorrow; no EARLIER WORK there"));
   const FString Accept=N.Work.IsValidIndex(0)?TutorialAcceptLine(TEXT("FF-D0001-J1"),N.JobPay(N.Work[0]),PayAfterDays(0)):FString();
   Check(N.Work.IsValidIndex(0)&&Accept.Contains(FString::Printf(TEXT("$20 training rate; regular cards pay $%d, more for good work."),PayAfterDays(0)))&&Accept.Contains(TEXT("register it here at OPS")),
    *FString::Printf(TEXT("R8D 7: the first job's acceptance says the $20 training rate and that regular cards pay $%d (the day-one card rate), more for good work"),PayAfterDays(0)));
   Check(PacketLine.Contains(TEXT("UNUSUAL RESULTS GO IN THE BINDER; THIS ONE IS PRACTICE."))&&PacketLine.Contains(TEXT("RECORDS ROOM: PLACE THE ORIGINAL PACKET IN THE BINDER")),
    TEXT("R8D 8: the first shift's binder step says unusual results go in the binder and this one is practice"));
  }
  N.Stop();
 }
 Check(TerminalNextLine(TEXT("ARRAY 12/27 / MEASUREMENT RATE 43% / BLOCKED: inspect ARRAY (left PC); need 24"),0)==TEXT("NEXT / USE THIS PC")&&TerminalNextLine(TEXT("ARRAY 12/27 / MEASUREMENT RATE 43% / BLOCKED: inspect ARRAY (left PC); need 24"),1)==TEXT("NEXT / ARRAY (LEFT PC)"),TEXT("A blocked array sends every workstation to ARRAY (left PC)"));
 // R8A-20261117: ARRAY STATUS writes ids as its grid (S13); the receiver's frame line on TUNE names only the place while START
 // RECORDING says why it is grey; TRACKING's small array line under the state box is one short line
 Check(R8aGridIds(TEXT("MAINTENANCE / 4 FAULTS / NEXT S-13"))==TEXT("MAINTENANCE / 4 FAULTS / NEXT S13")&&R8aGridIds(TEXT("S-03 CABLE JUNCTION, BOS-12"))==TEXT("S03 CABLE JUNCTION, BOS-12")
  &&TerminalNextLine(TEXT("TRACKING (right PC): Point the array at the selected source."),1)==TEXT("NEXT / TRACKING (RIGHT PC)")
  &&Workflow.TrackingArrayLine().Contains(TEXT("/27 ANTENNAS / "))&&!Workflow.TrackingArrayLine().Contains(TEXT("\n")),
  TEXT("R8A: S13 not S-13 on ARRAY STATUS, NEXT / TRACKING (RIGHT PC) under a grey START RECORDING, one short array line on TRACKING"));
 Check(TerminalNextLine(TEXT("EVENING OBSERVATION / 3C 286 IN VIEW FROM 19:20. TILL THEN: DAY WORK, REPAIRS, SUPPLIES, OR OUT WITH THE CAMERA. AFTER 02:00 IT IS BETTER INSIDE: ADVICE, NOT A RULE."),2)==TEXT("NEXT / 3C 286 IN VIEW FROM 19:20")&&TerminalNextLine(Workflow.EveningLine(*WJ),2).Contains(TEXT("IN VIEW FROM")),TEXT("An evening observation shows its time, and a clock's colon does not cut the line"));
 Check(TerminalNextLine(TEXT("S-03 CABLE JUNCTION / LOCAL BOX: SWITCH TO LOCAL AND OPEN THE RELAY HATCH"),1)==TEXT("NEXT / S-03 CABLE JUNCTION / LOCAL BOX")&&TerminalNextLine(TEXT("A very long sentence with no station in it that cannot fit on the glass at all"),1).IsEmpty()&&TerminalNextLine(TEXT("PAUSE MENU: LOAD A SAVED CASE TO CONTINUE AFTER CONTACT"),3).IsEmpty()&&TerminalNextLine(FString(),3).IsEmpty(),TEXT("NEXT line keeps a place that fits and says nothing rather than half a sentence"));
 {
  FS47FreeformSession Older(nullptr);Older.Begin(nullptr);
  Check(Older.MeasurementRecord().Contains(TEXT("0 FILED ORIGINALS / 0 REFERENCE BASELINES"))&&Older.MeasurementRecord().Contains(TEXT("No reference baseline")),TEXT("The bench's measurement record starts empty and says where a baseline comes from"));
  Older.Work[0].Stage=EJobStage::Filed;Older.Work[0].Id=TEXT("FF-D0002-REFERENCE-0005");const int32 OlderCash=Older.Budget();
  const FString OlderRecord=Older.MeasurementRecord();
  Check(OlderRecord.Contains(TEXT("1 FILED ORIGINALS / 1 REFERENCE BASELINES"))&&OlderRecord.Contains(TEXT("FF-D0002-REFERENCE-0005"))&&OlderRecord.Contains(TEXT("/ BASELINE"))&&!OlderRecord.Contains(TEXT("No reference baseline"))&&Older.Budget()==OlderCash,TEXT("The bench's measurement record lists a filed baseline and pays nothing"));
  Older.Stop();
 }
 Workflow.ServiceGuide=1;Workflow.bGuideFocus=true;
 Check(Workflow.ServiceGuideFocused()&&Workflow.SelectedJob()==0,TEXT("service focus is explicit without changing selected receiver job identity"));
 Workflow.FieldFocus=2;Check(!Workflow.ServiceGuideFocused()&&Workflow.SelectedJob()==-1,TEXT("field focus retains priority over legacy simultaneous service-focus flag"));
 Workflow.FieldFocus=-1;Workflow.ServiceGuide=2;Check(!Workflow.ServiceGuideFocused(),TEXT("archived service cannot remain followed"));Workflow.ServiceGuide=0;
 Workflow.bGuideFocus=true;Check(Workflow.SelectJob(1)&&!Workflow.bGuideFocus,TEXT("Explicit job selection returns focus from service to observing"));
 Workflow.Work[0].Stage=EJobStage::Chart;Workflow.Work[0].ChartFeed=PrinterSeconds;Workflow.Work[1].Stage=EJobStage::Integrating;
 Check(!Workflow.CollectChart()&&Workflow.FeedbackText().Contains(TEXT("Paper is waiting")),TEXT("Printer explains its pending queue when another recording prevents job switching"));Workflow.Work[1].Stage=EJobStage::New;
 Check(Workflow.CollectChart()&&Workflow.Selected==0&&Workflow.Work[0].Stage==EJobStage::Recorded,TEXT("Printer finds a waiting original even when another work order is selected"));
 WJ=Workflow.Job();WJ->Stage=EJobStage::Chart;Workflow.bPowerFault=true;Check(Workflow.NextAction().Contains(TEXT("PRINTER")),TEXT("An already printed original remains collectible during power loss"));WJ->Stage=EJobStage::Packet;Check(Workflow.NextAction().Contains(TEXT("BINDER")),TEXT("A collected packet can be physically filed without power"));Workflow.bPowerFault=false;
 WJ->Stage=EJobStage::Registered;WJ->bAnomaly=WJ->bControl=WJ->bAudioReviewed=true;WJ->ControlAt=8;WJ->MarkStart=9.2;WJ->MarkEnd=12.8;Workflow.AudioCursor=2;
 Check(!Workflow.AudioAction(TEXT("mark_start"))&&WJ->MarkStart==9.2&&WJ->bAudioReviewed,TEXT("Registered comparison marks and review are immutable while playback remains available"));
 const FString HintKey=WJ->Id+TEXT("/5");const auto BeforeHint=Workflow.Save();
 Check(Workflow.JournalHintLevel(HintKey)==0&&Workflow.RevealJournalHint(TEXT("unknown"))==0,TEXT("Journal reads and unknown hint keys do not invent hint state"));
 Check(Workflow.RevealJournalHint(HintKey)==1&&Workflow.RevealJournalHint(HintKey)==2&&Workflow.RevealJournalHint(HintKey)==3&&Workflow.RevealJournalHint(HintKey)==3&&WJ->Stage==EJobStage::Registered,TEXT("Explicit hints reveal at most three levels without completing work"));
 WJ->TraceTicks={9.3,11.4};WJ->bLegacyTrace=true;auto JournalSave=Workflow.Save();FS47FreeformSession JournalAgain(nullptr);JournalAgain.Begin(JournalSave);
 Check(JournalAgain.JournalHintLevel(HintKey)==3&&JournalAgain.CurrentJob()->TraceTicks.Num()==2,TEXT("Per-case hints and legacy trace survive Continue without duplicated ticks"));
 Check(JournalAgain.CurrentJob()->RecordingSoundVersion==0,TEXT("Legacy recordings remain beep-only without invented capture settings"));
 WJ->RecordingSoundVersion=1;WJ->RecordingGain=63;WJ->RecordingBandwidth=24;WJ->RecordingQuality=.85;
 FS47FreeformSession SoundAgain(nullptr);SoundAgain.Begin(Workflow.Save());const auto* Captured=SoundAgain.CurrentJob();
 Check(Captured&&Captured->RecordingSoundVersion==1&&Captured->RecordingGain==63&&Captured->RecordingBandwidth==24&&Captured->RecordingQuality==.85&&Captured->TraceTicks==WJ->TraceTicks,TEXT("Captured background settings and authoritative ticks survive Continue independently of current tuning"));SoundAgain.Stop();
 WJ->RecordingSoundVersion=2;FS47FreeformSession SoundV2(nullptr);SoundV2.Begin(Workflow.Save());
 Check(SoundV2.CurrentJob()&&SoundV2.CurrentJob()->RecordingSoundVersion==2&&SoundV2.CurrentJob()->RecordingGain==63&&SoundV2.CurrentJob()->RecordingBandwidth==24&&SoundV2.CurrentJob()->RecordingQuality==.85&&SoundV2.CurrentJob()->TraceTicks==WJ->TraceTicks,TEXT("v2 atmosphere version round-trips independently of current settings without changing authoritative evidence ticks"));SoundV2.Stop();
 auto Refund=Workflow.Save();Refund->RemoveField(TEXT("economyRevision"));S47J::Set(Refund,TEXT("upgrades"),TArray<double>{0,1,0});S47J::Set(Refund,TEXT("cash"),0);S47J::Set(Refund,TEXT("loan"),30);
 FS47FreeformSession RefundCase(nullptr);RefundCase.Begin(Refund);Check(RefundCase.Budget()==50&&RefundCase.Debt()==0&&!RefundCase.HasUpgrade(1)&&!RefundCase.Upgrade(1),TEXT("Retired comparison upgrade refunds debt first and cannot be bought again"));
 FS47FreeformSession RefundAgain(nullptr);RefundAgain.Begin(RefundCase.Save());Check(RefundAgain.Budget()==50&&RefundAgain.Debt()==0,TEXT("Refund is idempotent across save and Continue"));
 S47J::Set(Refund,TEXT("cash"),1000000);S47J::Set(Refund,TEXT("loan"),0);RefundCase.Begin(Refund);RefundAgain.Begin(RefundCase.Save());Check(RefundAgain.Budget()==1000080,TEXT("Legacy refund is not silently lost at the old cash ceiling"));
 Workflow.Stop();JournalAgain.Stop();RefundCase.Stop();RefundAgain.Stop();
 FS47FreeformSession Case(nullptr);Case.Begin(nullptr);
 Check(!Case.PlanCaseTest(0,0)&&Case.TonightPlan().IsEmpty(),TEXT("No case test can be planned before a reviewed discrepancy opens a case"));
 Case.RecordEvidence(TEXT("pulse-review"),TEXT("reviewed"));
 Check(Case.CaseFile().Get(0)->bOpen&&Case.TonightPlan().Contains(TEXT("NO TEST PLANNED")),TEXT("A reviewed extra-pulse discrepancy opens the interval case and shows tonight's plan"));
 const int32 JobsBefore=Case.Jobs().Num();
 Check(Case.PlanCaseTest(0,1)&&Case.Jobs().Num()==JobsBefore+1&&Case.Jobs().Last().CaseTest==1&&!Case.PlanCaseTest(0,0)&&Case.TonightPlan().Contains(TEXT("OFF-SOURCE")),TEXT("Planning a case test adds one dedicated job, shows it as tonight's plan and blocks a parallel plan"));
 Case.Selected=Case.Work.Num()-1;{const auto P=Case.EffectiveProfile(*Case.CurrentJob());Check(FMath::IsNearlyEqual(Case.TargetAz()-(P.Az[0]+P.Az[1])/2,FS47FreeformCases::OffSourceDegrees,1e-9),TEXT("The off-source case test points the array beside the pulsar"));}
 {
  auto& CJ=Case.Work.Last();const auto Truth=Case.CaseFile().Get(0)->Truth;const bool bHeard=FS47FreeformCases::PresentFor(0,Truth,1);
  if(bHeard)CJ.TraceTicks={9.3,11.4};CJ.Stage=EJobStage::Recorded;CJ.bPrinted=true;const int32 CashBefore=Case.Budget(),RelaysBefore=Case.InventoryCount(TEXT("relay"));
  Check(Case.RegisterComparison(TEXT("normal"))&&Case.Budget()==CashBefore+20&&Case.Work.Last().bCaseRecorded&&Case.CaseFile().Get(0)->Results[1].bDone&&Case.CaseFile().Get(0)->Results[1].bPresent==bHeard&&Case.InventoryCount(TEXT("relay"))==RelaysBefore+1,TEXT("A registered case test pays as routine work, retains its physical result and credits one service relay the first time"));
  FS47FreeformSession CaseAgain(nullptr);CaseAgain.Begin(S47J::Read(S47J::Write(Case.Save())));
  Check(CaseAgain.CaseFile().Get(0)->ValidTests==1&&CaseAgain.CaseFile().Get(0)->Planned<0&&CaseAgain.Jobs().Last().CaseTest==1&&CaseAgain.Jobs().Last().bCaseRecorded,TEXT("Case progress and the case job survive JSON save/Continue"));
  Check(!CaseAgain.ConcludeCase(0,Truth)&&CaseAgain.FeedbackText().Contains(TEXT("not excluded")),TEXT("One test cannot support a conclusion, even a correct guess"));
  CaseAgain.Stop();
 }
 {
  // Case 2 reads the receiver clock offset instead of the extra ticks.
  Case.RecordEvidence(TEXT("time_disagreement"),TEXT("timing path retained"));
  Check(Case.CaseFile().Get(1)&&Case.CaseFile().Get(1)->bOpen&&Case.CaseAwaitingChoice()>=0&&Case.TonightPlan().Contains(TEXT("DISAGREEING RECORDS")),TEXT("A retained timing discrepancy opens the disagreeing-records case alongside the first"));
  Check(Case.PlanCaseTest(1,1)&&Case.Jobs().Last().CaseLine==1,TEXT("The second case plans its own generator test job"));
  auto& DJ=Case.Work.Last();const int32 Truth=Case.CaseFile().Get(1)->Truth;const bool bOff=FS47FreeformCases::PresentFor(1,Truth,1);
  DJ.ReferenceClock=1000;DJ.ReceiverClock=1000+(bOff?FS47FreeformCases::ClockOffset:0);DJ.Stage=EJobStage::Recorded;DJ.bPrinted=true;
  Case.Selected=Case.Work.Num()-1;const int32 RelaysBefore=Case.InventoryCount(TEXT("relay"));
  Check(Case.RegisterComparison(TEXT("normal"))&&Case.CaseFile().Get(1)->Results[1].bDone&&Case.CaseFile().Get(1)->Results[1].bPresent==bOff&&Case.InventoryCount(TEXT("relay"))==RelaysBefore,TEXT("The clock-delta result is retained from the original counters; the first-test relay is not granted twice"));
 }
 {
  // Case 3: observation leads open the visitors case; its tests are field work reported by the world.
  FS47FreeformObservation O;O.Id=TEXT("observer.day1.1");O.Event=TEXT("observer");O.Place=TEXT("array service area");O.Bearing=TEXT("NE");O.Day=1;O.Clock=22*3600.;
  Case.Director->RetainObservation(O);Case.IngestObservations();
  Check(Case.CaseFile().Get(2)&&Case.CaseFile().Get(2)->bOpen&&Case.CaseFile().Get(2)->Leads.Contains(O.Id),TEXT("A retained visitor observation opens the visitors case as a lead"));
  Check(Case.PlanCaseTest(1,0),TEXT("Receiver-plan Continue fixture creates a new unfinished test after the previous result"));
  const int32 JobsBefore3=Case.Jobs().Num();
  Check(!Case.PlanCaseTest(2,2)&&Case.FeedbackText().Contains(TEXT("field logger")),TEXT("The two-site test waits for the loan field logger from the first case"));
  auto LoggerUnlocked=Case.Save();auto UnlockedCases=S47J::Obj(LoggerUnlocked,TEXT("cases"));
  S47J::Set(UnlockedCases,TEXT("access"),TArray<FString>{TEXT("access.fieldlogger")});
  FS47FreeformSession Unsupported(nullptr);Unsupported.Begin(S47J::Read(S47J::Write(LoggerUnlocked)));
  Check(Unsupported.CaseFile().HasAccess(TEXT("access.fieldlogger"))&&!Unsupported.PlanCaseTest(2,2)&&Unsupported.PlannedFieldTest(2)<0&&Unsupported.Jobs().Num()==JobsBefore3&&Unsupported.FeedbackText().Contains(TEXT("unavailable")),TEXT("Loan RF logger access does not enable unsupported two-site contact recording"));
  auto LegacyPlans=S47J::Arr(UnlockedCases,TEXT("cases"));
  S47J::Set(LegacyPlans[2]->AsObject(),TEXT("planned"),2);S47J::Set(LegacyPlans[2]->AsObject(),TEXT("plannedJob"),TEXT("legacy-two-sites"));
  Unsupported.Stop();Unsupported.Begin(S47J::Read(S47J::Write(LoggerUnlocked)));
  Check(Unsupported.PlannedFieldTest(2)==2&&Unsupported.FieldNextAction(2).Contains(TEXT("unavailable"))&&Unsupported.CancelFieldTest(2)&&Unsupported.PlanCaseTest(2,0),TEXT("Continue preserves the unavailable legacy plan and allows cancellation followed by a supported roof control"));
  Unsupported.Stop();
  Check(Case.PlanCaseTest(2,1)&&Case.Jobs().Num()==JobsBefore3&&Case.PlannedFieldTest(2)==1,TEXT("A field test is planned without a receiver job"));
  const FString FieldPlanId=Case.CaseFile().Get(2)->PlannedJob;
  FS47FreeformSession FieldAgain(nullptr);FieldAgain.Begin(S47J::Read(S47J::Write(Case.Save())));
  Check(FieldAgain.PlannedFieldTest(2)==1&&FieldAgain.CaseFile().Get(2)->PlannedJob==FieldPlanId&&FieldAgain.Jobs().Num()==JobsBefore3,TEXT("A planned field test survives JSON save/Continue with its original ID and no receiver job"));
  Check(FieldAgain.CaseFile().Get(1)->Planned==0,TEXT("A matching unfinished receiver case job remains planned after Continue"));
  Check(!FieldAgain.CancelFieldTest(1)&&FieldAgain.CaseFile().Get(1)->Planned==0,TEXT("Field-plan cancellation cannot cancel an active receiver case job"));
  auto MissingJob=Case.Save();const auto SavedCases=S47J::Arr(S47J::Obj(MissingJob,TEXT("cases")),TEXT("cases"));
  S47J::Set(SavedCases[1]->AsObject(),TEXT("plannedJob"),TEXT("missing-receiver-job"));
  FS47FreeformSession MissingAgain(nullptr);MissingAgain.Begin(S47J::Read(S47J::Write(MissingJob)));
  Check(MissingAgain.CaseFile().Get(1)->Planned<0&&MissingAgain.PlannedFieldTest(2)==1,TEXT("Continue discards an orphan receiver plan while preserving independent field work"));
  FieldAgain.Stop();MissingAgain.Stop();
  // CASETEST-20261109: an invalid field control is no result, and stays planned to take again with no new plan
  Check(Case.ReportFieldTest(2,1,false,false,TEXT("Too much of the window went unwatched."))&&Case.PlannedFieldTest(2)==1&&!Case.CaseFile().Get(2)->Results[1].bDone&&Case.CaseFile().Get(2)->ValidTests==0&&Case.FeedbackText().Contains(TEXT("stays planned")),TEXT("An invalid field control records nothing and stays planned to take again"));
  const bool bTrace=Case.FieldTestExpectsPresent(2,1);
  Check(!Case.ReportFieldTest(2,0,true,true,TEXT("x"))&&Case.ReportFieldTest(2,1,true,bTrace,TEXT("seal and strips inspected"))&&Case.CaseFile().Get(2)->Results[1].bDone&&Case.PlannedFieldTest(2)==-1&&!Case.FieldTestExpectsPresent(2,1),TEXT("Only the planned field test is answered and reported; the hidden cause is not readable afterwards"));
 }
 {
  // The night's mystery through the session. A trace opens it, an assessment goes in on that alone, and the next day's
  // reply follows what it was, not what was filed, and comes once. Under every cause, right and wrong.
  const int32 MLine=FS47FreeformCases::MysteryLine;
  for(int32 MWas=0;MWas<FS47FreeformCases::CauseCount;++MWas)
  {
   int32 MSeed=1;for(FS47FreeformCases MProbe;MSeed<512;++MSeed){MProbe.Reset(MSeed);if(MProbe.Get(MLine)->Truth==MWas)break;}
   FS47FreeformSession MBase(nullptr);MBase.Begin(nullptr);auto MState=MBase.Save();MBase.Stop();S47J::Set(MState,TEXT("jobSeed"),MSeed);S47J::Set(MState,TEXT("tutorial"),0);
   FS47FreeformSession MRight(nullptr);MRight.Begin(MState);
   Check(!MRight.CaseFile().Get(MLine)->bOpen&&MRight.CaseFile().Get(MLine)->Truth==MWas,TEXT("Mystery: closed until something is found, its cause set by the seed"));
   MRight.RecordEvidence(TEXT("carrier_saro"),MRight.CaseFile().ClueText(MLine,0));
   Check(MRight.CaseFile().Get(MLine)->bOpen&&MRight.FindingText(TEXT("carrier_saro"))==MRight.CaseFile().ClueText(MLine,0)&&MRight.TonightPlan().Contains(TEXT("file your assessment")),TEXT("Mystery: a kept trace opens the case and says what can be done"));
   const int32 MFuses=MRight.InventoryCount(TEXT("fuse"));const int32 MCash=MRight.Budget();
   Check(MRight.ConcludeCase(MLine,MWas)&&MRight.FeedbackText().Contains(TEXT("in the morning"))&&!MRight.FeedbackText().Contains(TEXT("right")),TEXT("Mystery: filing the right answer says nothing about being right"));
   MRight.StepCaseReplies();Check(!MRight.HasFinding(TEXT("case4-reply")),TEXT("Mystery: no reply the same day"));
   MRight.TestAdvance(86400.);MRight.StepCaseReplies();
   Check(MRight.HasFinding(TEXT("case4-reply"))&&!MRight.PowerFault()&&MRight.Budget()==MCash&&MRight.InventoryCount(TEXT("fuse"))==MFuses+(MWas==2?0:1),TEXT("Mystery: filed right, the next day brings no cost, a spare fuse, and nothing at all for the unexplained"));
   FS47FreeformSession MAgain(nullptr);MAgain.Begin(MRight.Save());MAgain.StepCaseReplies();
   Check(MAgain.CaseFile().Get(MLine)->bReplied&&MAgain.InventoryCount(TEXT("fuse"))==MRight.InventoryCount(TEXT("fuse")),TEXT("Mystery: the reply comes once, also after Continue"));
   MRight.Stop();MAgain.Stop();
   const int32 MFiled=(MWas+1)%FS47FreeformCases::CauseCount;
   FS47FreeformSession MWrong(nullptr);MWrong.Begin(MState);MWrong.RecordEvidence(TEXT("carrier_feeder"),MWrong.CaseFile().ClueText(MLine,1));
   // A plan not yet started goes back to ordinary work when the filing goes in.
   const int32 MJobs=MWrong.Jobs().Num();
   Check(MWrong.PlanCaseTest(MLine,1)&&MWrong.Jobs().Num()==MJobs+1&&MWrong.Jobs().Last().CaseTest==1,TEXT("Mystery: a control is one dedicated job"));
   Check(MWrong.ConcludeCase(MLine,MFiled)&&MWrong.Jobs().Last().CaseTest==-1&&MWrong.CaseFile().Get(MLine)->Planned<0&&MWrong.CaseFile().Get(MLine)->bConcluded,TEXT("Mystery: an assessment can be filed against the truth, and frees the planned job"));
   MWrong.TestAdvance(86400.);MWrong.StepCaseReplies();
   Check(MWrong.HasFinding(TEXT("case4-reply"))&&MWrong.InventoryCount(TEXT("fuse"))==MFuses,TEXT("Mystery: filed wrong, the next day never pays"));
   Check(!MWrong.ConcludeCase(MLine,MWas)&&MWrong.Active()&&MWrong.CaseFile().Get(MLine)->Conclusion==MFiled,TEXT("Mystery: a wrong filing stands, and the session goes on"));
   MWrong.Stop();
   // Nothing filed: the controls close after a while, the filing does not.
   FS47FreeformSession MLate(nullptr);MLate.Begin(MState);MLate.RecordEvidence(TEXT("carrier_saro"),MLate.CaseFile().ClueText(MLine,0));MLate.TestAdvance(3*86400.);
   Check(!MLate.PlanCaseTest(MLine,0)&&MLate.FeedbackText().Contains(S47TextCritic::On()?TEXT("trail is cold"):TEXT("gone cold"))&&MLate.ConcludeCase(MLine,MWas),TEXT("Mystery: a cold trail refuses a new control and still takes the filing"));
   MLate.Stop();
  }
 }
 {
  // M7's late lines through the session (S47PredecessorLate.cpp keeps their traces): the place opens the case, a person is not
  // tested, the printed minute takes a control, a filing is answered next morning as for the first mystery, and the county trusts a
  // station that files.
  FS47FreeformSession LBase(nullptr);LBase.Begin(nullptr);auto LState=LBase.Save();LBase.Stop();S47J::Set(LState,TEXT("tutorial"),0);
  FS47FreeformSession L(nullptr);L.Begin(LState);
  const int32 Post=FS47FreeformCases::PostLine,Minute=FS47FreeformCases::MinuteLine;
  L.RecordEvidence(TEXT("post_empty"),L.CaseFile().ClueText(Post,0));
  Check(L.CaseFile().Get(Post)->bOpen&&!L.CaseFile().Get(Minute)->bOpen&&!L.PlanCaseTest(Post,1)&&L.FeedbackText().Contains(TEXT("other place")),TEXT("Late cases: the empty post opens on its place, and offers no recording to test a person"));
  L.RecordEvidence(TEXT("minute_chart"),L.CaseFile().ClueText(Minute,0));
  Check(L.CaseFile().Get(Minute)->bOpen&&L.PlanCaseTest(Minute,0),TEXT("Late cases: the printed minute opens on its chart and takes a generator control"));
  const int32 Trust=L.SheriffTrust();
  Check(L.ConcludeCase(Post,2)&&L.SheriffTrust()==Trust+1,TEXT("Late cases: an assessment on the empty post goes in on any evidence, and the county counts it"));
  L.TestAdvance(86400.);L.StepCaseReplies();
  Check(L.HasFinding(TEXT("case6-reply"))&&L.CaseFile().Get(Post)->bReplied,TEXT("Late cases: the reply comes the next morning"));
  L.Stop();
 }
 {
  // LOOP-WHOLE-20261109, step 2: OUT ON THE LAND through the session. A record out there opens it and not the visitors'; what is the
  // base's still opens the visitors'; its controls answer to the kit's own records (a magnetometer reading, also at a place read
  // before; the trip camera's own frames); CaseStep and the case sheet have it, and the filed case is in RECORDS' terms; an older
  // save's land leads move over on Continue, once.
  constexpr int32 Land=FS47FreeformCases::LandLine;
  int32 LSeed=1;for(FS47FreeformCases Probe;LSeed<512;++LSeed){Probe.Reset(LSeed);if(Probe.Get(Land)->Truth==0)break;}
  FS47FreeformSession LBase(nullptr);LBase.Begin(nullptr);auto LState=LBase.Save();LBase.Stop();S47J::Set(LState,TEXT("tutorial"),0);S47J::Set(LState,TEXT("jobSeed"),LSeed);
  FS47FreeformSession L(nullptr);L.Begin(LState);
  L.RecordEvidence(TEXT("cattle_ring_d1"),TEXT("Seven head of cattle standing close in a ring, all facing in."));
  const auto* LC=L.CaseFile().Get(Land);
  Check(LC->bOpen&&!L.CaseFile().Get(2)->bOpen&&LC->Leads.Contains(TEXT("cattle_ring_d1"))&&L.CaseStep(Land).Step!=ECaseStep::Closed,TEXT("Land: a record out there opens OUT ON THE LAND, not the visitors' case, and CaseStep has it"));
  L.RecordEvidence(TEXT("door-visit-1"),TEXT("By a door that was tried in the night."));
  Check(L.CaseFile().Get(2)->bOpen&&!L.CaseFile().Get(2)->Leads.Contains(TEXT("cattle_ring_d1")),TEXT("Land: what is the base's still opens the visitors' case"));
  Check(L.CaseSheetHead(Land).StartsWith(TEXT("ASSESSMENT / CLOSES WHEN YOU FILE"))&&!L.CaseSupported(Land)&&!L.PlanCaseTest(Land,FS47FreeformCases::LandNeedle)&&L.FeedbackText().Contains(TEXT("magnetometer")),
   TEXT("Land: the case sheet says it is an assessment and how it closes; one night has nothing behind it; a control waits for its kit"));
  L.TestGiveKit(TEXT("magnetometer"));
  Check(L.PlanCaseTest(Land,FS47FreeformCases::LandNeedle)&&L.PlannedFieldTest(Land)==FS47FreeformCases::LandNeedle&&L.CaseStep(Land).Step==ECaseStep::RunPlan,TEXT("Land: the magnetometer control is planned as field work"));
  // PLAN-CHECK-5 / P3 (s47.case.PointOut): the control is read at the place its plan points out; a reading anywhere else stays a record
  {
   const FString Pointed=S47PointOut::PlaceOf(LC->PlannedJob);
   if(!Pointed.IsEmpty()&&Pointed!=TEXT("windmill"))
   {
    L.RecordEvidence(TEXT("place_windmill_needle"),TEXT("Magnetometer at the windmill on the Baca lease. All steel."));
    Check(!LC->Results[FS47FreeformCases::LandNeedle].bDone&&L.PlannedFieldTest(Land)==FS47FreeformCases::LandNeedle&&L.HasFinding(TEXT("place_windmill_needle"))&&!L.HasFinding(TEXT("case9-test2")),
     TEXT("PLAN-CHECK-5: a magnetometer reading away from the pointed place stays a record and answers nothing"));
   }
   const FString At=Pointed.IsEmpty()?FString(TEXT("windmill")):Pointed;
   L.RecordEvidence(TEXT("place_")+At+TEXT("_needle"),TEXT("Magnetometer at ")+S47PointOut::TitleFor(At)+TEXT(". All steel."));
  }
  Check(LC->Results[FS47FreeformCases::LandNeedle].bDone&&!LC->Results[FS47FreeformCases::LandNeedle].bPresent&&L.PlannedFieldTest(Land)<0&&L.HasFinding(TEXT("case9-test2"))&&L.CaseFile().Remaining(Land)==2,
   TEXT("Land: a magnetometer reading out there is the control's result, set against the survey sheet"));
  L.Field->TestBuiltTripCamera();
  Check(L.PlanCaseTest(Land,FS47FreeformCases::LandCamera),TEXT("Land: with the trip camera built, its control is planned"));
  L.RecordEvidence(TEXT("place_windmill_needle"),TEXT("again"));
  Check(L.PlannedFieldTest(Land)==FS47FreeformCases::LandCamera&&!LC->Results[FS47FreeformCases::LandCamera].bDone,TEXT("Land: a magnetometer reading does not answer the camera's control"));
  // T16-20: a blank roll from a camera that barely stood watch answers nothing; with its cover it is the result as before.
  if(L.TripCamera)
  {
   L.TripCamera->TestCover(600);L.RecordEvidence(TEXT("tripcam_d1"),TEXT("Trip camera at the windmill, read in the morning. The counter has not moved."));
   Check(!LC->Results[FS47FreeformCases::LandCamera].bDone&&L.PlannedFieldTest(Land)==FS47FreeformCases::LandCamera,TEXT("T16-20: a blank roll from a camera that stood watch ten minutes does not answer the land test"));
   L.TripCamera->TestCover(FS47TripCamera::EnoughCover);
  }
  L.RecordEvidence(TEXT("tripcam_d1"),TEXT("Trip camera at the windmill, read in the morning. The counter has not moved."));
  Check(LC->Results[FS47FreeformCases::LandCamera].bDone&&!LC->Results[FS47FreeformCases::LandCamera].bPresent&&L.CaseFile().Excluded(Land,2)&&L.CaseFile().Remaining(Land)==1&&LC->Leads.Contains(TEXT("tripcam_d1"))&&L.CaseStep(Land).Step==ECaseStep::File,
   TEXT("Land: the trip camera's own frames are the result: a quiet night rules out the unaccounted, and it is a field record of the land"));
  Check(L.CaseSupported(Land)&&L.ConcludeCase(Land,0)&&L.CaseStep(Land).Step==ECaseStep::AwaitReply&&L.CaseSheetHead(Land).Contains(TEXT("FILED AS YOUR ASSESSMENT")),TEXT("Land: with a control behind it the assessment is filed, as RECORDS shows a closed case"));
  L.TestAdvance(86400.);L.StepCaseReplies();
  Check(L.HasFinding(TEXT("case9-reply")),TEXT("Land: the reply comes the next morning"));
  // An older save (eight lines) whose visitors' case holds a land record: Continue moves it to the land, with the trip camera record it
  // kept, never a lead before; the visitors' case, opened by it alone, closes; the next Continue finds the same.
  FS47FreeformSession OBase(nullptr);OBase.Begin(LState);
  OBase.RecordEvidence(TEXT("cattle_ring_d1"),TEXT("Cattle in a ring."));OBase.RecordEvidence(TEXT("tripcam_d1"),TEXT("Trip camera, read in the morning."));
  auto OState=OBase.Save();OBase.Stop();
  auto OCases=S47J::Obj(OState,TEXT("cases"));auto OList=S47J::Arr(OCases,TEXT("cases"));
  auto Visitors=S47J::New();S47J::Set(Visitors,TEXT("open"),true);S47J::Set(Visitors,TEXT("openDay"),1);S47J::Set(Visitors,TEXT("leads"),TArray<FString>{TEXT("cattle_ring_d1")});
  if(OList.Num()==FS47FreeformCases::CaseCount){OList[2]=MakeShared<FJsonValueObject>(Visitors);OList.SetNum(Land);OCases->SetArrayField(TEXT("cases"),OList);}
  FS47FreeformSession O(nullptr);O.Begin(S47J::Read(S47J::Write(OState)));
  const auto* OL=O.CaseFile().Get(Land);
  Check(OL&&OL->bOpen&&OL->Leads.Contains(TEXT("cattle_ring_d1"))&&OL->Leads.Contains(TEXT("tripcam_d1"))&&!O.CaseFile().Get(2)->bOpen&&O.CaseFile().FromBeforeLand(),
   TEXT("Land: an older save's land leads move to OUT ON THE LAND on Continue, and the visitors' case, opened by them alone, closes"));
  FS47FreeformSession O2(nullptr);O2.Begin(S47J::Read(S47J::Write(O.Save())));
  Check(OL&&O2.CaseFile().Get(Land)->Leads==OL->Leads&&!O2.CaseFile().FromBeforeLand()&&!O2.CaseFile().Get(2)->bOpen,TEXT("Land: the next Continue finds the same"));
  O.Stop();O2.Stop();L.Stop();
 }
 Case.Stop();
 {
  // CASES-OPS-20261109: CaseStep through the session; a trial case concluded with a test still planned frees its job, which then
  // registers as routine work and records nothing for the closed case. Tom, 13 November: the repeat is withdrawn, never planned, and
  // an older save's repeat job goes on Continue without a word (or, already recorded, is routine work).
  FS47FreeformSession P(nullptr);P.Begin(nullptr);P.Tutorial=0;
  Check(P.CaseStep(0).Step==ECaseStep::Closed&&P.UrgentCase()<0&&!P.HudObjective().Contains(TEXT("\n")),TEXT("CaseStep: no case, no step, and the HUD card has one line (TASKS-TEN change 5)"));
  P.RecordEvidence(TEXT("pulse-review"),TEXT("reviewed"));
  Check(P.CaseStep(0).Step==ECaseStep::ChooseTest&&P.CaseAwaitingChoice()==0&&P.CaseStep(0).Task.Contains(TEXT("choose a test"))&&!P.HudObjective().Contains(TEXT("\n")),TEXT("CaseStep: an opened case asks for a test on its own row, and the HUD card keeps one line (TASKS-TEN change 5)"));
  const int32 Truth=P.CaseFile().Get(0)->Truth;
  const int32 UpBefore=P.CardsUp();
  Check(P.PlanCaseTest(0,1)&&P.CaseStep(0).Step==ECaseStep::RunPlan&&P.CaseAwaitingChoice()<0&&P.Tasks().ContainsByPredicate([](const FS47Task& T){return T.Text.Contains(TEXT(": run job "));}),TEXT("CaseStep: a planned test is run, and the case board's star is off"));
  {
   // TASKS-TEN-20261113 (change 8): a planned case test is never an "unfinished observation": the cards up stay as they were, and the
   // test is the case's own row (WORK, the station's), the ladder's step naming it (a job case test has no dated window: Tom withdrew
   // the repeat's on 13 November; the field controls' windows are FieldWindowWaits')
   P.WorkActivities(nullptr);
   Check(P.CardsUp()==UpBefore&&P.PickRow==P.CaseStep(0).Task&&P.CaseStep(0).Task.Contains(TEXT(": run job ")),
    TEXT("TASKS-TEN (change 8): a planned case test is not counted among the cards up; it is named on its own row, and the ladder's step is that row"));
  }
  auto St=P.Save();const auto List=S47J::Arr(S47J::Obj(St,TEXT("cases")),TEXT("cases"));
  TArray<TSharedPtr<FJsonValue>> Kept;
  // (tests 1 and 3 kept: the third is the withdrawn repeat, an older save's result, still evidence)
  for(int32 T=0;T<FS47FreeformCases::TestCount;++T){auto Y=S47J::New();if(T!=1){S47J::Set(Y,TEXT("done"),true);S47J::Set(Y,TEXT("present"),FS47FreeformCases::PresentFor(0,Truth,T));S47J::Set(Y,TEXT("day"),1);}Kept.Add(MakeShared<FJsonValueObject>(Y));}
  List[0]->AsObject()->SetArrayField(TEXT("results"),Kept);
  FS47FreeformSession Q(nullptr);Q.Begin(S47J::Read(S47J::Write(St)));Q.Tutorial=0;
  Check(Q.CaseFile().Get(0)->Planned==1&&Q.CaseFile().Remaining(0)==1&&Q.CaseStep(0).Step==ECaseStep::Conclude&&Q.UrgentCase()==0,TEXT("CaseStep: one explanation left is a conclusion to register, first of anything"));
  Check(!Q.PlanCaseTest(0,1)||Q.CaseFile().Get(0)->Planned==1,TEXT("CaseStep: no second plan beside the first"));
  Check(Q.ConcludeCase(0,Truth)&&Q.CaseFile().Get(0)->Planned<0&&Q.Jobs().Last().CaseTest==-1&&Q.Jobs().Last().CaseLine==-1&&Q.CaseStep(0).Step==ECaseStep::AwaitReply,TEXT("Conclusion: a trial case's planned test job goes back to ordinary work"));
  {
   auto& QJ=Q.Work.Last();QJ.Stage=EJobStage::Recorded;QJ.bPrinted=true;Q.Selected=Q.Work.Num()-1;
   Check(Q.RegisterComparison(TEXT("normal"))&&!Q.CaseFile().Get(0)->Results[1].bDone&&Q.CaseFile().Get(0)->bConcluded,TEXT("Conclusion: the freed job registers as routine and records nothing for the closed case"));
  }
  Check(Q.CaseRecordLine(TEXT("case1-test1")).Contains(TEXT("registered"))&&Q.CaseRecordLine(TEXT("case1-conclusion")).StartsWith(TEXT("THE REPEATED INTERVAL: "))&&FS47NightLog::CaseLine(Q.CaseRecordLine(TEXT("case1-conclusion")))&&FS47NightLog::CaseLine(TEXT("Case 1, THE REPEATED INTERVAL: old sheet"))&&!Q.CaseRecordLine(TEXT("case1-test1")).Contains(TEXT("Case 1"))&&Q.CaseRecordLine(TEXT("carrier_saro")).IsEmpty(),TEXT("Case records: one WORK line each for the night log"));
  FS47FreeformSession Wait(nullptr);Wait.Begin(nullptr);Wait.Tutorial=0;Wait.RecordEvidence(TEXT("pulse-review"),TEXT("reviewed"));
  {
   const int32 Before=Wait.Work.Num();
   Check(!Wait.PlanCaseTest(0,2)&&Wait.Work.Num()==Before&&Wait.CaseFile().Get(0)->Planned<0&&Wait.CaseStep(0).Step==ECaseStep::ChooseTest,TEXT("Repeat withdrawn: the repeat test cannot be planned, and the case still asks for a test"));
   // An older save: a repeat planned on a receiver job (as off-source is here, then rewritten to the third test), and a second one
   // already recorded. On Continue the first job and the plan go, the second is routine work; nothing says so.
   Check(Wait.PlanCaseTest(0,1),TEXT("Repeat withdrawn fixture: a receiver test planned"));
   auto RepeatSave=S47J::Read(S47J::Write(Wait.Save()));const FString PlannedId=Wait.CaseFile().Get(0)->PlannedJob;
   {
    const auto CaseList=S47J::Arr(S47J::Obj(RepeatSave,TEXT("cases")),TEXT("cases"));if(CaseList.Num()>0)S47J::Set(CaseList[0]->AsObject(),TEXT("planned"),2);
    TArray<TSharedPtr<FJsonValue>> SavedJobs=S47J::Arr(RepeatSave,TEXT("jobs"));
    for(const auto& V:SavedJobs)if(V&&V->Type==EJson::Object&&S47J::Str(V->AsObject(),TEXT("id"))==PlannedId)
    {
     const auto O=V->AsObject();S47J::Set(O,TEXT("caseTest"),2);
     const auto Copy=S47J::Clone(O);S47J::Set(Copy,TEXT("id"),PlannedId+TEXT("-B"));S47J::Set(Copy,TEXT("stage"),int32(EJobStage::Recorded));S47J::Set(Copy,TEXT("printed"),true);
     if(const auto Card=S47J::Obj(Copy,TEXT("card")))S47J::Set(Card,TEXT("text"),FString(TEXT("CASE TEST / REPEAT IN THE SAME WINDOW\nRecord the pulsar again.\n\nPULSAR ROUTINE")));
     SavedJobs.Add(MakeShared<FJsonValueObject>(Copy));break;
    }
    RepeatSave->SetArrayField(TEXT("jobs"),SavedJobs);
   }
   FS47FreeformSession Gone(nullptr);Gone.Begin(RepeatSave);Gone.Tutorial=0;
   const FJob* Freed=Gone.Jobs().FindByPredicate([&](const FJob& X){return X.Id==PlannedId+TEXT("-B");});
   Check(!Gone.Jobs().ContainsByPredicate([&](const FJob& X){return X.Id==PlannedId;})&&Gone.CaseFile().Get(0)->Planned<0&&Gone.CaseStep(0).Step==ECaseStep::ChooseTest
    &&Freed&&Freed->CaseTest<0&&Freed->CaseLine<0&&Freed->Card.Receiver.Card==TEXT("PULSAR ROUTINE")&&!Gone.FeedbackText().Contains(TEXT("SAME WINDOW"))&&!Gone.FeedbackText().Contains(TEXT("REPEAT TEST"))
    &&!Gone.TonightPlan().Contains(TEXT("SAME WINDOW"))&&!Gone.TonightPlan().Contains(TEXT("REPEAT WINDOW"))&&!Gone.CaseNextLine(0).Contains(TEXT("WINDOW")),TEXT("Repeat withdrawn: an older save's repeat job goes on Continue, a recorded one is routine work, and nothing mentions it"));
   Gone.Stop();
  }
  Wait.RecordEvidence(TEXT("case1-test3"),TEXT("CASE / test"));
  Check(Wait.HasFinding(TEXT("case1-test3"))&&FS47FreeformCases::IsCaseRecord(TEXT("case1-test3")),TEXT("Case records stay findings (for the night log) without a field record"));
  P.Stop();Q.Stop();Wait.Stop();
 }
 {
  // CASETEST-20261109: a spoiled receiver test stops at once and stays planned on the same job (TEST SPOILED on its row), is recorded
  // again from there or can still be cancelled; a relay fitted for the timing swap goes back to the depot; Continue observation takes
  // a case test that can be recorded now over a routine job not yet begun, but never one that waits for its window.
  FS47FreeformSession Sp(nullptr);Sp.Begin(nullptr);Sp.Tutorial=0;Sp.RecordEvidence(TEXT("pulse-review"),TEXT("reviewed"));
  const int32 Routine=Sp.Work.IndexOfByPredicate([](const FJob& X){return X.CaseTest<0&&X.Stage==EJobStage::New;});
  Check(Routine!=INDEX_NONE&&Sp.PlanCaseTest(0,1),TEXT("Continue fixture: a routine job not yet begun, and an off-source case test planned"));
  Sp.Selected=Routine;
  Check(Sp.ContinueJob()==Sp.Work.Num()-1,TEXT("Continue observation: an off-source case test, ready now, comes before a routine job not yet begun"));
  Check(Sp.CancelCaseJob(0)&&Sp.PlanCaseTest(0,0),TEXT("Spoiled test fixture: a generator test planned"));
  const FString SpId=Sp.Work.Last().Id;const int32 SpJobs=Sp.Work.Num();Sp.Selected=Routine;
  Check(Sp.ContinueJob()==Routine,TEXT("Continue observation: a case test whose condition is not met (generator stopped) is not offered first"));
  Sp.Selected=SpJobs-1;
  {auto& SJ=Sp.Work.Last();SJ.Stage=EJobStage::Integrating;SJ.Elapsed=9;SJ.bCaseValid=true;Sp.SpoilCaseTest(SJ,TEXT("the standby generator stopped,"));}
  {
   const auto& SJ=Sp.Work.Last();
   Check(SJ.Id==SpId&&Sp.Work.Num()==SpJobs&&SJ.Stage==EJobStage::Pointed&&SJ.Elapsed==0&&!SJ.bCaseValid&&!SJ.bCaseRecorded&&Sp.CaseFile().Get(0)->Planned==0&&Sp.CaseFile().Get(0)->PlannedJob==SpId
    &&StatusWord(SJ,true)==TEXT("TEST SPOILED")&&Sp.FeedbackText().Contains(TEXT("START RECORDING again"))&&Sp.CaseNextLine(0).Contains(TEXT("TEST SPOILED"))&&Sp.CaseStep(0).Next.Contains(TEXT("AGAIN")),
    TEXT("Spoiled receiver test: the recording stops, the same job stays planned and says TEST SPOILED, take it again"));
  }
  FS47FreeformSession SpAgain(nullptr);SpAgain.Begin(S47J::Read(S47J::Write(Sp.Save())));
  Check(SpAgain.CaseFile().Get(0)->Planned==0&&SpAgain.CaseFile().Get(0)->PlannedJob==SpId&&SpAgain.Jobs().Last().Id==SpId&&!SpAgain.Jobs().Last().bCaseValid,TEXT("Spoiled receiver test: its plan and its TEST SPOILED survive JSON save/Continue"));
  SpAgain.Stop();
  Check(Sp.CancelCaseJob(0)&&Sp.CaseFile().Get(0)->Planned<0&&Sp.Work.Num()==SpJobs-1,TEXT("Spoiled receiver test: still cancellable on the case board, since it is not recording"));
  Sp.RecordEvidence(TEXT("time_disagreement"),TEXT("timing path retained"));
  Check(Sp.CaseFile().Get(1)->bOpen&&Sp.PlanCaseTest(1,0),TEXT("Relay fixture: the timing swap planned"));
  Sp.AddItem(TEXT("relay"),1);const int32 Relays=Sp.InventoryCount(TEXT("relay"));Sp.Selected=Sp.Work.Num()-1;
  {auto& RJ=Sp.Work.Last();Check(Sp.Consume(TEXT("relay")),TEXT("Relay fixture: the spare is fitted as the recording starts"));RJ.Stage=EJobStage::Integrating;Sp.SpoilCaseTest(RJ,TEXT("a test fixture stopped it,"));}
  Check(Sp.InventoryCount(TEXT("relay"))==Relays&&Sp.Work.Last().Stage==EJobStage::Pointed,TEXT("Timing swap: a recording stopped short gives its fitted relay back to the depot"));
  // M3: given back once. A second stop on the stopped job, or a stop of a run already registered, gives nothing more.
  Sp.SpoilCaseTest(Sp.Work.Last(),TEXT("a test fixture stopped it again,"));Sp.UnfitCaseRelay(Sp.Work.Last());
  {auto& RJ=Sp.Work.Last();RJ.Stage=EJobStage::Integrating;RJ.bCaseRecorded=true;Sp.UnfitCaseRelay(RJ);RJ.bCaseRecorded=false;RJ.Stage=EJobStage::Pointed;}
  Check(Sp.InventoryCount(TEXT("relay"))==Relays,TEXT("Timing swap: the fitted relay comes back once, never for a second stop or a run already registered (M3)"));
  // M3: lost time in the middle of the swap gives the relay back once too, and the test stays planned on the same job.
  {auto& RJ=Sp.Work.Last();Check(Sp.Consume(TEXT("relay")),TEXT("Relay fixture: the spare fitted again"));RJ.Stage=EJobStage::Integrating;RJ.Elapsed=5;}
  const FString SwapId=Sp.Work.Last().Id;Sp.TakenAway(600.);Sp.TakenAway(600.);
  Check(Sp.InventoryCount(TEXT("relay"))==Relays&&Sp.Work.Last().Id==SwapId&&Sp.Work.Last().Stage==EJobStage::Pointed&&!Sp.Work.Last().bCaseRecorded&&Sp.CaseFile().Get(1)->Planned==0
   &&Sp.CaseFile().Get(1)->PlannedJob==SwapId&&!Sp.CaseFile().Get(1)->Results[0].bDone,TEXT("Timing swap: lost time mid-recording gives the relay back once, no result, the same job still planned (M3)"));
  Sp.Stop();
 }
 {
  // CASES-OPS-20261109, step 4: the case sheet says NEXT, the kind and ON CLOSE before any choice; a registered test result is printed
  // as a stamped result sheet after the job's papers, kept across a Continue, collected at the printer, and OPS then opens on its case.
  FS47FreeformSession Sh(nullptr);Sh.Begin(nullptr);Sh.Tutorial=0;Sh.RecordEvidence(TEXT("pulse-review"),TEXT("reviewed"));
  const FString Head=Sh.CaseSheetHead(0);
  Check(Sh.CaseNextLine(0).StartsWith(TEXT("NEXT > PLAN A TEST"))&&Head.Contains(TEXT("TRIAL CASE / CLOSES WHEN"))&&Head.Contains(TEXT("ON CLOSE: RECORDS REPLY AT ONCE"))
   &&Head.Contains(TEXT("SOURCE: RETAINED ORIGINAL"))&&Sh.CaseStanding(0,0)==TEXT("STILL POSSIBLE")&&Sh.CaseStanding(0,2)==TEXT("STILL POSSIBLE"),TEXT("Case sheet: NEXT from CaseStep, the kind, how it closes, ON CLOSE and the source, all three explanations still possible"));
  Sh.Cases.Open(FS47FreeformCases::MysteryLine,1,2*3600.);
  Check(Head.Contains(TEXT("ANSWERED AT ONCE")),TEXT("Case sheet: a trial case says it is answered at once"));
  Check(CaseKind(FS47FreeformCases::MysteryLine)==TEXT("ASSESSMENT")&&Sh.CaseSheetHead(FS47FreeformCases::MysteryLine).Contains(TEXT("ASSESSMENT / CLOSES WHEN YOU FILE"))&&Sh.CaseSheetHead(FS47FreeformCases::MysteryLine).Contains(TEXT("ANSWERED NEXT MORNING"))&&Sh.CaseOnClose(FS47FreeformCases::MysteryLine).Contains(TEXT("REPLY 08:00"))&&Sh.CaseNextLine(FS47FreeformCases::MysteryLine).StartsWith(TEXT("NEXT > ")),TEXT("Case sheet: an assessment says so, and that its reply comes at 08:00"));
  Check(Sh.PlanCaseTest(0,1),TEXT("Result sheet fixture: off-source pointing planned"));
  {auto& SJ=Sh.Work.Last();SJ.Stage=EJobStage::Recorded;SJ.bPrinted=true;Sh.Selected=Sh.Work.Num()-1;}
  const FString JobId=Sh.Work.Last().Id;
  Check(Sh.RegisterComparison(TEXT("normal"))&&Sh.CaseFile().Get(0)->Results[1].bDone&&Sh.CaseSheets.Num()==1&&Sh.SheetIndex()==0&&Sh.PrinterHint().Contains(TEXT("result sheet")),TEXT("Result sheet: registering a case test queues one sheet on the printer"));
  const auto& Res=Sh.CaseFile().Get(0)->Results[1];int32 Fell=0;
  for(int32 Cause=0;Cause<FS47FreeformCases::CauseCount;++Cause)Fell+=FS47FreeformCases::PresentFor(0,Cause,1)!=Res.bPresent?1:0;
  const FResultSheet Q0=Sh.CaseSheets[0];
  Check(Q0.Test==1&&Q0.Job==JobId&&(Fell>0?Q0.Stamp==FString::Printf(TEXT("RULED OUT / D%02d"),Q0.Day):Q0.Stamp==TEXT("STILL POSSIBLE"))&&Q0.Page.Contains(TEXT("NEXT > "))&&Q0.Page.Contains(TEXT("RESULT / "))&&Q0.Page.Contains(TEXT("ON CLOSE: "))
   &&(Fell==0||(Q0.Page.Contains(TEXT("<< THIS RESULT"))&&Q0.Page.Contains(TEXT("RULED OUT D")))),TEXT("Result sheet: stamped RULED OUT / Dnn when an explanation fell, STILL POSSIBLE when none did, with NEXT and the fallen row marked"));
  Check(Sh.Objective().Contains(TEXT("RESULT SHEET")),TEXT("Result sheet: the objective sends the player to the printer"));
  FS47FreeformSession ShR(nullptr);ShR.Begin(S47J::Read(S47J::Write(Sh.Save())));
  Check(ShR.CaseSheets.Num()==1&&ShR.CaseSheets[0].Page==Q0.Page&&ShR.CaseSheets[0].Stamp==Q0.Stamp,TEXT("Result sheet: a sheet still on the printer survives Save and Continue unchanged"));
  ShR.Work[0].Stage=EJobStage::Chart;ShR.Work[0].ChartFeed=0;
  Check(ShR.SheetIndex()<0&&ShR.PrinterJobId()==ShR.Work[0].Id,TEXT("Result sheet: a job's paper prints first; the sheet waits behind it"));
  {
   // PLAYTEST-20261115: a sheet the printer has started is not passed by the next test's chart; one job, one sheet, in order.
   ShR.CaseSheets[0].Feed=1.;ShR.Work[0].ChartFeed=PrinterSeconds;
   const bool bOnPlaten=ShR.SheetIndex()==0&&ShR.PrinterHint().Contains(TEXT("result sheet"));
   const bool bHeldBack=!ShR.CollectChart()&&ShR.CaseSheets.Num()==1; // half-fed: neither paper comes off
   ShR.CaseSheets[0].Feed=PrinterSeconds; // (StepPrinter is held without a game: the feed is set as the fixture above does)
   Check(bOnPlaten&&bHeldBack&&ShR.CollectChart()&&ShR.CaseSheets.IsEmpty()&&ShR.PrinterJobId()==ShR.Work[0].Id&&ShR.SheetIndex()<0,TEXT("Result sheet: a started sheet stays ahead of a later job's chart and comes off first, once"));
  }
  Check(!Sh.CollectChart()&&Sh.CaseSheets.Num()==1,TEXT("Result sheet: a sheet not yet printed cannot be collected"));
  Sh.CaseSheets[0].Feed=PrinterSeconds;
  Check(Sh.CollectChart()&&Sh.CaseSheets.IsEmpty()&&Sh.BoardLine==0&&Sh.FreshLine==0&&Sh.FreshTest==1&&Sh.FeedbackText().StartsWith(Q0.Stamp),TEXT("Result sheet: collected at the printer, and the next visit to OPS opens CASE BOARD on its case"));
  // REQUISITION, never debt, in what OPS says (Tom's word for the balance on STATION ACCOUNT).
  FString Said=SopCard().Page+OpsAccountLine(31,12)+QueueLine(0,0,0,0)+QueueLine(0,0,0,1)+QueueLine(3,2,1,0)+Q0.Page;
  for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)Said+=Sh.CaseSheetHead(Line)+Sh.CaseNextLine(Line)+CaseClosesWhen(Line)+Sh.CaseOnClose(Line);
  {auto Was=S47J::New();S47J::Set(Was,TEXT("economyRevision"),1);S47J::Set(Was,TEXT("upgrades"),TArray<double>{0,1,0});FS47FreeformSession E(nullptr);E.Begin(Was);Said+=E.FeedbackText();E.Stop();}
  Check(!Said.Contains(TEXT("DEBT"),ESearchCase::IgnoreCase)&&Said.Contains(TEXT("REQ $12")),TEXT("OPS text says REQUISITION, never DEBT"));
  Check(TerminalStation(3)==TEXT("SARO OPS V4.2  TERM 1  OPR NIGHT")&&TerminalStation(1)==TEXT("SARO RECEIVER V4.2  TERM 3  OPR NIGHT")&&TerminalStation(0).StartsWith(TEXT("SARO ARRAY "))&&TerminalStation(2).StartsWith(TEXT("SARO TRACKING "))&&!TerminalStation(1).Contains(TEXT("REYES"))&&Sh.TerminalDate(8*3600.).Len()==9&&Sh.TerminalDate(8*3600.).Contains(TEXT("-86")),TEXT("OPS header as Story's: SARO OPS V4.2, terminal, a new operator and DD-MON-86"));
  {
   // D81-HEADERS-20261116: every PC its own header: its own name drawn large and its own TERM, the receiver's design on all four
   TSet<FString> Names,Terms;bool bEach=true;
   for(int32 Screen=0;Screen<4;++Screen)
   {
    const FString Name=TerminalName(Screen),Station=TerminalStation(Screen);
    FString Term=Station;bEach&=Term.RemoveFromStart(Name+TEXT(" "))&&Term.StartsWith(TEXT("V4.2  TERM "));
    Names.Add(Name);Terms.Add(Term);
   }
   Check(bEach&&Names.Num()==4&&Terms.Num()==4&&TerminalName(0)==TEXT("SARO ARRAY")&&TerminalName(1)==TEXT("SARO RECEIVER")&&TerminalName(2)==TEXT("SARO TRACKING")&&TerminalName(3)==TEXT("SARO OPS"),
    TEXT("each PC's header has its own title and its own TERM (ARRAY, RECEIVER, TRACKING, OPS)"));
  }
  Sh.Stop();ShR.Stop();
 }
 {
  // LOOP-1-20261109: a bearing slip waits on the printer as a paper of no case, one a day, survives a Continue, and is collected there.
  FS47FreeformSession Sl(nullptr);Sl.Begin(nullptr);Sl.Tutorial=0;
  // D45-20261110: the slip as FS47Places writes it now (plain words, no degree sign), and its row on the list from the bearing it left
  FS47Places::FBearing Fix=FS47Places::StationFix(4,Sl.WorldClock,0,33,-300,-560,1340,.5f,TEXT("mine"));
  const bool bQueued=Sl.QueueBearingSlip(4,FS47Places::SlipLine(Fix),FS47Places::SlipNote(Fix,0))&&!Sl.QueueBearingSlip(4,TEXT("again"),TEXT("again"));
  FS47FreeformSession SlR(nullptr);SlR.Begin(S47J::Read(S47J::Write(Sl.Save())));
  const bool bKept=SlR.CaseSheets.Num()==1&&IsBearingSlip(SlR.CaseSheets[0])&&SlR.CaseSheets[0].Page==Sl.CaseSheets[0].Page;
  bool bAscii=true;for(const TCHAR Ch:Sl.CaseSheets[0].Page)bAscii&=Ch==TEXT('\n')||(Ch>=32&&Ch<127);
  Check(bQueued&&Sl.CaseSheets.Num()==1&&Sl.SheetIndex()==0&&Sl.PrinterHint().Contains(TEXT("bearing slip"))&&bKept&&Sl.CaseSheets[0].Page.Contains(TEXT("GOOD UNTIL NOON"))&&Sl.CaseSheets[0].Page.Contains(TEXT("DIRECTION ONLY"))
   &&Sl.CaseSheets[0].Page.Contains(TEXT("CIRCLED ON YOUR MAP"))&&Sl.CaseSheets[0].Page.Contains(TEXT("A BRANCH IS ONE ARM"))&&bAscii&&!Sl.CaseSheets[0].Page.Contains(TEXT("47"))&&S47Script::LintText(Sl.CaseSheets[0].Page).IsEmpty(),
   TEXT("Bearing slip: queued on the printer once a day, kept over a Continue, in plain words with no degree sign, and no 47 on it"));
  {
   // the bearing's own row on the list (FS47Places::SlipRows), through a save as the game keeps it
   auto Fx=S47J::New();S47J::Set(Fx,TEXT("day"),4);S47J::Set(Fx,TEXT("az"),Fix.Az);S47J::Set(Fx,TEXT("spread"),Fix.Spread);S47J::Set(Fx,TEXT("target"),Fix.Target);
   S47J::Set(Fx,TEXT("clock"),Fix.Clock);S47J::Set(Fx,TEXT("until"),Fix.Until);S47J::Set(Fx,TEXT("to"),TArray<double>{Fix.ToX,Fix.ToZ});S47J::Set(Fx,TEXT("ring"),TArray<double>{Fix.RingX,Fix.RingZ,Fix.RingR});
   auto Pl=S47J::New();TArray<TSharedPtr<FJsonValue>> One;One.Add(MakeShared<FJsonValueObject>(Fx));Pl->SetArrayField(TEXT("fixes"),One);
   if(Sl.Places)Sl.Places->Begin(Pl);
   const TArray<FS47Task> Listed=Sl.Tasks();
   Check(Fix.bRing&&Sl.Places&&Listed.ContainsByPredicate([](const FS47Task& Tk){return Tk.Text.StartsWith(TEXT("BEARING SLIP / New circle on your map, "))&&Tk.Text.EndsWith(TEXT("Drive out and look before noon."))&&!Tk.bDone;}),
    TEXT("Bearing slip: a live slip is on the task list, and so on NOW: a new circle on the map, look before noon"));
  }
  Sl.CaseSheets[0].Feed=PrinterSeconds;
  Check(Sl.CollectChart()&&Sl.CaseSheets.IsEmpty()&&Sl.BoardLine<0&&Sl.FeedbackText().StartsWith(TEXT("BEARING SLIP"))&&Sl.FeedbackText().Contains(TEXT("before noon")),TEXT("Bearing slip: collected at the printer like a result sheet, with no case board to open on"));
  {
   // R8D-20261117 (first-hour critic 4): day one with cards up and the slip live, the card says both in order (set up so that nothing
   // else on the ladder comes first: no telex, no pin, every card a day-one card waiting)
   Sl.TelexSheets.Empty();Sl.DayNumber=1;Sl.PinKey.Reset();Sl.PinText.Reset();Sl.bPinLive=false;
   for(FJob& J:Sl.Work){J.Stage=EJobStage::New;J.bDuplicateRejected=false;J.CaseTest=-1;J.Day=1;}
   FString SlipCard;const FString SlipFull=Sl.WorkActivities(&SlipCard);
   const int32 Up=Sl.CardsUp();
   const bool bReach=Sl.Places&&Up>0&&Sl.TelexLine().IsEmpty()&&!Sl.Places->SlipDue(Sl.WorldClock).IsEmpty();
   const FString Want=FString::Printf(TEXT("OPS // %d CARD%s, THEN THE SLIP'S CIRCLE (BEFORE NOON)."),Up,Up==1?TEXT(""):TEXT("S"));
   Sl.PinKey=TEXT("cards");Sl.bPinLive=true;FString PinFull,PinShort;const bool bPinned=Sl.PinnedStep(PinFull,PinShort);
   Sl.PinKey.Reset();Sl.bPinLive=false;
   Check(bReach&&Sl.Places->SlipDue(Sl.WorldClock)==TEXT("before noon")&&SlipCard==Want&&!SlipFull.Contains(TEXT("EARLIER WORK"))&&bPinned&&PinShort==Want&&PinFull==SlipFull,
    TEXT("R8D 4: on day one the desk's cards and the live slip are one ordered line on the card, cards first"));
  }
  Sl.Stop();SlR.Stop();
 }
 {
  // Tom, 9 November: RETAIN at the reel deck keeps the comparison and opens no case, even with the event's own record after it; a
  // Continue in between keeps it so; registering it at OPS opens THE REPEATED INTERVAL and says CASE OPENED, its SOURCE line from
  // the original's own clock. An older save whose case is already open goes on as before.
  FS47FreeformSession Fc(nullptr);Fc.Begin(nullptr);Fc.Tutorial=0;Fc.WorldClock=22*3600.;
  const int32 FcI=Fc.Work.IndexOfByPredicate([](const FJob& X){return X.Source==1&&X.CaseTest<0;});
  Check(FcI!=INDEX_NONE,TEXT("First case fixture: a pulsar job on the first day"));
  if(FcI!=INDEX_NONE)
  {
   Fc.Selected=FcI;
   {
    // GAMEPLAY-LOOP-01: the take heard once at the reel deck; no control, no marks set by hand
    FJob& FcJ=Fc.Work[FcI];FcJ.Stage=EJobStage::Recorded;FcJ.bPrinted=true;FcJ.bAnomaly=true;FcJ.bControl=false;FcJ.ControlAt=0;
    FcJ.OriginalCovered=18;FcJ.ControlCovered=0;FcJ.ReferenceClock=21.5*3600.;
   }
   const auto Before=Fc.Save();
   const bool bRetained=Fc.AudioAction(TEXT("confirm"));
   Fc.RecordEvidence(TEXT("extra_pulse"),TEXT("An extra pulse group survives a separate receiver check. The source is unresolved.")); // the event's own, as the Director keeps it
   // REEL-DIRECT-20261114: RETAIN at the reel deck registers the plain anomaly, and the registration opens the case as it did at OPS
   Check(bRetained&&Fc.Work[FcI].bAudioReviewed&&Fc.HasFinding(TEXT("pulse-review"))&&Fc.Work[FcI].Stage==EJobStage::Registered&&Fc.CaseFile().Get(0)->bOpen&&Fc.CaseStep(0).Step==ECaseStep::ChooseTest
    &&Fc.FeedbackText().StartsWith(TEXT("CASE OPENED: THE REPEATED INTERVAL"))&&Fc.CaseFile().Get(0)->RefDay==1&&FMath::IsNearlyEqual(Fc.CaseFile().Get(0)->RefClock,21.5*3600.),
    TEXT("First case: RETAIN at the reel deck registers the take, opens the case, says CASE OPENED, and keeps the original's clock for its SOURCE line"));
   const auto Between=S47J::Read(S47J::Write(Fc.Save()));
   FS47FreeformSession Fc2(nullptr);Fc2.Begin(Between);Fc2.Tutorial=0;Fc2.Selected=FcI;
   Check(Fc2.CaseFile().Get(0)->bOpen&&Fc2.Work[FcI].Stage==EJobStage::Registered&&!Fc2.RegisterComparison(TEXT("unresolved")),TEXT("First case: Continue keeps it registered with the case open; nothing more to register"));
   // An older save: the take retained on the deck (as before 14 Nov), the case opened at RETAIN, the comparison not registered yet;
   // RETAIN again on the deck registers it.
   auto Older=S47J::Read(S47J::Write(Before));
   {const auto List=S47J::Arr(S47J::Obj(Older,TEXT("cases")),TEXT("cases"));if(List.Num()>0){auto O0=List[0]->AsObject();S47J::Set(O0,TEXT("open"),true);S47J::Set(O0,TEXT("openDay"),1);S47J::Set(O0,TEXT("openClock"),21.75*3600.);}}
   FS47FreeformSession Fc3(nullptr);Fc3.Begin(Older);Fc3.Tutorial=0;Fc3.Selected=FcI;Fc3.Work[FcI].bAudioReviewed=true;
   Check(Fc3.CaseFile().Get(0)->bOpen&&Fc3.AudioAction(TEXT("confirm"))&&Fc3.Work[FcI].Stage==EJobStage::Registered&&Fc3.CaseFile().Get(0)->bOpen&&Fc3.CaseFile().Get(0)->OpenDay==1&&!Fc3.FeedbackText().Contains(TEXT("CASE OPENED")),TEXT("First case: an older save with the case open at RETAIN goes on as before"));
   Fc2.Stop();Fc3.Stop();
  }
  Fc.Stop();
 }
 {
  FS47FreeformSession Trial(nullptr);Trial.Begin(nullptr);Trial.Tutorial=0;
  constexpr int32 Line=0;
  const FString DocId=TEXT("freeform-case1-records");
  Trial.Cases.Open(Line,1,22*3600.);
  const int32 Cause=Trial.Cases.Get(Line)->Truth;
  for(int32 Test=0;Test<FS47FreeformCases::TestCount&&Trial.Cases.Remaining(Line)>1;++Test)
  {
   if(!Trial.Cases.Plan(Line,Test,TEXT("trial-telex")))continue;
   bool bFirst=false;
   Trial.Cases.Record(Line,Test,1,true,FS47FreeformCases::PresentFor(Line,Cause,Test),bFirst);
  }
  Check(Trial.ConcludeCase(Line,Cause)&&Trial.OnTelex(DocId)&&!Trial.InTelexTray(DocId)
   &&Trial.CaseStep(Line).Step==ECaseStep::AwaitReply,
   TEXT("Trial conclusion: the records reply waits on the physical telex and is the case's next step"));
  FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(Trial.Save())));
  if(!Back.TelexSheets.IsEmpty())Back.TelexSheets[0].Feed=TelexSeconds;
  Check(Back.OnTelex(DocId)&&Back.TearOffTelex()&&Back.InTelexTray(DocId)
   &&Back.CaseStep(Line).Step==ECaseStep::Closed&&!Back.ConcludeCase(Line,Cause),
   TEXT("Trial conclusion: Continue preserves the reply and tear-off closes the case without reprinting it"));
  Trial.Stop();Back.Stop();
 }
 {
  // TELEX-20261109: a filed case's morning reply prints on the telex and is no paper until it is torn off there: not in the tray, the
  // case's step, the HUD's second line, TONIGHT'S PLAN and the machine say so; it survives a Continue on the machine; torn off it is a
  // document (into the notebook with a running game) and lies in the OPS tray, also after a Continue.
  const int32 ML=FS47FreeformCases::MysteryLine;
  FS47FreeformSession X(nullptr);X.Begin(nullptr);X.Tutorial=0;
  X.RecordEvidence(TEXT("carrier_saro"),X.CaseFile().ClueText(ML,0));
  int32 Filed=0;for(int32 Cause=0;Cause<FS47FreeformCases::CauseCount;++Cause)if(!X.CaseFile().Excluded(ML,Cause)){Filed=Cause;break;}
  Check(X.ConcludeCase(ML,Filed),TEXT("Telex fixture: an assessment filed on a trace"));
  X.TestAdvance(86400.);X.StepCaseReplies();
  const FString Doc=FString::Printf(TEXT("freeform-case%d-reply"),ML+1);
  Check(X.HasFinding(FString::Printf(TEXT("case%d-reply"),ML+1))&&X.CaseFile().Get(ML)->bReplied&&X.OnTelex(Doc)&&!X.InTelexTray(Doc)&&X.TelexTray().IsEmpty()&&!X.TelexReady()&&!X.TearOffTelex(),
   TEXT("Telex: the morning reply comes in on the telex, not straight into the tray, and cannot be torn off while it prints"));
  const FCaseStep XS=X.CaseStep(ML);
  Check(XS.Step==ECaseStep::AwaitReply&&XS.Task.Contains(TEXT("tear off the reply at the telex"))&&X.CaseNextLine(ML).Contains(TEXT("TEAR IT OFF AT THE TELEX"))&&X.AvailableActivities().StartsWith(TEXT("TELEX (control room): A reply is waiting"))
   &&X.TonightPlan().StartsWith(TEXT("TELEX / A REPLY IS WAITING"))&&X.Label(TEXT("telex"))==TEXT("The telex is printing"),TEXT("Telex: CaseStep, the HUD's one line (paper waiting, blocking now: TASKS-TEN change 5), TONIGHT'S PLAN and the machine say a reply is waiting there"));
  if(!X.AvailableActivities().StartsWith(TEXT("TELEX (control room): A reply is waiting")))UE_LOG(LogTemp,Warning,TEXT("S47: telex self-test: the next step reads %s"),*X.AvailableActivities());
  FS47FreeformSession Y(nullptr);Y.Begin(S47J::Read(S47J::Write(X.Save())));Y.Tutorial=0;
  Check(Y.OnTelex(Doc)&&Y.TelexQueue().Num()==1&&Y.TelexQueue()[0].Page==X.TelexQueue()[0].Page&&!Y.InTelexTray(Doc)&&Y.CaseStep(ML).Step==ECaseStep::AwaitReply,TEXT("Telex: a paper on the machine survives Save and Continue, still not in the tray"));
  Y.TelexSheets[0].Feed=TelexSeconds;
  FS47Doc Torn;
  Check(Y.TelexReady()&&Y.Label(TEXT("telex"))==TEXT("Tear off the telex")&&Y.TearOffTelex(&Torn)&&Torn.Id==Doc&&Torn.Kind==TEXT("telex")&&Torn.Page==X.TelexQueue()[0].Page&&!Y.OnTelex(Doc)&&Y.InTelexTray(Doc)
   &&Y.TelexLine().IsEmpty()&&!Y.AvailableActivities().StartsWith(TEXT("TELEX"))&&Y.CaseStep(ML).Step==ECaseStep::Closed,TEXT("Telex: torn off, the reply is a document for the notebook and lies in the OPS tray; the case has nothing left"));
  FS47FreeformSession Z(nullptr);Z.Begin(S47J::Read(S47J::Write(Y.Save())));
  Check(Z.InTelexTray(Doc)&&Z.TelexQueue().IsEmpty()&&Z.TelexTray().Last().Page==Torn.Page,TEXT("Telex: the torn-off paper is still in the tray after Continue"));
  Check(Z.QueueTelex(TEXT("telex-selftest-1"),TEXT("Test"),TEXT("TELEX"),TEXT("PAGE"))&&!Z.QueueTelex(TEXT("telex-selftest-1"),TEXT("Test"),TEXT("TELEX"),TEXT("PAGE"))&&!Z.QueueTelex(Doc,TEXT("Test"),TEXT("TELEX"),TEXT("PAGE")),
   TEXT("Telex: a paper prints once, and one already torn off is not printed again"));
  {FS47FreeformSession TxOld(nullptr);TxOld.Begin(S47J::Read(TEXT("{\"v\":1}")));Check(TxOld.TelexQueue().IsEmpty()&&TxOld.TelexTray().IsEmpty()&&!TxOld.Save()->HasField(TEXT("telex")),TEXT("Telex: an older save has nothing on the machine and writes nothing"));TxOld.Stop();}
  X.Stop();Y.Stop();Z.Stop();
 }
 {
  // The first pulsar has the extra ticks; nothing else does by this rule; an older save with one recorded is left alone.
  FS47FreeformSession Pulse(nullptr);Pulse.Begin(nullptr);Pulse.TestFirstPulse();Pulse.Tutorial=0;
  auto& First=Pulse.Work[1];
  Check(First.Source==1&&First.Slot==1&&Pulse.FirstPulseDue(First)&&!Pulse.FirstPulseDue(Pulse.Work[0]),TEXT("Discrepancy: the first pulsar recording is the one that has it"));
  First.Stage=EJobStage::Recorded;Pulse.AddDay(2);
  const auto* Later=Pulse.Work.FindByPredicate([](const FJob& J){return J.Day==2&&J.Source==1;});
  Check(Later&&!Pulse.FirstPulseDue(*Later),TEXT("Discrepancy: never a second time by this rule, nor in a save that has recorded one"));
  FS47FreeformSession Dev(nullptr);Dev.Begin(nullptr);Dev.Tutorial=0;Check(!Dev.FirstPulseDue(Dev.Work[1]),TEXT("Discrepancy: developer fixtures keep their own"));
  Pulse.Stop();Dev.Stop();
 }
 {
  FS47FreeformSession Follow(nullptr);Follow.Begin(nullptr);Follow.Tutorial=0;Follow.AddDay(2);
  const int32 Next=Follow.Work.IndexOfByPredicate([](const FJob& J){return J.Day==2&&J.Source==1&&J.Slot==1;});
  if(Next!=INDEX_NONE)
  {
   FString Phen;bool bOut=false;
   Check(!Follow.TakeAnomalous(Follow.Work[Next],Phen,bOut),TEXT("Clock follow-up: a new operator can take routine cards without an early forced clock mismatch"));
   Follow.Cases.Open(0,1,22*3600.);
   const int32 Cause=Follow.Cases.Get(0)->Truth;
   for(int32 Test:{0,1})if(Follow.Cases.Plan(0,Test,TEXT("clock-followup")))
   {bool bFirst=false;Follow.Cases.Record(0,Test,1,true,FS47FreeformCases::PresentFor(0,Cause,Test),bFirst);}
   Check(Follow.ConcludeCase(0,Cause)&&Follow.TakeAnomalous(Follow.Work[Next],Phen,bOut)&&Phen==TEXT("time_disagreement")&&!bOut,
    TEXT("Clock follow-up: the next ordinary pulsar observation after the first conclusion records an instrument mismatch"));
   Follow.SetAnomaly(true);Follow.SetPhenomenon(TEXT("wrong_source"));
   Check(Follow.TakeAnomalous(Follow.Work[Next],Phen,bOut)&&Phen==TEXT("wrong_source"),TEXT("Clock follow-up: an active instrument event keeps its own observation"));
   Follow.SetAnomaly(false);Follow.SetPhenomenon(FString());
   Follow.Work[Next].Stage=EJobStage::Pointed;Follow.DecideTake(Follow.Work[Next]);
   FS47FreeformSession Restored(nullptr);Restored.Begin(S47J::Read(S47J::Write(Follow.Save())));
   Check(Restored.Work.IsValidIndex(Next)&&Restored.DecidedTake(Restored.Work[Next],Phen,bOut)&&Phen==TEXT("time_disagreement"),
    TEXT("Clock follow-up: Continue preserves the chosen timing observation"));
   Restored.Stop();
   const int32 InitialTrust=Follow.SheriffTrust();
   Follow.RecordEvidence(TEXT("time_disagreement"),TEXT("retained independent clock comparison"));
   const auto* ClockCase=Follow.Cases.Get(1);
   const int32 ClockCause=ClockCase->Truth;
   for(int32 Test=0;Test<3&&Follow.Cases.Remaining(1)>1;++Test)if(Follow.Cases.Plan(1,Test,TEXT("independent-control")))
   {bool bFirst=false;Follow.Cases.Record(1,Test,2,true,FS47FreeformCases::PresentFor(1,ClockCause,Test),bFirst);}
   Check(!Follow.TakeAnomalous(Follow.Work[Next],Phen,bOut)&&Follow.ConcludeCase(1,ClockCause)
    &&Follow.OnTelex(TEXT("freeform-case2-records"))&&Follow.SheriffTrust()==InitialTrust+1,
    TEXT("Clock follow-up: the supported answer prints once and contributes to county patrol trust"));
  }
  else Check(false,TEXT("Clock follow-up: day two has its standard evening pulsar card"));
  Follow.Stop();
 }
 {
  // LOOP-ANOMALY-ANY-CARD-20261113 (→ M7): before day 15 only the pulsar's card carries the out-there take; from day 15 the day's carrier
  // by the seed (the pulsar or the third card, never the pointing cross), the other once the carrier is past without it; one a night.
  bool bEarly=true,bSame=true,bBoth1=false,bBoth2=false;
  for(int32 Sd=1;Sd<=200;++Sd)for(int32 Day=1;Day<=40;++Day)
  {
   const int32 C=OddCarrier(Sd,Day);bSame&=C==OddCarrier(Sd,Day)&&(C==1||C==2);
   if(Day<AnyCardFrom)bEarly&=C==1;else{bBoth1|=C==1;bBoth2|=C==2;}
  }
  Check(bEarly&&bSame&&bBoth1&&bBoth2&&AnyCardFrom==15,TEXT("LOOP-ANOMALY-ANY-CARD: the carrier is the pulsar before day 15, then the pulsar or the third card by the seed and day, the same every time"));
  FS47FreeformSession Odd(nullptr);Odd.Begin(nullptr);Odd.AddDay(14);Odd.AddDay(15);
  const auto Find=[&Odd](int32 Day,int32 Slot){return Odd.Work.IndexOfByPredicate([Day,Slot](const FJob& X){return X.Day==Day&&X.Slot==Slot&&X.bGenerated&&X.CaseTest<0;});};
  const int32 E0=Find(14,0),E1=Find(14,1),E2=Find(14,2),L0=Find(15,0),L1=Find(15,1),L2=Find(15,2);
  if(E0<0||E1<0||E2<0||L0<0||L1<0||L2<0)Check(false,TEXT("LOOP-ANOMALY-ANY-CARD: days 14 and 15 have their three cards"));
  else
  {
   Odd.Work[E2].Source=Odd.Work[L2].Source=2; // (the plain rule, with hydrogen drift: a Virgo A card moves the take, LOOP-LEDGER-20261120, tested below)
   const int32 Carrier=OddCarrier(Odd.JobSeed,15),Other=Carrier==1?2:1;const int32 LC=Carrier==1?L1:L2,LO=Carrier==1?L2:L1;
   const bool bDay14=!Odd.OddCarries(Odd.Work[E0])&&Odd.OddCarries(Odd.Work[E1])&&!Odd.OddCarries(Odd.Work[E2]);
   const bool bFirst=Odd.OddCarries(Odd.Work[LC])&&!Odd.OddCarries(Odd.Work[LO])&&!Odd.OddCarries(Odd.Work[L0]);
   // the carrier's card worked plainly: the other may take it now
   Odd.Work[LC].Stage=EJobStage::Filed;Odd.Work[LC].bAnomaly=false;
   const bool bThen=Odd.OddCarries(Odd.Work[LO])&&!Odd.OddCarries(Odd.Work[L0]);
   // one a night: a take tonight already odd from what is out there (recorded tonight, or decided while pointed) shuts every other card
   Odd.Work[LC].bAnomaly=true;Odd.Work[LC].ReferenceClock=FMath::Max(1.,Odd.Clock());
   const bool bShutRecorded=!Odd.OddCarries(Odd.Work[LO]);
   Odd.Work[LC].bAnomaly=false;Odd.Work[LC].Stage=EJobStage::Pointed;Odd.Work[LC].TakeDecided=1;Odd.Work[LC].bTakeOut=true;
   const bool bShutDecided=!Odd.OddCarries(Odd.Work[LO])&&Odd.OddCarries(Odd.Work[LC]);
   Check(bDay14&&bFirst&&bThen&&bShutRecorded&&bShutDecided&&Other!=Carrier,
    TEXT("LOOP-ANOMALY-ANY-CARD: day 14 only card 2; day 15 the seed's carrier first, the other once it is past plainly, never card 1, and at most one a night"));
  }
  Odd.Stop();
 }
 {
  // DAY-WORK-20261124 (s47.jobs.DayWork): from day 2 the first two cards open by day, each when its source is up and clear of the Sun,
  // the night watch as before; same cards (the cards' own figures and pay are untouched: only the hour each opens)
  FSwitchScope DayHours(TEXT("s47.jobs.DayWork"),1);
  FS47FreeformSession DayRun(nullptr);DayRun.Begin(nullptr);DayRun.TestAdvance(86400);
  TArray<const FJob*> D2;for(const FJob& J:DayRun.Work)if(J.Day==2)D2.Add(&J);
  bool bDay=D2.Num()==3;
  if(bDay)
  {
   const double Up0=EveningUp(*D2[0]),Up1=EveningUp(*D2[1]),Up2=EveningUp(*D2[2]);
   bDay=Up0>=FS47FreeformJobs::DayTarget(0)&&Up0<EveningOpens&&Up1>=FS47FreeformJobs::DayTarget(1)&&Up1<EveningOpens&&NightWatch(*D2[2])&&Up2>=25*3600.&&Up2<=25*3600.+45*60.
    &&FS47FreeformJobs::SourceUp(D2[0]->Source,2,Up0)&&FS47FreeformJobs::SourceUp(D2[1]->Source,2,Up1)&&!FS47FreeformJobs::SourceUp(D2[0]->Source,2,Up0-5*60.)
    &&EveningShut(*D2[0])==EveningCloses&&D2[0]->Card.SuggestedClock>=18*3600.&&FS47FreeformJobs::Valid(D2[0]->Card)
    // the card shows SUGGESTED half an hour after it opens, the same on the card, after a Continue and in the binder's hour; the night watch's own
    &&FS47FreeformJobs::ShownSuggested(D2[0]->Card)==Up0+FS47FreeformJobs::OpenLead&&D2[0]->Card.Receiver.Card.Contains(TEXT("SUGGESTED ")+FS47FreeformCases::Clock(Up0+FS47FreeformJobs::OpenLead))
    &&FS47FreeformJobs::ShownSuggested(D2[2]->Card)==D2[2]->Card.SuggestedClock
    &&FS47FreeformJobs::Restamp(TEXT("X\nSUGGESTED 19:00 / FULL PAY"),16.5*3600.)==TEXT("X\nSUGGESTED 16:30 / FULL PAY")&&FS47FreeformJobs::Restamp(TEXT("NO HOUR"),3600.)==TEXT("NO HOUR");
   {
    FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(DayRun.Save())));
    const FJob* Again=Back.Work.FindByPredicate([&](const FJob& X){return X.Id==D2[0]->Id;});
    bDay&=Again&&Again->Card.Receiver.Card==D2[0]->Card.Receiver.Card;
    {FSwitchScope Off(TEXT("s47.jobs.DayWork"),0);FS47FreeformSession DwOld(nullptr);DwOld.Begin(S47J::Read(S47J::Write(DayRun.Save())));
     const FJob* Was=DwOld.Work.FindByPredicate([&](const FJob& X){return X.Id==D2[0]->Id;});
     bDay&=Was&&Was->Card.Receiver.Card.Contains(TEXT("SUGGESTED ")+FS47FreeformCases::Clock(D2[0]->Card.SuggestedClock))&&EveningUp(*Was)>=EveningOpens;DwOld.Stop();}
    Back.Stop();
   }
   DayRun.TestAdvance(FMath::Max(0.,86400.+Up1+60.-DayRun.Clock()));
   bDay&=!DayRun.EveningGated(*D2[1])&&DayRun.EveningGated(*D2[2])&&DayRun.GateWord(*D2[2]).StartsWith(TEXT("OPENS 01:"));
  }
  // over the month every day's early cards open by day and never with the source within ten degrees of the Sun; a run with no
  // catalogue place (the hydrogen strip) and the night card keep the old hour
  bool bMonth=true;double DwAz=0,DwEl=0,DwSun=0;
  for(int32 Day=2;Day<=31;++Day)for(int32 Slot=0;Slot<2;++Slot)
  {
   const double Up=FS47FreeformJobs::DayWorkUp(Day,Slot,Slot,EveningOpens);
   bMonth&=Up>=FS47FreeformJobs::DayTarget(Slot)&&Up<EveningOpens&&FS47FreeformJobs::SourceSky(Slot,Day,Up,DwAz,DwEl,DwSun)&&DwEl>=FS47SkyAcquire::ElMin&&DwSun>=FS47FreeformJobs::SunClear;
  }
  bMonth&=FS47FreeformJobs::DayWorkUp(5,2,3,26*3600.)<0&&FS47FreeformJobs::DayWorkUp(5,0,2,EveningOpens)<0&&FS47FreeformJobs::DayWorkUp(1,0,0,EveningOpens)<0;
  Check(bDay&&bMonth,TEXT("DAY-WORK: from day two the first two cards open by day when their source is up (18 degrees, clear of the Sun), before 19:00, the night watch after midnight as before; same cards"));
  DayRun.Stop();
 }
 {
  // LOOP-CAREFUL-PAYS-20261113 (→ M3, M2): tight marks are close round the ticks; a loose pair still covers them but is not tight.
  Check(MarksTight(9.,13.)&&MarksTight(9.3,12.6)&&MarksTight(8.9,13.2)&&!MarksTight(8.,13.5)&&!MarksTight(9.5,13.)&&!MarksTight(-1,-1)&&MarkCoversTicks(8.,13.5),
   TEXT("LOOP-CAREFUL-PAYS: marks are tight with at most a second to spare round the extra ticks; looser marks still pass RETAIN"));
 }
 {
  // The evening's cards, from the planner's own rules, for every source and slot.
  FSwitchScope OldHours(TEXT("s47.jobs.DayWork"),0); // DAY-WORK-20261124: the evening hours as they were (the day's own checks below)
  FS47FreeformSession Eve(nullptr);Eve.Begin(nullptr);Eve.TestAdvance(86400);
  TArray<const FJob*> Day2;for(const FJob& J:Eve.Work)if(J.Day==2)Day2.Add(&J);
  // LOOP-NIGHT-WATCH-20261113: the two early cards come up at 19:00 and about 19:30, the night watch between 01:15 and 01:45 (shift clock)
  bool bAll=Day2.Num()==3,bRange=Day2.Num()==3;
  for(const auto* J:Day2)bAll&=Eve.EveningGated(*J);
  if(bRange)bRange=EveningUp(*Day2[0])==EveningOpens&&EveningUp(*Day2[1])>=19*3600.+20*60.&&EveningUp(*Day2[1])<=19*3600.+40*60.&&!NightWatch(*Day2[0])&&!NightWatch(*Day2[1])
   &&NightWatch(*Day2[2])&&EveningUp(*Day2[2])>=25*3600.+15*60.&&EveningUp(*Day2[2])<=25*3600.+45*60.&&EveningShut(*Day2[2])==NightWatchCloses&&EveningShut(*Day2[0])==EveningCloses;
  Check(bAll&&bRange,TEXT("Day: from day two all three cards wait; the first is up at 19:00, the second between 19:20 and 19:40, the night watch between 01:15 and 01:45 after midnight (LOOP-NIGHT-WATCH)"));
  Check(!Eve.EveningGated(Eve.Work[0]),TEXT("Day: the first day's own cards are not held back"));
  double UpAt=0;const FJob* Soonest=Eve.NextEveningCard(UpAt);
  Check(Soonest&&UpAt==86400+EveningUp(*Soonest)&&UpAt>Eve.Clock(),TEXT("Day: OPS can name the soonest source and when"));
  Eve.TestAdvance(FMath::Fmod(86400.*2+22*3600.-Eve.Clock(),86400.));
  Check(!Eve.EveningGated(*Day2[0])&&!Eve.EveningGated(*Day2[1])&&Eve.EveningGated(*Day2[2]),TEXT("Day: at ten in the evening the two early sources are up, the night watch not yet"));
  {
   // TASKS-TEN-20261113 (change 4): one count everywhere: the cards up now, the night watch not among them
   int32 DayOne=0;for(const FJob& J:Eve.Work)DayOne+=J.Day==1&&J.Stage!=EJobStage::Filed&&!J.bDuplicateRejected&&J.CaseTest<0?1:0;
   FString UpCard;Eve.WorkActivities(&UpCard);
   Check(Eve.CardsUp()==2+DayOne&&UpCard.StartsWith(FString::Printf(TEXT("OPS // %d JOB CARD"),Eve.CardsUp()))&&Eve.PickRow==TEXT("cards"),
    TEXT("TASKS-TEN (change 4): at ten the cards up are counted once (CardsUp, the HUD, the map's OPS), the night watch not up is not counted"));
   // D69-20261113: with paid cards up, Dr. Ward's unread letter does not lead the HUD (it waits with the deadlines)
   Check(Eve.CardsUp()>0&&Eve.StepAheadOfLetter(),TEXT("TASKS-TEN (D69): a paid card up is a step ahead of Dr. Ward's unread letter (blocking > window > paid card > night's cards > deadline with the letter > free time)"));
  }
  {
   double WatchAt=0;const FJob* Next=Eve.NextEveningCard(WatchAt);
   Check(Next==Day2[2]&&WatchAt==86400.+EveningUp(*Day2[2])&&FS47FreeformSession::NightOf(WatchAt)==2,TEXT("Day: at ten OPS names the night watch, after midnight on shift day 2"));
  }
  Eve.TestAdvance(2*3600.);
  Check(Eve.EveningGated(*Day2[0]),TEXT("Day: a card not begun by half past eleven waits for the next evening"));
  {
   // WHY-GREY-20261115 (Tom, d74 note 31: POINT ARRAY grey at 03:27 with only «in view from 19:00»): at midnight the first card's window
   // has shut. POINT ARRAY's grey key says so, when it opens and what to work now, on the glass's own reason line; the job table, the
   // orange box (EveningLine) and its NEXT line say it shut; the night watch not up yet says when it opens. Another grey key (the
   // receiver's, OPS's photograph registration away from the desk) has its reason as well, and a key that works shows none.
   const int32 Was=Eve.Selected;Eve.Selected=int32(Day2[0]-Eve.Work.GetData());
   const FString Why=Eve.PointWhy(),Line=Eve.EveningLine(*Day2[0]);
   const S47Kit::FW Grey=S47FreeformTerminal::Big(FString(TEXT("POINT ARRAY")),nullptr,1,false,TAttribute<FString>::CreateLambda([&Eve]{return Eve.PointWhy();}));
   const S47Kit::FW Lit=S47FreeformTerminal::Big(FString(TEXT("POINT ARRAY")),nullptr,1,true,TAttribute<FString>::CreateLambda([&Eve]{return Eve.PointWhy();}));
   Check(Eve.WindowShut(*Day2[0])&&Why.StartsWith(TEXT("WINDOW CLOSED AT 23:30 / NEXT EVENING FROM 19:00. WORK NOW: "))&&S47Kit::WhyShown(Grey)==Why&&S47Kit::WhyShown(Lit).IsEmpty()
    &&Eve.GateWord(*Day2[0])==TEXT("CLOSED / NEXT EVENING")&&!Eve.WindowShut(*Day2[2])&&Eve.GateWord(*Day2[2]).StartsWith(TEXT("OPENS 01:"))
    &&Line.Contains(TEXT(" CLOSED AT 23:30. THE WINDOW HAS SHUT FOR TONIGHT. NEXT EVENING FROM 19:00. WORK NOW: "))&&!Line.Contains(TEXT("IN VIEW FROM"))&&TerminalNextLine(Line,2).EndsWith(TEXT(" CLOSED AT 23:30")),
    TEXT("WHY-GREY: POINT ARRAY grey for a shut evening window says it shut at 23:30, the next evening from 19:00 and the work for now; the table and the orange box say CLOSED, the night watch OPENS"));
   const FString RxWhy=Eve.RecordWhy(),Photo=Eve.PhotoWhy();
   const S47Kit::FW Register=S47FreeformTerminal::Button(TEXT("REGISTER / $20"),nullptr,true,Eve.CanRegisterPhotoEvidence(),Photo);
   const S47Kit::FW Stock=S47Kit::Button(TEXT("Refuel from a stock can"),nullptr,true,false,FString(TEXT("The tank is full.")));
   Check(RxWhy==Why&&!Photo.IsEmpty()&&S47Kit::WhyShown(Register)==Photo&&S47Kit::WhyShown(Stock)==TEXT("The tank is full.")&&S47Script::LintText(Photo).IsEmpty(),
    TEXT("WHY-GREY: the receiver's recording key, OPS's photograph registration and a lab-panel key say why they are grey"));
   Eve.Selected=Was;
  }
  auto* Begun=const_cast<FJob*>(Day2[0]);Begun->Stage=EJobStage::Pointed;
  Check(!Eve.EveningGated(*Begun),TEXT("Day: a card already begun runs out whenever it was begun"));
  // LOOP-NIGHT-WATCH-20261113: the night watch opens after midnight on its own shift day, pays as on its day, and waits from 04:00.
  Eve.TestAdvance(1.75*3600.+5*60.);
  Check(!Eve.EveningGated(*Day2[2])&&Eve.Day()==Day2[2]->Day&&FS47FreeformSession::NightOf(Eve.Clock())==2&&FMath::Max(0,Eve.Day()-Day2[2]->Day)==0,
   TEXT("Day: at 01:50 the night watch is up, on shift day 2: its day, full pay (LOOP-NIGHT-WATCH)"));
  Eve.TestAdvance(2.25*3600.);
  Check(Eve.EveningGated(*Day2[2])&&Eve.Day()==2,TEXT("Day: a night watch not begun by 04:00 waits for the next night"));
  Eve.Stop();
  // LOOP-NIGHT-WATCH-20261113: OPS's next step through an ordinary second night, the two early cards in by 20:30: once with a working
  // array (as an older save has it, no station goal), once with the repair parts in hand (Tom 13 November: «nattevakta gå foran»: the
  // night watch's line leads and the repair is said after it; at 02:42 the rest line is not hidden behind the goal's daylight wait).
  // (money enough that the line is not the one about stores)
  for(const bool bPartsWalk:{false,true})
  {
   auto WalkSave=[]{FS47FreeformSession W0(nullptr);W0.Begin(nullptr);auto Sv=S47J::Read(S47J::Write(W0.Save()));W0.Stop();return Sv;}();
   if(const auto Fd=S47J::Obj(WalkSave,TEXT("field"))){FS47ArrayWear WalkWear;if(bPartsWalk)WalkWear.Start();S47J::Set(Fd,TEXT("arrayWear"),WalkWear.Save());}
   FS47FreeformSession Walk(nullptr);Walk.Begin(WalkSave);Walk.Tutorial=0;Walk.ServiceGuide=0;Walk.Cash=50;Walk.Loan=0;Walk.TestLiveRules();
   const auto* WalkBranch=Walk.Field&&Walk.Field->ArrayWear().bActive?Walk.Field->ArrayWear().NextBranch():nullptr;
   if(!bPartsWalk)Check(!Walk.Field||Walk.StationGoalLine().IsEmpty(),TEXT("Next step on night 2: the walk's fixture has a working array (no station goal)"));
   else Check(WalkBranch&&Walk.Field->BranchNeeds(*WalkBranch).IsEmpty()&&!Walk.StationGoalLine().IsEmpty(),TEXT("Next step on night 2: the second walk's fixture has a worn array and the repair parts in hand"));
   for(FJob& J:Walk.Work)J.Stage=EJobStage::Filed;
   Walk.TestAdvance(86400);
   FJob* Watch=nullptr;for(FJob& J:Walk.Work)if(J.Day==2){if(J.Slot<2)J.Stage=EJobStage::Filed;else Watch=&J;}
   bool bGap=Watch!=nullptr,bNoRest=true,bGoalAfter=true,bOneArbiter=true;
   // TASKS-TEN-20261113 (change 2): one arbiter: at every hour the note's Next is the HUD's own row, and the workstations read the same
   // Objective the HUD's card is made from
   const auto Agree=[&Walk]()
   {
    S47TonightNote::FIn NoteIn;NoteIn.bFreeform=true;NoteIn.Clock=Walk.Clock();NoteIn.Next=Walk.HudObjective();NoteIn.NextRow=Walk.ObjectiveRow();
    for(const FS47Task& T:Walk.Tasks())NoteIn.Tasks.Add({T.Text,T.bDone});
    const S47TonightNote::FNote Plan=S47TonightNote::Build(NoteIn);
    const S47TonightNote::FLine* NextLine=Plan.Lines.FindByPredicate([](const S47TonightNote::FLine& L){return L.Mark==S47TonightNote::EMark::Next;});
    const bool bRow=NextLine&&(NextLine->Key==S47TonightNote::KeyOf(NoteIn.Next)||NextLine->Key==NoteIn.NextRow||NextLine->Key==S47TonightNote::KeyOf(NoteIn.NextRow));
    const FString Obj=Walk.Objective();
    return bRow&&!TerminalNextLine(Obj,0).IsEmpty()&&(Walk.HudObjective()==S47HudGauges::CardLine(Obj)||Walk.AvailableActivities(nullptr)==Obj||Walk.NextAction()==Obj);
   };
   for(const double H:{20.5,22.,23.5,24.5,25.1})
   {
    Walk.TestAdvance(FMath::Max(0.,86400.+H*3600.-Walk.Clock()));
    bOneArbiter&=Agree();
    FString WalkCard;const FString Line=Walk.WorkActivities(&WalkCard);
    bGap&=Line.StartsWith(TEXT("NIGHT WATCH / "))&&Line.Contains(TEXT("TONIGHT'S TWO CARDS ARE IN."))&&Line.Contains(TEXT("TILL THEN THE TIME IS YOURS"))&&TerminalNextLine(Line,2).Contains(TEXT("IN VIEW FROM 01:"))
     &&WalkCard.StartsWith(TEXT("NIGHT WATCH // "))&&WalkCard.Contains(TEXT("YOUR OWN TIME"));
    bNoRest&=!Line.Contains(TEXT("REST"));
    // the repair after the watch's line, never dropped: until one in the morning to be done, after it waiting for daylight; in the
    // notebook the night watch's card before the goal
    if(bPartsWalk)
    {
     const TArray<FS47Task> WalkTasks=Walk.Tasks();const FString WalkGoal=Walk.StationGoalLine();const FString WatchLine=Watch?Walk.JobLine(*Watch):FString();
     const int32 GoalRow=WalkTasks.IndexOfByPredicate([&WalkGoal](const FS47Task& T){return T.Text==WalkGoal;});
     const int32 WatchRow=WalkTasks.IndexOfByPredicate([&WatchLine](const FS47Task& T){return T.Text==WatchLine;});
     // (TASKS-TEN-20261113, change 3: from one in the morning the goal only waits for daylight: no row of its own, only the half-line)
     bGoalAfter&=Line.Find(TEXT("STATION GOAL / "))>Line.Find(TEXT("BE BACK IN THE CONTROL ROOM BY"))&&Line.Contains(H<25.?TEXT("REPAIR THE"):TEXT("WAITS FOR DAYLIGHT"))
      &&WatchRow>=0&&(H<25.?GoalRow>WatchRow:GoalRow==INDEX_NONE);
    }
   }
   Walk.TestAdvance(FMath::Max(0.,86400.+25.8*3600.-Walk.Clock()));
   const bool bUp=Walk.WorkActivities(nullptr).StartsWith(TEXT("OPS (corner PC), DAILY WORK"));
   bOneArbiter&=Agree();
   if(Watch)Watch->Stage=EJobStage::Filed;
   Walk.TestAdvance(FMath::Max(0.,86400.+26.2*3600.-Walk.Clock()));
   const FString Done=Walk.WorkActivities(nullptr);
   bOneArbiter&=Agree();
   Walk.TestAdvance(FMath::Max(0.,86400.+26.7*3600.-Walk.Clock()));
   FString LaterCard;const FString Later=Walk.WorkActivities(&LaterCard);
   bOneArbiter&=Agree();
   Check(bOneArbiter,TEXT("TASKS-TEN (change 2): one arbiter across night 2 (20:30 to 02:42): the note's Next is the HUD's own row at every hour, and the workstations read the Objective the HUD's card is made from"));
   if(bPartsWalk)bGoalAfter&=Done.StartsWith(TEXT("OPS: TODAY'S PAID WORK IS DONE."))&&Later.StartsWith(TEXT("OPS: TODAY'S PAID WORK IS DONE."))&&LaterCard.Contains(TEXT("OR REST"))
     &&Done.Contains(TEXT("WAITS FOR DAYLIGHT"))&&Later.Find(TEXT("STATION GOAL / "))>Later.Find(TEXT("OR REST."));
   Check(bGap&&bNoRest&&bUp&&Done.Contains(TEXT("PAID WORK IS DONE"))&&!Done.Contains(TEXT("REST"))&&Later.Contains(TEXT("OR REST")),
    bPartsWalk?TEXT("Next step on night 2, the repair parts in hand: 20:30 to 01:15 the night watch's hour and his own time, never rest; the watch up at 01:48; done at 02:12 no rest yet; at 02:42 the old line, or rest (LOOP-NIGHT-WATCH)")
     :TEXT("Next step on night 2: 20:30 to 01:15 the night watch's hour and his own time, never rest; the watch up at 01:48; done at 02:12 no rest yet; at 02:42 the old line, or rest (LOOP-NIGHT-WATCH)"));
   if(bPartsWalk)Check(bGoalAfter,TEXT("Next step on night 2, the repair parts in hand: the night watch leads from 20:30 and the repair is said after it (in the notebook too); at 02:12 and 02:42 the paid-work line, or rest, before the goal's daylight wait (Tom: nattevakta gå foran)"));
   Walk.Stop();
  }
  // TASKS-TEN-20261113 (change 7): what Dale asks on the walkie is kept, in his own words, under FOLLOW-UP, as the ladder's deadline;
  // it survives a Continue, is ticked off when done and goes at 08:00
  {
   FS47FreeformSession Ask(nullptr);Ask.Begin(nullptr);Ask.Tutorial=0;Ask.TestAdvance(FMath::Max(0.,86400.+22*3600.-Ask.Clock()));
   for(FJob& J:Ask.Work)J.Stage=EJobStage::Filed;
   Ask.DaleSaid(TEXT("Get outside and look south of the station, over the salt lick. The sky there is lit like a ballpark. Go and look, before it stops."));
   Ask.DaleSaid(TEXT("Out at the salt lick, a mile and a half from the station. Put it on your map. Not tonight: by daylight, with the walkie, and you look at the ground before you walk on it."));
   Ask.DaleSaid(TEXT("And write it in the night log while you still have it: the hour, the bearing, what you saw with your own eyes. Ward wants a case carried through, with times in it. Not stories."));
   Ask.DaleSaid(TEXT("Put it on your map.")); // the same ask again tonight is one row
   const TArray<FString> Rows=Ask.DaleAskRows();
   const bool bRows=Rows.Num()==3&&Rows[0]==TEXT("DALE ASKED / OUTSIDE: Get outside and look south of the station, over the salt lick.")
    &&Rows[1]==TEXT("DALE ASKED / MAP: Put it on your map: out at the salt lick, a mile and a half from the station.")
    &&Rows[2].StartsWith(TEXT("DALE ASKED / NIGHT LOG: Write it in the night log"));
   const TArray<FS47Task> AskTasks=Ask.Tasks();
   S47TonightNote::FIn AskIn;AskIn.bFreeform=true;AskIn.Clock=Ask.Clock();for(const FS47Task& T:AskTasks)AskIn.Tasks.Add({T.Text,T.bDone});
   const S47TonightNote::FNote AskNote=S47TonightNote::Gather(AskIn,true);
   const bool bFollow=AskNote.Lines.FilterByPredicate([](const S47TonightNote::FLine& L){return L.Source.StartsWith(TEXT("DALE ASKED / "))&&L.Kind==1&&S47TonightNote::TagText(L)==TEXT("THE LAND / until 08:00 / unknown");}).Num()==3;
   const bool bDue=Ask.DeadlineLine()==Rows[0];
   FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(Ask.Save())));Back.TestAdvance(FMath::Max(0.,Ask.Clock()-Back.Clock()));
   const bool bKept=Back.DaleAskRows()==Rows;
   ++S47TonightNote::MapLooks();Back.StepDaleAsks();
   const bool bTicked=Back.DaleAskRows().Num()==2&&Back.Tasks().ContainsByPredicate([&Rows](const FS47Task& T){return T.Text==Rows[1]&&T.bDone;});
   Back.TestAdvance(FMath::Max(0.,2*86400.+8.5*3600.-Back.Clock()));Back.StepDaleAsks();
   const bool bGone=Back.DaleAskRows().IsEmpty()&&!Back.Tasks().ContainsByPredicate([](const FS47Task& T){return T.Text.StartsWith(TEXT("DALE ASKED / "));});
   Check(bRows&&bFollow&&bDue&&bKept&&bTicked&&bGone,
    TEXT("TASKS-TEN (change 7): Dale's asks (outside, the map, the night log) are kept as DALE ASKED rows under FOLLOW-UP in his own words, the ladder's deadline, kept over a Continue, ticked off when done, gone at 08:00"));
   Ask.Stop();Back.Stop();
  }
  // TASKS-TEN-20261113 (change 10): a pinned row is the HUD's step (and the note's Next); a sheet waiting on the printer breaks through;
  // the pin is kept over a Continue, marked on the note, and clears at 08:00
  {
   FS47FreeformSession Pn(nullptr);Pn.Begin(nullptr);Pn.Tutorial=0;Pn.TestAdvance(FMath::Max(0.,86400.+21*3600.-Pn.Clock()));
   Pn.DaleSaid(TEXT("And write it in the night log while you still have it: the hour, the bearing, what you saw with your own eyes."));
   const FString Row=Pn.DaleAskRows().Num()?Pn.DaleAskRows()[0]:FString();
   Pn.WorkActivities(nullptr);const FString Before=Pn.PickRow;
   Pn.PinRow(S47TonightNote::KeyOf(Row),Row);Pn.StepPin();
   FString PinCard;Pn.WorkActivities(&PinCard);
   const bool bShows=!Row.IsEmpty()&&Before!=Row&&Pn.PickRow==Row&&Pn.PinnedKey()==S47TonightNote::KeyOf(Row)&&PinCard.Contains(TEXT("NIGHT LOG"));
   S47TonightNote::FIn PinIn;PinIn.bFreeform=true;PinIn.Clock=Pn.Clock();PinIn.Next=Pn.HudObjective();PinIn.NextRow=Pn.ObjectiveRow();PinIn.Pinned=Pn.PinnedKey();
   for(const FS47Task& T:Pn.Tasks())PinIn.Tasks.Add({T.Text,T.bDone});
   const S47TonightNote::FNote PinNote=S47TonightNote::Build(PinIn);
   const bool bMarked=PinNote.Lines.ContainsByPredicate([&Row](const S47TonightNote::FLine& L){return L.Source==Row&&L.bPinned&&L.Mark==S47TonightNote::EMark::Next;});
   FResultSheet Sheet;Sheet.Line=0;Sheet.Test=0;Sheet.Job=TEXT("pin-selftest");Pn.CaseSheets.Add(Sheet);
   const bool bBreaks=Pn.WorkActivities(nullptr).StartsWith(TEXT("PRINTER: COLLECT THE RESULT SHEET"));
   Pn.CaseSheets.Reset();
   FS47FreeformSession PinBack(nullptr);PinBack.Begin(S47J::Read(S47J::Write(Pn.Save())));PinBack.TestAdvance(FMath::Max(0.,Pn.Clock()-PinBack.Clock()));
   const bool bKept=PinBack.PinnedKey()==Pn.PinnedKey();
   PinBack.TestAdvance(FMath::Max(0.,2*86400.+8.25*3600.-PinBack.Clock()));PinBack.StepPin();
   // REVIEW-20261113: a pinned Ward matter goes inert when it is gone (that week's report sent; the assessment made)
   Check(MatterLive(TEXT("matter:report-2"),{2},FString())&&!MatterLive(TEXT("matter:report-2"),{3},FString())&&!MatterLive(TEXT("matter:report-2"),{},FString())
    &&MatterLive(TEXT("matter:assessment"),{},TEXT("SARO under review / Dr. Ward assesses the station on Monday."))&&!MatterLive(TEXT("matter:assessment"),{},TEXT("SARO KEPT OPEN / yours through June 30."))&&MatterLive(TEXT("matter:station"),{},FString()),
    TEXT("TASKS-TEN (REVIEW): a pinned weekly report or assessment stays live only while it still stands (sent or made: inert)"));
   Check(bShows&&bMarked&&bBreaks&&bKept&&PinBack.PinnedKey().IsEmpty(),
    TEXT("TASKS-TEN (change 10): a pinned row is the HUD's step and the note's starred Next; paper on the printer breaks through; kept over a Continue; cleared at 08:00"));
   Pn.Stop();PinBack.Stop();
  }
  // The next-step line across an ordinary night: no rest before the night watch (19:00 to 02:30), unless worn out; from 02:30 it may.
  {
   bool bNone=true;for(const double H:{19.,20.5,22.,23.5,24.,25.,26.,26.4})bNone&=!RestSuggestedAt(86400.+H*3600.,2,true,false);
   Check(bNone&&RestSuggestedAt(86400.+26.6*3600.,2,true,false)&&RestSuggestedAt(86400.+23*3600.,2,true,true)&&RestSuggestedAt(86400.+14*3600.,2,true,false)&&RestSuggestedAt(22*3600.,1,true,false)&&RestSuggestedAt(86400.+22*3600.,2,false,false),
    TEXT("Rest: OPS says no rest from 19:00 to 02:30 from day two, unless worn out; from 02:30, by day, on the first night and in a developer run as before (LOOP-NIGHT-WATCH)"));
  }
  FS47FreeformSession Hours(nullptr);Hours.Begin(nullptr);
  const double Night5=4*86400.+24*3600.;
  Check(Hours.TheirHoursNow(Night5+2.5*3600.)&&!Hours.TheirHoursNow(Night5+1.5*3600.)&&!Hours.QuietNight(5),TEXT("Hours: a developer run keeps the fixed two in the morning"));
  Hours.TestLiveRules();
  int32 Started=0,Calm=0;bool bNever=true;
  for(int32 N=2;N<=40;++N)
  {
   const double Mid=(N-1)*86400.+24*3600.;
   Check(FS47FreeformSession::NightOf(Mid+3600.)==N,TEXT("Hours: one in the morning belongs to the evening before"));
   bNever&=!Hours.TheirHoursNow(Mid-3600.)&&!Hours.TheirHoursNow(Mid+.5*3600.)&&!Hours.TheirHoursNow(Mid+7*3600.);
   Started+=Hours.NightStarted(Mid+3.01*3600.)?1:0;Calm+=Hours.QuietNight(N)?1:0;
   if(Hours.QuietNight(N))bNever&=!Hours.TheirHoursNow(Mid+3.5*3600.);
  }
  Check(bNever&&Started==39&&Calm>0,TEXT("Hours: no body before one in the morning, none after six, none on a calm night, and every night has begun by three"));
  const int32 Before=Hours.TimesTaken();Hours.RecordEvidence(TEXT("taken-3-100"),TEXT("gap"));
  Check(Hours.TimesTaken()==Before+1&&Hours.BodyStartHour(9)<=FS47NightRhythm::StartHour(Hours.JobSeed,9,0),TEXT("Hours: they come earlier to someone they have taken"));
  FS47FreeformSession Reread(nullptr);Reread.Begin(S47J::Read(S47J::Write(Hours.Save())));Check(Reread.TimesTaken()==Before+1,TEXT("Hours: that follows from the findings after a Continue, with nothing new saved"));
  Hours.Stop();Reread.Stop();
 }
 {
  // LOOP-SIMPLE-20261124: this block measures the old numbers and the old sheet (s47.econ.EvidenceLeads and s47.econ.OneLineBill at 0);
  // the new ones are measured in the LOOP-SIMPLE block after it
  const FSwitchScope OldLead(TEXT("s47.econ.EvidenceLeads"),0),OldBill(TEXT("s47.econ.OneLineBill"),0);
  const bool bT=Tune21();
  Check(bT?PayAfterDays(0)==4&&PayAfterDays(1)==4&&PayAfterDays(2)==3&&PayAfterDays(3)==2&&PayAfterDays(4)==1&&PayAfterDays(30)==1
   :PayAfterDays(0)==8&&PayAfterDays(1)==8&&PayAfterDays(2)==6&&PayAfterDays(3)==4&&PayAfterDays(4)==2&&PayAfterDays(30)==2,TEXT("ECON-R3/TUNE21: a card's base pays in full ($4, $8 with s47.econ.Tune21 0) on its day and the next, then less, and never nothing"));
  Check(PayAfterDays(0)+OnTimeBonus+CleanBonus==(bT?9:13)&&OnTimeBonus+CleanBonus+ControlBonus>=4&&OnTimeBonus+CleanBonus+ControlBonus<=6&&3*(PayAfterDays(0)+OnTimeBonus+CleanBonus)==(bT?27:39),TEXT("ECON-R3/TUNE21: the base and $4 to $6 for good work: a good card $9 ($13 old), three a night $27 ($39 old)"));
  { // ECON-TUNE21-20261121: the target. A careful desk-only week (three good cards a night, every antenna still out as in the 30-night run) leaves $0 to $150 on every sheet; the R3 numbers left $200 to $216
   bool bBand=true,bOldHigh=true,bRise=true;int32 Prev=-1;
   for(int32 W=1;W<=8;++W)
   {
    const int32 NewNet=7*3*PayAfterDaysFor(0,true)+7*3*(OnTimeBonus+CleanBonus)-(ReviewPowerFor(W,11,true)+ReviewFuel);
    const int32 OldNet=7*3*PayAfterDaysFor(0,false)+7*3*(OnTimeBonus+CleanBonus)-(ReviewPowerFor(W,11,false)+ReviewFuel);
    bBand&=NewNet>0&&NewNet<=150;bOldHigh&=OldNet>150;bRise&=Prev<0||NewNet<=Prev;Prev=NewNet;
   }
   Check(bBand&&bOldHigh&&bRise&&UpkeepRampFor(1,true)==UpkeepFirst()&&UpkeepRampFor(4,true)==70&&UpkeepRampFor(9,true)==70&&UpkeepRampFor(3,false)==0&&ReviewPowerFor(2,11,true)-ReviewPowerFor(2,11,false)==UpkeepRampFor(2,true),
    TEXT("ECON-TUNE21: a careful desk-only week leaves $0 to $150 after the sheet in every week and thins as the upkeep rises; the old numbers left over $150; with the switch off the ramp is nil"));
   Check(ReviewPowerFor(1,11,true)-ReviewPowerFor(1,27,true)==ReviewPowerFor(1,11,false)-ReviewPowerFor(1,27,false)&&2*25<=6*(ReviewPowerFor(3,12,true)-ReviewPowerFor(3,16,true)),
    TEXT("ECON-TUNE21: the rising upkeep is the same for every array, so a repaired antenna saves as much as before"));
  }
  { // LOOP-CASH-20261123: the proof of 0.9.193 kept $164 of week one after its sheet. The first sheet's upkeep $40 (s47.econ.FirstSheet40;
   // $25 with 0), rising $15 a week to the same $70; a case test pays the case, not money (s47.econ.CaseTestsUnpaid; a routine card's pay with 0)
   IConsoleVariable* LcSheetCv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.econ.FirstSheet40"));IConsoleVariable* LcCaseCv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.econ.CaseTestsUnpaid"));
   const int32 LcSheetWas=LcSheetCv?LcSheetCv->GetInt():1,LcCaseWas=LcCaseCv?LcCaseCv->GetInt():1;
   bool bLcRamp=false,bLcCase=false;int32 LcPaidOn=-1,LcPaidOff=-1;
   if(LcSheetCv&&LcCaseCv)
   {
    LcSheetCv->Set(1,ECVF_SetByCode);
    bLcRamp=UpkeepRampFor(1,true)==40&&UpkeepRampFor(2,true)==55&&UpkeepRampFor(3,true)==70&&UpkeepRampFor(4,true)==70&&UpkeepRampFor(2,false)==0;
    LcSheetCv->Set(0,ECVF_SetByCode);
    bLcRamp&=UpkeepRampFor(1,true)==25&&UpkeepRampFor(2,true)==40&&UpkeepRampFor(3,true)==55&&UpkeepRampFor(4,true)==70;
    FS47FreeformSession LcT(nullptr);LcT.Begin(nullptr);LcT.TestLiveRules();FJob& LcK=LcT.Work[0];LcK.Day=LcT.Day();LcK.Stage=EJobStage::Recorded;LcK.RecordingSoundVersion=2;LcK.RecordingQuality=.8;LcK.SkyBy=1;
    const int32 LcRoutine=LcT.JobPay(LcK);LcK.CaseTest=0;LcK.CaseLine=0;
    LcCaseCv->Set(1,ECVF_SetByCode);LcPaidOn=LcT.JobPay(LcK);
    LcCaseCv->Set(0,ECVF_SetByCode);LcPaidOff=LcT.JobPay(LcK);
    bLcCase=LcPaidOn==0&&LcPaidOff==LcRoutine&&LcRoutine>0&&CasePaidWords(TEXT("Case test registered"),0).Contains(TEXT("for the case"))&&CasePaidWords(TEXT("Case test registered"),9)==TEXT("Case test registered, $9 credited.");
    LcK.CaseTest=LcK.CaseLine=-1;bLcCase&=LcT.JobPay(LcK)==LcRoutine; // a routine card is paid as before either way
    LcT.Stop();
    LcSheetCv->Set(LcSheetWas,ECVF_SetByCode);LcCaseCv->Set(LcCaseWas,ECVF_SetByCode);
   }
   Check(bLcRamp,TEXT("LOOP-CASH: the first sheet's upkeep is $40, then $55, $70 from week three (s47.econ.FirstSheet40 1); $25, $40, $55, $70 with 0"));
   Check(bLcCase,*FString::Printf(TEXT("LOOP-CASH: a case test pays $%d with s47.econ.CaseTestsUnpaid 1 and a routine card's $%d with 0; its words say it is for the case"),LcPaidOn,LcPaidOff));
   // the weeks the proof saw (0.9.193, desk only, 11 antennas in service): earned $246, $195, $205, $195 in weeks 1 to 4, $27 of week one
   // in three case tests. After each week's own sheet: $164, $90, $85, $52 before; now week one $90 to $130 and no week under nothing.
   const int32 LcEarned[4]={246,195,205,195};int32 LcWas[4],LcNow[4];bool bLcWeeks=true;
   for(int32 LcW=0;LcW<4;++LcW)
   {
    const int32 LcTariff=ReviewPowerBase+16*UpkeepHalves(LcW+1)/2+ReviewFuel;
    LcWas[LcW]=LcEarned[LcW]-(LcTariff+FMath::Min(70,25+15*LcW));LcNow[LcW]=LcEarned[LcW]-(LcW==0?27:0)-(LcTariff+FMath::Min(70,40+15*LcW));
    bLcWeeks&=LcNow[LcW]>0&&LcNow[LcW]<=150;
   }
   Check(bLcWeeks&&LcWas[0]>150&&LcNow[0]>=90&&LcNow[0]<=130&&LcNow[0]>LcNow[1]&&LcWas[1]==90&&LcWas[3]==52,*FString::Printf(TEXT("LOOP-CASH: the proof's weeks after their sheets: $%d, $%d, $%d, $%d (before $%d, $%d, $%d, $%d)"),LcNow[0],LcNow[1],LcNow[2],LcNow[3],LcWas[0],LcWas[1],LcWas[2],LcWas[3]));
   // DAY-PAY-20261125: every day survey of week one done on time adds at most SurveyWeekCap ($10; 24 survey cards at most, $1 each,
   // uncapped $24): the proof's week one stays inside $150, and so does the band's top ($130)
   Check(LcNow[0]+FS47FreeformJobs::SurveyWeekCap<=150&&130+FS47FreeformJobs::SurveyWeekCap<=150&&LcNow[0]+FS47FreeformJobs::SurveyWeekCapWeeks<=150&&LcNow[1]+FS47FreeformJobs::SurveyWeekCapWeeks<=150&&LcNow[2]+FS47FreeformJobs::SurveyWeekCapWeeks<=150&&LcNow[3]+FS47FreeformJobs::SurveyWeekCapWeeks<=150&&130+FS47FreeformJobs::SurveyWeekCapWeeks<=150, // DAY-WORK-WEEKS-20261203: its $12 too, every week of the four
    *FString::Printf(TEXT("DAY-PAY: week one with every day survey done: $%d at most ($%d + the surveys' cap $%d; uncapped it could be $%d)"),LcNow[0]+FS47FreeformJobs::SurveyWeekCap,LcNow[0],FS47FreeformJobs::SurveyWeekCap,LcNow[0]+6*(FS47FreeformJobs::MaxDaily-FS47FreeformJobs::DailyCount)*FS47FreeformJobs::SurveyPay));
  }
  Check(SlipNetLine(7,4,0)==TEXT("$4 standby for mains and heating while you waited came off the cash. $3 to cash.")&&SlipNetLine(47,0,47).Contains(TEXT("$47 held against supply credit"))&&SlipNetLine(47,0,47).EndsWith(TEXT("$0 to cash."))&&SlipNetLine(5,9,0).EndsWith(TEXT("$0 to cash.")),TEXT("PLAY-1127-C: the slip's net line: $7 with $4 standby is $3 to cash; credit-held pay is $0 to cash"));
  {FS47FreeformSession Sk(nullptr);Sk.Begin(nullptr);Sk.TestLiveRules();Sk.TestAdvance(15*86400);Check(Sk.Day()==16&&Sk.ReviewWeek==0&&Sk.NextReviewDay()==8&&Sk.NextFutureReviewDay()==22&&(!SlipTruth()||Sk.NextReviewText().StartsWith(TEXT("DAY 22"))),TEXT("PLAY-1127-C: with ReviewWeek lagging on day 16 the old day is 8 (past); the sheet text names day 22"));Sk.StepWeeklyReview();Check(Sk.ReviewWeek==2&&Sk.NextFutureReviewDay()==22&&Sk.NextReviewDay()==22,TEXT("PLAY-1127-C: after a time skip to day 16 the next review is day 22, in the future"));}
  Check(StandbyFor(0)==0&&StandbyFor(3600)==1&&StandbyFor(9*3600.)==3&&StandbyFor(11*3600.)==4&&StandbyFor(40*3600.)==4,TEXT("Time: waiting costs a dollar per three hours, at most four"));
  FS47FreeformSession Econ(nullptr);Econ.Begin(nullptr);
  Check(Econ.JobPay(Econ.Work[0])==20,TEXT("Time: developer runs keep the flat rate"));
  Econ.TestLiveRules();Econ.TestAdvance(2*86400);
  Check(Econ.JobPay(Econ.Work[0])==PayAfterDays(2)&&Econ.JobBonus(Econ.Work[0])==0,TEXT("ECON-R3: a card two days old, not yet recorded, pays its base ($3; $6 old) and no bonus"));
  Econ.Work[0].bDocked=true;Check(Econ.JobPay(Econ.Work[0])==FMath::Max(PayAfterDays(4),PayAfterDays(2)/2),TEXT("Time: docked, half that"));Econ.Work[0].bDocked=false;
  { // DAY-WORK-MORE-20261125 (s47.loop.DayWorkMore): a real day 2 issues its day surveys after the three cards (5 to 7 in all), each
   // knowing the day's count; at 08:15 a day survey is up and the evening's cards are not; the day's cards all done well on the day pay
   // three cards' worth, the slip saying the split; the count survives a Continue; with the switch at 0 three cards and the old pay.
   bool DwmbIssued=false,DwmbUp=false,DwmbWorth=false,DwmbCut=false,DwmbSaved=false,DwmbOff=false;int32 DwmN=0,DwmSum=-1,DwmThree=-1,DwmOffThree=-2;
   const auto DwmGood=[](FJob& DwmX){DwmX.Stage=EJobStage::Recorded;DwmX.RecordingSoundVersion=2;DwmX.RecordingQuality=.8;DwmX.SkyBy=1;};
   {
    FSwitchScope DwmOn(TEXT("s47.loop.DayWorkMore"),1);FSwitchScope DwmWeeks(TEXT("s47.loop.DayWorkWeeks"),0); // as before DAY-WORK-WEEKS (its own check below)
    FS47FreeformSession DwmD(nullptr);DwmD.Begin(nullptr);DwmD.Tutorial=0;DwmD.TestLiveRules();DwmD.TestDayMore();DwmD.TestEveningGate();DwmD.AddDay(2);DwmD.DayNumber=2;DwmD.WorldClock=86400.+8.25*3600.;
    DwmN=FS47FreeformJobs::DayCount(DwmD.JobSeed,2);
    TArray<int32> DwmDay;for(int32 DwmI=0;DwmI<DwmD.Work.Num();++DwmI)if(DwmD.Work[DwmI].Day==2&&DwmD.Work[DwmI].bGenerated&&DwmD.Work[DwmI].CaseTest<0)DwmDay.Add(DwmI);
    DwmbIssued=DwmN>FS47FreeformJobs::DailyCount&&DwmN<=FS47FreeformJobs::MaxDaily&&DwmDay.Num()==DwmN;
    for(int32 DwmI:DwmDay)DwmbIssued&=DwmD.Work[DwmI].DayCards==DwmN&&DwmD.Work[DwmI].Slot<DwmN&&FS47FreeformJobs::Valid(DwmD.Work[DwmI].Card);
    const FJob* DwmFirst=DwmD.Work.FindByPredicate([](const FJob& DwmX){return DwmX.Day==2&&DwmX.Slot==FS47FreeformJobs::DailyCount;});
    const FJob* DwmCross=DwmD.Work.FindByPredicate([](const FJob& DwmX){return DwmX.Day==2&&DwmX.Slot==0&&DwmX.CaseTest<0;});
    DwmbUp=DwmFirst&&DwmCross&&!DwmD.EveningGated(*DwmFirst)&&DwmD.EveningGated(*DwmCross)&&DwmD.CardsUp()>=1;
    const S47J::FObj DwmSaved=S47J::Read(S47J::Write(DwmD.Save()));
    FS47FreeformSession DwmB(nullptr);DwmB.Begin(DwmSaved);
    DwmbSaved=true;for(int32 DwmI:DwmDay){const FString DwmId=DwmD.Work[DwmI].Id;const FJob* DwmBack=DwmB.Work.FindByPredicate([&DwmId](const FJob& DwmX){return DwmX.Id==DwmId;});DwmbSaved&=DwmBack&&DwmBack->DayCards==DwmN&&DwmBack->Slot==DwmD.Work[DwmI].Slot&&FS47FreeformJobs::Valid(DwmBack->Card);}
    DwmB.Stop();
    // DAY-PAY-20261125 (Tom: «Full pay, small extras»): the three cards pay as with s47.loop.DayWorkMore 0 (DwmOffThree, below), on time,
    // docked and late; each day survey $1 on time and docked, $0 once lapsed, no bonus; the week's surveys at most SurveyWeekCap
    DwmSum=0;DwmThree=0;
    bool DwmbSurvey=true;int32 DwmSurveys=0;
    {const int32 DwmDayWas=DwmD.DayNumber;
     for(int32 DwmAge=0;DwmAge<=6;++DwmAge){DwmD.DayNumber=DwmDayWas+DwmAge;for(int32 DwmI:DwmDay){FJob DwmY=DwmD.Work[DwmI];DwmGood(DwmY);
      const int32 DwmClean=DwmD.JobPay(DwmY);DwmY.bDocked=true;const int32 DwmDock=DwmD.JobPay(DwmY);
      if(DaySurveyCard(DwmY))DwmbSurvey&=DwmClean==(DwmAge<=1?FS47FreeformJobs::SurveyPay:0)&&DwmDock==DwmClean&&DwmD.JobBonus(DwmY)==0;
      else{const int32 DwmWhole=PayAfterDays(DwmAge)+DwmD.JobBonus(DwmY);DwmbSurvey&=DwmClean==DwmWhole&&DwmDock==FMath::Max(PayAfterDays(4),DwmWhole/2);}}}
     DwmD.DayNumber=DwmDayWas;}
    for(int32 DwmI:DwmDay){FJob& DwmX=DwmD.Work[DwmI];DwmGood(DwmX);DwmSum+=DwmD.JobPay(DwmX);if(DwmX.Slot<FS47FreeformJobs::DailyCount)DwmThree+=DwmD.JobPay(DwmX);else ++DwmSurveys;}
    {
     FJob DwmS=DwmD.Work[DwmDay.Last()];DwmGood(DwmS);
     const int32 DwmWas=DwmD.Work.Num();
     for(int32 DwmK=0;DwmK<FS47FreeformJobs::SurveyWeekCap;++DwmK){FJob DwmP=DwmS;DwmP.Id+=FString::Printf(TEXT("-cap%d"),DwmK);DwmP.bPaid=true;DwmP.PaidAmount=FS47FreeformJobs::SurveyPay;DwmD.Work.Add(DwmP);}
     DwmbCut=DaySurveyCard(DwmS)&&DwmD.JobPay(DwmS)==0;
     DwmD.Work.SetNum(DwmWas);
     DwmbCut&=DwmD.JobPay(DwmS)==FS47FreeformJobs::SurveyPay;
    }
    DwmbCut&=DwmbSurvey&&DwmSurveys==DwmN-FS47FreeformJobs::DailyCount&&DwmSum==DwmThree+DwmSurveys*FS47FreeformJobs::SurveyPay;
    DwmD.Stop();
   }
   {
    FSwitchScope DwmOff(TEXT("s47.loop.DayWorkMore"),0);FSwitchScope DwmWeeks(TEXT("s47.loop.DayWorkWeeks"),0);
    FS47FreeformSession DwmD(nullptr);DwmD.Begin(nullptr);DwmD.Tutorial=0;DwmD.TestLiveRules();DwmD.TestDayMore();DwmD.AddDay(2);DwmD.DayNumber=2;
    int32 DwmCards=0;DwmbOff=true;DwmOffThree=0;
    for(FJob& DwmX:DwmD.Work)if(DwmX.Day==2&&DwmX.bGenerated&&DwmX.CaseTest<0){++DwmCards;DwmGood(DwmX);const int32 DwmP=DwmD.JobPay(DwmX);DwmOffThree+=DwmP;DwmbOff&=DwmX.DayCards==FS47FreeformJobs::DailyCount&&!DaySurveyCard(DwmX)&&DwmP==PayAfterDays(0)+DwmD.JobBonus(DwmX);}
    DwmbOff&=DwmCards==FS47FreeformJobs::DailyCount;
    DwmD.Stop();
   }
   DwmbWorth=DwmThree>0&&DwmThree==DwmOffThree;
   Check(DwmbIssued&&DwmbUp&&DwmbWorth&&DwmbCut&&DwmbSaved&&DwmbOff,*FString::Printf(TEXT("DAY-WORK-MORE / DAY-PAY: day 2 has %d cards, a day survey up at 08:15 before the evening's; done well they pay $%d: the three $%d as with the switch off ($%d), each survey $1 (none once lapsed, at most $%d a week); Continue keeps it; off: three cards and the old pay (issued %d up %d worth %d pay %d saved %d off %d)"),
    DwmN,DwmSum,DwmThree,DwmOffThree,FS47FreeformJobs::SurveyWeekCap,int32(DwmbIssued),int32(DwmbUp),int32(DwmbWorth),int32(DwmbCut),int32(DwmbSaved),int32(DwmbOff)));
  }
  { // DAY-WORK-WEEKS-20261203 (s47.loop.DayWorkWeeks 1): a real day 1 (first shift over) issues its day surveys after the three cards; at
   // 08:15 the three are up and no survey; each survey opens at its own hour (EveningUp is its OpensAt, past 15:00 for the last), is up
   // from then and pays $1; at the next 08:00 a day-1 survey not begun is still there (two days, as its card says); Continue keeps them.
   bool DwwbIssued=false,DwwbGate=true,DwwbOpen=true,DwwbLate=false,DwwbKept=false,DwwbSaved=true;int32 DwwN=0;double DwwLast=0;
   FSwitchScope DwwMore(TEXT("s47.loop.DayWorkMore"),1);FSwitchScope DwwOn(TEXT("s47.loop.DayWorkWeeks"),1);
   FS47FreeformSession DwwD(nullptr);DwwD.Begin(nullptr);DwwD.Tutorial=0;DwwD.TutorialJobId.Empty();DwwD.TestLiveRules();DwwD.TestDayMore();DwwD.TestEveningGate();
   DwwD.Work.RemoveAll([](const FJob& DwwX){return DwwX.Day==1;});DwwD.Selected=0;DwwD.AddDay(1);DwwD.DayNumber=1;DwwD.WorldClock=8.25*3600.;
   DwwN=FS47FreeformJobs::DayCount(DwwD.JobSeed,1);
   TArray<int32> DwwDay;for(int32 DwwI=0;DwwI<DwwD.Work.Num();++DwwI)if(DwwD.Work[DwwI].Day==1&&DwwD.Work[DwwI].bGenerated&&DwwD.Work[DwwI].CaseTest<0)DwwDay.Add(DwwI);
   DwwbIssued=DwwN>FS47FreeformJobs::DailyCount&&DwwDay.Num()==DwwN;
   for(int32 DwwI:DwwDay)
   {
    const FJob& DwwX=DwwD.Work[DwwI];const bool DwwSurvey=DaySurveyCard(DwwX);
    DwwbGate&=DwwSurvey==DwwD.EveningGated(DwwX)&&FS47FreeformJobs::Valid(DwwX.Card);
    if(!DwwSurvey)continue;
    const double DwwUp=EveningUp(DwwX);DwwLast=FMath::Max(DwwLast,DwwUp);
    DwwbOpen&=DwwUp==FS47FreeformJobs::OpensAt(DwwX.Card)&&DwwUp>=10.5*3600.&&DwwUp<=18.5*3600.;
    const double DwwWas=DwwD.WorldClock;DwwD.WorldClock=DwwUp-60.;DwwbOpen&=DwwD.EveningGated(DwwX);DwwD.WorldClock=DwwUp+60.;DwwbOpen&=!DwwD.EveningGated(DwwX)&&DwwD.JobPay(DwwX)==FS47FreeformJobs::SurveyPay;DwwD.WorldClock=DwwWas;
   }
   DwwbLate=DwwLast>=15*3600.;
   {// during the first shift (Tutorial 1, its job slot 0): the surveys still wait for their hours, the first shift's job does not
    const int32 DwwTutWas=DwwD.Tutorial;const FString DwwIdWas=DwwD.TutorialJobId;DwwD.Tutorial=1;DwwD.TutorialJobId=FString::Printf(TEXT("FF-D%04d-J1"),1);
    for(int32 DwwI:DwwDay){const FJob& DwwX=DwwD.Work[DwwI];DwwbGate&=DaySurveyCard(DwwX)==DwwD.EveningGated(DwwX);}
    DwwD.Tutorial=DwwTutWas;DwwD.TutorialJobId=DwwIdWas;}
   const S47J::FObj DwwSaved=S47J::Read(S47J::Write(DwwD.Save()));
   {FS47FreeformSession DwwB(nullptr);DwwB.Begin(DwwSaved);for(int32 DwwI:DwwDay){const FString DwwId=DwwD.Work[DwwI].Id;const FJob* DwwBack=DwwB.Work.FindByPredicate([&DwwId](const FJob& DwwX){return DwwX.Id==DwwId;});DwwbSaved&=DwwBack&&DwwBack->bGenerated&&DwwBack->Source==DwwD.Work[DwwI].Source&&DwwBack->DayCards==DwwN;}DwwB.Stop();}
   DwwD.DayNumber=2;DwwD.WorldClock=86400.+8*3600.+60.;DwwD.LapseUntakenCards();
   DwwbKept=DwwD.Work.ContainsByPredicate([](const FJob& DwwX){return DwwX.Day==1&&DaySurveyCard(DwwX);});
   DwwD.Stop();
   Check(DwwbIssued&&DwwbGate&&DwwbOpen&&DwwbLate&&DwwbKept&&DwwbSaved,*FString::Printf(TEXT("DAY-WORK-WEEKS: day 1 has %d cards; its surveys held at 08:15 and open at their own hours up to %02d:%02d, $1 each, kept through the next 08:00 and a Continue (issued %d gate %d open %d late %d kept %d saved %d)"),
    DwwN,int32(DwwLast)/3600,int32(DwwLast)/60%60,int32(DwwbIssued),int32(DwwbGate),int32(DwwbOpen),int32(DwwbLate),int32(DwwbKept),int32(DwwbSaved)));
  }
  {
   // M7: quality pays better than quantity. The same card on its day: clean, on time, the anomaly controlled; or a recording nobody can read.
   FS47FreeformSession Q(nullptr);Q.Begin(nullptr);Q.TestLiveRules();FJob& C=Q.Work[0];C.Day=Q.Day();C.Stage=EJobStage::Recorded;C.RecordingSoundVersion=2;C.RecordingQuality=.8;
   FString Why;const int32 Good=Q.JobPay(C);Q.JobBonus(C,&Why);
   C.bAnomaly=C.bControl=true;const int32 Controlled=Q.JobPay(C);C.bAnomaly=C.bControl=false;
   C.RecordingQuality=.2;const int32 Muddy=Q.JobPay(C);
   Q.TestAdvance(3*86400);const int32 LateMuddy=Q.JobPay(Q.Work[0]);
   Check(Why.Contains(TEXT("for being on time and a clean recording"))&&JoinAnd({TEXT("a"),TEXT("b"),TEXT("c")})==TEXT("a, b and c"),TEXT("CRIT6: the pay line's reasons in plain English: for being on time and a clean recording"));
   Check(DeskText(true,false,95,1,23.5).Contains(TEXT("took 95 minutes"))&&DeskText(true,false,95,1,23.5).Contains(TEXT("6.5 hours left to 06:00"))&&!DeskText(true,false,300,2,1).Contains(TEXT("300"))&&DeskText(true,true,700,1,1).Contains(TEXT("earlier night"))&&!DeskText(true,true,700,1,1).Contains(TEXT("minutes"))&&DeskText(true,false,30,1,7).Contains(TEXT("the night is over"))&&!DeskText(true,false,30,1,7).Contains(TEXT("0.0 hours"))&&!DeskText(false,false,0,1,23).Contains(TEXT("took")),
    TEXT("CRIT6: the desk line: its minutes up to four hours, none from an earlier night or unknown, and after 06:00 the night is over"));
   Check(DeskText(true,false,29,2,11.75).Contains(TEXT("29 minutes of the day"))&&DeskText(true,false,29,2,11.75).Contains(TEXT("2 cards today, the night still to come"))
    &&!DeskText(true,false,29,2,11.75).Contains(TEXT("night is over"))&&!DeskText(true,false,29,2,15).Contains(TEXT("tonight"))&&DeskText(true,false,29,2,23).Contains(TEXT("cards tonight"))&&DeskText(true,false,29,1,7.5).Contains(TEXT("of the night")),
    TEXT("PLAYLOG-1124: a card filed at 11:45 on the first day is the day's (today, the night still to come), never \"the night is over\""));
   { // ECON-FOLLOW-20261122 (s47.econ.FollowCardTime): a routine card registered at OPS takes its write-up's 20 minutes of the clock, said
    // on the desk line; with the switch off the clock is as it was; never past the next 08:00
    IConsoleVariable* CardCv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.econ.FollowCardTime"));const int32 CardWas=CardCv?CardCv->GetInt():1;
    const auto Register=[](bool bOn,double At,double& Took,FString& Said)
    {
     IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.econ.FollowCardTime"));if(Cv)Cv->Set(bOn?1:0,ECVF_SetByCode);
     FS47FreeformSession R(nullptr);R.Begin(nullptr);R.Tutorial=0;R.TestLiveRules();R.AddDay(2);R.DayNumber=2;R.WorldClock=At;
     const int32 Card=R.Work.IndexOfByPredicate([](const FJob& X){return X.Day==2&&X.Slot==1&&X.bGenerated&&X.CaseTest<0;});
     bool bReg=false;Took=-1;Said.Reset();
     if(Card>=0)
     {
      FJob& Jb=R.Work[Card];Jb.Stage=EJobStage::Recorded;Jb.bAnomaly=false;Jb.RecordingSoundVersion=2;Jb.RecordingQuality=.95;Jb.SkyBy=1;R.Selected=Card;
      const double Was=R.WorldClock;const int32 Jobs=R.Work.Num();bReg=R.RegisterComparison(TEXT("normal"));Took=R.WorldClock-Was;Said=R.Feedback;
      bReg&=R.Work.Num()==Jobs&&R.Work[Card].Stage==EJobStage::Filed;
     }
     R.Stop();return bReg;
    };
    double OnTook=0,OffTook=0,LateTook=0;FString OnSaid,OffSaid,LateSaid;
    const bool bOn=Register(true,86400.+21*3600.,OnTook,OnSaid),bOff=Register(false,86400.+21*3600.,OffTook,OffSaid),bLate=Register(true,2*86400.+7*3600.+50*60.,LateTook,LateSaid);
    if(CardCv)CardCv->Set(CardWas,ECVF_SetByCode);
    Check(bOn&&bOff&&bLate&&FMath::IsNearlyEqual(OnTook,20*60.,1.)&&OnSaid.Contains(TEXT("Writing it up took 20 minutes at the desk; the clock says 21:20."))&&OffTook<1.&&!OffSaid.Contains(TEXT("Writing it up"))&&LateTook>0&&LateTook<10*60.+1,
     *FString::Printf(TEXT("ECON-FOLLOW: a card's write-up takes %.0f minutes of the clock and says so (%.0f with the switch off; %.0f at 07:50, never past the day's turn)"),OnTook/60.,OffTook/60.,LateTook/60.));
   }
   Check(Good==PayAfterDays(0)+OnTimeBonus+CleanBonus&&Controlled==Good+ControlBonus&&Muddy==PayAfterDays(0)+OnTimeBonus&&LateMuddy==PayAfterDays(3)&&Why.Contains(TEXT("clean recording")),*FString::Printf(TEXT("M7: good card $%d, anomaly controlled $%d, muddy on time $%d, muddy three days late $%d"),Good,Controlled,Muddy,LateMuddy));
   // two good cards are worth more than three muddy late ones
   Check(2*Good>3*LateMuddy,TEXT("M7: two good cards pay more than three muddy late ones"));
   {
    // LOOP-CAREFUL-PAYS-20261113 (→ M3, M2): the clean bonus only for a fix by hand; the assist's withholds it and says so; the rest stands
    FS47FreeformSession Fix(nullptr);Fix.Begin(nullptr);Fix.TestLiveRules();FJob& K=Fix.Work[0];K.Day=Fix.Day();K.Stage=EJobStage::Recorded;K.RecordingSoundVersion=2;K.RecordingQuality=.8;
    K.SkyBy=1;FString HandWhy;const int32 Hand=Fix.JobPay(K);Fix.JobBonus(K,&HandWhy);
    K.SkyBy=0;const int32 Unknown=Fix.JobPay(K);
    K.SkyBy=2;FString AssistWhy;const int32 Assisted=Fix.JobPay(K);const int32 AssistBonus=Fix.JobBonus(K,&AssistWhy);
    K.RecordingQuality=.2;FString MuddyWhy;const int32 MuddyAssisted=Fix.JobPay(K);Fix.JobBonus(K,&MuddyWhy);
    Check(Hand==PayAfterDays(0)+OnTimeBonus+CleanBonus&&Unknown==Hand&&Assisted==Hand-CleanBonus&&AssistBonus==OnTimeBonus&&AssistWhy.Contains(TEXT("no clean bonus, the sky fix was by assist"))&&!HandWhy.Contains(TEXT("assist"))
     &&MuddyAssisted==Assisted&&!MuddyWhy.Contains(TEXT("assist"))&&CleanBonusFor(K)==false,
     *FString::Printf(TEXT("LOOP-CAREFUL-PAYS: a fix by hand $%d (an older save's, not known, $%d), by assist $%d with no clean bonus and a line that says so"),Hand,Unknown,Assisted));
    // saved from the lock on; a job back at the start has none
    K.SkyBy=2;K.bOwnMarks=true;FS47FreeformSession FixAgain(nullptr);FixAgain.Begin(S47J::Read(S47J::Write(Fix.Save())));
    const bool bKept=FixAgain.Work.Num()==Fix.Work.Num()&&FixAgain.Work[0].SkyBy==2&&FixAgain.Work[0].bOwnMarks;
    K.Stage=EJobStage::New;FS47FreeformSession FixNew(nullptr);FixNew.Begin(S47J::Read(S47J::Write(Fix.Save())));
    Check(bKept&&FixNew.Work[0].SkyBy==0,TEXT("LOOP-CAREFUL-PAYS: how the fix was made and the operator's own marks survive a Continue; a job back at the start has no fix"));
    Fix.Stop();FixAgain.Stop();FixNew.Stop();
   }
   Q.Stop();
  }
  {
   // M7: side money is capped by the week, and the cap comes back the next week.
   FS47FreeformSession Side(nullptr);Side.Begin(nullptr);Side.TestLiveRules();const int32 Was=Side.Budget();
   const int32 A=Side.EarnSide(20,TEXT("test")),B=Side.EarnSide(SideCapNow(),TEXT("test")),C2=Side.EarnSide(5,TEXT("test")); // ECON-R3: B offers more than is left, so it takes the rest of the $60
   Check(A==20&&B==SideCapNow()-20&&C2==0&&Side.Budget()==Was+SideCapNow()&&Side.SideLeftThisWeek()==0,*FString::Printf(TEXT("M7: field-work money is capped at $%d a week (paid %d, %d, %d)"),SideCapNow(),A,B,C2));
   FS47FreeformSession SideAgain(nullptr);SideAgain.Begin(S47J::Read(S47J::Write(Side.Save())));SideAgain.TestLiveRules();
   Check(SideAgain.SideLeftThisWeek()==0&&SideAgain.EarnSide(10,TEXT("test"))==0,TEXT("M7: the week's side money survives a Continue"));
   SideAgain.TestAdvance(7*86400);Check(SideAgain.SideLeftThisWeek()==SideCapNow()&&SideAgain.EarnSide(10,TEXT("test"))==10,TEXT("M7: a new week, a new cap"));
   Check(SideCapNow()>=7*PayAfterDays(0)&&SideCapNow()<7*3*(PayAfterDays(0)+OnTimeBonus+CleanBonus),TEXT("ECON-R3: a week's field allowance is at least a base card a night, and under a week of three good cards (the desk stays the floor)"));
   {
    // CRIT6-20261109: the pickup's reward, the geiger jar and the stuck rig go through the cap too (FS47Happenings): two jars after it is used, nothing.
    const int32 Before=Side.Budget();const int32 Jar1=Side.EarnSide(10,TEXT("geiger jar")),Jar2=Side.EarnSide(10,TEXT("geiger jar")),Reward=Side.EarnSide(20,TEXT("pickup reward")),Rig=Side.EarnSide(15,TEXT("stuck rig"));
    Check(Jar1==0&&Jar2==0&&Reward==0&&Rig==0&&Side.Budget()==Before,TEXT("CRIT6: past the week's cap two geiger jars, the pickup's reward and the stuck rig pay nothing"));
   }
   Side.Stop();SideAgain.Stop();
  }
  Econ.Cash=200; // ECON-R3: with no array in a self-test every antenna is out ($79 on the first sheet), more than the $60 a game starts with
  const int32 Start=Econ.Budget(),Week=Econ.ReviewPowerNow()+ReviewFuel;Econ.TestAdvance(5*86400);Econ.StepWeeklyReview();
  Check(Econ.Day()==8&&Econ.Budget()==Start-Week&&Econ.Arrears()==0&&Econ.HasFinding(TEXT("week-review-1"))&&Econ.Debt()==0&&Econ.NextReviewDay()==15,TEXT("Time: the first review falls on day eight, power by the antennas on the line and fuel, on a sheet"));
  Econ.StepWeeklyReview();Check(Econ.Budget()==Start-Week,TEXT("Time: a review is paid once"));
  { // ECON-TUNE21 follow-up: the rising upkeep is a line of its own, and the sheet's total adds up with it
   const FString Sheet1=Econ.FindingText(TEXT("week-review-1"));
   const int32 Tariff1=ReviewPowerFor(1,Econ.AvailableDishCount())-UpkeepRamp(1);
   Check(Tune21()==Sheet1.Contains(FString::Printf(TEXT("STATION UPKEEP, WEEK 1: $%d (rises $15 a week, at most $70)"),UpkeepRampFor(1,true)))&&Tune21()==Sheet1.Contains(TEXT("UPKEEP IS A LINE OF ITS OWN"))&&Tune21()==Sheet1.Contains(FString::Printf(TEXT("IT STARTS AT $%d AND RISES"),UpkeepRampFor(1,true)))
    &&Sheet1.Contains(FString::Printf(TEXT("TOTAL $%d\n"),Tariff1))&&Sheet1.Contains(FString::Printf(TEXT("TOTAL OF THIS WEEK'S CHARGES $%d"),Tariff1+UpkeepRamp(1)+ReviewFuel)),TEXT("TUNE21: the weekly sheet shows the upkeep on its own line, the same first-week figure in its note, and the charges add up to the total"));
   IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.econ.Tune21"));const int32 Was=Cv?Cv->GetInt():1;
   if(Cv){
    Cv->Set(0,ECVF_SetByCode);
    FS47FreeformSession Off(nullptr);Off.Begin(nullptr);Off.TestLiveRules();Off.Cash=200;Off.TestAdvance(7*86400);Off.StepWeeklyReview();
    const FString SheetOff=Off.FindingText(TEXT("week-review-1"));
    FMidWeek MOff;MOff.Day=5;MOff.Power=34;MOff.Fuel=ReviewFuel;
    Cv->Set(1,ECVF_SetByCode);
    FMidWeek MOn=MOff;MOn.Upkeep=25;MOn.Power=34+25;
    FS47FreeformSession On(nullptr);On.Begin(nullptr);On.TestLiveRules();On.Cash=200;On.TestAdvance(7*86400);On.StepWeeklyReview();
    const FString SheetOn=On.FindingText(TEXT("week-review-1"));
    const FString MidOn=MidWeekSheetText(MOn),MidOff=MidWeekSheetText(MOff);
    Check(!SheetOff.IsEmpty()&&!SheetOff.Contains(TEXT("STATION UPKEEP"))&&SheetOn.Contains(FString::Printf(TEXT("STATION UPKEEP, WEEK 1: $%d"),UpkeepRampFor(1,true)))&&MidOn.Contains(TEXT("STATION UPKEEP, WEEK 1: $25 (rises"))&&!MidOff.Contains(TEXT("STATION UPKEEP"))
     &&MidWeekBill(MOn)==MidWeekBill(MOff)+25&&MidOn.Contains(TEXT("AS THE ARRAY STANDS $34")),TEXT("TUNE21: the upkeep line is on both sheets with s47.econ.Tune21 1 and on neither with 0; the mid-week bill still carries it"));
    Cv->Set(Was,ECVF_SetByCode);
   }
  }
  const int32 Week2=ReviewPowerFor(2,Econ.AvailableDishCount())+ReviewFuel;
  const int32 Short=FMath::Max(10,Week2-ArrearsCap+10); // ECON-R3: the doubled tariff makes week two $92 with every antenna out; what is carried stays under ArrearsCap
  Econ.Cash=Short;Econ.TestAdvance(7*86400);Econ.StepWeeklyReview();
  Check(Week2-Short<ArrearsCap&&Econ.Budget()==0&&Econ.Arrears()==Week2-Short&&Econ.Debt()==0,TEXT("Time: short of money it takes what is there, carries the rest, and never touches the requisition"));
  FS47FreeformSession EconAgain(nullptr);EconAgain.Begin(S47J::Read(S47J::Write(Econ.Save())));
  Check(EconAgain.Arrears()==Week2-Short&&EconAgain.NextReviewDay()==22,TEXT("Time: what is carried survives a Continue, and is not charged again"));
  auto OldEcon=Econ.Save();OldEcon->RemoveField(TEXT("reviewWeek"));OldEcon->RemoveField(TEXT("carried"));S47J::Set(OldEcon,TEXT("cash"),60);
  FS47FreeformSession OldGame(nullptr);OldGame.Begin(OldEcon);OldGame.TestLiveRules();OldGame.StepWeeklyReview();
  Check(OldGame.Budget()==60&&OldGame.Arrears()==0,TEXT("Time: an older save on day fifteen is not charged for the weeks behind it"));
  {
   // LOOP-R8B-20261117: what goes over the carry limit is written off on the sheet, by name, not dropped without a word.
   FS47FreeformSession Over(nullptr);Over.Begin(nullptr);Over.TestLiveRules();
   Over.Carried=ArrearsCap;Over.Cash=5;const int32 Due=Over.ProjectedBill();Over.TestAdvance(7*86400);Over.StepWeeklyReview();
   const FString Sheet=Over.FindingText(TEXT("week-review-1"));const int32 Off=Due-5-ArrearsCap;
   Check(Off>0&&Over.Arrears()==ArrearsCap&&Over.Budget()==0&&Sheet.Contains(FString::Printf(TEXT("WRITTEN OFF ABOVE THE $%d CARRY LIMIT $%d"),int32(ArrearsCap),Off)),*FString::Printf(TEXT("LOOP-R8B: $%d over the carry limit is written off on the sheet, by name"),Off));
   Check(!Econ.FindingText(TEXT("week-review-1")).Contains(TEXT("WRITTEN OFF"))&&ForgivenLine(0).IsEmpty(),TEXT("LOOP-R8B: a sheet with nothing written off has no such line"));
   Over.Stop();
   // Two days before a sheet, when it comes to more than the budget holds: days 6 and 13, not 5, 7 or 8, and not when it is covered.
   Check(BillWarnDue(6,8,90,60)&&BillWarnDue(13,15,90,60)&&!BillWarnDue(6,8,50,60)&&!BillWarnDue(5,8,90,60)&&!BillWarnDue(7,8,90,60)&&!BillWarnDue(8,8,90,60)&&!BillWarnDue(14,15,90,60),TEXT("LOOP-R8B: the sheet's warning on days 6 and 13, only when it comes to more than the budget"));
   FS47FreeformSession Warn(nullptr);Warn.Begin(nullptr);Warn.TestLiveRules();Warn.Cash=0;Warn.TestAdvance(5*86400+3600);
   const int32 Was=Warn.BillWarnedDay;const bool bFired=Warn.StepBillWarning();const bool bAgain=Warn.StepBillWarning();
   // R8D-20261117 (review): fired or not, as StepBillWarning says it; and not with the money to cover the sheet
   FS47FreeformSession Covered(nullptr);Covered.Begin(nullptr);Covered.TestLiveRules();Covered.TestAdvance(5*86400+3600);Covered.Cash=Covered.ProjectedBill()+100;
   const bool bCovered=Covered.StepBillWarning();
   Check(Warn.Day()==6&&Was!=6&&bFired&&!bAgain&&Warn.BillWarnedDay==6&&Covered.Day()==6&&!bCovered&&Warn.ProjectedBill()>0&&(BillWarnText(Warn.ProjectedBill(),0).Contains(TEXT("$0 in the budget"))||BillWarnText(Warn.ProjectedBill(),0).Contains(TEXT("$0 cash on hand"))),
    TEXT("LOOP-R8B: the warning fires once on day 6 when short, not again the same day, not when the budget covers the sheet; it names the sheet so far and the budget"));
   Warn.Stop();Covered.Stop();
  }
  Econ.Stop();EconAgain.Stop();OldGame.Stop();
  // The running costs: a recording nobody can read costs Ward's re-check on the sheet.
  FS47FreeformSession Fees(nullptr);Fees.Begin(nullptr);Fees.TestLiveRules();
  Fees.Work[0].Stage=EJobStage::Filed;Fees.Work[0].CaseTest=-1;Fees.Work[0].Day=1;Fees.Work[0].RecordingSoundVersion=2;Fees.Work[0].RecordingQuality=.1;
  Fees.Cash=200;const int32 FeeStart=Fees.Budget();Fees.TestAdvance(7*86400);Fees.StepWeeklyReview();
  Check(Fees.Budget()==FeeStart-ReviewPowerFor(1,Fees.AvailableDishCount())-ReviewFuel-PoorRecordFee&&Fees.FindingText(TEXT("week-review-1")).Contains(TEXT("RE-CHECK")),TEXT("Time: Ward charges for a recording nobody can read, on the sheet, and not much"));
  Check(WearCap+FilmCap+FeeCap+TapeCap+RepairCap+ReviewPowerFor(4,0)+ReviewFuel<=(Tune21()?260:170)&&WearCap+FilmCap+FeeCap+TapeCap+RepairCap+ReviewPowerFor(4,0)+ReviewFuel<7*3*(PayAfterDays(0)+OnTimeBonus+CleanBonus)+(Tune21()?SideCapNow():0),TEXT("ECON-R3/TUNE21: the worst week (week four, every antenna out, every cost at its cap) costs at most $260 ($170 old), under a week of three good cards plus the field allowance ($189 alone, old)"));
  Check(ReviewPowerFor(1,0)<ReviewPowerFor(2,0)&&ReviewPowerFor(3,0)<ReviewPowerFor(4,0)&&ReviewPowerFor(1,0)==64+UpkeepRamp(1)&&ReviewPowerFor(4,0)==91+UpkeepRamp(4),TEXT("ECON-R3/TUNE21: the fault tariff goes up with the weeks, $64 to $91 with every antenna out, $89 to $161 with the rising upkeep"));
  Check(ReviewPowerFor(1,12)-ReviewPowerFor(1,16)==8&&2*25<=6*(ReviewPowerFor(2,12)-ReviewPowerFor(2,16))&&2*25>=4*(ReviewPowerFor(4,12)-ReviewPowerFor(4,16)),TEXT("ECON-R3: the east branch (two $25 relays, four antennas back) saves $8 to $12 a week: it pays for itself in four to six weeks"));
  Check(ReviewPowerFor(1,12)==40+UpkeepRamp(1)&&ReviewPowerFor(1,13)<ReviewPowerFor(1,12)&&ReviewPowerFor(4,26)<ReviewPowerFor(4,25)&&ReviewPowerFor(4,27)==ReviewPowerBase+UpkeepRamp(4),TEXT("CHAIN-5-20261109: every repaired antenna makes the sheet cheaper, a full array costs the base only"));
  {
   // M7: gear broken in the field goes on the next sheet once, then is cleared
   FS47FreeformSession Br(nullptr);Br.Begin(nullptr);Br.TestLiveRules();Br.BreakGear(TEXT("flashlight"),4);Br.BreakGear(TEXT("flashlight"),40);
   Br.Cash=200;const int32 B0=Br.Budget(),Due=Br.RepairsDue();Br.TestAdvance(7*86400);Br.StepWeeklyReview();
   Check(Due==RepairCap&&Br.Budget()==B0-ReviewPowerFor(1,Br.AvailableDishCount())-ReviewFuel-Due&&Br.RepairsDue()==0&&Br.FindingText(TEXT("week-review-1")).Contains(TEXT("REPAIRS")),TEXT("M7: field repairs go on the next sheet, capped, and only once"));
   Br.Stop();
  }
  Fees.Stop();
  // Being taken, in the session's books.
  FS47FreeformSession Gone(nullptr);Gone.Begin(nullptr);Gone.TestLiveRules();Gone.TestAdvance(86400+17*3600.);
  const double Safe=Gone.Clock();Gone.Work.Last().Stage=EJobStage::Pointed;Gone.TakenAway(5*3600.);const FString Cost=Gone.TakenCosts(Safe);
  const auto* LostCase=Gone.CaseFile().Get(FS47FreeformCases::LostLine);
  Check(LostCase&&LostCase->bOpen&&Cost.Contains(TEXT("half rate"))&&Gone.Work.Last().Stage==EJobStage::New&&Gone.Work.Last().bDocked&&Gone.JobPay(Gone.Work.Last())==(PayAfterDays(1)+OnTimeBonus+S47LoopLedger::VirgoPayFor(Gone.Work.Last().Slot,Gone.Work.Last().Source,Gone.Work.Last().CaseTest))/2,TEXT("Taken: the case opens, today's cards go in at half rate, and a pointed array has to be pointed again"));
  Gone.LostTimeTrace(1);Check(Gone.HasFinding(TEXT("lost_ground"))&&FS47FreeformCases::LineForFinding(TEXT("lost_clock"))==FS47FreeformCases::LostLine,TEXT("Taken: going back gives the case a trace"));
  // Critic round 5: one trace of the lost hours is not a case carried through; the clock at OPS as well is.
  {const bool bOne=Gone.CaseSupported(FS47FreeformCases::LostLine);FS47FreeformSession Both(nullptr);Both.Begin(S47J::Read(S47J::Write(Gone.Save())));Both.TestLiveRules();Both.LostTimeTrace(0);
   Check(!bOne&&Both.CaseSupported(FS47FreeformCases::LostLine),TEXT("Taken: one trace of the lost hours has nothing behind it for Ward; the OPS clock and the place together have"));Both.Stop();}
  FS47FreeformSession GoneAgain(nullptr);GoneAgain.Begin(S47J::Read(S47J::Write(Gone.Save())));
  Check(GoneAgain.Work.Last().bDocked&&GoneAgain.CaseFile().Get(FS47FreeformCases::LostLine)->bOpen,TEXT("Taken: all of that survives a Continue"));
  Check(GoneAgain.ConcludeCase(FS47FreeformCases::LostLine,1)&&GoneAgain.CaseFile().HasAccess(TEXT("access.lostHours")),TEXT("Taken: an assessment can be filed, and opens what follows"));
  Gone.Stop();GoneAgain.Stop();
 }
 { // LOOP-SIMPLE-20261124 (Tom 24 Nov: the loop simpler, each change behind its switch, 0 = old): the four switches' own checks
  using FCv=FSwitchScope;
  { // s47.econ.EvidenceLeads: the card a dollar less, the allowance $120, a source's photograph by its quality
   bool bBase=false,bCap=false,bPhoto=false;int32 Low=-1,High=-1,Flat=-1;
   {
    const FCv On(TEXT("s47.econ.EvidenceLeads"),1);
    bBase=!Tune21()||(PayAfterDays(0)==3&&PayAfterDays(1)==3&&PayAfterDays(2)==2&&PayAfterDays(3)==1&&PayAfterDays(30)==1);
    FS47FreeformSession L(nullptr);L.Begin(nullptr);L.TestLiveRules();
    const int32 A=L.EarnSide(SideCapLead-20,TEXT("test")),B=L.EarnSide(50,TEXT("test"));
    bCap=SideCapNow()==SideCapLead&&A==SideCapLead-20&&B==20&&L.SideLeftThisWeek()==0;
    FS47FreeformDirector::FPhotoClaim C;C.Id=TEXT("strange.pale.n3");C.SourceId=TEXT("src.n3.1");
    C.Quality=.02;Low=FS47FreeformDirector::ClaimReward(C);C.Quality=.3;High=FS47FreeformDirector::ClaimReward(C);
    FS47FreeformDirector::FPhotoClaim P;P.Id=TEXT("strange.place.n9.saucer_rock");P.SourceId=TEXT("src.n9.1");P.Quality=.5;
    bPhoto=High==2*FS47FreeformDirector::StrangeBase(TEXT("pale"))&&Low<High&&Low>=FS47FreeformDirector::StrangeBase(TEXT("pale"))*3/4&&FS47FreeformDirector::ClaimReward(P)==FS47FreeformDirector::StrangeBase(TEXT("place"));
    L.Stop();
   }
   {
    const FCv Off(TEXT("s47.econ.EvidenceLeads"),0);
    bBase&=!Tune21()||(PayAfterDays(0)==4&&PayAfterDays(2)==3);
    FS47FreeformSession L(nullptr);L.Begin(nullptr);L.TestLiveRules();
    bCap&=SideCapNow()==SideCap&&L.EarnSide(SideCapLead,TEXT("test"))==SideCap;
    FS47FreeformDirector::FPhotoClaim C;C.Id=TEXT("strange.pale.n3");C.SourceId=TEXT("src.n3.1");C.Quality=.3;Flat=FS47FreeformDirector::ClaimReward(C);
    bPhoto&=Flat==FS47FreeformDirector::StrangeBase(TEXT("pale"));
    L.Stop();
   }
   Check(bBase,TEXT("LOOP-SIMPLE: with s47.econ.EvidenceLeads a card's base is $3 on its day and the next, then $2, then $1 ($4, $3 with 0)"));
   Check(bCap,*FString::Printf(TEXT("LOOP-SIMPLE: the field allowance is $%d a week with s47.econ.EvidenceLeads, $%d with 0"),int32(SideCapLead),int32(SideCap)));
   Check(bPhoto,*FString::Printf(TEXT("LOOP-SIMPLE: a photograph at a field source pays by its quality ($%d poor, $%d good; $%d flat with 0); a place's own stays flat"),Low,High,Flat));
   // Week one, after its sheet, with 11 antennas in service as the 30-night proof had them (0.9.193: desk only, earned $246, $27 of it
   // in three case tests, unpaid now). The desk-only player: the proof's cards a dollar less each (22 paid cards in week one, 21 after).
   // The player who also goes out three nights: three cards fewer, two photographs at sources ($40 good, $27 fair), a logger tape ($6),
   // a jar to Dr. Ward ($8), two firsts of their kind and one close work outside the allowance, and the field's costs on the sheet
   // (truck wear at its cap, two prints, one cassette).
   const FCv On(TEXT("s47.econ.EvidenceLeads"),1);
   const int32 Cut=PayAfterDaysFor(0,true)-PayAfterDaysLead(0);
   const int32 Earned[4]={246-27-22*Cut,195-21*Cut,205-21*Cut,195-21*Cut};
   bool bDesk=true;int32 Net[4];
   for(int32 W=0;W<4;++W){Net[W]=Earned[W]-(ReviewPowerFor(W+1,11,true)+ReviewFuel);bDesk&=Net[W]>=0;}
   const int32 Card=PayAfterDaysLead(0)+OnTimeBonus+CleanBonus;
   const int32 Photos=FS47FreeformDirector::SourceReward(20,.25)+FS47FreeformDirector::SourceReward(20,.12);
   const int32 Allowance=FMath::Min(int32(SideCapLead),Photos+LoggerPay+8),Outside=2*FirstKindPay+CloseWorkPay,FieldCosts=WearCap+2*FilmPerPrint+TapePerTake;
   const int32 FieldNet=Earned[0]-3*Card+Allowance+Outside-(ReviewPowerFor(1,11,true)+ReviewFuel+FieldCosts);
   Check(Tune21()&&UpkeepFirst()==40&&bDesk&&Net[0]>=0&&Net[0]<=150&&FieldNet>=Net[0]+50,
    *FString::Printf(TEXT("LOOP-SIMPLE: week one desk-only keeps $%d after its $%d sheet (weeks 2-4: $%d, $%d, $%d, never under nothing); out in the field too $%d (allowance $%d, outside it $%d, field costs $%d)"),
     Net[0],ReviewPowerFor(1,11,true)+ReviewFuel,Net[1],Net[2],Net[3],FieldNet,Allowance,Outside,FieldCosts));
  }
  { // s47.loop.DeckDecides: the station retains the odd take itself; the reel deck is the next step named
   FS47FreeformSession D(nullptr);D.Begin(nullptr);FJob& K=D.Work[0];K.bAnomaly=true;K.CaseTest=-1;K.Phenomenon.Empty();K.Stage=EJobStage::Recorded;K.bPrinted=false;K.bAudioReviewed=false;
   bool bNoM=false,bWords=false;FString Waits,Kept;
   {
    const FCv On(TEXT("s47.loop.DeckDecides"),1);
    bNoM=!D.DeckRetain()&&RetainWaits(K); // no world, no paper: the old step stands, never a silent skip
    Waits=D.JobNextAction(K);K.bPrinted=true;Kept=D.JobNextAction(K);K.bPrinted=false;
    bWords=FString(DeckNextLine()).Contains(TEXT("REEL DECK"))&&!FString(DeckNextLine()).Contains(TEXT("RECORD tab"))&&S47LoopLedger::PulsarControl().Contains(TEXT("kept by itself"))&&!S47LoopLedger::ReferenceControl().Contains(TEXT("RETAIN TAKE"));
   }
   {
    const FCv Off(TEXT("s47.loop.DeckDecides"),0);
    bWords&=S47LoopLedger::PulsarControl().Contains(TEXT("RETAIN TAKE on the RECORD tab"));
    bNoM&=!D.DeckRetain();
   }
   Check(bNoM&&Waits.Contains(TEXT("RETAIN THE TAKE"))&&Kept.StartsWith(TEXT("REEL DECK")),*(TEXT("LOOP-SIMPLE: with s47.loop.DeckDecides a take the station could not keep still asks for RETAIN TAKE; once kept the task line names the reel deck: ")+Kept));
   Check(bWords,TEXT("LOOP-SIMPLE: the card's words say the odd take is kept by itself with s47.loop.DeckDecides, and RETAIN TAKE on the RECORD tab with 0"));
   D.Stop();
  }
  { // s47.loop.AutoFile: a routine card is stamped filed in the binder as OPS registers it; anomalies, case tests and the first shift's not
   const auto Register=[](int32 On,bool& bStamped,FString& Said,bool& bWho)
   {
    const FCv Cv(TEXT("s47.loop.AutoFile"),On);
    FS47FreeformSession R(nullptr);R.Begin(nullptr);R.Tutorial=0;R.TestLiveRules();R.AddDay(2);R.DayNumber=2;R.WorldClock=86400.+21*3600.;
    const int32 Card=R.Work.IndexOfByPredicate([](const FJob& X){return X.Day==2&&X.Slot==1&&X.bGenerated&&X.CaseTest<0;});
    bool bReg=false;bStamped=false;Said.Reset();bWho=false;
    if(Card>=0)
    {
     FJob& Jb=R.Work[Card];Jb.bAnomaly=false;
     FJob Odd=Jb;Odd.bAnomaly=true;FJob Test=Jb;Test.CaseTest=0;
     bWho=R.AutoFiles(Jb)==(On!=0)&&!R.AutoFiles(Odd)&&!R.AutoFiles(Test);
     Jb.Stage=EJobStage::Recorded;Jb.RecordingSoundVersion=2;Jb.RecordingQuality=.95;Jb.SkyBy=1;R.Selected=Card;
     bReg=R.RegisterComparison(TEXT("normal"))&&R.Work[Card].Stage==EJobStage::Filed;
     bStamped=R.BinderFiled.Contains(R.Work[Card].Id);Said=R.Feedback;
    }
    R.Stop();return bReg;
   };
   bool bOnStamp=false,bOffStamp=true,bOnWho=false,bOffWho=false;FString OnSaid,OffSaid;
   const bool bOn=Register(1,bOnStamp,OnSaid,bOnWho),bOff=Register(0,bOffStamp,OffSaid,bOffWho);
   Check(bOn&&bOff&&bOnStamp&&!bOffStamp&&bOnWho&&bOffWho&&OnSaid.Contains(TEXT("filed in the binder by itself"))&&OffSaid.Contains(TEXT("EARLIER WORK")),
    TEXT("LOOP-SIMPLE: with s47.loop.AutoFile a routine card is filed and stamped in the binder when OPS registers it, an anomaly or a case test is not; with 0 no stamp, the old words"));
  }
  { // s47.econ.OneLineBill: one upkeep line and the repairs, the same money; no mid-week sheet
   const auto Sheet=[](int32 On,int32& Cash,int32& Owed,FString& Text)
   {
    const FCv Cv(TEXT("s47.econ.OneLineBill"),On);
    FS47FreeformSession B(nullptr);B.Begin(nullptr);B.TestLiveRules();B.BreakGear(TEXT("flashlight"),4);
    B.Work[0].Stage=EJobStage::Filed;B.Work[0].CaseTest=-1;B.Work[0].Day=1;B.Work[0].RecordingSoundVersion=2;B.Work[0].RecordingQuality=.1;
    B.Cash=60;B.Carried=10;B.TestAdvance(7*86400);B.StepWeeklyReview();
    Cash=B.Budget();Owed=B.Arrears();Text=B.FindingText(TEXT("week-review-1"));B.Stop();
   };
   int32 CashOn=0,CashOff=0,OwedOn=0,OwedOff=0;FString On,Off;
   Sheet(1,CashOn,OwedOn,On);Sheet(0,CashOff,OwedOff,Off);
   const int32 At=Off.Find(TEXT("TOTAL OF THIS WEEK'S CHARGES $"));const FString Total=At>=0?Off.Mid(At).Left(Off.Mid(At).Find(TEXT("\n"))):FString(TEXT("none"));
   Check(CashOn==CashOff&&OwedOn==OwedOff&&!Total.IsEmpty()&&On.Contains(Total+TEXT("\n"))&&On.Contains(TEXT("STATION UPKEEP: POWER, FUEL, TRUCK, FILM AND TAPE $"))&&On.Contains(TEXT("REPAIRS TO GEAR DAMAGED IN THE FIELD $4"))
    &&!On.Contains(TEXT("COUNTY LINE"))&&!On.Contains(TEXT("FUEL AND STORES"))&&!On.Contains(TEXT("RE-CHECK"))&&Off.Contains(TEXT("COUNTY LINE"))&&Off.Contains(TEXT("RE-CHECK")),
    *FString::Printf(TEXT("LOOP-SIMPLE: with s47.econ.OneLineBill the weekly sheet is one upkeep line and the repairs, and charges the same (budget $%d/$%d, carried $%d/$%d, %s)"),CashOn,CashOff,OwedOn,OwedOff,*Total));
   const auto Mid=[](int32 Cv)
   {
    const FCv Bill(TEXT("s47.econ.OneLineBill"),Cv);
    FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();S.WorldClock=4*86400.+8*3600.+60;S.DayNumber=5;S.Cash=120;
    const bool bPrinted=S.StepMidWeekSheet()&&S.HasFinding(TEXT("midweek-sheet-1"));S.Stop();return bPrinted;
   };
   Check(!Mid(1)&&Mid(0)==S47LoopWeek1::On(),TEXT("LOOP-SIMPLE: no mid-week sheet with s47.econ.OneLineBill; with 0 it prints on day 5 as before"));
  }
 }
 {
  // The stores list: priced, waiting on something real, kept by name.
  FS47FreeformSession Shop(nullptr);Shop.Begin(nullptr);
  Check(!Shop.KitWaits(TEXT("magnetometer")).IsEmpty()&&!Shop.BuyKit(TEXT("magnetometer"))&&Shop.Budget()==StartCash,TEXT("Stores: nothing is sold before what it waits for"));
  Check(!Shop.KitWaits(TEXT("logger2")).IsEmpty()&&!Shop.KitWaits(TEXT("film")).IsEmpty()&&!Shop.KitWaits(TEXT("alarm")).IsEmpty()&&!Shop.BuyKit(TEXT("nonsense")),TEXT("Stores: each waits for its own thing"));
  Shop.RecordEvidence(TEXT("anything"),TEXT("a record"));
  Check(Shop.KitWaits(TEXT("cot")).IsEmpty()&&Shop.BuyKit(TEXT("cot"))&&Shop.HasKit(TEXT("cot"))&&Shop.Budget()==StartCash-20&&!Shop.BuyKit(TEXT("cot")),TEXT("Stores: paid for once, at the price it says"));
  Check(!Shop.KitWaits(TEXT("magnetometer")).IsEmpty(),TEXT("Stores: a record at the station does not open the magnetometer"));
  Shop.RecordEvidence(TEXT("place_windmill"),TEXT("a place"));
  Check(Shop.KitWaits(TEXT("magnetometer")).IsEmpty()&&Shop.KitPrice(TEXT("magnetometer"))==40,TEXT("Stores: the first place found opens the magnetometer, at full price, without being taken"));
  Shop.Cash=5;Shop.TestGiveKit(TEXT("alarm"));Check(!Shop.BuyKit(TEXT("alarm"))&&Shop.Budget()==5,TEXT("Stores: what is in hand is not sold again"));
  FS47FreeformSession ShopAgain(nullptr);ShopAgain.Begin(S47J::Read(S47J::Write(Shop.Save())));Check(ShopAgain.HasKit(TEXT("cot"))&&ShopAgain.HasKit(TEXT("alarm")),TEXT("Stores: what was bought survives a Continue"));
  auto Oldest=Shop.Save();Oldest->RemoveField(TEXT("kit"));FS47FreeformSession OldShop(nullptr);OldShop.Begin(Oldest);Check(!OldShop.HasKit(TEXT("cot")),TEXT("Stores: an older save has none, and reads without complaint"));
  S47J::Set(Oldest,TEXT("kit"),TArray<FString>{TEXT("cot"),TEXT("flying carpet")});FS47FreeformSession OddShop(nullptr);OddShop.Begin(Oldest);Check(OddShop.HasKit(TEXT("cot"))&&!OddShop.HasKit(TEXT("flying carpet")),TEXT("Stores: nonsense in a save is dropped"));
  Check(FS47FreeformCases::UnavailableReason(2,2,false).Contains(TEXT("unavailable"))&&FS47FreeformCases::UnavailableReason(2,2,true).IsEmpty(),TEXT("Two sites: real once the second logger is in hand"));
  Shop.Stop();ShopAgain.Stop();OldShop.Stop();OddShop.Stop();
  // CHAIN-2-20261109: what the field brings in opens it, money buys it; the week alone opens nothing on the truck.
  FS47FreeformSession Truck(nullptr);Truck.Begin(nullptr);Truck.DayNumber=8;
  Check(!Truck.KitWaits(TEXT("truck_tires")).IsEmpty()&&!Truck.KitWaits(TEXT("truck_rack")).IsEmpty()&&!Truck.KitWaits(TEXT("truck_engine")).IsEmpty(),TEXT("CHAIN-2: on day 8 the truck's upgrades still wait for something from out on the land"));
  Truck.RecordEvidence(TEXT("place_windmill"),TEXT("a place"));
  Check(Truck.KitWaits(TEXT("truck_tires")).IsEmpty()&&Truck.KitWaits(TEXT("truck_rack")).IsEmpty()&&Truck.KitWaits(TEXT("truck_tank")).IsEmpty()&&!Truck.KitWaits(TEXT("truck_engine")).IsEmpty(),TEXT("CHAIN-2: a place found opens the tires, the rack and the tank; the engine waits for two kinds of night record"));
  {
   // JEEP2-LAMPS-20261118: the lamp sets open and sell as the tires do, each on its own, and what is bought survives a Continue
   const int32 Before=Truck.Budget();Truck.Cash=FMath::Max(Truck.Cash,200);const int32 Had=Truck.Budget();
   const bool bOpen=Truck.KitWaits(TEXT("truck_lamps")).IsEmpty()&&Truck.KitWaits(TEXT("truck_lightbar")).IsEmpty();
   const bool bNone=FS47Outfit::LampsFor(&Truck)==0&&FS47Outfit::LampsFor(nullptr)==0;
   const bool bBought=Truck.BuyKit(TEXT("truck_lamps"))&&Truck.Budget()==Had-40&&!Truck.BuyKit(TEXT("truck_lamps"));
   const bool bOne=FS47Outfit::LampsFor(&Truck)==FS47Outfit::LampDriving;
   FS47FreeformSession Again(nullptr);Again.Begin(S47J::Read(S47J::Write(Truck.Save())));
   const bool bKept=FS47Outfit::LampsFor(&Again)==FS47Outfit::LampDriving&&Again.HasKit(TEXT("truck_lamps"))&&!Again.HasKit(TEXT("truck_lightbar"));
   auto Older=Truck.Save();Older->RemoveField(TEXT("kit"));FS47FreeformSession NoKit(nullptr);NoKit.Begin(Older);
   const bool bOldNone=FS47Outfit::LampsFor(&NoKit)==0;
   Again.TestGiveKit(TEXT("truck_lightbar"));const bool bBoth=FS47Outfit::LampsFor(&Again)==(FS47Outfit::LampDriving|FS47Outfit::LampRoofBar);
   Again.Stop();NoKit.Stop();Truck.TestTakeKit(TEXT("truck_lamps"));Truck.Cash=Before;
   Check(bOpen&&bNone&&bBought&&bOne&&bKept&&bOldNone&&bBoth,*FString::Printf(TEXT("JEEP2-LAMPS: a place found opens the two lamp sets; the driving lamps sell once for $40 and are then the only set fitted, saved and read back, an older save has none, the roof bar is its own set (open %d none %d bought %d one %d kept %d old %d both %d)"),bOpen,bNone,bBought,bOne,bKept,bOldNone,bBoth));
  }
  Truck.RecordEvidence(TEXT("cattle_ring_d7"),TEXT("a ring"));Truck.RecordEvidence(TEXT("carcass_d7"),TEXT("a cow"));
  Check(Truck.KitWaits(TEXT("truck_engine")).IsEmpty()&&!Truck.KitWaits(TEXT("rdf")).IsEmpty(),TEXT("CHAIN-2: two kinds of night record open the engine; the direction finder waits for day 15"));
  Truck.DayNumber=15;Check(!Truck.KitWaits(TEXT("rdf")).IsEmpty(),TEXT("CHAIN-2: on day 15 the direction finder still wants a third kind, or a field time that matched the array"));
  Truck.RecordEvidence(TEXT("minute_yes_F-0012"),TEXT("SAME MINUTE ON ARRAY: YES"));Check(Truck.KitWaits(TEXT("rdf")).IsEmpty(),TEXT("CHAIN-2: a field time that matched the array opens the direction finder"));
  Truck.Stop();
  Check(FieldRecordKey(TEXT("place_windmill"))&&!FieldRecordKey(TEXT("place_windmill_needle"))&&FieldRecordKey(TEXT("minute_no_F-0001"))&&FieldRecordKey(TEXT("carcass_d3"))&&!FieldRecordKey(TEXT("carrier_saro")),TEXT("CHAIN-2: a field record is a place, marks, what the night left out there, or a field time"));
  {
   // CHAIN-2-20261109: the same minute, with the feeder on the county road looked at, is a case with something from out on the land.
   FS47FreeformSession ChainDesk(nullptr);ChainDesk.Begin(nullptr);ChainDesk.TestLiveRules();
   const int32 ChainLine=FS47FreeformCases::MysteryLine;
   for(int32 ChainClue=0;ChainClue<FS47FreeformCases::ClueCount;++ChainClue)ChainDesk.RecordEvidence(FS47FreeformCases::Def(ChainLine).Mystery->Clues[ChainClue].Finding,ChainDesk.CaseFile().ClueText(ChainLine,ChainClue));
   int32 ChainCause=0;while(ChainCause<FS47FreeformCases::CauseCount-1&&ChainDesk.CaseFile().Excluded(ChainLine,ChainCause))++ChainCause;
   const bool bFiled=ChainDesk.CaseSupported(ChainLine)&&ChainDesk.ConcludeCase(ChainLine,ChainCause);
   Check(bFiled&&ChainDesk.CaseFromField(ChainLine)&&!ChainDesk.CaseFromField(FS47FreeformCases::LostLine),TEXT("CHAIN-2: the same minute with the remote feeder looked at counts as a case from out on the land; a case not carried through does not"));
   ChainDesk.Stop();
  }
 }
 Check(FS47FarmSite::ByDaylight(7*3600.)&&!FS47FarmSite::ByDaylight(2*3600.)&&!FS47FarmSite::ByDaylight(21*3600.),TEXT("Marks: daylight is the morning after"));
 {
  int32 Reads[3]={0,0,0};bool bStable=true;
  for(int32 D=1;D<=300;++D){const int32 R0=FS47FarmSite::DaylightRead(47,TEXT("farm"),D);++Reads[R0];bStable&=R0==FS47FarmSite::DaylightRead(47,TEXT("farm"),D);}
  Check(bStable&&Reads[0]>30&&Reads[1]>30&&Reads[2]>30,TEXT("Marks: the second look reads ordinary, undecided or strange, and looking again never changes it"));
  bool bWords=true;for(int32 R0=0;R0<3;++R0)for(bool bFarmSite:{true,false}){const FString T0=FS47FarmSite::DaylightText(R0,bFarmSite);bWords&=T0.Contains(TEXT("by daylight"))&&!T0.Contains(TEXT("records"));}
  Check(bWords,TEXT("Marks: every daylight record says what is there and no more"));
 }
 {bool bNamed=true;for(int32 L0=0;L0<FS47FarmSite::SecondCallLines;++L0)bNamed&=FS47FarmSite::SecondCallLine(L0,TEXT("the church")).Contains(TEXT("the church"));Check(bNamed,TEXT("Calls: every second call names the place and says nothing about what it is"));}
 Check(FS47FreeformCases::LineForFinding(TEXT("farm_trace_daylight_d3"))==2,TEXT("Marks: a daylight record goes to the visitors' case"));
 {
  // PT-FEEDER-20261109 (d37: «lights at the remote feeder», only sounds and a flickering lamp, the line never ticked off). A reported
  // place always gives at least one find, at every hour: an arrival record of its own for each tier and pick, naming the place, never
  // the same at two hours; a lead in OUT ON THE LAND (case 8) and a field record in the notebook; and the report is then done.
  bool bEvery=true,bApart=true;
  for(int32 T0=0;T0<FS47FarmSite::ArrivalTiers;++T0)for(int32 P0=0;P0<FS47FarmSite::ArrivalPicks;++P0)
  {
   const FString A0=FS47FarmSite::ArrivalText(T0,P0,TEXT("the remote feeder on the county road"));
   bEvery&=A0.StartsWith(TEXT("The remote feeder on the county road, "))&&A0.Contains(TEXT("dark patches in the dirt"))&&A0.Len()>80&&!FS47FarmSite::ArrivalToast(T0).IsEmpty()&&!A0.Contains(TEXT("47"));
   for(int32 T1=T0+1;T1<FS47FarmSite::ArrivalTiers;++T1)for(int32 P1=0;P1<FS47FarmSite::ArrivalPicks;++P1)bApart&=A0!=FS47FarmSite::ArrivalText(T1,P1,TEXT("the remote feeder on the county road"));
  }
  const FString Key=FS47FarmSite::ArrivalKey(TEXT("feeder"),2);
  FS47FreeformSession Out(nullptr);Out.Begin(nullptr);
  const bool bBefore=!FS47FarmSite::CheckedIn(Out,TEXT("feeder"),2,false);
  Out.RecordEvidence(Key,FS47FarmSite::ArrivalText(2,0,TEXT("the remote feeder on the county road")));
  const auto* Land=Out.CaseFile().Get(FS47FreeformCases::LandLine);
  const bool bLead=FS47FreeformCases::LineForFinding(Key)==FS47FreeformCases::LandLine&&FS47FreeformCases::LineForFinding(TEXT("lights_trace_feeder"))==FS47FreeformCases::LandLine
   &&FS47FreeformCases::LineForFinding(TEXT("lights_trace_feeder_daylight_d3"))==FS47FreeformCases::LandLine&&Land&&Land->bOpen&&Land->Leads.Contains(Key)&&Out.HasFinding(Key)&&Out.FieldRecordKept();
  const bool bDone=FS47FarmSite::CheckedIn(Out,TEXT("feeder"),2,false)&&!FS47FarmSite::CheckedIn(Out,TEXT("feeder"),3,false)&&!FS47FarmSite::CheckedIn(Out,TEXT("church"),2,false);
  FS47FreeformSession Looked(nullptr);Looked.Begin(nullptr);Looked.RecordEvidence(TEXT("lights_trace_church"),TEXT("Open ground outside the church, the night of the lights."));
  FS47FreeformSession Morning(nullptr);Morning.Begin(nullptr);Morning.RecordEvidence(TEXT("farm_trace_daylight_d3"),TEXT("Pasture at the Alderete place, by daylight."));
  const bool bOther=FS47FarmSite::CheckedIn(Looked,TEXT("church"),4,false)&&FS47FarmSite::CheckedIn(Morning,TEXT("farm"),2,false)&&FS47FarmSite::CheckedIn(Out,TEXT("motel"),2,true);
  const bool bNote=FS47FreeformDirector::ReportDoneWith(false,true,true)&&!FS47FreeformDirector::ReportDoneWith(true,true,true)&&!FS47FreeformDirector::ReportDoneWith(false,true,false)&&!FS47FreeformDirector::ReportDoneWith(false,false,true)
   // TOM-REPORTED-20261117: the lights seen at the place (gone up as he came, photographed) tick it without the marks; not while up, not another place
   &&FS47FreeformDirector::ReportDoneWith(false,true,false,FS47FreeformDirector::ReportWitnessedAt(TEXT("road:pullout_south"),TEXT("road:pullout_south")))&&!FS47FreeformDirector::ReportDoneWith(true,true,false,true)
   &&!FS47FreeformDirector::ReportWitnessedAt(TEXT("road:pullout_north"),TEXT("road:pullout_south"))&&!FS47FreeformDirector::ReportWitnessedAt(FString(),FString());
  Check(bEvery&&bApart&&bBefore&&bLead&&bDone&&bOther&&bNote,TEXT("Reported place: at every hour a find of its own, kept in the notebook and as a lead out on the land, and the report ticked off once the place is found or found empty"));
  // The big night has the night: marks standing tonight keep what they are, but nothing more comes and no second call goes out.
  FS47FarmSite Yield(nullptr);Yield.TestArm(5*86400.);const bool bWould=Yield.WillStandAt(4*86400.)&&!Yield.Nudged();
  Yield.YieldTo(TEXT("big_night"));
  Check(bWould&&!Yield.WillStandAt(4*86400.)&&Yield.Nudged()&&Yield.Yielded()&&Yield.VisitStage()==4&&Yield.Armed(),TEXT("Reported place: marks standing on the big night's night yield to it, and stay to be found"));
  Out.Stop();Looked.Stop();Morning.Stop();
 }
 {
  FS47FreeformSession Trust(nullptr);Trust.Begin(nullptr);
  Check(!Trust.DeputyOnRoute()&&Trust.SheriffTrust()==0,TEXT("Patrol: nobody has written to the county yet"));
  Trust.TestLiveRules();Trust.TestAdvance(86400);Trust.TakenAway(3600);Trust.TakenCosts(Trust.Clock()-3600);
  Check(Trust.ConcludeCase(FS47FreeformCases::LostLine,1)&&Trust.SheriffTrust()==1&&Trust.DeputyOnRoute(),TEXT("Patrol: any case carried to a conclusion and filed earns the county's trust, whatever it says"));
  Trust.Stop();
 }
 {
  // M7-HUD-20261109: the HUD's card (the place and the next thing, in seventy characters), the station goal by night, the letter first
  FS47FreeformSession H(nullptr);H.Begin(nullptr);
  auto Sv=S47J::Read(S47J::Write(H.Save()));H.Stop();
  if(const auto Fd=S47J::Obj(Sv,TEXT("field"))){FS47ArrayWear Aw;Aw.Start();S47J::Set(Fd,TEXT("arrayWear"),Aw.Save());}
  FS47FreeformSession G(nullptr);G.Begin(Sv);G.Tutorial=0;G.ServiceGuide=0;G.Cash=50;G.Loan=0;
  const auto* Next=G.Field&&G.Field->ArrayWear().bActive?G.Field->ArrayWear().NextBranch():nullptr;
  Check(Next!=nullptr,TEXT("HUD card: the fixture's array is worn and has a next branch"));
  const double Base=G.WorldClock-FMath::Fmod(G.WorldClock,86400.);
  if(Next)
  {
   FString Card;G.WorldClock=Base+10*3600.;
   const FString Work=G.AvailableActivities(&Card);
   Check(Work.Contains(TEXT("UNFINISHED OBSERVATIONS"))&&Card.StartsWith(TEXT("OPS // "))&&Card.Contains(TEXT("JOB CARDS UP"))&&!Card.Contains(TEXT("OF 27"))&&!Work.Contains(TEXT("OF 27"))&&Card.Len()<=S47HudGauges::CardMost,
    TEXT("D45: HUD card: the day's work in one short line; the array count is not repeated on it (it stands on the STATION GOAL line)"));
   Check(G.StationGoalLine().Contains(TEXT("REPAIR THE"))&&!G.StationGoalLine().Contains(TEXT("DAYLIGHT")),TEXT("Station goal: by day, the repair"));
   { // PT160 (playtest d160, 421): a plain fault's NOW line by its kind, the relay only for the old relay order
    const FString Fuse=ServiceFaultLineOf(TEXT("S-05"),true,TEXT("NO POWER")),Relay=ServiceFaultLineOf(TEXT("S-05"),false,FString());
    Check(Fuse.StartsWith(TEXT("S-05 / Off remote, NO POWER."))&&!Fuse.Contains(TEXT("relay"))&&Relay.Contains(TEXT("replace the relay"))&&ServiceFaultLineOf(FString(),true,TEXT("NO POWER")).IsEmpty()
     &&G.ServiceFaultLine().IsEmpty()==!(G.Field&&G.Field->HasArrayFault()),TEXT("PT160: NOW names a plain array fault by how it reads (NO POWER), not \"replace the relay\"; no fault, no line"));
   }
   // D45-20261110: the count is the live one, and the line says what this repair brings back
   Check(G.ArrayUpCount()==27-G.Field->ArrayWear().DownCount()&&G.StationGoalLine().Contains(FString::Printf(TEXT("ARRAY %d OF 27"),G.ArrayUpCount()))
    &&G.StationGoalLine().Contains(FString::Printf(TEXT("(+%d ANTENNAS)"),Next->Dishes.Num())),TEXT("D45: Station goal: the live array count once, and what the next repair brings back"));
   G.WorldClock=Base+2.5*3600.;
   Check(G.StationGoalLine().Contains(TEXT("WAITS FOR DAYLIGHT"))&&!G.StationGoalLine().Contains(TEXT("REPAIR THE")),TEXT("Station goal: at 02:30 it waits for daylight"));
   G.WorldClock=Base+.5*3600.;const bool bLate=!G.StationGoalLine().Contains(TEXT("DAYLIGHT"));G.WorldClock=Base+6*3600.;
   Check(bLate&&!G.StationGoalLine().Contains(TEXT("DAYLIGHT"))&&GoalWaits(Base+1*3600.)&&GoalWaits(Base+5.9*3600.)&&!GoalWaits(Base+23*3600.),TEXT("Station goal: it waits from one in the morning until six, not before or after"));
   for(FJob& J:G.Work)J.Stage=EJobStage::Filed;
   const bool bParts=G.Field->BranchNeeds(*Next).IsEmpty();
   G.WorldClock=Base+10*3600.;Card.Reset();G.AvailableActivities(&Card);
   Check(Card.StartsWith(FString(TEXT("ANTENNA "))+Next->Junction+TEXT(" // "))&&Card.Contains(bParts?TEXT("PARTS IN HAND"):TEXT("NEEDS"))&&Card.Len()<=S47HudGauges::CardMost,TEXT("HUD card: with the day's work done, the antenna and the repair"));
   G.WorldClock=Base+2.5*3600.;Card.Reset();const FString Night=G.AvailableActivities(&Card);
   // TASKS-TEN-20261113 (change 3): waiting for daylight is no task: the card says the night's own line, the wait is the half-line after it
   Check(Night.Contains(TEXT("WAITS FOR DAYLIGHT"))&&Night.Find(TEXT("STATION GOAL / "))>0&&!Card.Contains(TEXT("WAITS FOR DAYLIGHT"))&&Card.StartsWith(TEXT("OPS // "))&&Card.Len()<=S47HudGauges::CardMost
    &&G.HudObjective()==Card,TEXT("HUD card: at 02:30 the station goal's wait for daylight is only the half-line after the night's own line, never the card (TASKS-TEN change 3)"));
  }
  // every task the jobs and the first shift can give fits the card
  bool bFits=true;FString Longest;
  auto Try=[&](const FString& Task){const FString C=S47HudGauges::CardLine(Task);if(C.Len()>S47HudGauges::CardMost||(C.IsEmpty()&&!Task.IsEmpty())){bFits=false;Longest=C;}};
  for(int32 Stage=0;Stage<=int32(EJobStage::Filed);++Stage)for(int32 Kind=0;Kind<8;++Kind)
  {
   FJob J=G.Work[0];J.Stage=EJobStage(Stage);J.bAnomaly=Kind>0;J.bControl=Kind>1&&Kind<6;J.ControlAt=Kind>2&&Kind<6?8:0;J.bAudioReviewed=Kind==5||Kind==7;
   // GAMEPLAY-LOOP-01: 6 and 7 are the extra-tick take, before and after its one listen
   J.Phenomenon=Kind==3?TEXT("wrong_source"):Kind==4?TEXT("duplicate_print"):Kind>=6?TEXT("extra_pulse"):TEXT("time_disagreement");Try(G.JobNextAction(J));
  }
  for(int32 T=1;T<=6;++T){G.Tutorial=T;Try(G.TutorialObjective());}
  G.Tutorial=0;Try(G.Objective());
  Check(bFits,*(FString(TEXT("HUD card: every job step and the first shift fit in seventy characters "))+Longest));
  Check(LetterWaits(TEXT("MAILBOX / A letter from Dr. Ward's office is in the box at the road."))&&LetterWaits(TEXT("OPS / There is a letter from Dr. Ward's office in the tray."))
   &&LetterWaits(TEXT("OPS / Dr. Ward's assessment is in the tray."))&&!LetterWaits(TEXT("SARO under review / Dr. Ward assesses the station on May 12."))&&!LetterWaits(FString()),
   TEXT("HUD card: Ward's letter or her assessment, in the box or the tray, comes before the day's work"));
  G.Stop();
 }
 auto Future=S47J::New();S47J::Set(Future,TEXT("v"),2);R.Begin(Future);Check(!R.Active(),TEXT("Unknown Freeform save revisions do not restart a fresh session"));
 OK&=MinuteSelfTest(Lines); // LOOP-3-20261109 (S47FreeformMinute.cpp)
 OK&=CloseEncounterSelfTest(Lines); // CLOSE-ENCOUNTERS-20261118 (S47CloseEncounter.cpp)
 OK&=SkySelfTest(Lines); // RX-ACQUIRE-SKY-20261113 (S47FreeformSky.cpp, S47SkyAcquire.cpp, SS47SkyChart.cpp)
 S.Stop();R.Stop();return OK;
}
UE_ENABLE_OPTIMIZATION_SHIP

bool FS47FreeformSession::ValidJournalHint(const FString& Id)const
{
 for(int32 Line=0;Line<FS47FreeformCases::CaseCount;++Line)if(Id==FString::Printf(TEXT("field-plan/%d"),Line)){const auto* C=Cases.Get(Line);return C&&C->bOpen;}
 for(const auto& J:Work)if(Id==J.Id+FString::Printf(TEXT("/%d"),int32(J.Stage)))return true;
 return ServiceGuide>0&&Id==FString::Printf(TEXT("service/%d"),ServiceGuide);
}
bool FS47FreeformSession::ValidJournalEntry(const FString& Id)const
{return FS47Journal::Guide(Id)||(M&&M->Story&&M->Story->Docs().ContainsByPredicate([&](const FS47Doc& D){return D.Id==Id;}));}
int32 FS47FreeformSession::JournalHintLevel(const FString& Id)const{return Journal.Hints.FindRef(Id);}
int32 FS47FreeformSession::RevealJournalHint(const FString& Id){if(!ValidJournalHint(Id))return 0;int32& L=Journal.Hints.FindOrAdd(Id);L=FMath::Min(3,L+1);if(M&&M->Flow)M->Flow->RequestAutosave(false);return L;}
bool FS47FreeformSession::JournalEntryRead(const FString& Id)const{return Journal.Read.Contains(Id);}
void FS47FreeformSession::MarkJournalEntryRead(const FString& Id){if(ValidJournalEntry(Id)&&!Journal.Read.Contains(Id)){Journal.Read.Add(Id);if(M&&M->Flow)M->Flow->RequestAutosave(false);}}
