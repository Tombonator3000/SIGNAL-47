// CRYPTID-QUIET-20261203: the cryptids' one sense, the quiet (S47Cryptid.h).
#include "S47Cryptid.h"
#include "S47AlienAgenda.h"
#include "S47Audio.h"
#include "S47DreadHaunt.h"
#include "S47EarlyJN.h"
#include "S47Gaze.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Hive.h"
#include "S47HiveCore.h"
#include "S47Main.h"
#include "S47NightRhythm.h"
#include "S47NightTally.h"
#include "S47NightShape.h"
#include "S47LoudSlots.h"
#include "S47Omen.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"
#include "CoreGlobals.h"

namespace S47CryptidLocal
{
 TAutoConsoleVariable<int32> CvQuiet(TEXT("s47.cryptid.Quiet"),1,TEXT("CRYPTID-QUIET-20261203 (Tom 3 Dec, the cryptids as one family): 1 near a cryptid (the Shadow Man, Red Hill, the grade and the little one in the hay door, the pump, the siege, the haul road, the figure that comes nearer on foot, the woman by the road) nothing can be read: the lamp, the walkie, the truck, the watch and the compass read nothing, ordinary causes too; the radio plays clean (no hiss, no bare carrier, no squelch); dogs and crickets go silent; the room's echo goes; no clock runs ahead; nothing is written down; the crew keeps off (no event of theirs starts there, none of them takes anybody there); night 4 has one such quiet with nothing in it; a photograph has a black unexposed patch where one stood; figure_near is always the Shadow Man's body. 0 exactly as before."));
 TAutoConsoleVariable<int32> CvArc(TEXT("s47.cryptid.Arc"),1,TEXT("CRYPTID-QUIET-20261203 (TOTAL-PAKKE 7.5; on by default since 3 Dec 16:30, Tom left the choice to Claude): 1 (default) the month's cryptid nights trimmed to the design: Red Hill only on night 10, the grade only on night 21, the woman by the road once in week three, the Shadow Man on nights 22-27 by his draw and on night 29 only standing from 03:00 (no chase, no lost time), the pump, the siege and the haul road only after night 30. 0 as before (s47.scen.EarlyJN's weeks: up to 15 cryptid nights that never yield)."));
 TAutoConsoleVariable<int32> CvShade(TEXT("s47.cryptid.FigureShade"),0,TEXT("CRYPTID-QUIET-20261203 (TOTAL-PAKKE 8 item 5, waiting for Tom's yes): 1 figure_near out in the county is always the Shadow Man's black body (never Nordic or Cosmic unless F10 names one), and it and the woman by the road are cryptids (their own quiet, the crew keeps off). 0 (default) as Tom chose before: figure_near's bodies by the seed, both the crew's."));
 int32 ForceQuiet=-1,ForceArc=-1,ForceShade=-1;
 bool bQuietLatch=false,bSoftHere=false,bExempt=false;
 struct FHeld{FString Key;FVector At=FVector::ZeroVector;uint8 Flags=0;double Stamp=0;};
 TArray<FHeld> Held;
 double PlayClock=0;      // seconds of play (Frame's Dt): the holds lapse by it, so a menu holds them as they are
 int32 NightNow=0;        // the night Frame last saw (QuietAt's reach)
 double HereK=0,VerbAt=0; // at the player; the strength the room's echo was last set for
 bool bYieldHere=false;
 constexpr uint32 SaltLoneFrom=0x4c4f4e46u,SaltLoneLen=0x4c4f4e4cu,SaltHitch=0x48495443u;
 bool Live(const FHeld& H){return PlayClock-H.Stamp<=S47Cryptid::HoldSeconds;}
 void Lapse(){Held.RemoveAll([](const FHeld& H){return !Live(H);});}
 // GAZE-MORE-20261204 (S47Gaze.h, s47.gaze.More): each body out (an FBody hold) watched by the shared gaze check while it stands
 // ("cryptid:<its hold>": its feet, waist and head, out to PhotoM), one line when it goes. Measured only: the quiet is as it was.
 TSet<FString> CgWatched;
 double CgT=0; // (every tenth of a second, as SaroMoved's: the time since the last look is what is counted)
 void CgCloseAll(bool bQuiet){CgT=0;for(const FString& K:CgWatched){if(bQuiet)S47Gaze::ClosePrefix(*K,true);else S47Gaze::Close(K);}CgWatched.Reset();}
 void CgWatch(US47Main* M,double Dt)
 {
  if(!S47Gaze::MoreOn()||!M||!M->Player||!M->Web){if(!CgWatched.IsEmpty())CgCloseAll(false);return;}
  if(FMath::IsFinite(Dt)&&Dt>0)CgT+=Dt;
  if(CgT<.1)return;
  const double Step=FMath::Min(CgT,S47Gaze::MaxStep);CgT=0;
  const FVector Eye=S47Three::ToThree(M->Player->EyeUE()),Fwd=S47Three::ToThree(M->Player->ForwardUE());
  TSet<FString> Now;
  for(const FHeld& H:Held)
  {
   if(!Live(H)||!(H.Flags&S47Cryptid::FBody))continue;
   const FString Key=FString(TEXT("cryptid:"))+H.Key;
   if(Now.Contains(Key))continue;
   Now.Add(Key);
   const FVector Pts[]={H.At+FVector(0,.1,0),H.At+FVector(0,1.,0),H.At+FVector(0,1.7,0)};
   S47Gaze::Watch(Key,TEXT("cryptid"),M->Web->Area(),NightNow).Tick(Step,
    S47Gaze::SeesScene(M->Web,Eye,Fwd,Pts,S47Gaze::GlanceDeg,S47Cryptid::PhotoM,S47Cryptid::BodyClearCm));
  }
  for(const FString& K:CgWatched)if(!Now.Contains(K))S47Gaze::Close(K); // (gone: its line)
  CgWatched=MoveTemp(Now);
 }
 uint32 Mix(uint32 V){V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;V^=V>>16;return V;}
 // NIGHT-TALLY-20261203 (s47.night.OneTally): a hold as the night's tally names it: an early night's scene by its letter (the same claim
 // the Hive author makes when it plans that night: never counted twice), the night's own ground by its event's id. Empty: not a scene
 // (the Plaza as a refuge is a quiet, not an act).
 FString CqTallyWhat(const FString& Key)
 {
  static const TCHAR* const JnKeys[]={TEXT("grade"),TEXT("pump"),TEXT("siege"),TEXT("redhill"),TEXT("haulroad")}; // (ES47Jn's order)
  static_assert(UE_ARRAY_COUNT(JnKeys)==size_t(ES47Jn::Num),"one key a scenario of J to N");
  for(int32 I=0;I<int32(ES47Jn::Num);++I)if(Key==JnKeys[I])return S47EarlyJN::Letter(ES47Jn(I));
  if(Key==TEXT("plaza_refuge"))return FString();
  if(Key.StartsWith(TEXT("night:")))return Key.Mid(6);
  return Key;
 }
 // Each frame of play: every scene held (not a gentle quiet) is counted in the night's loud slots (exempt: it has already shown, its own
 // plan asked before it; with s47.cryptid.Arc 0 the S47EarlyJN nights are the owner's and never yield, Tom's decision: they are only
 // counted here, so the readout is honest) and kept in progress while it is held.
 void CqTally(int32 Night)
 {
  if(!S47NightTally::OneTallyOn()||Night<=0)return;
  for(const FHeld& H:Held)
  {
   if(H.Flags&S47Cryptid::FSoft)continue;
   const FString CqWhat=CqTallyWhat(H.Key);
   if(CqWhat.IsEmpty())continue;
   // (review 3: one act, one claim) the spine's own act already (its lead happening on the ground): kept in progress as the spine's
   if(S47LoudSlots::Had(S47LoudSlots::ESys::Spine,Night,CqWhat)){S47NightTally::Keep(S47LoudSlots::ESys::Spine,Night,CqWhat,true,S47NightTally::HoldS(S47LoudSlots::ESys::Spine));continue;}
   // ... on a story night (25, 27, 28-30) the scene is the night's own act (the Shadow Man on 29): it shares that claim; else counted, exempt
   if(!(S47LoudSlots::StoryNight(Night)&&S47LoudSlots::TookShared(S47LoudSlots::ESys::Cryptid,Night,CqWhat)))
    S47LoudSlots::Took(S47LoudSlots::ESys::Cryptid,Night,true,CqWhat);
   S47NightTally::Keep(S47LoudSlots::ESys::Cryptid,Night,CqWhat,true,S47NightTally::HoldS(S47LoudSlots::ESys::Cryptid));
  }
 }
}

bool S47Cryptid::On(){using namespace S47CryptidLocal;return ForceQuiet>=0?ForceQuiet!=0:CvQuiet.GetValueOnAnyThread()!=0;}
bool S47Cryptid::ArcOn(){using namespace S47CryptidLocal;return ForceArc>=0?ForceArc!=0:CvArc.GetValueOnAnyThread()!=0;}
bool S47Cryptid::ShadeOn(){using namespace S47CryptidLocal;return On()&&(ForceShade>=0?ForceShade!=0:CvShade.GetValueOnAnyThread()!=0);}
S47Cryptid::FTestHold::FTestHold(int32 bQuiet,int32 bArc,int32 bShade):WasQuiet(S47CryptidLocal::ForceQuiet),WasArc(S47CryptidLocal::ForceArc),WasShade(S47CryptidLocal::ForceShade)
{S47CryptidLocal::ForceQuiet=bQuiet;S47CryptidLocal::ForceArc=bArc;S47CryptidLocal::ForceShade=bShade;}
S47Cryptid::FTestHold::~FTestHold(){S47CryptidLocal::ForceQuiet=WasQuiet;S47CryptidLocal::ForceArc=WasArc;S47CryptidLocal::ForceShade=WasShade;}

S47Cryptid::EMeaning S47Cryptid::Meaning(int32 Night)
{
 // Night 1 to 3: the hay door's little one, only (the quiet is there, narrow). 4 to 9: the quiet is new and wrong. 10 to 21: it comes before a
 // figure. 22 to 28: the place the lights go round. 29 and 30: the one place the crew will not come, and him. After the month: as in weeks 2-3.
 if(Night<LoneNight)return EMeaning::First;
 if(Night<10)return EMeaning::New;
 if(Night<22)return EMeaning::Herald;
 if(Night<StandNight)return EMeaning::Around;
 if(Night<=30)return EMeaning::Refuge;
 return EMeaning::After;
}
const TCHAR* S47Cryptid::MeaningName(EMeaning E)
{
 switch(E){case EMeaning::First:return TEXT("first");case EMeaning::New:return TEXT("new");case EMeaning::Herald:return TEXT("herald");case EMeaning::Around:return TEXT("around");case EMeaning::Refuge:return TEXT("refuge");default:break;}
 return TEXT("after");
}
double S47Cryptid::ReachK(int32 Night)
{
 switch(Meaning(Night)){case EMeaning::First:return .6;case EMeaning::Around:return 1.3;case EMeaning::Refuge:return 1.5;default:break;}
 return 1.;
}
double S47Cryptid::Falloff(double Metres,double Reach)
{
 if(!FMath::IsFinite(Metres)||!FMath::IsFinite(Reach)||Reach<=0)return 0;
 const double Full=Reach*FullShare;
 if(Metres<=Full)return 1;
 if(Metres>=Reach)return 0;
 const double T=(Metres-Full)/(Reach-Full);
 return 1-T*T*(3-2*T);
}

void S47Cryptid::Hold(const TCHAR* Key,const FVector& At,uint8 Flags)
{
 using namespace S47CryptidLocal;
 if(!Key||!*Key||At.ContainsNaN()||!On())return;
 for(FHeld& H:Held)if(H.Key==Key){H.At=At;H.Flags=Flags;H.Stamp=PlayClock;return;}
 if(Held.Num()>=16)Lapse();
 if(Held.Num()>=16)return;
 FHeld H;H.Key=Key;H.At=At;H.Flags=Flags;H.Stamp=PlayClock;Held.Add(H);
}
void S47Cryptid::Let(const TCHAR* Key){using namespace S47CryptidLocal;if(Key)Held.RemoveAll([Key](const FHeld& H){return H.Key==Key;});}

double S47Cryptid::QuietAtWith(const FVector& At,int32 Night,uint8 NeedFlags,uint8 SkipFlags)
{
 using namespace S47CryptidLocal;
 if(!On()||At.ContainsNaN())return 0;
 const double Reach=QuietM*ReachK(Night);
 double Best=0;
 for(const FHeld& H:Held)
 {
  if(!Live(H)||(H.Flags&NeedFlags)!=NeedFlags||(H.Flags&SkipFlags))continue;
  Best=FMath::Max(Best,Falloff(FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(H.At.X,H.At.Z)),Reach));
 }
 return Best;
}
double S47Cryptid::QuietAt(const FVector& At){return QuietAtWith(At,S47CryptidLocal::NightNow,FNone,FNone);} // (the gentle ones too: the dogs)
int32 S47Cryptid::Bodies(TArray<FVector>& Out)
{
 using namespace S47CryptidLocal;
 Out.Reset();
 if(!On())return 0;
 for(const FHeld& H:Held)if(Live(H)&&(H.Flags&FBody))Out.Add(H.At);
 return Out.Num();
}

bool S47Cryptid::Nearest(const FVector& At,FVector& Out)
{
 using namespace S47CryptidLocal;
 if(!On()||At.ContainsNaN())return false;
 const double Reach=QuietM*ReachK(NightNow);
 double Best=-1;
 for(const FHeld& H:Held)
 {
  if(!Live(H))continue;
  const double D=FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(H.At.X,H.At.Z));
  if(D<Reach&&(Best<0||D<Best)){Best=D;Out=H.At;}
 }
 return Best>=0;
}

double S47Cryptid::Here(){return On()?S47CryptidLocal::HereK:0.;}
bool S47Cryptid::Quiet(){return On()&&S47CryptidLocal::bQuietLatch;}
bool S47Cryptid::Yields(){return On()&&S47CryptidLocal::bYieldHere;}
bool S47Cryptid::Hush(){return Quiet()||(On()&&S47CryptidLocal::bSoftHere);}
double S47Cryptid::Ease(double Was,double Want,double Dt)
{
 if(!FMath::IsFinite(Want))return 0;
 Want=FMath::Clamp(Want,0.,1.);
 if(Want>=Was||!FMath::IsFinite(Was))return Want;
 return FMath::Max(Want,Was-FallPerSecond*(FMath::IsFinite(Dt)?FMath::Max(Dt,0.):0.));
}
bool S47Cryptid::Latch(bool bWas,double K){return bWas?K>=QuietTo:K>=QuietFrom;}
void S47Cryptid::ExemptNext(bool bOn){S47CryptidLocal::bExempt=bOn;}

void S47Cryptid::ResetSession()
{
 using namespace S47CryptidLocal;
 CgCloseAll(IsEngineExitRequested()); // GAZE-MORE-20261204: a body still out as the session goes: its line (at exit, dropped)
 Held.Reset();PlayClock=0;NightNow=0;HereK=0;bYieldHere=false;bQuietLatch=false;bSoftHere=false;bExempt=false;
 // (VerbAt is kept: the next Frame with the audio puts the room's echo back if it was taken)
}

void S47Cryptid::Frame(US47Main* M,double Dt)
{
 using namespace S47CryptidLocal;
 // NIGHT-TALLY-20261203: the world clock for the night's tally (what is in progress lapses by it), whatever the quiet's switch
 if(M&&M->IsFreeform()&&M->Freeform.IsValid())S47NightTally::Tick(M->Freeform->Clock());
 S47NightShape::Frame(M); // NIGHT-SHAPE-20261203: the night's phase follows the clock and the player (s47.night.Shape)
 const bool bPlay=On()&&M&&M->IsFreeform()&&M->Freeform.IsValid()&&M->Player&&M->Web;
 if(!bPlay){Held.Reset();HereK=0;bYieldHere=false;bQuietLatch=false;bSoftHere=false;if(!CgWatched.IsEmpty())CgCloseAll(IsEngineExitRequested()||GExitPurge);}
 else
 {
  if(FMath::IsFinite(Dt)&&Dt>0)PlayClock+=FMath::Min(Dt,.5);
  const FS47FreeformSession& F=*M->Freeform;
  const double Clock=F.Clock();
  NightNow=FS47FreeformSession::NightOf(Clock);
  const FVector Eye=S47Three::ToThree(M->Player->EyeUE());
  // The night's own ground: the figure that comes nearer, the woman by the road (theirs while it is on).
  if(const FS47Happenings* Haps=F.Happenings.Get())
  {
   const FString& Ground=Haps->Ground();
   FVector GroundAt=FVector::ZeroVector;
   if(!Ground.IsEmpty()&&S47AlienAgenda::IsCryptid(Ground)&&Haps->LiveAt(GroundAt))Hold(*(TEXT("night:")+Ground),GroundAt,FBody);
   // The little one in the hay door, night 1's only (the enlarger's: no patch in the photograph, it is to be found there): a gentle quiet,
   // the dogs and the crickets, nothing refused (the first hour's own events and photograph go on). Not the dread haunt's, which borrows
   // the body at the player's habit spot (SARO, in week four), as FS47FreeformDirector's photo claim asks it.
   FBox Box(ForceInit);TArray<const UPrimitiveComponent*> Parts;
   if(NightNow==1&&FS47Happenings::FirstHourOn()&&Haps->FirstHourFigureShown()&&!S47DreadHaunt::FigureShown()&&Haps->FirstHourFigureSubject(Box,Parts))
    Hold(TEXT("hayloft"),S47Three::ToThree(Box.GetCenter()),FSoft);
  }
  Lapse();
  CgWatch(M,Dt); // GAZE-MORE-20261204 (s47.gaze.More)
  CqTally(NightNow); // NIGHT-TALLY-20261203 (s47.night.OneTally)
  double K=QuietAtWith(Eye,NightNow);
  bool bYield=QuietAtWith(Eye,NightNow,FYield)>=QuietFrom;
  // Night 4: a quiet with nothing in it, out on the land or the road, never at SARO.
  if(M->Web->Area()!=TEXT("saro")&&LoneNow(F.Seed(),NightNow,FS47Happenings::NightHour(Clock))){K=1;bYield=true;}
  HereK=Ease(HereK,K,Dt);bYieldHere=bYield;bQuietLatch=Latch(bQuietLatch,HereK);
  bSoftHere=QuietAtWith(Eye,NightNow,FSoft,FNone)>=QuietFrom;
 }
 // The room's own echo with it (US47Audio::ApplyVerb reads Here()): set again when it has moved.
 if(M&&IsValid(M->Audio)&&(FMath::Abs(HereK-VerbAt)>.05||(HereK<=0&&VerbAt>0)))
 {
  VerbAt=HereK;
  M->Audio->SetRoomVerb(M->Audio->RoomVerbShort(),M->Audio->RoomVerbLong(),.5f);
 }
}

void S47Cryptid::Quieten(TArray<FS47OmenSource>& In,const FVector& Eye,double Strength,bool bHush)
{
 if(FMath::IsFinite(Strength)&&Strength>0)
 {
  const double K=1-FMath::Clamp(Strength,0.,1.);
  for(FS47OmenSource& S:In)S.Severity*=K;
  In.RemoveAll([](const FS47OmenSource& S){return S.Severity<.01;});
 }
 if(!bHush)return;
 FS47OmenSource Hush;Hush.Id=HushId;Hush.At=Eye;Hush.Severity=1;Hush.Reach=40;Hush.bHushOnly=true;
 In.Add(Hush);
}

bool S47Cryptid::LoneWindow(int32 Seed,int32 Night,double& OutFromHour,double& OutSeconds)
{
 using namespace S47CryptidLocal;
 OutFromHour=OutSeconds=0;
 if(Night!=LoneNight)return false;
 OutFromHour=LoneFromHour+double(FS47NightRhythm::Roll(Seed,Night,SaltLoneFrom))*LoneSpanHours;
 OutSeconds=LoneMinS+double(FS47NightRhythm::Roll(Seed,Night,SaltLoneLen))*(LoneMaxS-LoneMinS);
 return true;
}
bool S47Cryptid::LoneNow(int32 Seed,int32 Night,double NightHour)
{
 double From=0,Secs=0;
 if(!On()||!LoneWindow(Seed,Night,From,Secs)||!FMath::IsFinite(NightHour))return false;
 return NightHour>=From&&NightHour<From+Secs/3600.;
}

bool S47Cryptid::Refuses(const FString& Id,int32 Seed,int32 Night,double Strength,FString& Why)
{
 if(ArcOn()&&Id==TEXT("hitchhiker")&&Night>=1&&Night<=30&&Night!=HitchNight(Seed)){Why=TEXT("not her night (s47.cryptid.Arc)");return true;}
 if(S47CryptidLocal::bExempt||Id==TEXT("big_night"))return false; // (a big night, the spine's lead, a promise kept: never the quiet's to refuse)
 if(On()&&Strength>=QuietFrom&&!S47AlienAgenda::IsCryptid(Id)){Why=TEXT("too quiet here: something not theirs holds the ground");return true;}
 return false;
}
bool S47Cryptid::NearIsShade(const FString& Want){return ShadeOn()&&Want.IsEmpty();}
bool S47Cryptid::LensSees(UWorld* World,const FVector& LensUE,const FVector& ChestUE)
{
 if(!World)return true;
 const double Len=FVector::Distance(LensUE,ChestUE);
 if(Len<=BodyClearCm)return true;
 // GAZE-MORE-20261204 (s47.gaze.More): the shared sight line (glass and haze looked through, the hidden look proxies passed, the triangles,
 // the simple shapes and the line back); what is hit within BodyClearCm of the chest is the figure. 0: the single trace as before.
 if(S47Gaze::MoreOn())return S47Gaze::ClearInWorld(World,LensUE,ChestUE,TArrayView<UPrimitiveComponent* const>(),BodyClearCm);
 FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47CryptidLens),true);
 if(!World->LineTraceSingleByChannel(Hit,LensUE,ChestUE,ECC_Visibility,Q))return true;
 return Hit.Distance>=Len-BodyClearCm; // (what it hit is the figure itself, or something at it)
}

bool S47Cryptid::Covers(const FVector& Foot,const FVector& Subject)
{
 if(Foot.ContainsNaN()||Subject.ContainsNaN())return false;
 const double Up=Subject.Y-Foot.Y;
 return FVector2D::Distance(FVector2D(Foot.X,Foot.Z),FVector2D(Subject.X,Subject.Z))<=CoverM&&Up>=-.5&&Up<=CoverUpM;
}

int32 S47Cryptid::HitchNight(int32 Seed)
{
 return ArcHitchFrom+FMath::Min(ArcHitchTo-ArcHitchFrom,int32(FS47NightRhythm::Roll(Seed,ArcHitchFrom,S47CryptidLocal::SaltHitch)*float(ArcHitchTo-ArcHitchFrom+1)));
}
bool S47Cryptid::ShadowArcNight(int32 Night,bool& bOut)
{
 bOut=false;
 if(!ArcOn()||Night<22||Night>30)return false;
 if(Night==StandNight){bOut=true;return true;}
 if(Night>ArcShadowLast)return true;
 return false;
}
bool S47Cryptid::ShadowStandOnly(int32 Night){return ArcOn()&&Night==StandNight;}

bool S47Cryptid::Gap(TArray<FColor>& Px,int32 W,int32 H,double U,double VTop,double VFoot,uint32 Seed)
{
 using namespace S47CryptidLocal;
 if(W<=0||H<=0||Px.Num()!=W*H||!FMath::IsFinite(U)||!FMath::IsFinite(VTop)||!FMath::IsFinite(VFoot))return false;
 const double Top=FMath::Min(VTop,VFoot)*H,Foot=FMath::Max(VTop,VFoot)*H;
 const double Tall=FMath::Clamp(Foot-Top,4.,H*.6);
 const double Cx=U*W,Half=FMath::Max(3.,Tall*.24)+1.5;
 // a touch uneven, as a fault in the film is: each edge off by up to a pixel and a half, the seed's
 const auto Jit=[Seed](uint32 Salt){return (double(Mix(Seed^Salt)%1000u)/1000.-.5)*3.;};
 const double X0=Cx-Half+Jit(1u),X1=Cx+Half+Jit(2u),Y0=Foot-Tall*1.06-1+Jit(3u),Y1=Foot+Tall*.03+1+Jit(4u);
 if(X1<0||X0>=W||Y1<0||Y0>=H||X1-X0<2||Y1-Y0<2)return false;
 const int32 Xa=FMath::Clamp(FMath::FloorToInt32(X0)-1,0,W-1),Xb=FMath::Clamp(FMath::CeilToInt32(X1)+1,0,W-1);
 const int32 Ya=FMath::Clamp(FMath::FloorToInt32(Y0)-1,0,H-1),Yb=FMath::Clamp(FMath::CeilToInt32(Y1)+1,0,H-1);
 bool bAny=false;
 for(int32 Y=Ya;Y<=Yb;++Y)
 {
  // the unexposed film is not quite even: a faint density that drifts down the patch
  const double Drift=double(Mix(Seed^uint32(Y/3)*0x9e3779b9u)%5u);
  for(int32 X=Xa;X<=Xb;++X)
  {
   const double In=FMath::Min(FMath::Min(X+.5-X0,X1-(X+.5)),FMath::Min(Y+.5-Y0,Y1-(Y+.5)));
   const double A=FMath::Clamp((In+1.)/2.,0.,1.)*.93;
   if(A<=0)continue;
   FColor& C=Px[Y*W+X];
   const double D=6.+Drift;
   C.R=uint8(FMath::RoundToInt(FMath::Lerp(double(C.R),D,A)));
   C.G=uint8(FMath::RoundToInt(FMath::Lerp(double(C.G),D,A)));
   C.B=uint8(FMath::RoundToInt(FMath::Lerp(double(C.B),D+1.,A)));
   bAny=true;
  }
 }
 return bAny;
}

bool S47Cryptid::SelfTest(TArray<FString>& Lines)
{
 using namespace S47CryptidLocal;
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bPass,const FString& Why){bOk&=bPass;Lines.Add(FString::Printf(TEXT("%s cryptid quiet: %s"),bPass?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // the registry is the game's: keep it as it was
 const TArray<FHeld> WasHeld=Held;const double WasClock=PlayClock,WasHere=HereK;const int32 WasNight=NightNow;const bool WasYield=bYieldHere;
 {
  bool B=Falloff(0,250)==1&&Falloff(100,250)==1&&Falloff(250,250)==0&&Falloff(400,250)==0&&Falloff(1,0)==0;
  double Last=1;for(double D=0;D<=260;D+=5){const double F=Falloff(D,250);B&=F<=Last+1e-9&&F>=0&&F<=1;Last=F;}
  B&=Meaning(1)==EMeaning::First&&Meaning(4)==EMeaning::New&&Meaning(10)==EMeaning::Herald&&Meaning(21)==EMeaning::Herald&&Meaning(22)==EMeaning::Around
   &&Meaning(29)==EMeaning::Refuge&&Meaning(30)==EMeaning::Refuge&&Meaning(31)==EMeaning::After&&ReachK(29)>ReachK(22)&&ReachK(22)>ReachK(10)&&ReachK(1)<ReachK(4);
  Check(B,TEXT("full near, nothing past its reach, smooth between; its meaning by the month (first, new on 4, a herald 10-21, the place they go round 22-28, the refuge 29-30), wider in week four"));
 }
 {
  const FTestHold T(1,0);
  Held.Reset();PlayClock=100;
  Hold(TEXT("test"),FVector(0,0,0),FBody|FYield);
  const double Near=QuietAtWith(FVector(50,3,0),12),Edge=QuietAtWith(FVector(200,0,0),12),Far=QuietAtWith(FVector(0,0,400),12);
  TArray<FVector> B;const int32 NB=Bodies(B);
  bool Bk=Near==1&&Edge>0&&Edge<1&&Far==0&&NB==1&&QuietAtWith(FVector(50,0,0),12,FYield)==1;
  Hold(TEXT("test2"),FVector(1000,0,0),FNone);
  Bk&=Bodies(B)==1&&QuietAtWith(FVector(1000,0,0),12,FYield)==0&&QuietAtWith(FVector(1000,0,0),12)==1;
  PlayClock+=HoldSeconds+.1;
  Bk&=QuietAtWith(FVector(50,0,0),12)==0&&Bodies(B)==0;
  Hold(TEXT("test"),FVector(0,0,0),FBody);Let(TEXT("test"));
  Bk&=QuietAtWith(FVector(0,0,0),12)==0;
  {const FTestHold Off(0,0);Hold(TEXT("off"),FVector(0,0,0),FBody);Bk&=QuietAtWith(FVector(0,0,0),12)==0&&!Held.ContainsByPredicate([](const FHeld& H){return H.Key==TEXT("off");});}
  // FSoft: only the gentle quiet (QuietAt, the dogs), never the player's strength nor the crew's keeping off
  Hold(TEXT("soft"),FVector(0,0,0),FSoft);
  Bk&=QuietAtWith(FVector(10,0,0),1)==0&&QuietAtWith(FVector(10,0,0),1,FSoft,FNone)==1&&QuietAtWith(FVector(10,0,0),1,FYield,FNone)==0;
  Let(TEXT("soft"));
  Check(Bk,FString::Printf(TEXT("a hold is quiet round it (%.2f at 50 m, %.2f at 200 m, nothing at 400 m), its body for the photograph, the crew's keeping off only where it says; it lapses unsaid and is let go; nothing with s47.cryptid.Quiet 0"),Near,Edge));
 }
 {
  TArray<FS47OmenSource> Src;
  FS47OmenSource A;A.Id=TEXT("visit");A.At=FVector(10,0,0);A.Severity=.9;A.Reach=70;Src.Add(A);
  FS47OmenSource Bs;Bs.Id=TEXT("marks");Bs.At=FVector(5,0,0);Bs.Severity=.12;Bs.Reach=16;Bs.bResidual=true;Src.Add(Bs);
  TArray<FS47OmenSource> Half=Src,Full=Src,None=Src;
  TArray<FS47OmenSource> Soft=Src;
  Quieten(Half,FVector::ZeroVector,.2,false);Quieten(Full,FVector::ZeroVector,1,true);Quieten(None,FVector::ZeroVector,0,false);Quieten(Soft,FVector::ZeroVector,0,true);
  // the gentle one (night 1's hay door): every source as it is, and only the hush beside them
  const bool bSoftOk=Soft.Num()==3&&Soft[0].Severity==Src[0].Severity&&Soft[2].Id==HushId;
  // the edge: up at once, down slowly; quiet from QuietFrom, let go only under QuietTo
  const bool bEdge=Ease(0,1,.1)==1&&Ease(1,0,.5)>.7&&Ease(1,0,10)==0&&!Latch(false,.3)&&Latch(false,.4)&&Latch(true,.3)&&!Latch(true,.2);
  const bool bHush=Full.Num()==1&&Full[0].Id==HushId&&Full[0].bHushOnly&&Full[0].Severity>=.35;
  const double LvFull=FS47Omen::LevelAt(FVector::ZeroVector,Full),LvHalf=FS47Omen::LevelAt(FVector::ZeroVector,Half),LvNone=FS47Omen::LevelAt(FVector::ZeroVector,None);
  Check(bSoftOk&&bEdge&&bHush&&LvFull==0&&FS47Omen::LevelRealAt(FVector::ZeroVector,Full)==0&&LvHalf<LvNone&&LvHalf>0&&None.Num()==2&&!FS47Omen::MissesFor(1,4,HushId,ES47OmenChannel::Hush),
   FString::Printf(TEXT("the Omen near one: every source down by the strength (level %.2f, %.2f in its edge, %.2f without), quiet: only a hush the night's sounds hear, never missed"),LvFull,LvHalf,LvNone));
 }
 {
  const FTestHold T(1,0);
  bool B=true;int32 Ins=0;
  for(int32 Seed=1;Seed<=40;++Seed)
  {
   double From=0,Secs=0;
   B&=LoneWindow(Seed,LoneNight,From,Secs)&&From>=22.5&&From<=25.5&&Secs>=60&&Secs<=90&&!LoneWindow(Seed,3,From,Secs)&&!LoneWindow(Seed,5,From,Secs);
   LoneWindow(Seed,LoneNight,From,Secs);
   B&=LoneNow(Seed,LoneNight,From+.005)&&!LoneNow(Seed,LoneNight,From-.01)&&!LoneNow(Seed,LoneNight,From+Secs/3600.+.01)&&!LoneNow(Seed,10,From+.005);
   for(double Hr=18;Hr<22;Hr+=.25)Ins+=LoneNow(Seed,LoneNight,Hr);
  }
  {const FTestHold Off(0,0);double From=0,Secs=0;LoneWindow(7,LoneNight,From,Secs);B&=!LoneNow(7,LoneNight,From+.005);}
  Check(B&&Ins==0,TEXT("night 4's quiet with nothing in it: after 22:00 (never before), 60 to 90 s, only that night; nothing with the switch off"));
 }
 {
  const FTestHold T(1,0,1);
  FString Why;
  bool B=Refuses(TEXT("clock_ahead"),1,12,1,Why)&&Refuses(TEXT("landing"),1,12,.5,Why)&&!Refuses(TEXT("landing"),1,12,.2,Why)&&!Refuses(TEXT("figure_near"),1,12,1,Why)&&!Refuses(TEXT("hitchhiker"),1,12,1,Why)
   &&S47AlienAgenda::IsCryptid(FString(TEXT("figure_near")))&&S47AlienAgenda::IsCryptid(FString(TEXT("hitchhiker")))&&NearIsShade(FString())&&!NearIsShade(TEXT("nordic"));
  // never the big night, nor what is exempted (the spine's lead and a promise kept go round Refuses in StartEvent; PlayPromised exempts)
  B&=!Refuses(TEXT("big_night"),1,13,1,Why);
  ExemptNext(true);B&=!Refuses(TEXT("landing"),1,12,1,Why);ExemptNext(false);B&=Refuses(TEXT("landing"),1,12,1,Why);
  {const FTestHold Def(1,0,0);B&=!S47AlienAgenda::IsCryptid(FString(TEXT("figure_near")))&&!S47AlienAgenda::IsCryptid(FString(TEXT("hitchhiker")))&&!NearIsShade(FString())&&Refuses(TEXT("figure_near"),1,12,1,Why);}
  {const FTestHold Off(0,0,1);B&=!Refuses(TEXT("clock_ahead"),1,12,1,Why)&&!S47AlienAgenda::IsCryptid(FString(TEXT("figure_near")))&&!S47AlienAgenda::IsCryptid(FString(TEXT("hitchhiker")))&&!NearIsShade(FString());}
  Check(B,TEXT("in the quiet none of the crew's things start (no clock runs ahead), the cryptids' own do, never a big night or a kept promise; with s47.cryptid.FigureShade 1 figure_near and the woman by the road are cryptids and figure_near the Shadow Man's body unless F10 names one (0, the default: as Tom chose); all as before with the quiet off"));
 }
 {
  bool B=true;
  for(int32 Seed=1;Seed<=60;++Seed)
  {
   const FTestHold T(1,1);
   const int32 Hn=HitchNight(Seed);FString Why;
   B&=Hn>=ArcHitchFrom&&Hn<=ArcHitchTo&&!Refuses(TEXT("hitchhiker"),Seed,Hn,0,Why)&&Refuses(TEXT("hitchhiker"),Seed,Hn==15?16:15,0,Why)&&Refuses(TEXT("hitchhiker"),Seed,12,0,Why)&&!Refuses(TEXT("hitchhiker"),Seed,33,0,Why);
   bool bHis=false;
   B&=ShadowArcNight(29,bHis)&&bHis&&ShadowArcNight(28,bHis)&&!bHis&&ShadowArcNight(30,bHis)&&!bHis&&!ShadowArcNight(23,bHis)&&!ShadowArcNight(31,bHis)&&ShadowStandOnly(29)&&!ShadowStandOnly(27);
   int32 RedN=0,GradeN=0;
   for(int32 N=1;N<=30;++N)
   {
    RedN+=S47EarlyJN::EarlyNight(ES47Jn::RedHill,Seed,N);GradeN+=S47EarlyJN::EarlyNight(ES47Jn::Grade,Seed,N);
    B&=!S47EarlyJN::EarlyNight(ES47Jn::Grade,Seed,N)||(N>=ArcGradeFrom&&N<=ArcGrade);
    B&=!S47EarlyJN::EarlyNight(ES47Jn::Pump,Seed,N)&&!S47EarlyJN::EarlyNight(ES47Jn::Siege,Seed,N)&&!S47EarlyJN::EarlyNight(ES47Jn::Haulroad,Seed,N);
   }
   // the design's night when nothing else holds the place, else one near it in its week (none: not this month)
   B&=RedN<=1&&GradeN<=1&&(S47EarlyJN::Clash(Seed,ArcRedHill,S47EarlyJN::PlaceOf(ES47Jn::RedHill,Seed))||S47EarlyJN::EarlyNight(ES47Jn::RedHill,Seed,ArcRedHill));
   B&=S47EarlyJN::Clash(Seed,ArcGrade,S47EarlyJN::PlaceOf(ES47Jn::Grade,Seed))||S47EarlyJN::EarlyNight(ES47Jn::Grade,Seed,ArcGrade);
   B&=S47EarlyJN::FirstOpen(ES47Jn::Pump,33,true)==33&&S47EarlyJN::FirstOpen(ES47Jn::Grade,33,true)==ArcGradeFrom;
  }
  int32 GradeOn=0;{const FTestHold T(1,1);for(int32 Seed=1;Seed<=60;++Seed)GradeOn+=S47EarlyJN::EarlyNight(ES47Jn::Grade,Seed,ArcGrade);}
  bool bOff=true;
  {const FTestHold T(1,0);bool bHis=false;FString Why;for(int32 Seed=1;Seed<=20;++Seed){bOff&=!ShadowArcNight(29,bHis)&&!ShadowStandOnly(29)&&!Refuses(TEXT("hitchhiker"),Seed,12,0,Why)&&S47EarlyJN::WeekFrom(ES47Jn::Grade)==8&&S47EarlyJN::FirstOpen(ES47Jn::Pump,33,true)==15;}}
  Check(B&&bOff&&GradeOn>0,FString::Printf(TEXT("s47.cryptid.Arc: Red Hill on night 10 (or one near it when 10's place is held), the grade on 21 (%d of 60 games; else one of week three), the woman by the road once in week three, the Shadow Man to 27 and on 29 only standing, the pump, siege and haul road not in the month; 0 as now"),GradeOn));
 }
 {
  const int32 W=96,H=60;TArray<FColor> Px;Px.Init(FColor(150,140,130,255),W*H);
  const TArray<FColor> Was=Px;
  const bool bDrawn=Gap(Px,W,H,.5,.3,.8,7);
  int32 Dark=0,Mid=0,Changed=0;const FColor C0=Px[(H*55/100)*W+W/2];
  for(int32 I=0;I<W*H;++I){if(Px[I]!=Was[I])++Changed;if(Px[I].R<24)++Dark;}
  for(int32 X=0;X<W;++X)if(Px[(H*55/100)*W+X].R<24)++Mid;
  TArray<FColor> Out=Was;const bool bOut=Gap(Out,W,H,1.6,.3,.8,7)||Gap(Out,W,H,.5,1.3,1.9,7)||Gap(Out,0,0,.5,.3,.8,7);
  const bool bSame=Out==Was;
  Check(bDrawn&&C0.R<24&&C0.R>2&&Dark>0&&Dark<W*H/5&&Mid>=4&&Mid<=W/3&&Px[0]==Was[0]&&!bOut&&bSame&&Changed<W*H/4,
   FString::Printf(TEXT("the photograph's one less: a near-black patch over the figure (%d px dark, %d across its middle, its middle %d), a little wider than it, soft at the edge, the rest untouched; nothing out of the frame"),Dark,Mid,int32(C0.R)));
 }
 // HIVE-NEXT-20261203: under the patch is not photographed (a subject at the body, not one beside it); the nearest hold for the cattle;
 // with s47.cryptid.FigureShade the figure on foot and the woman by the road leave the Hive's notes (the catalog read again, the grade's
 // nights with the Arc too)
 {
  bool bCover=Covers(FVector(0,0,0),FVector(.5,1.2,1))&&Covers(FVector(0,0,0),FVector(2,0,1))&&!Covers(FVector(0,0,0),FVector(4,1,0))&&!Covers(FVector(0,0,0),FVector(0,5,0))&&!Covers(FVector(0,0,0),FVector(0,-3,0));
  {
   const FTestHold T(1,0);
   Held.Reset();PlayClock=200;NightNow=12;
   Hold(TEXT("near"),FVector(30,0,0),FYield);Hold(TEXT("far"),FVector(200,0,0),FBody);
   FVector Got=FVector::ZeroVector;
   bCover&=Nearest(FVector(0,0,0),Got)&&Got.Equals(FVector(30,0,0))&&!Nearest(FVector(0,0,5000),Got);
  }
  bool bNotes=true;
  const auto CqRow=[](const TCHAR* Id)->const S47HiveCore::FAct*{const int32 I=S47Hive::Find(FName(Id));const TArray<S47HiveCore::FAct>& A=S47Hive::Catalog();return A.IsValidIndex(I)?&A[I]:nullptr;};
  {const FTestHold T(1,0,1);const S47HiveCore::FAct* Fn=CqRow(TEXT("figure_near"));const S47HiveCore::FAct* Hh=CqRow(TEXT("hitchhiker"));bNotes&=(!Fn||(!Fn->bCrew&&Fn->Intents==0&&!Fn->bPlannable))&&(!Hh||(!Hh->bCrew&&Hh->Intents==0&&!Hh->bPlannable));}
  {const FTestHold T(1,0,0);const S47HiveCore::FAct* Fn=CqRow(TEXT("figure_near"));bNotes&=!Fn||(Fn->bCrew&&Fn->Intents!=0);}
  {const FTestHold T(1,1,0);const S47HiveCore::FAct* Gr=CqRow(TEXT("grade"));bNotes&=!Gr||Gr->FromNight==ArcGradeFrom;}
  {const FTestHold T(1,0,0);const S47HiveCore::FAct* Gr=CqRow(TEXT("grade"));bNotes&=!Gr||Gr->FromNight==8;}
  Check(bCover&&bNotes,TEXT("the black patch takes its subject (within 2.5 m of the body, up to its height) and nothing beside it; the cattle turn from the nearest quiet; with FigureShade the figure on foot and the woman by the road are out of the Hive's notes, and the catalog follows the Arc's nights"));
 }
 Held=WasHeld;PlayClock=WasClock;HereK=WasHere;NightNow=WasNight;bYieldHere=WasYield;
 return bOk;
}
