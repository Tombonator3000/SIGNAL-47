#include "S47FreeformInternal.h"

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
   // the test hold off: nothing of the record is read (and it stays in the save)
   {
    const S47SignalKept::FTestHold KeptOff(false);
    bOff=KeptOf(BJ)==nullptr&&MarkedAsHeard(KJ).IsEmpty()&&Back.Save().IsValid()&&BJ&&BJ->AsHeard.Kept();
   }
   Back.Stop();Prior.Stop();
  }
  Ks.Stop();
  Check(bSaved,TEXT("SIGNAL-EXT-04: a take kept as heard survives the session's Save and Continue exactly (its stretches, ticks and marks' words); the control tape carries none"));
  Check(bOld&&bOff,TEXT("SIGNAL-EXT-04: an older save's take (no record) and kept-as-heard off play and print as before; the record stays in the save"));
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
  S47LoopTest::FDayWorkHold DayHours(true);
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
    {S47LoopTest::FDayWorkHold Off(false);FS47FreeformSession DwOld(nullptr);DwOld.Begin(S47J::Read(S47J::Write(DayRun.Save())));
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
  S47LoopTest::FDayWorkHold OldHours(false); // DAY-WORK-20261124: the evening hours as they were (the day's own checks below)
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
  const FEconTestHold OldLead(-1,0,0);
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
    S47LoopTest::FDayWorkMoreHold DwmOn(true);S47LoopTest::FDayWorkWeeksHold DwmWeeks(0); // as before DAY-WORK-WEEKS (its own check below)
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
    S47LoopTest::FDayWorkMoreHold DwmOff(false);S47LoopTest::FDayWorkWeeksHold DwmWeeks(0);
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
   S47LoopTest::FDayWorkMoreHold DwwMore(true);S47LoopTest::FDayWorkWeeksHold DwwOn(1);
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
   { // ECON-FOLLOW-20261122: a routine card registered at OPS takes its write-up's 20 minutes of the clock, said
    // on the desk line; with the test hold off the clock is as it was; never past the next 08:00
    const auto Register=[](bool bOn,double At,double& Took,FString& Said)
    {
     const S47EconFollow::FTestHold HoldCard(true,true,bOn);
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
   FMidWeek MOff;MOff.Day=5;MOff.Power=34;MOff.Fuel=ReviewFuel;
   FMidWeek MOn=MOff;MOn.Upkeep=25;MOn.Power=34+25;
   FString SheetOff,SheetOn;
   {
    const FEconTestHold TuneOff(-1,-1,-1,0);
    FS47FreeformSession Off(nullptr);Off.Begin(nullptr);Off.TestLiveRules();Off.Cash=200;Off.TestAdvance(7*86400);Off.StepWeeklyReview();
    SheetOff=Off.FindingText(TEXT("week-review-1"));Off.Stop();
   }
   const FString MidOff=MidWeekSheetText(MOff);
   {
    const FEconTestHold TuneOn(-1,-1,-1,1);
    FS47FreeformSession On(nullptr);On.Begin(nullptr);On.TestLiveRules();On.Cash=200;On.TestAdvance(7*86400);On.StepWeeklyReview();
    SheetOn=On.FindingText(TEXT("week-review-1"));On.Stop();
   }
   const FString MidOn=MidWeekSheetText(MOn);
   Check(!SheetOff.IsEmpty()&&!SheetOff.Contains(TEXT("STATION UPKEEP"))&&SheetOn.Contains(FString::Printf(TEXT("STATION UPKEEP, WEEK 1: $%d"),UpkeepRampFor(1,true)))&&MidOn.Contains(TEXT("STATION UPKEEP, WEEK 1: $25 (rises"))&&!MidOff.Contains(TEXT("STATION UPKEEP"))
    &&MidWeekBill(MOn)==MidWeekBill(MOff)+25&&MidOn.Contains(TEXT("AS THE ARRAY STANDS $34")),TEXT("TUNE21: the upkeep line is on both sheets with Tune21 on and on neither with 0; the mid-week bill still carries it"));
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
    const FEconTestHold On(-1,1);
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
    const FEconTestHold Off(-1,0);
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
   const FEconTestHold On(-1,1);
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
    const S47LoopTest::FDeckDecidesHold On(true);
    bNoM=!D.DeckRetain()&&RetainWaits(K); // no world, no paper: the old step stands, never a silent skip
    Waits=D.JobNextAction(K);K.bPrinted=true;Kept=D.JobNextAction(K);K.bPrinted=false;
    bWords=FString(DeckNextLine()).Contains(TEXT("REEL DECK"))&&!FString(DeckNextLine()).Contains(TEXT("RECORD tab"))&&S47LoopLedger::PulsarControl().Contains(TEXT("kept by itself"))&&!S47LoopLedger::ReferenceControl().Contains(TEXT("RETAIN TAKE"));
   }
   {
    const S47LoopTest::FDeckDecidesHold Off(false);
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
    const S47LoopTest::FAutoFileHold Cv(On!=0);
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
    const FEconTestHold Cv(-1,-1,On);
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
    const FEconTestHold Bill(-1,-1,Cv);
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
