#include "S47WardPhoto.h"
#include "S47Album.h"
#include "S47Dossier.h"
#include "S47Freeform.h"
#include "S47FreeformCases.h"
#include "S47FreeformDirector.h"
#include "S47Main.h"
#include "S47Marginalia.h"
#include "S47Night.h"
#include "S47PhotoOwn.h"
#include "S47PhotoGaze.h"
#include "S47PhotoLoop.h"
#include "S47Places.h"
#include "HAL/IConsoleManager.h"

// WARD-BEST-PHOTO-20261122 (S47WardPhoto.h): Dr. Ward's reply reads the week's best print.

namespace S47WardPhotoLocal
{
 TAutoConsoleVariable<int32> CvWardReads(TEXT("s47.photo.WardReads"),1,TEXT("Dr. Ward's weekly reply: 1 reads the week's best developed print (what is in it, what makes it good or weak, what she wants next time; a good print raises her trust by one), or says in one line that there was none; 0 the reply as before."));

 // What the land's things look like on a print, in her words: never what anything is. Keyed by the claim's group ("strange.<group>.").
 const TPair<const TCHAR*,const TCHAR*> Groups[]={
  {TEXT("sky"),TEXT("a point of light high in the sky")},
  {TEXT("marks"),TEXT("pressed ground with marks in it")},
  {TEXT("prints"),TEXT("a line of prints in the soft ground at the road's shoulder")},
  {TEXT("scorch"),TEXT("a ring of scorched ground")},
  {TEXT("cattle"),TEXT("a cow down on her side in the grass")},
  {TEXT("bigmark"),TEXT("large marks across the ground, laid out in a pattern")},
  {TEXT("bigglow"),TEXT("a large light low over the land")},
  {TEXT("shade"),TEXT("an upright figure on the skyline of the height")},
  {TEXT("shadow"),TEXT("an upright shape, darker than the dark behind it")},
  {TEXT("tallfigure"),TEXT("a tall upright figure, narrow")},
  {TEXT("tall"),TEXT("a tall upright figure in the open")},
  {TEXT("crawler"),TEXT("a low shape on four legs")},
  {TEXT("nordic"),TEXT("a figure standing still, pale against the ground")},
  {TEXT("cosmic"),TEXT("a figure brighter than anything near it")},
  {TEXT("roswell"),TEXT("a small upright figure")},
  {TEXT("pale"),TEXT("a pale shape low on the ground")},
  {TEXT("aftermath"),TEXT("something left behind on the ground")},
  {TEXT("cowlift"),TEXT("a cow clear of the ground, in a column of light")},
  {TEXT("strike"),TEXT("lightning on the flat")},
  {TEXT("fulgurite"),TEXT("sand fused to glass on the flat")},
  {TEXT("place"),TEXT("the ground the slip sent you to")},
  {TEXT("sabotage"),TEXT("a service cabinet with its hatch forced")},
  {TEXT("visor"),TEXT("a short figure, dark where the face should be")},
  {TEXT("claws"),TEXT("a broad figure, the hands long and hooked")},
  {TEXT("siege"),TEXT("a small figure with large ears")},
  {TEXT("redmist"),TEXT("a tall figure in a red light")},
  {TEXT("haul"),TEXT("a small figure covered in hair")},
  {TEXT("lowlight"),TEXT("a light low over the land, out past the road")}}; // ORB-PHOTO-20261125
 const TCHAR* const Formation=TEXT("three points of light high up, keeping their places to one another");
 // The Director's own incidents and the road's light, by the claim id's first part; the barn's mission by its own.
 const TPair<const TCHAR*,const TCHAR*> Events[]={
  {TEXT("dusk_orb"),TEXT("a light low over the horizon at dusk")},
  {TEXT("flyover"),TEXT("lights crossing high over the land")},
  {TEXT("close_pass"),TEXT("lights passing low and close")},
  {TEXT("response_lights"),TEXT("lights out over the land, holding still")},
  {TEXT("farm_lights"),TEXT("lights low over the farm")},
  {TEXT("town_lights"),TEXT("lights over the town")},
  {TEXT("landing_trace"),TEXT("pressed ground in a round patch")},
  {TEXT("empty_car"),TEXT("a car standing empty with its light on")},
  {TEXT("observer"),TEXT("a figure at the edge of the light")},
  {TEXT("service_presence"),TEXT("a figure at the edge of the light")},
  {TEXT("feeder_presence"),TEXT("a figure at the edge of the light")},
  {TEXT("array_presence"),TEXT("a figure at the edge of the light")},
  {TEXT("highway-ufo"),TEXT("lights low over the highway")},
  {TEXT("mission.alderete"),TEXT("a light at the door of the Alderete barn")}};
 // A night record's drawn kinds (FS47FreeformSession::NightTarget + kind; "x*" any kind beginning "x"). A phrase starting "=" is a
 // group's words above.
 const TPair<const TCHAR*,const TCHAR*> Nights[]={
  {TEXT("rabbits"),TEXT("rabbits in the open, running")},
  {TEXT("devil"),TEXT("a column of dust standing up off the flat")},
  {TEXT("lander"),TEXT("a shape on the ground with lights along it")},
  {TEXT("ring"),TEXT("a ring of pressed ground")},
  {TEXT("embers"),TEXT("something on the ground still glowing")},
  {TEXT("passer"),TEXT("a car stopped on the road")},
  {TEXT("hitcher"),TEXT("someone at the roadside")},
  {TEXT("phone"),TEXT("the pay phone with nobody at it")},
  {TEXT("tvlight"),TEXT("a window lit by a television")},
  {TEXT("eyes"),TEXT("two pale points at a window")},
  {TEXT("window"),TEXT("a dark window")},
  {TEXT("lantern"),TEXT("a lantern lit among the stones")},
  {TEXT("shacklamp"),TEXT("a lamp lit in the line shack")},
  {TEXT("flare"),TEXT("a road flare burning")},
  {TEXT("carcass"),TEXT("=cattle")},
  {TEXT("deadcow*"),TEXT("=cattle")},
  {TEXT("cattle"),TEXT("cattle standing in a ring")},
  {TEXT("rv"),TEXT("a camper standing off the road")},
  {TEXT("pickup"),TEXT("a pickup standing empty")},
  {TEXT("driveout*"),TEXT("a pickup and a stock trailer backed up to a gate")}, // PHOTO-LOOP-20261122 (S47DriveOut.cpp): what is in it, nothing more
  {TEXT("litwin"),TEXT("a lit window")},
  {TEXT("cinemalight"),TEXT("light from the cinema")},
  {TEXT("cairnring"),TEXT("stones set out in a ring")},
  {TEXT("deadbirds"),TEXT("dead birds by the trough")},
  {TEXT("roadtracks*"),TEXT("=prints")},
  {TEXT("tracks"),TEXT("tire tracks in the dirt")},
  {TEXT("bigglow*"),TEXT("=bigglow")},
  {TEXT("bigmark*"),TEXT("=bigmark")},
  {TEXT("shade"),TEXT("=shade")}};
 const TCHAR* const Unworded=TEXT("what your night's record puts at that hour");
 const TCHAR* const Nothing=TEXT("nothing in it I can put a word to");
 // Lights: on film a spot of silver.
 const TCHAR* const LampGroups[]={TEXT("sky"),TEXT("bigglow"),TEXT("strike"),TEXT("lowlight")};
 const TCHAR* const LampEvents[]={TEXT("dusk_orb"),TEXT("flyover"),TEXT("close_pass"),TEXT("response_lights"),TEXT("farm_lights"),TEXT("town_lights"),TEXT("highway-ufo"),TEXT("mission.alderete")};
 const TCHAR* const LampNights[]={TEXT("lantern"),TEXT("shacklamp"),TEXT("flare"),TEXT("litwin"),TEXT("tvlight"),TEXT("cinemalight"),TEXT("bigglow*")};

 bool KeyMatches(const TCHAR* Key,const FString& Kind)
 {
  const FString K(Key);
  return K.EndsWith(TEXT("*"))?Kind.StartsWith(K.LeftChop(1)):Kind==K;
 }
 FString GroupOf(const FString& ClaimId)
 {
  if(!ClaimId.StartsWith(TEXT("strange.")))return FString();
  FString G=ClaimId.Mid(8);int32 Dot=INDEX_NONE;if(G.FindChar(TEXT('.'),Dot))G.LeftInline(Dot);
  return G;
 }
 // The claim is of this incident or mission ("farm_lights" for "farm_lights.day3.7", "mission.alderete" for "mission.alderete.barn").
 bool EventIs(const FString& ClaimId,const TCHAR* Key)
 {
  const int32 N=FCString::Strlen(Key);
  return ClaimId.StartsWith(Key,ESearchCase::CaseSensitive)&&(ClaimId.Len()==N||ClaimId[N]==TEXT('.'));
 }
 const TCHAR* GroupWords(const FString& G)
 {
  for(const auto& R:Groups)if(G==R.Key)return R.Value;
  return nullptr;
 }
 // The night kind's own row (the alias followed), or a glimpse's group, or null.
 const TCHAR* NightWords(const FString& Kind)
 {
  for(const auto& R:Nights)if(KeyMatches(R.Key,Kind))return R.Value[0]==TEXT('=')?GroupWords(R.Value+1):R.Value;
  if(Kind.StartsWith(TEXT("glimpse_")))if(const TCHAR* W=GroupWords(FS47FreeformDirector::StrangeGroupOf(Kind)))return W;
  return nullptr;
 }
}

namespace S47WardPhoto
{
using namespace S47WardPhotoLocal;

bool On(){return CvWardReads.GetValueOnAnyThread()!=0;}

double Score(const FPrint& P)
{
 if(P.Subject.IsEmpty())return P.bEmpty?0.:OrdinaryScore;
 if(P.Subject.StartsWith(TEXT("night:")))return NightScore+(P.bPlaced?.002:0.);
 double S=P.bClaimPhoto&&FMath::IsFinite(P.Quality)?FMath::Clamp(P.Quality,.025,1.):.025;
 if(P.bEnlarged)S*=.5; // its size is the enlargement's, and so is its grain
 if(P.bClose)S+=CloseBonus;
 if(P.bPlaced)S+=PlacedBonus;
 if(P.Grade>=0)S+=GradeBonus*FMath::Min(P.Grade,3); // PHOTO-GRADE-20261124
 return S;
}

int32 Best(const TArray<FPrint>& Prints)
{
 int32 Out=INDEX_NONE;double Top=-1;
 for(int32 I=0;I<Prints.Num();++I)
 {
  const double S=Score(Prints[I]);
  if(Out==INDEX_NONE||S>Top+1e-9||(FMath::Abs(S-Top)<=1e-9&&Prints[I].Clock>=Prints[Out].Clock)){Out=I;Top=S;}
 }
 return Out;
}

bool Good(const FPrint& P)
{
 // a place of the land a slip pointed at is a landmark, not the week's work
 if(P.Subject.IsEmpty()||P.bEmpty||P.Subject.StartsWith(TEXT("night:"))||P.bEnlarged||GroupOf(P.Subject)==TEXT("place"))return false;
 const double Q=P.bClaimPhoto&&FMath::IsFinite(P.Quality)?P.Quality:0.;
 if(P.Grade>=0&&P.bClaimPhoto)return P.Grade>=2; // PHOTO-GRADE-20261124: the grade on the back is her measure (CLEAR or CLOSE)
 return P.bClose||Q>=FS47FreeformDirector::CloseQuality||(P.bPlaced&&Q>=SmallQ);
}

FString Seen(const FString& Subject,const FString& Title)
{
 if(Subject.IsEmpty())return Nothing;
 if(Subject.StartsWith(TEXT("night:")))
 {
  const TCHAR* W=NightWords(Subject.Mid(6));
  return W?FString(W):FString(Unworded);
 }
 if(const FString G=GroupOf(Subject);!G.IsEmpty())
 {
  if(G==TEXT("sky")&&Title.Contains(TEXT("formation")))return Formation;
  if(const TCHAR* W=GroupWords(G))return W;
  return Unworded;
 }
 for(const auto& R:Events)if(EventIs(Subject,R.Key))return R.Value;
 return Unworded;
}

bool Lamp(const FString& Subject)
{
 if(Subject.StartsWith(TEXT("night:"))){const FString K=Subject.Mid(6);for(const TCHAR* L:LampNights)if(KeyMatches(L,K))return true;return false;}
 if(const FString G=GroupOf(Subject);!G.IsEmpty()){for(const TCHAR* L:LampGroups)if(G==L)return true;return false;}
 for(const TCHAR* L:LampEvents)if(EventIs(Subject,L))return true;
 return false;
}

FString Frame(const FString& Id)
{
 FString Head=Id;int32 At=INDEX_NONE;if(Head.FindChar(TEXT('@'),At))Head.LeftInline(At);
 int32 Digits=Head.Len();while(Digits>0&&FChar::IsDigit(Head[Digits-1]))--Digits;
 const FString Kind=Head.Left(Digits),Number=Head.Mid(Digits);
 if(Kind==TEXT("enl"))return TEXT("an enlargement");
 if(Number.IsEmpty()||Number.Contains(TEXT("47")))return Kind==TEXT("trail")?TEXT("a trail camera frame"):Kind==TEXT("trip")?TEXT("a trip camera frame"):TEXT("a frame");
 return Kind==TEXT("trail")?TEXT("trail camera frame ")+Number:Kind==TEXT("trip")?TEXT("trip camera frame ")+Number:TEXT("frame ")+Number;
}

FString Read(const FPrint* P,bool bFilmWaiting)
{
 if(!P)return bFilmWaiting?FString(TEXT("No prints from the station this week. Exposed film is not a record until it is developed, and the bench is in the photo lab."))
  :FString(TEXT("No prints from the station this week. The photo lab has a camera and a bench, and I would like to see both used."));
 const FPrint& Pr=*P;
 const bool bNight=Pr.Subject.StartsWith(TEXT("night:")),bSubject=!Pr.Subject.IsEmpty(),bGood=Good(Pr);
 const double Q=Pr.bClaimPhoto&&FMath::IsFinite(Pr.Quality)?Pr.Quality:0.;
 const bool bSmall=!bGood&&(bNight||Pr.bEnlarged||Q<SmallQ);
 // Which print, and what is in it.
 FString What=Seen(Pr.Subject,Pr.Title);
 const bool bPlaceShot=GroupOf(Pr.Subject)==TEXT("place");
 if(bPlaceShot&&!Pr.PlaceTitle.IsEmpty())What=Pr.PlaceTitle+TEXT(", ")+What;
 else if(!Pr.PlaceTitle.IsEmpty()&&bSubject)What+=TEXT(", and ")+Pr.PlaceTitle+TEXT(" in the frame with it");
 TArray<FString> Said;
 const FString Which=FString::Printf(TEXT("The best print of the week is %s, from night %d at %s"),*Frame(Pr.Id),S47Dossier::ShownNight(Pr.Night),*FS47Places::SlipClock(Pr.Clock));
 if(!bSubject&&Pr.bFieldDetail)return Which+TEXT(". I can make something out against the dark. I need another frame from the same spot.");
 if(!bSubject&&Pr.bEmpty)Said.Add(Which+TEXT(", and it came up black: no horizon, nothing in it I can read."));
 else Said.Add(Which+TEXT(": ")+What+TEXT("."));
 if(!bSubject)
 {
  // Nothing the station records: what to bring back, and nothing to do with this one.
  Said.Add(TEXT("Next time, keep what you went out for in the middle of the frame."));
  return FString::Join(Said,TEXT(" "));
 }
 // What makes it good or weak: its size, its grain, its light.
 if(Pr.bEnlarged)Said.Add(TEXT("It came up only under enlargement, and the grain is as coarse as the detail."));
 else if(bNight||!Pr.bClaimPhoto)Said.Add(TEXT("It is there, but small and soft; I would not put a measurement to it."));
 else if(bGood&&(Pr.bClose||Q>=FS47FreeformDirector::CloseQuality))Said.Add(TEXT("It fills a good part of the frame, and the edges hold."));
 else if(Q>=SmallQ)Said.Add(TEXT("It is clear enough to measure, if not large."));
 else Said.Add(TEXT("It is small in the frame, a few grains across; I can say where it is and little more."));
 // PHOTO-GRADE-20261124: what she makes of the grade on the back
 if(Pr.bClaimPhoto&&Pr.Grade>=0)Said.Add(Pr.Grade>=3?TEXT("It is marked CLOSE on the back, and it is: near, and shot at the moment it counted.")
  :Pr.Grade==2?TEXT("It is marked CLEAR on the back, and I agree.")
  :Pr.Grade==1?TEXT("It is marked FAIR on the back. Fair is what it is.")
  :TEXT("It is marked FAINT on the back. Nearer, square in the frame, and hold still."));
 if(Lamp(Pr.Subject))Said.Add(TEXT("A light on film is a round spot of silver: it tells me where, not what."));
 else if(Pr.bFlash)Said.Add(TEXT("The flash has flattened it: a hard shadow behind, no depth."));
 // What she wants next time.
 if(bGood)Said.Add(Pr.bPlaced||bPlaceShot?TEXT("Next time, a second frame from another side, so the two can be set against each other.")
  :TEXT("Next time, something in the frame I know the size of: a fence post, the truck."));
 else if(Lamp(Pr.Subject))Said.Add(TEXT("Next time, something fixed in the frame with it, the dishes or a fence line, so I can take a bearing off it."));
 else if(bSmall)Said.Add(TEXT("Next time, nearer, or with something beside it I know the size of: a fence post, the truck."));
 else Said.Add(Pr.bPlaced?TEXT("Next time, nearer, and a second frame from another side."):TEXT("Next time, nearer, and something in the frame I know the size of."));
 // One thing the station already lets you do about it.
 if(Pr.bRegistrable)Said.Add(TEXT("It is not on the station's register yet; the photo desk at OPS takes it."));
 else if(Pr.bControlOpen)Said.Add(TEXT("Plan the return to the same viewpoint at OPS: the same view later tells me more than a new one."));
 else if(!bGood&&Pr.bNegative&&!Pr.bEnlarged)Said.Add(TEXT("Its negative is still at the station; the enlarger in the photo lab will give me more of the middle."));
 else if(bGood)Said.Add(TEXT("Go back to the same ground another night."));
 if(bGood)Said.Add(TEXT("It goes in my file as it is."));
 return FString::Join(Said,TEXT(" "));
}

TArray<FString> Subjects()
{
 TArray<FString> Out;
 for(const auto& R:Groups)Out.Add(FString::Printf(TEXT("strange.%s.n9"),R.Key));
 for(const auto& R:Events)Out.Add(FString(R.Key)+TEXT(".day9.3"));
 for(const auto& R:Nights){FString K(R.Key);if(K.EndsWith(TEXT("*")))K=K.LeftChop(1)+TEXT("_x");Out.Add(TEXT("night:")+K);}
 for(const TCHAR* G:{TEXT("glimpse_nordic"),TEXT("glimpse_cosmic"),TEXT("glimpse_tall"),TEXT("glimpse_shadow"),TEXT("glimpse_crawler")})Out.Add(FString(TEXT("night:"))+G);
 Out.Add(TEXT("night:nothing_known"));Out.Add(TEXT("strange.unknowngroup.n9"));Out.Add(TEXT("unknown_event.day9.1"));
 return Out;
}

TArray<FPrint> Gather(US47Main* M,int32 First,int32 Last,bool& bFilmWaiting)
{
 bFilmWaiting=false;
 TArray<FPrint> Out;
 if(!M||!M->Freeform||!M->Night||!M->Night->Album)return Out;
 const FS47FreeformSession& F=*M->Freeform;
 const FS47FreeformDirector* Dir=F.Director.Get();
 for(const FS47AlbumShot& S:M->Night->Album->Shots())
 {
  if(S.bUnavailable||S.Url.IsEmpty()||!FMath::IsFinite(S.Clock))continue;
  const int32 Nt=FS47FreeformSession::NightOf(S.Clock);
  if(Nt<First||Nt>Last)continue;
  if(!S.IsDeveloped()){bFilmWaiting=true;continue;}
  if(F.PhotoFogged(S.Id))continue;
  FPrint P;
  P.Id=S.Id;P.Clock=S.Clock;P.Night=Nt;P.bFlash=S.bFlash;P.bEnlarged=!S.Enlarged.IsEmpty();P.bNegative=!S.Neg.IsEmpty()&&S.Enlarged.IsEmpty();
  // The claim whose own photograph it is (the best of them, when the developing made it the photograph of more than one).
  const FS47FreeformDirector::FPhotoClaim* C=nullptr;
  if(Dir)for(const auto& K:Dir->PhotoClaims())if(K.PhotoId==S.Id&&(!C||K.Quality>C->Quality))C=&K;
  if(C)
  {
   P.Subject=C->Id;P.Title=C->Title;P.Quality=C->Quality;P.bClaimPhoto=true;P.bClose=C->bClose;P.bRegistrable=!C->bPaid;
   P.bEnlarged|=FS47FreeformDirector::FoundOnPrint(S,C->Id);
   P.bControlOpen=C->Id.StartsWith(TEXT("dusk_orb."))&&C->ControlPlannedAt<0&&S.Pose.IsSet();
   P.Grade=S47PhotoLoop::Grade()?S.Grade:-1; // PHOTO-GRADE-20261124
  }
  else
  {
   // An older frame of a claim: what it shows, not what it is worth (its claim has a better photograph).
   for(const TPair<FString,FVector2D>& T:S.Targets)
   {
    if(!T.Key.StartsWith(TEXT("freeform:")))continue;
    const FString Id=T.Key.Mid(9);
    const FS47FreeformDirector::FPhotoClaim* K=Dir?Dir->PhotoClaims().FindByPredicate([&Id](const FS47FreeformDirector::FPhotoClaim& X){return X.Id==Id;}):nullptr;
    if(K){P.Subject=K->Id;P.Title=K->Title;break;}
   }
   if(P.Subject.IsEmpty())for(const TPair<FString,FVector2D>& T:S.Targets)if(T.Key.StartsWith(FS47FreeformSession::NightTarget)){P.Subject=TEXT("night:")+T.Key.Mid(FCString::Strlen(FS47FreeformSession::NightTarget));break;}
   // a field record OPS would register now (FS47FreeformSession::FieldRecordDue's rule)
   P.bRegistrable=S.Enlarged.IsEmpty()&&!F.NightPhotoRegistered(S.Id)&&(S.Text.StartsWith(TEXT("Trip camera"))||!F.NightPhotoShows(S.Clock,S.Targets).IsEmpty());
  }
  P.bFieldDetail=P.Subject.IsEmpty()&&S47PhotoGaze::FieldDetail(S);
  P.bEmpty=P.Subject.IsEmpty()&&(S.Text==S47PhotoOwn::EmptyCaption(true)||S.Text==S47PhotoOwn::EmptyCaption(false)||(Dir&&Dir->PrintEmpty(S.Id)));
  // The place of the land in it; a name that would say too much is left out (the frame still counts as placed).
  const FString PlaceId=FS47Places::FramePlace(S.Targets,C?C->Id:FString());
  if(const FS47Places::FDef* D=PlaceId.IsEmpty()?nullptr:FS47Places::Def(PlaceId))
  {
   const FString Title(D->Title);
   if(!Title.IsEmpty()&&S47Dossier::LintWords({Title}).IsEmpty())P.PlaceTitle=Title;
   P.bPlaced=!P.Subject.IsEmpty()&&FS47Places::PlaceOfClaim(P.Subject).IsEmpty();
  }
  Out.Add(P);
 }
 return Out;
}

bool SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&Lines,&bOk](bool bPass,const TCHAR* What)
 {
  Lines.Add(FString::Printf(TEXT("S47: %s ward photo: %s"),bPass?TEXT("PASS"):TEXT("FAIL"),What));
  bOk&=bPass;
 };
 const auto Print=[](const TCHAR* Id,double Clock,const TCHAR* Subject,double Q,bool bClaim)
 {
  FPrint P;P.Id=Id;P.Clock=Clock;P.Night=FS47FreeformSession::NightOf(Clock);P.Subject=Subject;P.Quality=Q;P.bClaimPhoto=bClaim;
  return P;
 };
 const double N9=8*86400.+26*3600.+14*60.; // night 9, 02:14
 // ---- choosing ----
 {
  const FPrint Close=[&]{FPrint P=Print(TEXT("free12@1"),N9,TEXT("strange.prints.n9"),.3,true);P.bClose=true;return P;}();
  const FPrint Mid=Print(TEXT("free13@2"),N9+60,TEXT("strange.sky.n9"),.12,true);
  const FPrint NightRec=Print(TEXT("free14@3"),N9+120,TEXT("night:rabbits"),0,false);
  const FPrint Plain=Print(TEXT("free15@4"),N9+180,TEXT(""),0,false);
  const FPrint Black=[&]{FPrint P=Print(TEXT("free16@5"),N9+240,TEXT(""),0,false);P.bEmpty=true;return P;}();
  Check(Best({Mid,Close,NightRec,Plain,Black})==1&&Best({Mid,NightRec,Plain,Black})==0&&Best({Black,Plain,NightRec})==2&&Best({Black,Plain})==1&&Best({Black})==0&&Best({})==INDEX_NONE,
   TEXT("the best print: a claim's photograph by its size and close work, then a night record's subject, then a plain frame, last one that came up black"));
  const FPrint Older=Print(TEXT("free20@6"),N9+600,TEXT("night:devil"),0,false);
  const FPrint SameQa=Print(TEXT("free21@7"),N9,TEXT("strange.scorch.n9"),.1,true),SameQb=Print(TEXT("free22@8"),N9+900,TEXT("strange.marks.n9"),.1,true);
  Check(Best({Older,NightRec})==0&&Best({NightRec,Older})==1&&Best({SameQb,SameQa})==0&&Best({SameQa,SameQb})==1,TEXT("ties go to the newest print"));
  FPrint Placed=Mid;Placed.bPlaced=true;FPrint Plain3=Close;Plain3.bClose=false;FPrint Enl=Plain3;Enl.bEnlarged=true;
  Check(Score(Placed)>Score(Mid)&&Best({Placed,Mid})==0&&Score(Enl)<Score(Plain3)&&Best({Enl,Plain3})==1&&Score(NightRec)<Score(Print(TEXT("free1@1"),N9,TEXT("strange.sky.n9"),.025,true)),
   TEXT("a place of the land in the frame counts for it; an enlargement's size counts half; a night record stays under any claim"));
  const FPrint Landmark=Print(TEXT("free30@9"),N9,TEXT("strange.place.n9.cairn"),.4,true);
  Check(Good(Close)&&!Good(Mid)&&Good(Placed)&&!Good(NightRec)&&!Good(Plain)&&!Good(Black)&&!Good(Enl)&&!Good(Landmark),
   TEXT("good work: close, or placed and clear; never a night record, an enlargement, a slip's landmark or a frame with nothing"));
  // PHOTO-GRADE-20261124: the grade on the back ranks and judges a claim's photograph
  FPrint MidClear=Mid;MidClear.Grade=2;FPrint CloseFaint=Close;CloseFaint.Grade=0;FPrint MidClose=Mid;MidClose.Grade=3;
  Check(Score(MidClose)>Score(MidClear)&&Score(MidClear)>Score(Mid)&&Good(MidClear)&&Good(MidClose)&&!Good(CloseFaint)&&Best({Mid,MidClose})==1,
   TEXT("a graded print ranks by its grade, and from CLEAR it is good work; a FAINT one is not, however close"));
  FPrint NightGraded=NightRec;NightGraded.Grade=3;
  Check(!Good(NightGraded)&&Score(NightGraded)<Score(Print(TEXT("free1@1"),N9,TEXT("strange.sky.n9"),.025,true)),TEXT("a grade lifts no night record over a claim and makes none good work"));
 }
 // ---- the words ----
 TArray<FString> Said;
 const FString NoneLine=Read(nullptr,false),FilmLine=Read(nullptr,true);
 Said.Add(NoneLine);Said.Add(FilmLine);
 Check(!NoneLine.Contains(TEXT("\n"))&&NoneLine.Contains(TEXT("photo lab"))&&FilmLine.Contains(TEXT("photo lab"))&&FilmLine.Contains(TEXT("developed"))&&NoneLine.Len()<160&&FilmLine.Len()<160,
  TEXT("a week with no developed print: one dry line toward the photo lab (film waiting: that it is not developed)"));
 FPrint Good1=Print(TEXT("free12@93780"),N9,TEXT("strange.prints.n9"),.31,true);Good1.bClose=true;Good1.bFlash=true;Good1.bPlaced=true;Good1.PlaceTitle=TEXT("Tafoya Flat");
 const FString GoodText=Read(&Good1,false);Said.Add(GoodText);
 Check(GoodText.StartsWith(TEXT("The best print of the week is frame 12, from night 9 at 02:14: a line of prints"))&&GoodText.Contains(TEXT("Tafoya Flat in the frame"))
  &&GoodText.Contains(TEXT("edges hold"))&&GoodText.Contains(TEXT("flash"))&&GoodText.Contains(TEXT("second frame from another side"))&&GoodText.Contains(TEXT("another night"))&&GoodText.Contains(TEXT("my file")),
  TEXT("a good print: the frame and night, what is in it, why it is good, what she wants next, where to go, her file"));
 {
  FPrint G1=Good1;G1.Grade=3;FPrint G0=Print(TEXT("free8@3"),N9,TEXT("strange.prints.n9"),.04,true);G0.Grade=0;
  const FString CloseText=Read(&G1,false),FaintText=Read(&G0,false);Said.Add(CloseText);Said.Add(FaintText);
  Check(CloseText.Contains(TEXT("marked CLOSE on the back"))&&CloseText.Contains(TEXT("my file"))&&FaintText.Contains(TEXT("marked FAINT"))&&!FaintText.Contains(TEXT("my file"))&&!GoodText.Contains(TEXT("on the back")),
   TEXT("she reads the grade on the back (PHOTO-GRADE-20261124); an ungraded print is read as before"));
 }
 FPrint Weak1=Print(TEXT("free7@2"),N9-6*86400.,TEXT("strange.sky.n3"),.03,true);Weak1.bRegistrable=true;Weak1.bNegative=true;
 const FString WeakText=Read(&Weak1,false);Said.Add(WeakText);
 Check(WeakText.StartsWith(TEXT("The best print of the week is frame 7, from night 3 at 02:14: a point of light high in the sky."))&&WeakText.Contains(TEXT("small in the frame"))
  &&WeakText.Contains(TEXT("round spot"))&&WeakText.Contains(TEXT("take a bearing"))&&WeakText.Contains(TEXT("photo desk at OPS"))&&!WeakText.Contains(TEXT("my file")),
  TEXT("a weak print: small, a light that is only a spot, something fixed in the frame asked for, the photo desk pointed to, not in her file"));
 FPrint Weak2=Print(TEXT("free8@3"),N9,TEXT("strange.prints.n9"),.04,true);
 const FString SmallText=Read(&Weak2,false);Said.Add(SmallText);
 Check(SmallText.Contains(TEXT("small in the frame"))&&SmallText.Contains(TEXT("know the size of"))&&!SmallText.Contains(TEXT("my file")),TEXT("a small mark on the ground: nearer, or a scale beside it"));
 Weak1.bRegistrable=false;
 const FString EnlargeText=Read(&Weak1,false);Said.Add(EnlargeText);
 Check(EnlargeText.Contains(TEXT("enlarger in the photo lab")),TEXT("a weak print already registered, its negative kept: the enlarger"));
 FPrint Dusk=Print(TEXT("free3@4"),N9,TEXT("dusk_orb.day9.2"),.12,true);Dusk.bControlOpen=true;
 const FString DuskText=Read(&Dusk,false);Said.Add(DuskText);
 Check(DuskText.Contains(TEXT("same viewpoint at OPS")),TEXT("a light at dusk without a return planned: the return to the same viewpoint"));
 FPrint Black=Print(TEXT("free16@5"),N9,TEXT(""),0,false);Black.bEmpty=true;
 FPrint Field=Black;Field.bFieldDetail=true;
 const FString FieldText=Read(&Field,false);Said.Add(FieldText);
 Check(FieldText.Contains(TEXT("against the dark"))&&!FieldText.Contains(TEXT("came up black"))&&Score(Field)==Score(Black)&&!Good(Field),TEXT("a seen field subject changes the reading without changing the rank or trust"));
 const FString BlackText=Read(&Black,false);Said.Add(BlackText);
 Check(BlackText.Contains(TEXT("came up black"))&&BlackText.Contains(TEXT("Next time")),TEXT("a print that came up black is read as that"));
 Check(Frame(TEXT("free12@1"))==TEXT("frame 12")&&Frame(TEXT("trail2@1"))==TEXT("trail camera frame 2")&&Frame(TEXT("trip1@1"))==TEXT("trip camera frame 1")&&Frame(TEXT("enl3@1"))==TEXT("an enlargement")
  &&Frame(TEXT("free47@1"))==TEXT("a frame")&&Frame(TEXT("free147@1"))==TEXT("a frame"),TEXT("the frame by its number, never one that prints 47"));
 // Every subject, every way a print can come out.
 for(const FString& Sub:Subjects())
 {
  for(int32 Way=0;Way<8;++Way)
  {
   FPrint P=Print(TEXT("free9@1"),N9+Way*3600.,*Sub,Way<2?.3:Way<4?.1:.03,Way!=5);
   P.bClose=Way==0;P.bFlash=(Way&1)!=0;P.bPlaced=Way==2||Way==6;P.PlaceTitle=P.bPlaced?TEXT("Tafoya Flat"):TEXT("");P.bRegistrable=Way==3;P.bNegative=Way==4;P.bEnlarged=Way==7;P.bControlOpen=Way==6;
   P.Title=Way==1?TEXT("lights in formation"):TEXT("");
   Said.Add(Read(&P,false));
  }
  Said.Add(Seen(Sub));
 }
 bool bShort=true;for(const FString& S:Said)bShort&=S.Len()<=700&&!S.IsEmpty();
 Check(bShort,TEXT("every reading fits the telex: at most 700 characters"));
 const FString Bad=S47Dossier::LintWords(Said);
 bool bNames=false;for(const FString& S:Said)bNames|=S47Marginalia::NamesKind(S);
 Check(Bad.IsEmpty()&&!bNames,TEXT("no word for what anything is, none of Freeform's banned words, nothing that prints 47"));
 if(!Bad.IsEmpty())Lines.Add(TEXT("S47: ward photo: ")+Bad.Left(600));
 // No case's answer, and no word that says what happened rather than what is on the print.
 bool bAnswer=false;
 for(int32 L=0;L<FS47FreeformCases::CaseCount;++L)for(int32 Ca=0;Ca<FS47FreeformCases::CauseCount;++Ca)
 {
  const TCHAR* Cause=FS47FreeformCases::Def(L).Causes[Ca];
  if(Cause&&*Cause)for(const FString& S:Said)bAnswer|=S.Contains(Cause);
 }
 static const TCHAR* const Telling[]={TEXT("craft"),TEXT("landing"),TEXT("landed"),TEXT("lander"),TEXT("ship"),TEXT("probe"),TEXT("orb"),TEXT("creature"),TEXT("being"),TEXT("beings"),TEXT("came down"),TEXT("came for"),TEXT("explains"),TEXT("proves"),TEXT("caused")};
 for(const FString& S:Said)
 {
  // Punctuation ends a word ("ship.", "craft,"): ParseIntoArrayWS takes one extra delimiter string, not a set of characters, so
  // everything but letters and digits is made a space first.
  FString Low=S.ToLower();
  for(int32 I=0;I<Low.Len();++I)if(!FChar::IsAlnum(Low[I]))Low[I]=TEXT(' ');
  TArray<FString> Words;Low.ParseIntoArrayWS(Words);
  for(const TCHAR* T:Telling)bAnswer|=FCString::Strchr(T,TEXT(' '))?Low.Contains(T):Words.Contains(FString(T));
 }
 Check(!bAnswer,TEXT("she reads what the print shows: no case's cause, no word for what it was or what happened"));
 return bOk;
}
}
