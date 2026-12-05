#include "S47FieldQuestions.h"
#include "S47Rumble.h"
#include "S47Audio.h"
#include "S47DevWaves.h"
#include "S47Dossier.h"
#include "S47FieldSources.h"
#include "S47Freeform.h"
#include "S47GearEdge.h"
#include "S47Main.h"
#include "S47Places.h"
#include "S47Story.h"
#include "S47PlasterCast.h"
#include "S47Tape.h"
#include "S47UfoTropes.h"
#include "S47UI.h"
#include "SS47FieldInstruments.h"
#include "SS47FieldMap.h"
#include "HAL/IConsoleManager.h"

// FELT-0212 slice A: see S47FieldQuestions.h.
namespace S47FieldQuestionsLocal
{
 TAutoConsoleVariable<int32> CvQuestions(TEXT("s47.field.Questions"),1,TEXT("FELT-0212: each field tool answers its own question about a place (photo WHAT, needle and counter survey WHERE, tape and logger WHEN, cast and jar TOUCHED); a place's 2nd and 3rd question pay outside the allowance with two standing marks, a sound and a line, and the pay slip says what the place answered (SEEN, PLACED, CORROBORATED, DOCUMENTED). 1 on, 0 exactly as before. Read live."));
 TAutoConsoleVariable<int32> CvNeedleFix(TEXT("s47.field.NeedleFix"),1,TEXT("FELT-0212: standing still about three seconds at the magnetometer's strongest pull inside a live bearing circle takes a fix: the needle's WHERE for that source (paid once), an x pencilled on the map. 1 on, 0 none. Read live."));
 TAutoConsoleVariable<int32> CvNeedle(TEXT("s47.field.Needle"),1,TEXT("FELT-0212: the magnetometer is held up as an instrument: a dial on screen whose needle swings with the pull, ticks that speed up near the source, the fix band (finer scale with the gear edge). 0: the old five-second text ticker only. Read live."));
 TAutoConsoleVariable<int32> CvTapeFeel(TEXT("s47.field.TapeFeel"),1,TEXT("FELT-0212: the field recorder shows REC, turning reels and a level needle while it runs (the needle kicks when the tape takes what you did not hear), and the stop says whether something is on the tape. 1 on, 0 as before. Read live."));
 TAutoConsoleVariable<int32> CvCastFeel(TEXT("s47.field.CastFeel"),1,TEXT("FELT-0212: plaster pours, settles and lifts with sounds, its surface dries from wet grey to white over the twenty minutes, and the lifted cast lies by the print a while showing how deep it was. 1 on, 0 as before. Read live."));

 TAutoConsoleVariable<int32> CvNeedleInCircle(TEXT("s47.field.NeedleInCircle"),1,TEXT("FELT-GAPS-20261205: inside a pencilled circle (CROSSTALK, crossing, note, call, an event's or a source's) the magnetometer still finds what it points at after the circle is ticked as looked at, so the three-second fix can be taken, until it is fixed, its cause settled or its place found. 1 on, 0 as before (the needle drops the circle the moment the player stands in it). Read live."));
 TAutoConsoleVariable<int32> CvCountAtSource(TEXT("s47.field.CountAtSource"),1,TEXT("FELT-GAPS-20261205: a needle fix in a circle without a source of its own is tied to the night's source at the circle's place (its WHERE), and a plaster cast is tied to its source when lifted (its TOUCHED), not only when shelved, so both count for that source's outcome (DOCUMENTED and Earl on 1420). Pay is unchanged. 1 on, 0 as before. Read live."));

 void Chime(US47Main* M,int32 N)
 {
  // its own two (three) notes, a slip of paper under them: not the pay stamp, not a milestone's card
  if(!M||!IsValid(M->Audio))return;
  M->Audio->Beep(523.f,.10f,.06f,0.f,TEXT("sine"));
  M->Audio->Beep(N>=3?988.f:784.f,.18f,.06f,.11f,TEXT("sine"));
  if(N>=3)M->Audio->Beep(1319.f,.24f,.05f,.24f,TEXT("sine"));
  FS47Sound P;P.Gain=.3f;P.When=.05f;M->Audio->Sfx(TEXT("paper1"),P);
 }
}

bool S47FieldQuestions::On(){return S47FieldQuestionsLocal::CvQuestions.GetValueOnAnyThread()!=0;}
bool S47FieldQuestions::NeedleFixOn(){return S47FieldQuestionsLocal::CvNeedleFix.GetValueOnAnyThread()!=0;}
bool S47FieldQuestions::NeedleOn(){return S47FieldQuestionsLocal::CvNeedle.GetValueOnAnyThread()!=0;}
bool S47FieldQuestions::TapeFeel(){return S47FieldQuestionsLocal::CvTapeFeel.GetValueOnAnyThread()!=0;}
bool S47FieldQuestions::CastFeel(){return S47FieldQuestionsLocal::CvCastFeel.GetValueOnAnyThread()!=0;}
bool S47FieldQuestions::NeedleInCircleOn(){return S47FieldQuestionsLocal::CvNeedleInCircle.GetValueOnAnyThread()!=0;}
bool S47FieldQuestions::CountAtSourceOn(){return S47FieldQuestionsLocal::CvCountAtSource.GetValueOnAnyThread()!=0;}

bool S47FieldQuestions::InstrumentsLive(const US47Main* M)
{
 if(!M||!M->Player||!M->IsFreeform()||!M->Freeform||M->Freeform->Held())return false; // Held: menus, modals, the director's camera, INVASION's waves
 if(FS47DevWaves::On(M))return false;
 return !(M->Story&&M->Story->IsCinematic());
}
uint8 S47FieldQuestions::QuestionOf(const FString& Type)
{
 if(Type==TEXT("photo"))return What;
 if(Type==TEXT("needle")||Type==TEXT("survey"))return Where;
 if(Type==TEXT("recording")||Type==TEXT("logger")||Type==TEXT("tape"))return When;
 if(Type==TEXT("cast")||Type.StartsWith(TEXT("sample")))return Touched;
 return None;
}
const TCHAR* S47FieldQuestions::Word(uint8 Bit)
{
 switch(Bit){case What:return TEXT("WHAT");case Where:return TEXT("WHERE");case When:return TEXT("WHEN");case Touched:return TEXT("TOUCHED");default:return TEXT("");}
}
int32 S47FieldQuestions::Count(uint8 Mask){return int32(FMath::CountBits(uint64(Mask&All)));}
FString S47FieldQuestions::GradeWord(int32 N)
{
 switch(FMath::Clamp(N,0,4)){case 1:return TEXT("SEEN");case 2:return TEXT("PLACED");case 3:return TEXT("CORROBORATED");case 4:return TEXT("DOCUMENTED");default:return FString();}
}
FString S47FieldQuestions::Names(uint8 Mask)
{
 TArray<FString> Parts;
 for(const uint8 Bit:{uint8(What),uint8(Where),uint8(When),uint8(Touched)})if(Mask&Bit)Parts.Add(Word(Bit));
 return FString::Join(Parts,TEXT(", "));
}
uint8 S47FieldQuestions::Answered(const TArray<FS47FieldPay::FPaid>& Rows,const FString& Ref)
{
 if(Ref.IsEmpty())return None;
 const FString Tie=TieRef(Ref);
 uint8 Mask=None;
 for(const FS47FieldPay::FPaid& P:Rows)if(P.Ref==Ref||P.Ref==Tie)Mask|=QuestionOf(P.Type);
 return Mask;
}
int32 S47FieldQuestions::PaidThreshold(uint8 Before,uint8 After)
{
 const int32 B=Count(Before),A=Count(After);
 if(A<=B)return 0;
 if(B<3&&A>=3)return 3;
 if(B<2&&A>=2)return 2;
 return 0;
}
bool S47FieldQuestions::Documented(uint8 Before,uint8 After){return Count(Before)<4&&Count(After)>=4;}
int32 S47FieldQuestions::PayAt(int32 Threshold){return Threshold==2?int32(PayTwo):Threshold==3?int32(PayThree):0;}
FString S47FieldQuestions::MomentToast(int32 N)
{
 if(N>=4)return TEXT("Every question answered at one place. Documented.");
 if(N==3)return TEXT("Three kinds from one place. Hard to argue with now.");
 if(N==2)return TEXT("Two kinds from one place. The file holds.");
 return FString();
}
FString S47FieldQuestions::SlipLine(int32 N,uint8 Mask,int32 Paid)
{
 const FString Said=Paid>0?FString::Printf(TEXT("+$%d %s"),Paid,*MomentToast(N)):MomentToast(N);
 return FString::Printf(TEXT("%s (%s: %s)"),*Said,*Names(Mask),*GradeWord(Count(Mask)));
}
FString S47FieldQuestions::ReceiptLine(uint8 Mask)
{
 if(Count(Mask)<=0)return FString();
 return FString::Printf(TEXT("This place answers %s: %s."),*Names(Mask),*GradeWord(Count(Mask)));
}
TArray<FString> S47FieldQuestions::Words()
{
 TArray<FString> W;
 for(int32 N=1;N<=4;++N){W.Add(MomentToast(N));W.Add(GradeWord(N));}
 W.Add(SlipLine(2,What|Where,PayTwo));W.Add(SlipLine(3,What|Where|When,PayThree));W.Add(SlipLine(4,All,0));W.Add(ReceiptLine(What|Touched));
 W.Add(S47NeedleInstrument::FixToast());W.Add(S47NeedleInstrument::FixRecord(3));
 return W;
}

int32 S47FieldQuestions::Settle(FS47FreeformSession& F,US47Main* M,const FString& Ref,uint8 Before)
{
 if(!On())return 0;
 const uint8 After=Answered(F.FieldPay.All(),Ref);
 const int32 N=Count(After),Th=PaidThreshold(Before,After);
 if(After==Before){if(N>=2)F.SlipNote(ReceiptLine(After));return 0;} // the receipt says what the place answers, once it is more than one (an open slip only)
 int32 Paid=0;
 if(Th>0)
 {
  Paid=F.EarnOutside(PayAt(Th),TEXT("questions answered at one place"));
  if(FS47FreeformSession::EvidenceStanding())
  {
   const int32 Counted=F.AddStanding(FS47FieldPay::WeekOf(F.Day()),Marks);
   F.LastStandingOffered+=Marks;F.LastStandingCounted+=Counted;
  }
 }
 if(Th>0||Documented(Before,After))
 {
  // the felt moment: on the pay slip when one is open (its stamp with the milestone's sound), else a toast of its own
  if(F.SlipNote(SlipLine(N,After,Paid)))F.bSlipMilestone=true;
  else if(M&&M->UI)M->UI->Toast(MomentToast(N)+(Paid>0?FString::Printf(TEXT(" +$%d, outside the allowance."),Paid):FString())+TEXT(" ")+ReceiptLine(After),6.f);
  S47FieldQuestionsLocal::Chime(M,N);
 }
 UE_LOG(LogTemp,Display,TEXT("S47: field questions at %s: %s -> %s (%s)%s"),*Ref,*Names(Before),*Names(After),*GradeWord(N),Paid>0?*FString::Printf(TEXT(", +$%d and %d marks"),Paid,int32(Marks)):TEXT(""));
 return Paid;
}
int32 S47FieldQuestions::Tie(FS47FreeformSession& F,US47Main* M,const FString& Src,const FString& Type)
{
 if(!On()||!F.SourcesLive()||Src.IsEmpty()||!F.FieldSources.Find(Src)||QuestionOf(Type)==None)return 0;
 const FString R=TieRef(Src);
 if(F.FieldPay.Has(R,Type))return 0;
 const uint8 Before=Answered(F.FieldPay.All(),Src);
 if(!F.FieldPay.Note(R,Type,TEXT("question"),0,0,FS47FieldPay::WeekOf(F.Day()),F.Clock()))return 0;
 return Settle(F,M,Src,Before);
}
bool S47FieldQuestions::TieAtSource(FS47FreeformSession& F,US47Main* M,const FString& Src,const FString& Ref,const FString& Type)
{
 if(!CountAtSourceOn()||!On()||Src.IsEmpty()||Src==Ref||!F.SourcesLive()||!F.FieldSources.Find(Src)||QuestionOf(Type)==None)return false;
 if(F.FieldPay.Has(Src,Type)||F.FieldPay.Has(TieRef(Src),Type))return false;
 Tie(F,M,Src,Type);
 return F.FieldPay.Has(TieRef(Src),Type);
}

// ---------------------------------------------------------------- the magnetometer as an instrument
namespace S47NeedleInstrumentLocal
{
 struct FState
 {
  TWeakObjectPtr<US47Main> Main;
  double FindIn=0,TickIn=0,Held=0,Shown=0,HoldClickIn=0;
  FVector2D Anchor=FVector2D::ZeroVector;bool bAnchor=false;
  S47NeedleInstrument::FTarget T;
  TSet<FString> Fixed; // fixed this run (the field pay row keeps it over a Continue)
  int32 Strength=0;
 };
 FState& St(){static FState S;return S;}
 void Fix(US47Main* M,FS47FreeformSession& F,FState& S,double Px,double Pz)
 {
  using namespace S47NeedleInstrument;
  const S47NeedleInstrument::FTarget T=S.T;
  S.Held=0;S.bAnchor=false;S.Fixed.Add(T.Ref);
  FS47FreeformSession::EFieldPay Why=FS47FreeformSession::EFieldPay::Paid;
  const int32 Paid=F.EarnFieldFor(S47FieldQuestions::NeedlePay,TEXT("needle fix"),T.Ref,TEXT("needle"),&Why,F.Clock());
  F.RecordEvidence((TEXT("needle-fix.")+T.Ref).Left(80),FixRecord(T.Day));
  // FELT-GAPS-20261205 (s47.field.CountAtSource): a fix under its own key is the WHERE of the night's source at that place too
  if(S47FieldQuestions::TieAtSource(F,M,T.Src,T.Ref,TEXT("needle")))UE_LOG(LogTemp,Display,TEXT("S47: magnetometer fix tied to source %s: its WHERE counts for its outcome"),*T.Src);
  // an x in pencil on the map where the player stood (the player's own marks; not twice in one spot)
  bool bPencilled=false;
  if(F.Places)
  {
   bool bNear=false;for(const FVector2D& Mk:F.Places->MapMarks())bNear|=FVector2D::Distance(Mk,FVector2D(Px,Pz))<15.;
   bPencilled=!bNear&&F.Places->ToggleMark(Px,Pz,1.,true); // (N-67: the game's own x, night 0: the hive does not read it as the player's pencil)
  }
  if(M&&IsValid(M->Audio))
  {
   // the satisfying click of the needle settling on its stop, a high tick, the pencil on paper
   FS47Sound C;C.Gain=.55f;C.Rate=.62f;M->Audio->Sfx(TEXT("click"),C);
   M->Audio->Beep(1480.f,.035f,.07f,.02f);
   FS47Sound P;P.Gain=.32f;P.When=.18f;M->Audio->Sfx(TEXT("paper0"),P);
  }
  S47Rumble::Pulse(M,.6f,.25f,S47Rumble::Thump); // FELT-0212
  if(M&&M->UI)M->UI->Toast(FixToast()+TEXT(" ")+FS47FreeformSession::FieldPayLine(Paid,Why),5.f);
  UE_LOG(LogTemp,Display,TEXT("S47: magnetometer fix at %.0f %.0f for %s (day %d slip toward %s), %.1f m from its place, paid %d, pencilled %d"),Px,Pz,*T.Ref,T.Day,*T.Target,T.CircleBest,Paid,bPencilled?1:0);
  if(M)M->RequestAutosave();
 }
}
double S47NeedleInstrument::Pull(double Metres)
{
 if(!FMath::IsFinite(Metres)||Metres>=Range)return 0;
 return FMath::Pow(FMath::Clamp(1.-FMath::Max(0.,Metres)/Range,0.,1.),1.3);
}
double S47NeedleInstrument::TickGap(double P)
{
 if(!FMath::IsFinite(P)||P<=.005)return 0;
 return FMath::Lerp(1.1,.07,FMath::Pow(FMath::Clamp(P,0.,1.),1.4));
}
double S47NeedleInstrument::FixReach(double Edge){return FixM*(1.+FMath::Clamp(Edge,0.,.9));}
FString S47NeedleInstrument::OwnRef(const FString& Target,int32 Day){return FString::Printf(TEXT("needle.%s.d%d"),*Target.Left(32),FMath::Max(0,Day));}
FString S47NeedleInstrument::FixToast(){return TEXT("Strongest pull here. Pencilled.");}
FString S47NeedleInstrument::FixRecord(int32 Day)
{
 return FString::Printf(TEXT("Magnetometer fix inside the circle of the bearing slip of day %d: I stood where the needle pulled hardest until it settled, and pencilled an x on the map there."),FMath::Max(0,Day));
}
bool S47NeedleInstrument::Rose(int32 Strength)
{
 int32& Last=S47NeedleInstrumentLocal::St().Strength;
 if(Strength<=0){Last=0;return false;}
 const bool bUp=Strength>Last;Last=Strength;
 return bUp;
}
void S47NeedleInstrument::Rest(US47Main* M)
{
 S47NeedleInstrumentLocal::FState& S=S47NeedleInstrumentLocal::St();
 if(S.Main.Get()!=M)return;
 S.Held=0;S.bAnchor=false;S.Shown=0;S.FindIn=0;
}
void S47NeedleInstrument::Step(US47Main* M,double Dt,TFunctionRef<void(FTarget&)> Find)
{
 using namespace S47NeedleInstrumentLocal;
 FS47FreeformSession* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!M->Player||!FMath::IsFinite(Dt))return;
 if(!S47FieldQuestions::InstrumentsLive(M)){Rest(M);return;}
 FState& S=St();
 // a long frame (a load, a time skip, a hitch) never counts toward the hold: the fix needs ~3 s of real standing
 const bool bLongFrame=Dt>.25;
 Dt=FMath::Clamp(Dt,0.,.1);
 if(S.Main.Get()!=M){const int32 Keep=S.Strength;S=FState();S.Main=M;S.Strength=Keep;}
 S.FindIn-=Dt;
 if(S.FindIn<=0){S.FindIn=.1;S.T=FTarget();Find(S.T);S47UfoTropes::NeedleTarget(M,S.T);} // UFO-TROPES-20261203 (s47.ufo.Compass): a real source out there pulls the needle too
 const FTarget& T=S.T;
 const bool bWander=T.Wander>4&&(T.What.IsEmpty()||T.Best>20);
 const double Dist=T.bCircle?T.CircleBest:T.Best;
 const double Want=T.bAny||T.bCircle?Pull(Dist):0.;
 S.Shown+=(Want-S.Shown)*FMath::Min(1.,Dt*4.); // the needle's own weight
 double Px=0,Pz=0,Facing=0;FString Area;bool bWheel=false;
 const bool bMe=S47FieldMap::Me(M,Px,Pz,Facing,Area,bWheel);
 if(!bMe||(!T.bAny&&!T.bCircle&&!bWander&&S.Shown<.01)){S.Held=0;S.bAnchor=false;return;} // nothing pulls: the instrument is lowered
 // which way it lies against where the player faces (map degrees: from north, clockwise; z is south)
 const double Ax=T.bCircle?T.ToX:T.AtX,Az=T.bCircle?T.ToZ:T.AtZ;
 double Rel=FMath::RadiansToDegrees(FMath::Atan2(Ax-Px,-(Az-Pz)))-Facing;
 Rel=FMath::Fmod(Rel+540.,360.)-180.;
 // the ticks: faster as the pull grows, a little higher too
 if(const double Gap=TickGap(S.Shown);Gap>0&&M->Audio)
 {
  S.TickIn-=Dt;
  if(S.TickIn<=0){S.TickIn=Gap;M->Audio->Beep(820.f+float(S.Shown)*620.f,.012f,.025f+.035f*float(S.Shown));}
 }
 // the fix: stand still at the strongest pull inside a live circle
 const double Edge=S47GearEdge::Held(F,TEXT("magnetometer"));
 const bool bFixedHere=T.bCircle&&(S.Fixed.Contains(T.Ref)||F->FieldPay.Has(T.Ref,TEXT("needle")));
 const bool bBand=S47FieldQuestions::NeedleFixOn()&&T.bCircle&&!bFixedHere&&!T.Ref.IsEmpty()&&T.CircleBest<=FixReach(Edge);
 if(bBand)
 {
  const FVector2D Here(Px,Pz);
  if(bLongFrame||!S.bAnchor||FVector2D::Distance(S.Anchor,Here)>StillM){S.Anchor=Here;S.bAnchor=true;S.Held=0;S.HoldClickIn=1;}
  else
  {
   S.Held+=Dt;
   // a soft tick each second of the hold, as the needle comes to rest
   if((S.HoldClickIn-=Dt)<=0&&S.Held<FixHoldS&&M->Audio){S.HoldClickIn=1;FS47Sound C;C.Gain=.18f;C.Rate=1.3f;M->Audio->Sfx(TEXT("click"),C);}
   if(S.Held>=FixHoldS)Fix(M,*F,S,Px,Pz);
  }
 }
 else{S.Held=0;S.bAnchor=false;}
 S47FieldInstruments::FNeedle N;
 N.Pull=float(S.Shown);N.AngleDeg=float(Rel);N.Lock=float(FMath::Clamp(S.Held/FixHoldS,0.,1.));
 N.Band=S47FieldQuestions::NeedleFixOn()?float(Pull(FixReach(Edge))):0.f;
 N.bFine=Edge>0;N.bWander=bWander;N.bFixed=T.bCircle&&(S.Fixed.Contains(T.Ref)||F->FieldPay.Has(T.Ref,TEXT("needle")));
 S47FieldInstruments::Needle(N);
}
bool S47NeedleInstrument::CircleOpen(bool bChecked,bool bCheckedUnvisited,bool bVisited,bool bDone,bool bSwitch)
{
 if(!bChecked)return true;
 // only a circle ticked by standing in it (nothing else done there) stays open to the needle, until the fix or the find
 return bSwitch&&bVisited&&!bCheckedUnvisited&&!bDone;
}
bool S47NeedleInstrument::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("FELT-0212 needle: ")+Name);};
 bool bDown=true;for(double D=0;D<Range;D+=5)bDown&=Pull(D)>Pull(D+5);
 Check(FMath::IsNearlyEqual(Pull(0),1.)&&Pull(Range)==0&&Pull(500)==0&&bDown,TEXT("the pull is full at the source, falls with distance and is nothing past the range"));
 Check(TickGap(0)==0&&TickGap(.2)>TickGap(.6)&&TickGap(.6)>TickGap(1)&&TickGap(1)>=.05,TEXT("no ticks without a pull; the ticks come faster as the pull grows"));
 Check(FMath::IsNearlyEqual(FixReach(0),FixM)&&FMath::IsNearlyEqual(FixReach(.2),FixM*1.2)&&Pull(FixReach(.2))<Pull(FixReach(0))&&Pull(FixReach(0))<1,
  TEXT("the gear edge widens the fix band by its fifth, and the band is shown lower on the scale"));
 int32& Last=S47NeedleInstrumentLocal::St().Strength;const int32 Was=Last;Last=0;
 const bool b1=Rose(1),b1b=Rose(1),b3=Rose(3),b2=Rose(2),b3b=Rose(3),b0=Rose(0),b1c=Rose(1);
 Last=Was;
 Check(b1&&!b1b&&b3&&!b2&&b3b&&!b0&&b1c,TEXT("with the dial up the ticker speaks only when the pull rises; nothing pulling resets it"));
 Check(OwnRef(TEXT("saucer_rock"),3)==TEXT("needle.saucer_rock.d3")&&FS47FieldPay::Sound(OwnRef(TEXT("saucer_rock"),3),TEXT("needle")),TEXT("a fix without a source registers under its own once-only key"));
 // FELT-GAPS-20261205 (s47.field.NeedleInCircle)
 Check(CircleOpen(false,false,false,false,true)&&CircleOpen(false,false,false,false,false)&&CircleOpen(true,false,true,false,true),
  TEXT("gap 1a: a pencilled circle the player stands in (ticked by that alone) stays open to the needle"));
 Check(!CircleOpen(true,false,true,true,true)&&!CircleOpen(true,true,true,false,true)&&!CircleOpen(true,false,false,false,true),
  TEXT("gap 1b: closed once fixed, settled or found, or checked by something other than standing in it"));
 Check(!CircleOpen(true,false,true,false,false),TEXT("gap 1c: s47.field.NeedleInCircle 0: a checked circle is dropped at once, as before"));
 return bOk;
}

// ---------------------------------------------------------------- self-test
bool S47FieldQuestions::SelfTest(TArray<FString>& Lines)
{
 bool bOk=S47NeedleInstrument::SelfTest(Lines);
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("FELT-0212 questions: ")+Name);};
 Check(QuestionOf(TEXT("photo"))==What&&QuestionOf(TEXT("needle"))==Where&&QuestionOf(TEXT("survey"))==Where&&QuestionOf(TEXT("recording"))==When&&QuestionOf(TEXT("logger"))==When
  &&QuestionOf(TEXT("tape"))==When&&QuestionOf(TEXT("cast"))==Touched&&QuestionOf(TEXT("sample-ground"))==Touched&&QuestionOf(TEXT("sample-blood"))==Touched
  &&QuestionOf(TEXT("witness"))==None&&QuestionOf(TEXT("report"))==None&&QuestionOf(FString())==None,
  TEXT("the question table: photo WHAT, needle and survey WHERE, recording, logger and tape WHEN, cast and jars TOUCHED, the rest none"));
 bool bMono=GradeWord(0).IsEmpty();
 for(int32 N=1;N<=4;++N)bMono&=!GradeWord(N).IsEmpty()&&GradeWord(N)!=GradeWord(N-1);
 Check(bMono&&GradeWord(1)==TEXT("SEEN")&&GradeWord(4)==TEXT("DOCUMENTED")&&GradeWord(9)==GradeWord(4)&&Count(All)==4&&Count(What|When)==2,TEXT("the grade climbs one word a question: SEEN, PLACED, CORROBORATED, DOCUMENTED"));
 Check(PaidThreshold(What,What|Where)==2&&PaidThreshold(What|Where,What|Where|When)==3&&PaidThreshold(What|Where|When,All)==0&&Documented(What|Where|When,All)
  &&PaidThreshold(What,What)==0&&PaidThreshold(None,What)==0&&PayAt(2)==PayTwo&&PayAt(3)==PayThree&&PayAt(4)==0,TEXT("the 2nd and the 3rd question pay, the 4th is said; nothing again for what was answered"));
 {
  TArray<FS47FieldPay::FPaid> Rows;
  const auto Row=[&Rows](const TCHAR* R,const TCHAR* T){FS47FieldPay::FPaid P;P.Ref=R;P.Type=T;Rows.Add(P);};
  Row(TEXT("src.n3.1"),TEXT("photo"));Row(TEXT("src.n3.1"),TEXT("cast"));Row(TEXT("src.n4.1"),TEXT("needle"));Row(TEXT("q:src.n3.1"),TEXT("tape"));Row(TEXT("tape_2"),TEXT("logger"));
  Check(Answered(Rows,TEXT("src.n3.1"))==(What|Touched|When)&&Answered(Rows,TEXT("src.n4.1"))==Where&&Answered(Rows,FString())==None&&Names(What|When)==TEXT("WHAT, WHEN"),
   TEXT("what a source answered is read from its pay rows and its tie rows, and from nothing else"));
 }
 Check(S47Dossier::LintWords(Words()).IsEmpty(),TEXT("the words pass the lint"));
 { // the plaster's feel (s47.field.CastFeel): it dries lighter as it sets, every shape says its depth, a tall print the deepest
  const auto Lum=[](uint32 H){return int32((H>>16)&255)+int32((H>>8)&255)+int32(H&255);};
  bool bDries=true;for(int32 I=0;I<10;++I)bDries&=Lum(S47Cast::SettingHex(I/10.))<Lum(S47Cast::SettingHex((I+1)/10.));
  bool bDepth=true;TArray<FString> Said;
  for(int32 Sh=0;Sh<int32(S47Cast::EShape::Count);++Sh){const S47Cast::EShape E=S47Cast::EShape(Sh);bDepth&=!S47Cast::DepthLine(E).IsEmpty()&&S47Cast::DepthOf(E)>0&&S47Cast::DepthOf(E)<=S47Cast::DepthOf(S47Cast::EShape::Tall);Said.Add(S47Cast::DepthLine(E));}
  Said.Add(S47Cast::SetToast(3));
  Check(bDries&&bDepth&&S47Dossier::LintWords(Said).IsEmpty(),TEXT("plaster dries from grey to white over the cure; lifted, each shape says how deep its print was"));
 }
 // the session: the moment once a threshold, outside the allowance, two marks each; the switch at 0 is EarnFieldFor exactly as before
 {
  struct FRun{int32 Cash=0,Marks=0,Rows=0;uint8 Mask=0;int32 Ties=0;bool bTieAgain=false;};
  const auto Run=[](int32 Switch)
  {
   const FS47FreeformSession::FSwitchScope Q(TEXT("s47.field.Questions"),Switch);
   const FS47FreeformSession::FSwitchScope Leads(TEXT("s47.econ.EvidenceLeads"),0);
   FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
   const FString Src=S.FieldSources.Ensure(3,TEXT("felt_test"),TEXT("the test place"),100,200);
   const int32 Cash0=S.Budget();
   S.EarnFieldFor(20,TEXT("photo credit"),Src,TEXT("photo"));
   S.EarnFieldFor(8,TEXT("sample"),Src,TEXT("sample-ground"));
   S.EarnFieldFor(8,TEXT("sample"),Src,TEXT("sample-ground")); // paid before: no second moment
   S.EarnFieldFor(S47FieldQuestions::NeedlePay,TEXT("needle fix"),Src,TEXT("needle"));
   FRun R;R.Ties=S47FieldQuestions::Tie(S,nullptr,Src,TEXT("tape"));R.bTieAgain=S47FieldQuestions::Tie(S,nullptr,Src,TEXT("tape"))==0&&(Switch==0)!=S.FieldPay.Has(S47FieldQuestions::TieRef(Src),TEXT("tape"));
   R.Cash=S.Budget()-Cash0;R.Marks=S.StandingMarksIn(1);R.Rows=S.FieldPay.All().Num();R.Mask=S47FieldQuestions::Answered(S.FieldPay.All(),Src);
   // over a Continue: what was answered stays, nothing pays again
   FS47FreeformSession Back(nullptr);Back.Begin(S47J::Read(S47J::Write(S.Save())));Back.TestLiveRules();
   const int32 B0=Back.Budget();Back.EarnFieldFor(20,TEXT("photo credit"),Src,TEXT("photo"));
   if(Back.Budget()!=B0||S47FieldQuestions::Answered(Back.FieldPay.All(),Src)!=R.Mask)R.Rows=-1;
   S.Stop();Back.Stop();
   return R;
  };
  const FRun New=Run(1),Old=Run(0);
  Check(New.Cash-Old.Cash==PayTwo+PayThree&&New.Ties==0&&New.bTieAgain&&New.Mask==All&&New.Rows==Old.Rows+1,
   TEXT("a place's 2nd and 3rd question pay once each outside the allowance; the 4th (a tape tied to it) is said and not paid; nothing twice, also after a Continue"));
  Check(!FS47FreeformSession::EvidenceStanding()||New.Marks==FMath::Min(Old.Marks+2*int32(Marks),int32(FS47FreeformSession::StandingWeekCap)),TEXT("two standing marks at each paid threshold"));
  Check(Old.Rows==3&&Old.Ties==0&&Old.Mask==(What|Where|Touched),TEXT("s47.field.Questions 0: EarnFieldFor pays and keeps exactly as before, no tie rows"));
 }
 // FELT-GAPS-20261205 gap 2 (s47.field.CountAtSource): a fix under its own key and a cast lifted at a source count for that source
 {
  struct FGap{uint8 Mask=0;bool bNeedle=false,bCast=false,bAgain=true;int32 Cash=0;};
  const auto Run=[](int32 Switch)
  {
   const FS47FreeformSession::FSwitchScope Q(TEXT("s47.field.CountAtSource"),Switch);
   const FS47FreeformSession::FSwitchScope Leads(TEXT("s47.econ.EvidenceLeads"),0);
   FS47FreeformSession S(nullptr);S.Begin(nullptr);S.TestLiveRules();
   const FString Src=S.FieldSources.Ensure(3,TEXT("felt_gap"),TEXT("the gap place"),300,400);
   const FString Own=S47NeedleInstrument::OwnRef(TEXT("gap_place"),3);
   S.EarnFieldFor(20,TEXT("photo credit"),Src,TEXT("photo"));
   S.EarnFieldFor(S47FieldQuestions::NeedlePay,TEXT("needle fix"),Own,TEXT("needle"));
   const int32 Cash0=S.Budget();
   FGap G;G.bNeedle=S47FieldQuestions::TieAtSource(S,nullptr,Src,Own,TEXT("needle"));
   G.bCast=S47FieldQuestions::TieAtSource(S,nullptr,Src,TEXT("cast.1"),TEXT("cast"));
   G.bAgain=S47FieldQuestions::TieAtSource(S,nullptr,Src,Own,TEXT("needle"))||S47FieldQuestions::TieAtSource(S,nullptr,Src,Src,TEXT("cast"));
   G.Cash=S.Budget()-Cash0;G.Mask=S47FieldQuestions::Answered(S.FieldPay.All(),Src);
   S.Stop();
   return G;
  };
  const FGap On1=Run(1),Off=Run(0);
  Check(On1.bNeedle&&On1.bCast&&!On1.bAgain&&On1.Mask==(What|Where|Touched)&&Count(On1.Mask)>=2,
   TEXT("gap 2a: a needle fix under its own key and a lifted cast count for their source (WHAT, WHERE, TOUCHED), once each"));
  Check(On1.Cash==PayTwo+PayThree,TEXT("gap 2b: tying them pays the 2nd and 3rd question's moment, nothing for the fix again"));
  Check(!Off.bNeedle&&!Off.bCast&&Off.Mask==What&&Off.Cash==0,TEXT("gap 2c: s47.field.CountAtSource 0: the fix stays under its own key, the cast counts only on the shelf, as before"));
 }
 return bOk;
}
