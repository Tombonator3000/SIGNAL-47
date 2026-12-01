#include "S47LoopWeek1.h"
#include "S47TextFix.h"
#include "S47Audio.h"
#include "S47Dossier.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Keys.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47NightRhythm.h"
#include "S47Openings.h"
#include "S47Places.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Web.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

// LOOP-WEEK1-20261120: see S47LoopWeek1.h. The big night's own part is in S47BigNight.cpp (FS47Happenings::BigTakeNow, BigOutcomes,
// BigSheet), the camera's in S47FreeformDirector.cpp (the "bigglow" claim), the catalog's in S47Openings.cpp (FirstDayFor, WaitsFor).

namespace S47LoopWeek1Local
{
 TAutoConsoleVariable<int32> CvWeek1(TEXT("s47.loop.Week1"),1,
  TEXT("LOOP-WEEK1-20261120: week one's choices. 1 (default): the big night's take at the receiver or frame on the camera, the driving lamps and the field recorder from day 4, the mid-week sheet on day 5. 0: as before."));
 // The big night's bearing from the receiver's take: every dish on remote stood on it, so the narrowest give or take there is.
 constexpr int32 BigTakeSteps=4;
 constexpr uint32 SaltTakeLine=0x4249475au,SaltTakeRing=0x4249475bu;
 int32 UpTo(double X){return FMath::IsFinite(X)&&X>0?FMath::CeilToInt(X-1e-9):0;}
}

bool S47LoopWeek1::On(){return S47LoopWeek1Local::CvWeek1.GetValueOnAnyThread()!=0;}
bool S47LoopWeek1::EarlyKit(const FString& Id){return Id==TEXT("truck_lamps")||Id==TEXT("field_recorder");}

FString S47LoopWeek1::BigPrompt(bool bAtSaro)
{
 // MANUS-20261129 (s47.text.Manus1): what to do and what the other choice gives, once each; "a claim at OPS" said where it is earned
 if(S47Manus1On())return bAtSaro
  ?FString(TEXT("RECEIVER / The array has swung onto it by itself. START RECORDING now: a take prints its bearing. Outside, the camera could take a frame instead."))
  :FString(TEXT("CAMERA / Raise the camera and take a frame while it stands, a claim at OPS. Or go in to the receiver: a take there prints its bearing."));
 return bAtSaro
  ?FString(TEXT("RECEIVER / The array has swung onto it by itself. START RECORDING at the receiver now and a take keeps it, with its bearing. Outside, the camera could keep a frame of it instead."))
  :FString(TEXT("CAMERA / Get the camera up and keep a frame of it while it stands: that is a claim at OPS. At the receiver, the array would be keeping a take of it."));
}
FString S47LoopWeek1::BigSheetText(bool bTake,bool bPhoto,bool bSeen,bool bSlept)
{
 // MANUS-20261129 (s47.text.Manus1): which it was, the next step, and in one line what the other would have given (the self test's
 // words kept: "kept a take", "camera", "frame of it", "The receiver was idle when it peaked", "Both", "seen with your own eyes")
 if(S47Manus1On())
 {
  if(bTake&&bPhoto)return TEXT("Big night: a take at the receiver and a frame on the roll. Both kept.\nThe bearing slip is at the OPS printer. Develop the frame and claim it at OPS.");
  if(bTake)return TEXT("Big night: the receiver kept a take of it. The bearing slip is at the OPS printer, give or take a few degrees.\nNo frame: the camera was not up.");
  if(bPhoto)return TEXT("Big night: a frame of it is on your roll. Develop it and claim it at OPS.\nThe receiver was idle when it peaked. No take, so no bearing slip.");
  const FString NoneKept=TEXT("The receiver was idle when it peaked and no camera was up: no bearing slip, no frame.");
  if(bSlept)return TEXT("Big night: slept through. Only the array's own record of where it turned is kept.\nAwake, a take at the receiver or a frame on the camera would have kept more.");
  if(bSeen)return TEXT("Big night: seen with your own eyes, and kept only as that.\n")+NoneKept;
  return TEXT("Big night: felt, not seen. The lights went and the note came. Nothing else is kept.\n")+NoneKept;
 }
 if(bTake&&bPhoto)return TEXT("Big night: a take at the receiver and a frame on the roll. Both kept.\nThe take's bearing slip is at the OPS printer; the frame is a claim at OPS once it is developed.");
 if(bTake)return TEXT("Big night: the receiver kept a take of it and printed its bearing, give or take a few degrees.\nNobody was outside with the camera: a frame of it would have been a claim at OPS.");
 if(bPhoto)return TEXT("Big night: a frame of it is on your roll, a claim at OPS once it is developed.\nThe receiver was idle when it peaked. A take would have printed its bearing, give or take a few degrees.");
 const FString Other=TEXT("The receiver was idle when it peaked, and no camera was up. A take would have printed its bearing; a frame of it would have been a claim at OPS.");
 if(bSlept)return TEXT("Big night: slept through. Only the array's record of where it turned is kept.\nAwake, the receiver could have kept a take of it, or the camera a frame.");
 if(bSeen)return TEXT("Big night: seen with your own eyes, and kept only as that.\n")+Other;
 return TEXT("Big night: felt, not seen. The lights went and the note came, and that is all that is kept.\n")+Other;
}

// ---------- the big night's bearing from the receiver's take (FS47Places) ----------
bool FS47Places::BigTakeFix(double ToX,double ToZ,const FString& Target)
{
 namespace L=S47LoopWeek1Local;
 if(!M||!M->Freeform||!M->Freeform->RulesLive()||Target.IsEmpty()||!FMath::IsFinite(ToX)||!FMath::IsFinite(ToZ))return false;
 auto& F=*M->Freeform;
 const double At=F.Clock();
 double SaroX=0,SaroZ=0;SaroRoad(SaroX,SaroZ);
 // StationFix's own ladder at its narrowest (SpreadFor: 4 degrees) and its circle; it is not the night's pointing-out (the big night
 // owns its night: FS47Happenings::BigOwns), and nothing else points that night.
 const FBearing B=StationFix(F.Day(),At,L::BigTakeSteps,SaroX,SaroZ,ToX,ToZ,FS47NightRhythm::Roll(F.Seed(),F.Day(),L::SaltTakeLine),Target.Left(64),FS47NightRhythm::Roll(F.Seed(),F.Day(),L::SaltTakeRing));
 Fixes.Add(B);while(Fixes.Num()>MaxFixes)Fixes.RemoveAt(0);
 F.RecordEvidence(FString::Printf(TEXT("bearing_d%d_big"),F.Day()),FString::Printf(TEXT("The receiver's take, the array on it by itself: %s."),*SlipLine(B)));
 const FString Note=FString::Printf(TEXT("THE RECEIVER KEPT A TAKE WHILE EVERY DISH ON REMOTE STOOD ON IT BY ITSELF: THE BEARING IS AS NARROW AS THE ARRAY MAKES IT.\n%s"),
  B.bRing?*FString::Printf(TEXT("THE AREA TO SEARCH IS CIRCLED ON YOUR MAP (%s): %s. DRIVE OUT AND LOOK %s."),*S47Keys::MapSaid().ToUpper(),*SlipWhere(B).ToUpper(),*NoonWords(B.Until,B.Clock).ToUpper())
  :*FString::Printf(TEXT("THE DIRECTION IS PENCILED ON YOUR MAP (%s)."),*S47Keys::MapSaid().ToUpper()));
 const bool bPrinted=F.QueueBearingSlip(B.Day,SlipLine(B),Note,true);
 UE_LOG(LogTemp,Display,TEXT("S47: bearing: %.0f within %.0f toward %s from the big night's take, circle %.0f %.0f r%.0f, printed %d"),B.Az,B.Spread,*Target,B.RingX,B.RingZ,B.RingR,bPrinted?1:0);
 M->RequestAutosave();
 return true;
}

// ---------- the session: the receiver's key, the morning sheet's line, the mid-week sheet ----------
bool FS47FreeformSession::BigTakeOpen() const{return Happenings.IsValid()&&Happenings->BigTakeOpen();}
FString FS47FreeformSession::BigNightSheet(int32 Night) const{return Happenings.IsValid()?Happenings->BigSheet(Night):FString();}
int32 FS47FreeformSession::SheetPaid(const FString& Sheet)
{
 // MorningSheetText's last line: "The night paid $N in all."
 static const FString Lead=TEXT("The night paid $");
 const int32 At=Sheet.Find(Lead,ESearchCase::CaseSensitive,ESearchDir::FromEnd);
 if(At==INDEX_NONE)return 0;
 int32 Value=0,Digits=0;
 for(int32 I=At+Lead.Len();I<Sheet.Len()&&FChar::IsDigit(Sheet[I])&&Digits<7;++I,++Digits)Value=Value*10+(Sheet[I]-'0');
 return Digits>0?Value:0;
}
int32 FS47FreeformSession::MidWeekBill(const FMidWeek& W)
{
 // The day-8 sheet at this rate: the running costs so far carried on over the whole week (each at its own cap), the rest as it stands.
 const double K=7./FMath::Max(1,W.Day-1);
 using S47LoopWeek1Local::UpTo;
 return FMath::Max(0,W.Power)+FMath::Max(0,W.Fuel)+FMath::Max(0,W.Carried)+FMath::Max(0,W.Repairs)+FMath::Max(0,W.Fee)
  +FMath::Min(int32(WearCap),UpTo(W.Wear*K))+FMath::Min(int32(FilmCap),UpTo(W.Film*K))+FMath::Min(int32(TapeCap),UpTo(W.Tape*K));
}
int32 FS47FreeformSession::MidWeekProjection(const FMidWeek& W)
{
 // What is in hand on day 8 once the sheet is paid: today's budget, the nights left at the week's own rate, less the sheet.
 const int32 Left=FMath::Max(0,8-W.Day);
 const int32 More=W.Nights>0?FMath::RoundToInt(double(FMath::Max(0,W.Earned))*Left/W.Nights):0;
 return W.Cash+More-MidWeekBill(W);
}
FString FS47FreeformSession::MidWeekSheetText(const FMidWeek& W)
{
 FString T=FString::Printf(TEXT("SARO OPERATIONS / MID-WEEK SHEET / DAY %d\nSO FAR THIS WEEK, NOT CHARGED UNTIL THE DAY 8 SHEET:"),W.Day);
 T+=FString::Printf(TEXT("\nTRUCK: TIRES, OIL AND WEAR, %.0f KM $%d\nFILM AND DARKROOM CHEMICALS, %d %s $%d"),W.Km,W.Wear,W.Prints,W.Prints==1?TEXT("PRINT"):TEXT("PRINTS"),W.Film);
 if(W.Tapes>0)T+=FString::Printf(TEXT("\nCASSETTES, %d %s $%d"),W.Tapes,W.Tapes==1?TEXT("TAKE"):TEXT("TAKES"),W.Tape);
 if(W.Repairs>0)T+=FString::Printf(TEXT("\nREPAIRS TO GEAR DAMAGED IN THE FIELD $%d"),W.Repairs);
 if(W.Fee>0)T+=FString::Printf(TEXT("\nDR. WARD'S RE-CHECKS OF RECORDINGS NOBODY CAN READ $%d"),W.Fee);
 T+=FString::Printf(TEXT("\nFUEL AND STORES ACCOUNT $%d\nCOUNTY LINE AND FAULT TARIFF, AS THE ARRAY STANDS $%d"),W.Fuel,W.Power-W.Upkeep);
 if(W.Upkeep>0)T+=FString::Printf(TEXT("\nSTATION UPKEEP, WEEK %d: $%d (rises $15 a week, at most $70)"),(W.Day-1)/7+1,W.Upkeep);
 if(W.Carried>0)T+=FString::Printf(TEXT("\nCARRIED FROM BEFORE $%d"),W.Carried);
 T+=FString::Printf(TEXT("\nEARNED, NIGHTS 1 TO %d: $%d\nIN THE BUDGET TODAY $%d"),FMath::Max(1,W.Nights),W.Earned,W.Cash);
 const int32 Bill=MidWeekBill(W),Proj=MidWeekProjection(W);
 T+=Proj>=0?FString::Printf(TEXT("\nAT THIS RATE THE DAY 8 SHEET ASKS ABOUT $%d AND LEAVES ABOUT $%d IN THE BUDGET."),Bill,Proj)
  :FString::Printf(TEXT("\nAT THIS RATE THE DAY 8 SHEET ASKS ABOUT $%d AND THE BUDGET COMES UP ABOUT $%d SHORT."),Bill,-Proj);
 if(Proj<0)T+=FString::Printf(TEXT("\nACCOUNT LOW\nWHAT IS SHORT IS CARRIED, UP TO $%d. THE DESK PAYS EVERY NIGHT; THE FIELD ALLOWANCE IS $%d A WEEK."),int32(ArrearsCap),SideCapNow());
 return T;
}
FS47FreeformSession::FMidWeek FS47FreeformSession::MidWeekNow() const
{
 FMidWeek W;W.Day=DayNumber;
 const FWeekCosts X=WeekCosts(ReviewWeek+1);
 W.Km=X.Km;W.Wear=X.Wear;W.Prints=X.Prints;W.Film=X.Film;W.Tapes=X.Tapes;W.Tape=X.Tape;W.Repairs=X.Repairs;W.Fee=X.Fee;
 W.Power=ReviewPowerNow();W.Upkeep=UpkeepRamp(ReviewWeek+1);W.Fuel=ReviewFuel;W.Carried=Carried;W.Cash=Cash;
 // the morning sheets of the week's nights so far (their last line, as MorningSheetText writes it; a night that paid nothing has none)
 const int32 First=ReviewWeek*7+1;
 for(int32 N=First;N<DayNumber;++N){W.Earned+=SheetPaid(FindingText(FString::Printf(TEXT("morning-sheet-%d"),N)));++W.Nights;}
 return W;
}
bool FS47FreeformSession::MidWeekDue(bool bOn,int32 Day,int32 WeekReviewed,bool bDone,bool bMorningOwed)
{
 return bOn&&!bDone&&!bMorningOwed&&WeekReviewed==0&&Day>=S47LoopWeek1::MidWeekDay&&Day<8;
}
bool FS47FreeformSession::StepMidWeekSheet()
{
 if(!RulesLive()||Tutorial>0)return false;
 static const TCHAR* const Key=TEXT("midweek-sheet-1");
 // the night's own morning sheet first (StepMorningSheet), so that its pay is in the sum
 const bool bOwed=NightPay.Night>0&&NightOf(WorldClock)>NightPay.Night;
 if(!MidWeekDue(S47LoopWeek1::On()&&!OneLineBill(),DayNumber,ReviewWeek,HasFinding(Key),bOwed))return false; // LOOP-SIMPLE-20261124: none with s47.econ.OneLineBill
 const FMidWeek W=MidWeekNow();
 const FString Sheet=MidWeekSheetText(W);
 RecordEvidence(Key,Sheet);
 const int32 Bill=MidWeekBill(W),Proj=MidWeekProjection(W);
 UE_LOG(LogTemp,Display,TEXT("S47: mid-week sheet day %d: earned %d over %d nights, cash %d, bill at this rate %d, day 8 left %d%s"),W.Day,W.Earned,W.Nights,W.Cash,Bill,Proj,Proj<0?TEXT(", ACCOUNT LOW"):TEXT(""));
 if(!M)return true;
 if(M->Audio){FS47Sound O{.Gain=.4f,.Dur=1.f};if(M->Web){const FVector P=M->Web->PropLocation(TEXT("printer"));if(!P.IsNearlyZero())O.At=S47Three::ToThree(P);}M->Audio->Sfx(TEXT("printer"),O);}
 PaySoundAt=-1e9;PaySound();
 if(!M->UI)return true;
 M->UI->Toast(Proj>=0?FString::Printf(TEXT("08:00. Mid-week sheet: $%d earned so far. At this rate the day 8 sheet asks about $%d and leaves about $%d. It is in your notebook."),W.Earned,Bill,Proj)
  :FString::Printf(TEXT("08:00. Mid-week sheet: $%d earned so far. At this rate the day 8 sheet asks about $%d: about $%d short. ACCOUNT LOW."),W.Earned,Bill,-Proj),9);
 if(Proj>=0)return true;
 // ACCOUNT LOW: the sheet itself with a red stamp across it, when nothing else is open and the truck is not being driven
 if(M->Audio){FS47Sound Thud;Thud.Gain=.5f;Thud.Rate=.85f;Thud.When=.25f;M->Audio->Sfx(TEXT("thudSoft"),Thud);}
 if(M->ModalOpen()||(M->World&&M->World->bDriving)){M->UI->Alert(TEXT("ACCOUNT LOW. The mid-week sheet is in your notebook."),6);return true;}
 const TSharedRef<SWidget> Stamp=SNew(SBox).HAlign(HAlign_Right).Padding(FMargin(0,6,36,6))
 [
  SNew(STextBlock).Text(FText::FromString(TEXT("ACCOUNT LOW"))).Font(FCoreStyle::GetDefaultFontStyle("Bold",36))
   .ColorAndOpacity(FSlateColor(FLinearColor(.80f,.07f,.05f,.92f)))
   .RenderTransform(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(-7.f)))).RenderTransformPivot(FVector2D(.5f,.5f))
 ];
 M->UI->Open(S47Kit::Shell(M->UI,FString::Printf(TEXT("MID-WEEK SHEET / DAY %d"),W.Day),S47Kit::Col({S47Kit::Paper(Sheet),Stamp}),760));
 return true;
}

// ---------- self-tests ----------
bool FS47FreeformSession::LoopWeek1SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const FString& Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("LOOP-WEEK1: ")+Name);};
 { // the morning sheet's sum is read back from its own words
  FNightPay P;P.Night=2;P.Desk=26;P.Field=12;P.Ward=0;P.Outside=15;
  Check(SheetPaid(MorningSheetText(P))==53&&SheetPaid(FString())==0&&SheetPaid(TEXT("The night paid $ in all."))==0,TEXT("the mid-week sheet reads each night's pay from the morning sheet's last line"));
 }
 { // the numbers: a careful week and a spent one (no number in either prints 47)
  FMidWeek W;W.Day=5;W.Km=14;W.Wear=7;W.Prints=2;W.Film=4;W.Tapes=1;W.Tape=1;W.Power=34;W.Fuel=ReviewFuel;W.Earned=156;W.Nights=4;W.Cash=96;
  // at this rate: wear 7 x 7/4 = 12.25 -> 13, film 4 -> 7, tape 1 -> 2; 34 + 15 + 13 + 7 + 2 = 71; 96 + 156 x 3/4 = 213, less 71 = 142
  const int32 Bill=MidWeekBill(W),Proj=MidWeekProjection(W);
  const FString Sheet=MidWeekSheetText(W);
  Check(Bill==71&&Proj==142&&Sheet.Contains(TEXT("EARNED, NIGHTS 1 TO 4: $156"))&&Sheet.Contains(TEXT("TRUCK: TIRES, OIL AND WEAR, 14 KM $7"))&&Sheet.Contains(TEXT("2 PRINTS $4"))
   &&Sheet.Contains(TEXT("FUEL AND STORES ACCOUNT $15"))&&Sheet.Contains(TEXT("ASKS ABOUT $71 AND LEAVES ABOUT $142"))&&!Sheet.Contains(TEXT("ACCOUNT LOW")),
   *FString::Printf(TEXT("a careful week: the running costs carried to day 8 ($%d), the budget after it ($%d), no stamp"),Bill,Proj));
  FMidWeek Low=W;Low.Cash=4;Low.Earned=40;Low.Wear=14;Low.Film=10;Low.Prints=5;Low.Repairs=6;
  // wear 14 x 7/4 = 24.5 -> the cap 15, film 10 -> the cap 10, tape 2; 34 + 15 + 6 + 15 + 10 + 2 = 82; 4 + 30 - 82 = -48
  const int32 LowBill=MidWeekBill(Low),LowProj=MidWeekProjection(Low);
  const FString LowSheet=MidWeekSheetText(Low);
  Check(LowBill==82&&LowProj==-48&&LowSheet.Contains(TEXT("ACCOUNT LOW"))&&LowSheet.Contains(TEXT("ABOUT $48 SHORT"))&&LowSheet.Contains(TEXT("REPAIRS TO GEAR DAMAGED IN THE FIELD $6")),
   *FString::Printf(TEXT("a spent week: each running cost at its cap, the budget short on day 8 ($%d), ACCOUNT LOW stamped"),LowProj));
  Check(S47Dossier::LintWords({MidWeekSheetText(W),S47LoopWeek1::BigPrompt(true),S47LoopWeek1::BigPrompt(false)}).IsEmpty(),TEXT("the mid-week sheet and the big night's prompts pass the word check"));
 }
 { // when it prints: day 5 to 7 of week one, after the night's morning sheet, once, with the switch on
  const bool bWhen=MidWeekDue(true,5,0,false,false)&&MidWeekDue(true,7,0,false,false)&&!MidWeekDue(true,4,0,false,false)&&!MidWeekDue(true,8,0,false,false)
   &&!MidWeekDue(true,5,1,false,false)&&!MidWeekDue(true,5,0,true,false)&&!MidWeekDue(true,5,0,false,true)&&!MidWeekDue(false,5,0,false,false);
  Check(bWhen,TEXT("the mid-week sheet comes from 08:00 on day 5 of week one, after the morning sheet, once; never with s47.loop.Week1 0"));
 }
 { // played through a session: nights 1 to 4 paid, day 5 at 08:00, the sheet once, a Continue does not print it again
  const FSwitchScope OldBill(TEXT("s47.econ.OneLineBill"),0); // LOOP-SIMPLE-20261124: the mid-week sheet is the old bill's
  FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
  for(int32 N=1;N<=4;++N){FNightPay P;P.Night=N;P.Desk=30+N;S.RecordEvidence(FString::Printf(TEXT("morning-sheet-%d"),N),MorningSheetText(P));}
  S.WorldClock=4*86400.+8*3600.+60;S.DayNumber=5;S.Cash=120;
  const bool bOn=S47LoopWeek1::On();
  const bool bFirst=S.StepMidWeekSheet();
  const FString Got=S.FindingText(TEXT("midweek-sheet-1"));
  const bool bAgain=S.StepMidWeekSheet();
  FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(S.Save())));Back.TestLiveRules();
  const bool bBack=!Back.StepMidWeekSheet()&&Back.HasFinding(TEXT("midweek-sheet-1"));
  Check(bOn?bFirst&&!bAgain&&bBack&&Got.Contains(TEXT("EARNED, NIGHTS 1 TO 4: $130"))&&Got.Contains(TEXT("IN THE BUDGET TODAY $120")):!bFirst&&Got.IsEmpty(),
   TEXT("in play: day 5 at 08:00 the sheet sums nights 1 to 4 ($130) and today's budget, once, and not again after a Continue"));
  S.Stop();Back.Stop();
 }
 { // the catalog: the driving lamps and the field recorder on day 4 with the switch, day 8 without; their field gates stay; prices stay
  const FS47KitOffer* Lamps=FS47Openings::Def(TEXT("truck_lamps"));const FS47KitOffer* Rec=FS47Openings::Def(TEXT("field_recorder"));
  const bool bDays=FS47Openings::FirstDayFor(TEXT("truck_lamps"),true)==4&&FS47Openings::FirstDayFor(TEXT("field_recorder"),true)==4
   &&FS47Openings::FirstDayFor(TEXT("truck_lamps"),false)==8&&FS47Openings::FirstDayFor(TEXT("field_recorder"),false)==8
   &&FS47Openings::FirstDayFor(TEXT("truck_tires"),true)==8&&FS47Openings::FirstDayFor(TEXT("truck_lightbar"),true)==8&&FS47Openings::FirstDayFor(TEXT("night_camera"),true)==8;
  const bool bWords=Lamps&&Rec&&FString(FS47Openings::WaitsFor(*Lamps,true)).Contains(TEXT("day 4"))&&FString(FS47Openings::WaitsFor(*Lamps,true)).Contains(TEXT("field record"))
   &&FString(FS47Openings::WaitsFor(*Rec,true)).Contains(TEXT("cassette"))&&FString(FS47Openings::WaitsFor(*Lamps,false)).Contains(TEXT("day 8"))&&Lamps->Price==40&&Rec->Price==60&&Lamps->Week==2&&Rec->Week==2;
  Check(bDays&&bWords,TEXT("the driving lamps ($40) and the better field recorder ($60) open on day 4 (with s47.loop.Week1; day 8 without), with their field gates; the rest of week two waits for day 8"));
  FS47FreeformSession K(nullptr);K.Begin(nullptr);K.TestLiveRules();K.DayNumber=4;
  const bool bShut=!K.KitWaits(TEXT("truck_lamps")).IsEmpty();
  K.RecordEvidence(TEXT("place_windmill"),TEXT("a place"));
  const bool bOpen=K.KitWaits(TEXT("truck_lamps")).IsEmpty()==S47LoopWeek1::On()&&!K.KitWaits(TEXT("truck_tires")).IsEmpty()&&!K.KitWaits(TEXT("truck_lightbar")).IsEmpty();
  K.DayNumber=3;const bool bNotYet=!K.KitWaits(TEXT("truck_lamps")).IsEmpty();
  Check(bShut&&bOpen&&bNotYet,TEXT("in play: on day 4 a field record kept opens the driving lamps, not the tires or the light bar; on day 3 nothing"));
  K.Stop();
 }
 { // the field allowance comment and the take's pay agree with the numbers
  Check(SideCap==60&&S47LoopWeek1::BigTakePay>0&&S47LoopWeek1::BigTakePay<SideCap,TEXT("the receiver's take pays field money under the $60 allowance"));
 }
 return bOk;
}
bool S47LoopWeek1::SelfTest(TArray<FString>& Lines)
{
 bool bOk=FS47FreeformSession::LoopWeek1SelfTest(Lines);
 bOk&=FS47Happenings::BigOutcomeSelfTest(Lines);
 Lines.Add(FString::Printf(TEXT("PASS LOOP-WEEK1: s47.loop.Week1 is %d"),On()?1:0));
 return bOk;
}
