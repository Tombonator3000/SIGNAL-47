#include "S47FreeformInternal.h"

namespace T=S47FreeformTerminal;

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
float FS47FreeformSession::SiteVisitChance()const{return RulesLive()?(S47AlienAgenda::CrewAway(DayNumber)?0.f:FS47NightRhythm::VisitChance(DayNumber)):.6f;}
 // (ALIEN-AGENDA-20261124: the crew's own visit; none once it has gone)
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
   case FS47FreeformCases::EReply::None:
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
   case ECaseCondition::OffSource:case ECaseCondition::Repeat:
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
// ENTRANCE-USABLE-20261204: once the player has been inside the station, outdoors at SARO the first step's card says the control room.
int32 FS47FreeformSession::FirstShiftWhere()const
{
 if(!M||!M->World||!M->Player||!M->Web||M->World->Area!=TEXT("saro"))return 0;
 const FVector P=M->Player->Pos;
 const FS47Area Room=M->Web->Rect(TEXT("room.bounds"));
 if(!Room.bValid||Room.Contains(P)){if(Room.bValid)bFirstShiftInside=true;return 0;}
 if(M->Web->Rect(TEXT("annex.zone.corridor")).Contains(P)||M->Web->Rect(TEXT("annex.zone.southDoor")).Contains(P)){bFirstShiftInside=true;return 2;}
 if(M->World->Indoors(P)){bFirstShiftInside=true;return 2;} // CONTROL-DOOR-20261204: elsewhere in the building it names the door
 // outdoors: the way in, until the player has been in (or carries the walkie from the hall dresser)
 const bool bBeenIn=bFirstShiftInside||(M->FieldRadio&&M->FieldRadio->Owned());
 return bBeenIn?2:1;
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
  case EJobStage::Filed:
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
   case ECaseCondition::OffSource:case ECaseCondition::Repeat:case ECaseCondition::FieldWork:case ECaseCondition::PointedOut:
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
