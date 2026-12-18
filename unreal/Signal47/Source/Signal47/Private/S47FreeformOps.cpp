#include "S47FreeformInternal.h"

namespace T=S47FreeformTerminal;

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
 // D48-20261110: frames on one contact strip (was a sheet of nine)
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
 case FS47FreeformCases::EMatch::Closed:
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
  case ECaseCondition::OffSource:case ECaseCondition::Repeat:case ECaseCondition::FieldWork:case ECaseCondition::PointedOut:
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
  case ECaseStep::Closed:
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
bool FS47FreeformSession::WakeBefore(double Target,double& Out)
{
 bWokeForFloor=false;
 const double RestStart=WorldClock; // the slot the rest starts in keys the wake draws (S47RestWake)
 const auto RestDraw=[&](int32 Night,uint32 Salt){return S47RestWake::Draw(true,S47NightTally::Seed(JobSeed),Night,RestStart,Salt);};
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
  const bool bDue=Director->DrawForNight(Night,Wake,RestDraw(Night,S47RestWake::SaltGate))||FarmSite->WillStandAt(Two);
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
