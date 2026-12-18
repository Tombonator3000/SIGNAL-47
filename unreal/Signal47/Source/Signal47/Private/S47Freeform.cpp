#include "S47Freeform.h"
#include "S47FreeformInternal.h"

namespace S47FreeformLocal
{
	FBasisEar BasisEar;
	FKeptEar KeptEar;
    bool Basis(int32 Source){return S47SignalBasis::On()&&S47SignalBasis::Known(Source);}
 void BasisBeep(US47Audio& A,const S47SignalBasis::FSound& S,double Delay){A.Beep(S.Hz,S.Len,S.Gain,float(FMath::Clamp(Delay,0.,.25)),S.Wave);}
 void BasisSounds(US47Audio& A,int32 Source,double From,double To,double Length,float C)
 {S47SignalBasis::Sounds(Source,From,To,Length,C,[&A](const S47SignalBasis::FSound& S){BasisBeep(A,S);});}
 void BasisTick(US47Audio& A,int32 Source,float C){S47SignalBasis::Tick(Source,C,[&A](const S47SignalBasis::FSound& S){BasisBeep(A,S,S.At);});}
   void InstrumentSounds(US47Audio& A,int32 Source,double From,double To,double Length,float C,const S47SignalInstrument::FHeard& H,double Far)
 {S47SignalBasis::Sounds(Source,From,To,Length,C,[&A,Source,&H,Far](const S47SignalBasis::FSound& S){S47SignalBasis::FSound X=S;S47SignalInstrument::Shape(X,Source,H);X.Gain*=float(Far);BasisBeep(A,X);});}
 void InstrumentTick(US47Audio& A,int32 Source,float C,double Far)
 {S47SignalBasis::Tick(Source,C,[&A,Far](const S47SignalBasis::FSound& S){S47SignalBasis::FSound X=S;X.Gain*=float(Far);BasisBeep(A,X,X.At);});}
  const FS47Profile& CardOf(const FS47FreeformSession::FJob& J){return J.bGenerated?J.Card.Receiver:FS47Observing::Runs()[FMath::Clamp(J.Source,0,3)].P;}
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
 double SafeNum(const S47J::FObj& O,const TCHAR* K,double D) { const double V=S47J::Num(O,K,D);return FMath::IsFinite(V)?V:D; }
 int32 SafeInt(const S47J::FObj& O,const TCHAR* K,int32 D) { return int32(FMath::Clamp(SafeNum(O,K,D),-100000000.,100000000.)); }
 bool Specialized(const FString& Id){return Id==TEXT("wrong_source")||Id==TEXT("time_disagreement")||Id==TEXT("duplicate_print");}
 bool MarkCoversTicks(double In,double Out){return In>=0&&In<=TicksIn&&Out>=TicksOut&&Out-In<=6;}
   uint32 TakeSeed(const FS47FreeformSession::FJob& J,int32 Tape){return HashCombine(GetTypeHash(J.Id),GetTypeHash(Tape*7919+J.Day));}
      float TakeClarity(const FS47FreeformSession::FJob& J)
 {
  if(S47SignalInstrument::On()&&J.RecordingSoundVersion>=1)if(const double Off=TrueOffDeg(J);Off!=0.)return S47SignalBasis::Clarity(J.RecordingQuality*S47SignalInstrument::TapeShare(Off));
  return S47SignalBasis::TakeClarity(J.RecordingSoundVersion,J.RecordingQuality);
 }
 int32 TapeSource(const FS47FreeformSession::FJob* J,bool bControl){return J&&!bControl&&S47SignalBasis::On()?J->Source:-1;}
   const S47SignalKept::FTake* KeptOf(const FS47FreeformSession::FJob* J,bool bControl)
 {return J&&!bControl&&S47SignalKept::On()&&Basis(J->Source)&&J->AsHeard.Source==J->Source&&J->AsHeard.Kept()?&J->AsHeard:nullptr;}
 void KeptSounds(US47Audio& A,const S47SignalKept::FTake& K,double From,double To,double Length,float Fallback)
 {S47SignalKept::Sounds(K,From,To,Length,Fallback,[&A](const S47SignalBasis::FSound& S){BasisBeep(A,S);});}
 void KeptTick(US47Audio& A,const S47SignalKept::FTake& K,double At,float Fallback)
 {S47SignalKept::Tick(K,At,Fallback,[&A](const S47SignalBasis::FSound& S){BasisBeep(A,S,S.At);});}
   FString MarkedAsHeard(const FS47FreeformSession::FJob& J)
 {
  const S47SignalKept::FTake* Kp=KeptOf(&J);
  if(!Kp||J.MarkStart<0||J.MarkEnd<J.MarkStart)return FString();
  const FString Said=S47SignalKept::Stretch(*Kp,J.MarkStart,J.MarkEnd);
  return Said.IsEmpty()?FString():FString(TEXT("MARKED STRETCH AS HEARD / "))+Said+TEXT("\n");
 }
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
 ECaseCondition CaseCondition(int32 Line,int32 Test){return FS47FreeformCases::Def(Line).Tests[FMath::Clamp(Test,0,FS47FreeformCases::TestCount-1)].Condition;}
 FString CaseTestName(int32 Line,int32 Test){return FS47FreeformCases::Def(Line).Tests[FMath::Clamp(Test,0,FS47FreeformCases::TestCount-1)].Name;}
  FString LateStep(int32 Line,const TMap<FString,FString>& Kept)
 {
  if(Line<FS47FreeformCases::LateFirst||FS47FreeformCases::UnavailableReason(Line,0).IsEmpty())return FString();
  if(const auto* Y=FS47FreeformCases::Def(Line).Mystery)for(const auto& Clue:Y->Clues)if(!Kept.Contains(Clue.Finding)){FString Place=Clue.Place;if(Place.Len()>1&&FChar::IsLower(Place[1]))Place[0]=FChar::ToLower(Place[0]);return TEXT("look at ")+Place+TEXT(", or file your assessment");}
  return TEXT("file your assessment");
 }
  FString JoinAnd(const TArray<FString>& L)
 {
  if(L.Num()<=1)return L.Num()?L[0]:FString();
  FString Out;for(int32 I=0;I<L.Num();++I)Out+=(I==0?FString():I==L.Num()-1?FString(TEXT(" and ")):FString(TEXT(", ")))+L[I];
  return Out;
 }
   FString DeskText(bool bKnown,bool bEarlier,double Minutes,int32 Tonight,double Hour,bool bEyes)  {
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
	// R8A-20261117 (the terminal critic: S13 on the grid, S-13 beside it): ARRAY STATUS writes antenna ids as its grid does, S13
FString R8aGridIds(FString Text)
{
 for(int32 I=Text.Len()-3;I>=0;--I)if(Text[I]==TEXT('S')&&Text[I+1]==TEXT('-')&&FChar::IsDigit(Text[I+2])&&(I==0||!FChar::IsAlpha(Text[I-1])))Text.RemoveAt(I+1);
 return Text;
}	// TURN-ENVELOPE-20261124 (s47.array.SlewTime): POINT ARRAY's move at a believable pace, each dish at its own speed for its own
// move so that they arrive together (S47ArrayWork::BelievableSlew: the angle at 2 deg/s, never quicker than Base, lengthened to at most 8 s);
// off: every dish at Base as before. The encoders (PointReady) and Settle wait for the real arrival either way.
void S47PointArrayAtPace(AS47Web* W,double Az,double El,double Base)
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
}	// A station file as pages: whole paragraphs where they fit, a long one broken between two sentences.
TArray<FString> S47StationPages(const FString& Text,int32 Wide,int32 Budget)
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
  int32 CaseStepRank(FS47FreeformSession::ECaseStep S)
 {
  using E=FS47FreeformSession::ECaseStep;
  switch(S){case E::Conclude:return 6;case E::RunPlan:return 5;case E::File:return 4;case E::ChooseTest:return 3;case E::Gather:return 2;case E::AwaitReply:return 1;case E::Closed:default:return 0;}
 }
}

namespace S47RestWake
{
 int64 SlotOf(double Clock){return FMath::IsFinite(Clock)?int64(FMath::FloorToDouble(Clock/SlotS)):0;}
 float Draw(bool bSeeded,int32 Seed,int32 Night,double StartClock,uint32 Salt)
 {
  if(!bSeeded)return FMath::FRand();
  const int64 C=SlotOf(StartClock);
  const uint32 K=Salt^(uint32(C)*2654435761u)^(uint32(C>>32)*40503u);
  return S47NightTally::DrawWith(Seed,Night,K);
 }
 bool SelfTest(TArray<FString>& Lines)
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

FS47FreeformSession::FS47FreeformSession(US47Main* Main):M(Main) { OfficePapers=MakeShared<FS47OfficePapers>(); }
 // STORY-OUT-20261123 (slice 5): before any office begins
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
  if(bDayTurned)if(FJob* StaleJob=Job())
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
FVector2D FS47FreeformSession::CrossOffsetNow()const{return Cross[FMath::Clamp(CrossPoint,0,4)];}
 // LOOP-DESK-20261120
void FS47FreeformSession::PointCross()
{
 Settle=CrossSample=0;if(M&&M->Web)M->Web->PointDishes(TargetAz()+Cross[CrossPoint].X,TargetEl()+Cross[CrossPoint].Y,2.2);
}
void FS47FreeformSession::PointBeamControl()
{
 FJob* J=Job();if(!J)return;J->BeamSettle=J->BeamSample=0;
 if(M&&M->Web)M->Web->PointDishes(TargetAz()+BeamOffsets[J->BeamPoint],TargetEl(),2.2);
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
namespace
{
 bool bEconTune21ForTest=true,bEconEvidenceLeadsForTest=true,bEconOneLineBillForTest=true,bEconEvidenceStandingForTest=true;
}
bool FS47FreeformSession::Tune21(){return bEconTune21ForTest;}
// LOOP-CASH-20261123: week one kept too much (the proof of 0.9.193: +$246 to night 7, +$164 after the first sheet). Two switches, see S47Freeform.h.
static TAutoConsoleVariable<int32> CVarCaseTestsUnpaid(TEXT("s47.econ.CaseTestsUnpaid"),1,TEXT("LOOP-CASH-20261123: 1 (default, Tom 24 Nov: week one inside $0-150): a case test is the case's own work and pays no card pay (its result, the first test's relay, the conclusion's access stand). 0: paid as a routine card (as approved 13 Nov)."));
static TAutoConsoleVariable<int32> CVarFirstSheet40(TEXT("s47.econ.FirstSheet40"),1,TEXT("LOOP-CASH-20261123: 1 (default, Tom 24 Nov: week one inside $0-150): the station's upkeep on the first weekly sheet is $40 (then $55, $70 from week three). 0: $25 (then $40, $55, $70, ECON-TUNE21 as approved 21 Nov). Only with Tune21 on."));
bool FS47FreeformSession::CaseTestsUnpaid(){return CVarCaseTestsUnpaid.GetValueOnAnyThread()!=0;}
int32 FS47FreeformSession::UpkeepFirst(){return CVarFirstSheet40.GetValueOnAnyThread()!=0?40:25;}
// LOOP-SIMPLE-20261124 (Tom 24 Nov: the loop is too advanced; ANALYSE-SPILLET-20261124 section 7, proposals 1, 2, 3 and 5).
static bool bDeckDecidesForTest=true;
static bool bAutoFileForTest=true;
bool FS47FreeformSession::EvidenceLeads(){return bEconEvidenceLeadsForTest;}
bool FS47FreeformSession::DeckDecides(){return bDeckDecidesForTest;}
bool FS47FreeformSession::AutoFile(){return bAutoFileForTest;}
S47LoopTest::FDeckDecidesHold::FDeckDecidesHold(bool bOn):bPrev(bDeckDecidesForTest){bDeckDecidesForTest=bOn;}
S47LoopTest::FDeckDecidesHold::~FDeckDecidesHold(){bDeckDecidesForTest=bPrev;}
S47LoopTest::FAutoFileHold::FAutoFileHold(bool bOn):bPrev(bAutoFileForTest){bAutoFileForTest=bOn;}
S47LoopTest::FAutoFileHold::~FAutoFileHold(){bAutoFileForTest=bPrev;}
bool FS47FreeformSession::SlipTruth(){return true;}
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
bool FS47FreeformSession::OneLineBill(){return bEconOneLineBillForTest;}
bool FS47FreeformSession::EvidenceStandingHold(){return bEconEvidenceStandingForTest;}
FS47FreeformSession::FEconTestHold::FEconTestHold(int32 InStanding,int32 InLeads,int32 InOneLine,int32 InTune21)
 :bPrevStanding(bEconEvidenceStandingForTest)
 ,bPrevLeads(bEconEvidenceLeadsForTest)
 ,bPrevOneLine(bEconOneLineBillForTest)
 ,bPrevTune21(bEconTune21ForTest)
{
 if(InStanding>=0)bEconEvidenceStandingForTest=InStanding!=0;
 if(InLeads>=0)bEconEvidenceLeadsForTest=InLeads!=0;
 if(InOneLine>=0)bEconOneLineBillForTest=InOneLine!=0;
 if(InTune21>=0)bEconTune21ForTest=InTune21!=0;
}
FS47FreeformSession::FEconTestHold::~FEconTestHold()
{
 bEconEvidenceStandingForTest=bPrevStanding;
 bEconEvidenceLeadsForTest=bPrevLeads;
 bEconOneLineBillForTest=bPrevOneLine;
 bEconTune21ForTest=bPrevTune21;
}
FS47FreeformSession::FSwitchScope::FSwitchScope(const TCHAR* Name,int32 Value)
{
 Cv=IConsoleManager::Get().FindConsoleVariable(Name);
 S47CasesWard::HoldSet(Cv,Value,Was,WasFlags); // review 24 Nov: at the console's priority, so a console or command-line value cannot refuse it
}
FS47FreeformSession::FSwitchScope::~FSwitchScope(){S47CasesWard::HoldRestore(Cv,Was,WasFlags);}
void FS47FreeformSession::JourneyLadder()
{
 if(FParse::Param(FCommandLine::Get(),TEXT("S47LoopSimple")))return;
 bDeckDecidesForTest=false;bAutoFileForTest=false;
 UE_LOG(LogTemp,Display,TEXT("S47: journey test on the old ladder (DeckDecides 0, AutoFile 0; -S47LoopSimple keeps them on)"));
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
