#include "S47TakenWake.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47CalicheAccess.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Obj.h"
#include "S47OpenLand.h"
#include "S47Predecessor.h"
#include "S47Room6.h"
#include "S47ScenSounds.h"
#include "S47Taken.h"
#include "S47TownRemodel.h"
#include "S47TownRemodelPlan.h"
#include "S47TownSites.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WebAudio.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"
#include "Math/RandomStream.h"
#include <limits>

// FF-FARM-MISSING-TIME-01: the town's rooms, the week's length and the come-to sound (S47TakenWake.h has the rules and the shot list).

namespace S47TakenWakeLocal
{
 TAutoConsoleVariable<int32> CVarTownWake(TEXT("s47.taken.TownWake"),1,
  TEXT("FF-FARM-MISSING-TIME-01: 1 (default) a taking in Caliche by the small ones or the crab ends somewhere else in town by the week ")
  TEXT("(week 1 mostly where they stood, week 2 on the floor of the nearest rebuilt building, week 3 a back room of one of the four, from week 4 a back room, ")
  TEXT("the cemetery behind the church or room 6 at the Sierra once it is opened, the truck in the court's lot); the crab keeps to the cemetery; the tall one ")
  TEXT("still takes them home; seen coming to on the ground and getting up. 2: the same without room 6. 0: where they stood, as before."),ECVF_Default);
 TAutoConsoleVariable<int32> CVarWeekLength(TEXT("s47.taken.WeekLength"),1,
  TEXT("FF-FARM-MISSING-TIME-01: 1 (default) the time gone with the small ones, the crab and the tall one grows with the week: 0.6 of their span in week 1, ")
  TEXT("0.7 in week 2, as written in week 3, 1.25 from week 4 (the shadow man, the grade, the ridge and a scenario's own terms as written). 0: as written, every week."),ECVF_Default);
 TAutoConsoleVariable<int32> CVarWakeSound(TEXT("s47.taken.WakeSound"),1,
  TEXT("FF-FARM-MISSING-TIME-01: 1 (default) coming to after a taking is heard: a high ringing in the ears from the dark, fading over ten seconds; the heart, ")
  TEXT("fast and slowing; the night silent, then the wind back with a gust. Existing sounds only (the audio graph's own oscillators, the scenario pack's ")
  TEXT("heartbeat, the gust). 0: as before."),ECVF_Default);

 TAutoConsoleVariable<int32> CVarRingBack(TEXT("s47.body.RingBack"),1,
  TEXT("N-63: 1 (default) the ringing from coming to after a taking comes back in the silence of the next two nights (dead air, a cryptid's hush, or a quiet night at SARO with the radio off): ")
  TEXT("the same two tones at half the level for 4 s, at most three times a night, no text. Kept across a Continue. 0: never."),ECVF_Default);

 using EPlace=S47TakenWake::EPlace;
 // On the town's ground: within this many road metres of one of Caliche's places (S47EventPlaces, the Town trait).
 constexpr double TownWithinM=60;
 // The nearest of the four for a floor: no further than this from where they stood (Caliche's main street is about 250 m long).
 constexpr double FloorWithinM=150;
 // The week's lengths: week 1, week 2, week 3 (as written), week 4 on.
 constexpr double Lengths[4]={.6,.7,1.,1.25};
 // The ringing: its pitch (a little under five kilohertz, the second voice a hair above it for a slow waver), its level and how long.
 constexpr double RingHz=4700,RingWaver=1.0009,RingGain=.04,RingHold=2.8,RingSeconds=11;
 // N-63: the ring coming back: half the level, 4 s.
 constexpr double BackGain=.04,BackSaroGain=.03,BackSeconds=4;
 // The heart: beats from this far into the dark, fast to slow, louder to softer.
 constexpr int32 HeartBeats=9;
 constexpr double HeartFrom=.5,HeartFast=.72,HeartSlow=1.3;
 // The night held silent this long (the dark and the first seconds of seeing), then the wind back; its gust a moment after.
 constexpr double HushSeconds=7,HushLevel=.03,HushTau=.25,HushBack=3;
 // Where in the cemetery they come to (the site's own metres: the yard is x -11 to 11, z -11 to 10, the path along z 0 from the gate).
 constexpr double CemeterySpots[][2]={{-4,0},{2,0},{6,0},{-7,0},{0,4},{0,-4},{4,5},{-4,-5},{5,-6},{-6,6},{8,3},{-2,7}};
 const TCHAR* const Room6Anchor=TEXT("world.room6.anchors.arrive");

 const S47TakenWake::FRoomRow RoomRows[]={
  {TEXT("cinema"),TEXT("hall"),false,TEXT("on the floor of the Plaza's auditorium, in the aisle between the seats")},
  {TEXT("cinema"),TEXT("foyer"),false,TEXT("on the floor of the Plaza's foyer, by the ticket window")},
  {TEXT("feed"),TEXT("shop"),false,TEXT("on the floor of the feed store, between the shelves")},
  {TEXT("radio"),TEXT("reception"),false,TEXT("on the floor of the radio station's front office")},
  {TEXT("sheriff"),TEXT("reception"),false,TEXT("on the floor of the substation's front office, by the counter")},
  {TEXT("cinema"),TEXT("service"),true,TEXT("in the room behind the Plaza's screen")},
  {TEXT("feed"),TEXT("packing"),true,TEXT("in the feed store's packing room, among the cartons")},
  {TEXT("feed"),TEXT("store"),true,TEXT("in the feed store's back storeroom, against the sacks")},
  {TEXT("feed"),TEXT("bay"),true,TEXT("in the feed store's receiving bay, by the roll door")},
  {TEXT("radio"),TEXT("archive"),true,TEXT("in the radio station's tape archive, between the shelves")},
  {TEXT("radio"),TEXT("equipment"),true,TEXT("in the radio station's equipment room, by the transmitter")},
  {TEXT("sheriff"),TEXT("records"),true,TEXT("in the substation's records room, between the cabinets")},
  {TEXT("sheriff"),TEXT("office"),true,TEXT("in the deputy's office at the substation")},
 };
 // The place (also the toast's: "You come to ..."), and what only the note says after it, in the first person.
 const TCHAR* const CemeteryWords=TEXT("among the graves behind the church");
 const TCHAR* const CemeteryAfter=TEXT(", flat on my back");
 const TCHAR* const Room6Words=TEXT("in room 6 at the Sierra Motor Court, the set on and hissing");
 const TCHAR* const Room6After=TEXT(". The truck is in the court's lot, and I did not drive it there");
 const TCHAR* const NotGoneIn=TEXT(". I do not remember going in");

 // The heart's beats, seconds from now: fast to slow.
 double HeartAt(int32 I)
 {
  double T=HeartFrom;
  for(int32 K=0;K<I;++K)T+=FMath::Lerp(HeartFast,HeartSlow,double(K)/double(HeartBeats-2));
  return T;
 }
 bool Room6Here(US47Main* M,bool bDev)
 {
  if(!M||!M->Freeform||!M->Freeform->Predecessor||!M->Web||!IsValid(M->Room6))return false;
  return M->Freeform->Predecessor->Room6Wakes(bDev)&&M->Web->Pose(Room6Anchor).bValid;
 }
 // The rebuilt building the player stood in (its room in S47CalicheAccess), or the nearest of the four standing, by its street door.
 FString BuildingAt(const FVector& Before,double WithinM,bool& bInside)
 {
  bInside=false;
  FString Room;
  if(S47CalicheAccess::RoomAt(Before,Room))for(const FString& Id:S47TownRemodel::Ids())if(Id.Equals(Room,ESearchCase::IgnoreCase)&&S47TownRemodel::On(Id)){bInside=true;return Id;}
  FString Best;double BestD=WithinM;
  for(const FString& Id:S47TownRemodel::Ids())
  {
   double X=0,Z=0;if(!S47TownRemodel::On(Id)||!S47TownRemodel::MainDoorAt(Id,X,Z))continue;
   const double D=FVector2D::Distance(FVector2D(X,Z),FVector2D(Before.X,Before.Z));
   if(D<BestD){BestD=D;Best=Id;}
  }
  return Best;
 }
 // One of the four's rooms, the row's: a clear spot on its floor (S47TownRemodel::RoomSpot keeps off the furniture).
 bool InRoom(const S47TakenWake::FRoomRow& Row,FRandomStream& R,bool bWasInside,const FString& WasIn,S47TakenWake::FWake& Out)
 {
  FVector Spot;
  if(!S47TownRemodel::On(Row.Building)||!S47TownRemodel::RoomSpot(Row.Building,Row.Room,Spot)||!FMath::IsFinite(Spot.Y))return false;
  Out.Feet=Spot;Out.Yaw=R.FRandRange(0.f,6.2831853f);Out.Pitch=-.06;Out.Building=Row.Building;Out.bLie=true;Out.bOnBack=false;
  Out.Words=Row.Words;Out.After=bWasInside&&WasIn==Row.Building?FString():FString(NotGoneIn);
  return true;
 }
 bool Floor(const FVector& Before,FRandomStream& R,S47TakenWake::FWake& Out)
 {
  bool bInside=false;
  const FString B=BuildingAt(Before,FloorWithinM,bInside);
  if(B.IsEmpty())return false;
  TArray<const S47TakenWake::FRoomRow*> Rows;
  for(const S47TakenWake::FRoomRow& Row:RoomRows)if(!Row.bBack&&B==Row.Building)Rows.Add(&Row);
  if(Rows.IsEmpty())return false;
  const int32 From=R.RandHelper(Rows.Num());
  for(int32 I=0;I<Rows.Num();++I)if(InRoom(*Rows[(From+I)%Rows.Num()],R,bInside,B,Out))return true;
  return false;
 }
 bool Back(const FVector& Before,FRandomStream& R,S47TakenWake::FWake& Out)
 {
  bool bInside=false;
  const FString WasIn=BuildingAt(Before,0,bInside);
  const TArray<FString>& Ids=S47TownRemodel::Ids();
  if(Ids.IsEmpty())return false;
  const int32 FromB=R.RandHelper(Ids.Num());
  for(int32 I=0;I<Ids.Num();++I)
  {
   const FString& B=Ids[(FromB+I)%Ids.Num()];
   if(!S47TownRemodel::On(B))continue;
   TArray<const S47TakenWake::FRoomRow*> Rows;
   for(const S47TakenWake::FRoomRow& Row:RoomRows)if(Row.bBack&&B==Row.Building)Rows.Add(&Row);
   if(Rows.IsEmpty())continue;
   const int32 From=R.RandHelper(Rows.Num());
   for(int32 J=0;J<Rows.Num();++J)if(InRoom(*Rows[(From+J)%Rows.Num()],R,bInside,WasIn,Out))return true;
  }
  return false;
 }
 bool Cemetery(US47Main* M,FRandomStream& R,S47TakenWake::FWake& Out)
 {
  const S47TownSites::FSite* C=S47TownSites::Find(TEXT("cemetery"));
  if(!C||!M||!M->Player||!M->Web||!M->World)return false;
  const int32 N=UE_ARRAY_COUNT(CemeterySpots);
  const int32 From=R.RandHelper(N);
  for(int32 I=0;I<N;++I)
  {
   const double* S=CemeterySpots[(From+I)%N];
   const FVector2D Road=S47TownSites::ToRoad(*C,S[0],S[1]);
   const FVector W=S47OpenLand::FromRoad(TEXT("road"),Road.X,Road.Y);
   if(!M->Player->Walkable(W.X,W.Z))continue;
   const double Y=M->Player->Floor?M->Player->Floor(W.X,W.Z):std::numeric_limits<double>::quiet_NaN();
   if(M->World->Indoors(FVector(W.X,(FMath::IsFinite(Y)?Y:M->Player->FloorY)+1,W.Z)))continue;
   bool bClear=true;
   for(const FS47Rect& Rc:M->Web->Colliders())if(Rc.bEnabled&&W.X>Rc.MinX-.5&&W.X<Rc.MaxX+.5&&W.Z>Rc.MinZ-.5&&W.Z<Rc.MaxZ+.5){bClear=false;break;}
   if(!bClear)continue;
   Out.Feet=FVector(W.X,FMath::IsFinite(Y)?Y:M->Player->FloorY,W.Z);Out.Yaw=R.FRandRange(0.f,6.2831853f);Out.Pitch=-.06;Out.Building.Empty();
   Out.bLie=false;Out.bOnBack=true;Out.Words=CemeteryWords;Out.After=CemeteryAfter;
   return true;
  }
  return false;
 }
 bool Motel(US47Main* M,bool bDev,S47TakenWake::FWake& Out)
 {
  if(!Room6Here(M,bDev))return false;
  const FS47Pose P=M->Web->Pose(Room6Anchor);
  Out.Feet=FVector(P.X,0,P.Z);Out.Yaw=P.Yaw;Out.Pitch=-.12;Out.Building.Empty();Out.bLie=Out.bOnBack=false;Out.Words=Room6Words;Out.After=Room6After;
  return true;
 }
}

int32 S47TakenWake::TownMode(){return FMath::Clamp(S47TakenWakeLocal::CVarTownWake.GetValueOnAnyThread(),0,2);}
bool S47TakenWake::LengthOn(){return S47TakenWakeLocal::CVarWeekLength.GetValueOnAnyThread()!=0;}
bool S47TakenWake::SoundOn(){return S47TakenWakeLocal::CVarWakeSound.GetValueOnAnyThread()!=0;}

int32 S47TakenWake::WeekOf(int32 Night){return FMath::Max(1,(FMath::Max(1,Night)-1)/7+1);}

double S47TakenWake::LengthScaleFor(int32 Night){return S47TakenWakeLocal::Lengths[FMath::Clamp(WeekOf(Night),1,4)-1];}

double S47TakenWake::LengthScale(ES47Taker Who,int32 Night)
{
 if(!LengthOn()||(Who!=ES47Taker::Roswell&&Who!=ES47Taker::Crab&&Who!=ES47Taker::Tall))return 1.;
 return LengthScaleFor(Night);
}

const TCHAR* S47TakenWake::PlaceName(EPlace P)
{
 switch(P)
 {
  case EPlace::Floor:return TEXT("floor");
  case EPlace::Back:return TEXT("back room");
  case EPlace::Cemetery:return TEXT("cemetery");
  case EPlace::Motel:return TEXT("room 6");
  default:return TEXT("where they stood");
 }
}

S47TakenWake::EPlace S47TakenWake::Pick(int32 Night,float Roll,bool bCrab,bool bMotel)
{
 // The crab keeps to open ground: the graves are the open ground in town.
 if(bCrab)return EPlace::Cemetery;
 const float U=FMath::Clamp(Roll,0.f,.99999f);
 switch(FMath::Clamp(WeekOf(Night),1,4))
 {
  case 1:return U<.7f?EPlace::Stood:EPlace::Floor;
  case 2:return U<.35f?EPlace::Stood:EPlace::Floor;
  case 3:return U<.3f?EPlace::Floor:U<.85f?EPlace::Back:EPlace::Cemetery;
  default:
   if(bMotel)return U<.3f?EPlace::Back:U<.65f?EPlace::Cemetery:EPlace::Motel;
   return U<.45f?EPlace::Back:EPlace::Cemetery;
 }
}

S47TakenWake::EPlace S47TakenWake::Nearer(EPlace P)
{
 switch(P)
 {
  case EPlace::Motel:return EPlace::Cemetery;
  case EPlace::Cemetery:return EPlace::Back;
  case EPlace::Back:return EPlace::Floor;
  default:return EPlace::Stood;
 }
}

TConstArrayView<S47TakenWake::FRoomRow> S47TakenWake::Rooms(){return MakeArrayView(S47TakenWakeLocal::RoomRows);}

bool S47TakenWake::Find(US47Main* M,ES47Taker Who,int32 Night,int32 Seed,double SafeClock,const FVector& Before,TOptional<EPlace> DevPlace,FWake& Out)
{
 namespace L=S47TakenWakeLocal;
 Out=FWake();
 const int32 Mode=TownMode();
 if(Mode==0||!M||!M->Freeform||!M->Web||!M->Player||!M->World||M->World->bDriving)return false;
 // The small ones and the crab only: the tall one takes them home to SARO, always, and the scenarios' own (the shadow man in the Plaza,
 // the grade, the ridge) leave them where their scenario says.
 if((Who!=ES47Taker::Roswell&&Who!=ES47Taker::Crab)||FS47Taken::Terms(Who).bHome)return false;
 // On Caliche's ground (the road's and the diner's areas are one frame) and near one of its places: a taking in town.
 const FString Area=M->Web->Area();
 if(Area!=TEXT("road")&&Area!=TEXT("diner"))return false;
 const FS47EventPlaces* Places=M->Freeform->EventPlaces.Get();
 const FS47EventPlace* Near=Places?Places->Nearest(L::TownWithinM,ES47PlaceTrait::Town):nullptr;
 if(!Near)return false;
 FRandomStream R(int32(HashCombine(HashCombine(GetTypeHash(Seed),GetTypeHash(Night)),GetTypeHash(int32(FMath::Fmod(FMath::Max(0.,SafeClock),1e9)/60.)))));
 const bool bCrab=Who==ES47Taker::Crab;
 const bool bDev=DevPlace.IsSet();
 const bool bMotel=Mode==1&&L::Room6Here(M,bDev);
 EPlace Kind=bDev?DevPlace.GetValue():Pick(Night,R.FRand(),bCrab,bMotel);
 if(Mode==2&&Kind==EPlace::Motel)Kind=EPlace::Cemetery;
 for(int32 Tries=0;Tries<5&&Kind!=EPlace::Stood;++Tries)
 {
  const bool bGot=Kind==EPlace::Motel?L::Motel(M,bDev,Out):Kind==EPlace::Cemetery?L::Cemetery(M,R,Out):Kind==EPlace::Back?L::Back(Before,R,Out):L::Floor(Before,R,Out);
  if(bGot)
  {
   Out.Kind=Kind;
   UE_LOG(LogTemp,Display,TEXT("S47: taken: comes to %s (%s%s), night %d week %d, taken near %s%s"),PlaceName(Kind),*Out.Words,*Out.After,Night,WeekOf(Night),*Near->Id,bDev?TEXT(", an F10 line's place"):TEXT(""));
   return true;
  }
  UE_LOG(LogTemp,Display,TEXT("S47: taken: no %s to come to here; nearer"),PlaceName(Kind));
  // The crab keeps to open ground: without the graves, its own ring out of town as before.
  if(bCrab)return false;
  Kind=Nearer(Kind);
 }
 return false;
}

bool S47TakenWake::Put(US47Main* M,const FWake& W)
{
 if(!M||!M->Player||!M->World||!M->Web||W.Kind==EPlace::Stood)return false;
 if(W.Kind==EPlace::Motel)
 {
  const FS47Pose P=M->Web->Pose(S47TakenWakeLocal::Room6Anchor);if(!P.bValid)return false;
  // As the tall one leaves it on its pad: the truck where they woke, not where they left it.
  M->World->PlaceTruck(TEXT("motel"));
  if(M->World->Area!=TEXT("room6"))M->World->Enter(TEXT("room6"));
  M->Player->Place(P.X,P.Z,P.Yaw);M->Player->Pitch=W.Pitch;
  return true;
 }
 M->Player->FloorY=W.Feet.Y;M->Player->Place(W.Feet.X,W.Feet.Z,W.Yaw);M->Player->Pitch=W.Pitch;
 return true;
}

bool S47TakenWake::RingBackOn(){return S47TakenWakeLocal::CVarRingBack.GetValueOnGameThread()!=0;}
double S47TakenWake::RingBackGain(bool bSaroQuiet){return bSaroQuiet?S47TakenWakeLocal::BackSaroGain:S47TakenWakeLocal::BackGain;}
double S47TakenWake::RingBackSeconds(){return S47TakenWakeLocal::BackSeconds;}

bool S47TakenWake::RingBackDue(int32 TakenNight,int32 Night,bool bQuiet,int32 CountTonight)
{
 return TakenNight>0&&bQuiet&&CountTonight>=0&&CountTonight<RingBackMost&&(Night==TakenNight+1||Night==TakenNight+2);
}

bool S47TakenWake::Ring(US47Main* M,double Gain,double Seconds)
{
 namespace L=S47TakenWakeLocal;
 if(!M||!IsValid(M->Audio))return false;
 US47Audio* A=M->Audio;
 if(!A->Ctx.IsValid()||!A->SfxBus.IsValid()||A->SfxBus->Gain.Value()<.5)return false; // no bus, or muted or ducked: not heard, not counted
 const TSharedRef<FS47AudioContext> Ctx=A->Ctx.ToSharedRef();
 FS47AudioContext::FBatch Batch(*Ctx);
 const double T=Ctx->CurrentTime()+.05;
 const double Hold=Seconds==L::RingSeconds?L::RingHold:Seconds*L::RingHold/L::RingSeconds;
 for(int32 I=0;I<2;++I)
 {
  const double Hz=I==0?L::RingHz:L::RingHz*L::RingWaver,K=Gain*(I==0?1.:.55);
  auto O=Ctx->CreateOscillator();O->SetType(TEXT("sine"));
  O->Frequency.SetValueAtTime(Hz,T);O->Frequency.LinearRampToValueAtTime(Hz*.97,T+Seconds);
  auto G=Ctx->CreateGain();FS47AudioParam& V=G->Gain;
  V.SetValueAtTime(0,T);V.LinearRampToValueAtTime(K,T+.6);V.SetValueAtTime(K,T+Hold);V.ExponentialRampToValueAtTime(K*.004,T+Seconds);V.LinearRampToValueAtTime(0,T+Seconds+.1);
  O->Connect(G);G->Connect(A->SfxBus);
  O->Start(T);O->Stop(T+Seconds+.2);
 }
 return true;
}

void S47TakenWake::ComeTo(US47Main* M,const FVector& Feet)
{
 namespace L=S47TakenWakeLocal;
 if(!SoundOn()||!M||!IsValid(M->Audio))return;
 US47Audio* A=M->Audio;
 // The ringing in the ears: two sines a hair apart (a slow waver), up out of the dark, held, then falling away and a little lower.
 Ring(M,L::RingGain,L::RingSeconds);
 // The heart, close: the scenario pack's double beat (or two low sines where this build has none), fast and slowing, softer as it slows.
 const FString Own=S47ScenSounds::Own(A,TEXT("scenHeartbeatPair"));
 for(int32 I=0;I<L::HeartBeats;++I)
 {
  const double When=L::HeartAt(I),K=1.-.6*double(I)/double(L::HeartBeats-1);
  if(!Own.IsEmpty()){FS47Sound S;S.Gain=float(.95*K);S.Rate=float(1.04-.08*double(I)/double(L::HeartBeats-1));S.Lp=420.f;S.When=float(When);A->Sfx(Own,S);}
  else{A->Beep(46.f,.16f,float(.09*K),float(When),TEXT("sine"));A->Beep(46.f,.12f,float(.055*K),float(When+.26),TEXT("sine"));}
 }
 // The night held silent through it, then the wind back: a gust first, from out there (the walls take it down indoors).
 if(A->Night.IsValid())A->Night->Hush(L::HushSeconds,L::HushLevel,L::HushTau,L::HushBack);
 const FString Gust=A->Or(TEXT("gust"),TEXT("gust"));
 if(A->Buf.Contains(Gust)){FS47Sound S;S.Gain=.5f;S.Rate=.85f;S.When=float(L::HushSeconds+.4);S.Dest=TEXT("outdoor");S.At=Feet+FVector(16,2.5,-12);A->Sfx(Gust,S);}
 UE_LOG(LogTemp,Display,TEXT("S47: taken: coming to is heard (the ring %.0f s, %d heartbeats%s, the wind back after %.0f s)"),L::RingSeconds,L::HeartBeats,Own.IsEmpty()?TEXT(" as sines"):TEXT(""),L::HushSeconds);
}

bool S47TakenWake::SelfTest(TArray<FString>& Lines)
{
 namespace L=S47TakenWakeLocal;
 bool bOk=true;
 const auto Check=[&](bool B,const FString& Why){bOk&=B;Lines.Add(FString::Printf(TEXT("%s taken wake: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 Check(IConsoleManager::Get().FindConsoleVariable(TEXT("s47.taken.TownWake"))&&IConsoleManager::Get().FindConsoleVariable(TEXT("s47.taken.WeekLength"))&&IConsoleManager::Get().FindConsoleVariable(TEXT("s47.taken.WakeSound")),
  TEXT("s47.taken.TownWake, s47.taken.WeekLength and s47.taken.WakeSound are there"));
 // N-63: the ring coming back.
 {
  bool bWin=true;for(int32 N=1;N<=40;++N)bWin&=RingBackDue(10,N,true,0)==(N==11||N==12);
  Check(IConsoleManager::Get().FindConsoleVariable(TEXT("s47.body.RingBack"))&&bWin&&!RingBackDue(10,11,false,0)&&RingBackDue(10,11,true,RingBackMost-1)&&!RingBackDue(10,11,true,RingBackMost)&&!RingBackDue(0,1,true,0),
   TEXT("N-63: the ring comes back only on the two nights after a taking, only in silence, at most three times a night, never without a taking"));
  Check(RingBackGain(false)==.04&&RingBackGain(true)==.03&&RingBackGain(true)<RingBackGain(false)&&RingBackSeconds()==4.&&RingBackSeconds()<S47TakenWakeLocal::RingSeconds,TEXT("N-63: the ring back is shorter than the waking, softer at a quiet SARO's (0.04 in silence, 0.03 at a quiet SARO; the waking's own values are unchanged: 0.04, 11 s)"));
  Check(S47TakenWakeLocal::RingGain==.04&&S47TakenWakeLocal::RingSeconds==11.&&S47TakenWakeLocal::RingHold==2.8&&S47TakenWakeLocal::RingHz==4700.,TEXT("N-63: coming to rings as before (the ring is shared, the old values stand)"));
 }
 // The weeks.
 Check(WeekOf(1)==1&&WeekOf(7)==1&&WeekOf(8)==2&&WeekOf(14)==2&&WeekOf(15)==3&&WeekOf(22)==4&&WeekOf(0)==1&&WeekOf(-3)==1,TEXT("nights 1-7 are week 1, 8-14 week 2, 15-21 week 3, from 22 week 4"));
 // The length: week 2 short, week 3 as written, week 4 long; never shorter from one night to the next; the kinds keep their order.
 {
  bool bRising=true;for(int32 N=2;N<=60;++N)bRising&=LengthScaleFor(N)>=LengthScaleFor(N-1);
  const auto& Ro=FS47Taken::Terms(ES47Taker::Roswell);const auto& Cr=FS47Taken::Terms(ES47Taker::Crab);const auto& Ta=FS47Taken::Terms(ES47Taker::Tall);
  bool bOrder=true;for(int32 N=1;N<=40;++N){const double S=LengthScaleFor(N);bOrder&=Ro.MaxMinutes*S<=Cr.MinMinutes*S&&Cr.MaxMinutes*S<=Ta.MinMinutes*S;}
  Check(bRising&&LengthScaleFor(10)<1.&&LengthScaleFor(17)==1.&&LengthScaleFor(24)>1.&&LengthScaleFor(3)<=LengthScaleFor(10)&&bOrder,
   FString::Printf(TEXT("the time gone rises with the week (%.2f, %.2f, %.2f, %.2f of the span): week 2 short, week 4 long, each kind still more than the one before"),LengthScaleFor(3),LengthScaleFor(10),LengthScaleFor(17),LengthScaleFor(24)));
  Check(Ro.MinMinutes*LengthScaleFor(10)>=20&&Ta.MaxMinutes*LengthScaleFor(30)<=9*60,FString::Printf(TEXT("the small ones never under 20 minutes (%.0f in week 2), the tall one never over nine hours (%.0f in week 4)"),Ro.MinMinutes*LengthScaleFor(10),Ta.MaxMinutes*LengthScaleFor(30)));
 }
 // The waking place by the week: rising, never where they stood from week 3, room 6 only when it may be.
 {
  int32 Count[4][5]={};int32 NoMotel[5]={};int32 Crab=0;
  for(int32 I=0;I<1000;++I)
  {
   const float Roll=(I+.5f)/1000.f;
   for(int32 Wk=0;Wk<4;++Wk)++Count[Wk][int32(Pick(Wk*7+3,Roll,false,true))];
   ++NoMotel[int32(Pick(25,Roll,false,false))];
   Crab+=Pick(10,Roll,true,true)==EPlace::Cemetery?1:0;
  }
  const auto Far=[&](int32 Wk){double S=0;for(int32 P=0;P<5;++P)S+=P*Count[Wk][P];return S/1000.;};
  Check(Count[0][0]>Count[0][1]&&Count[0][1]>0&&Count[1][1]>Count[1][0]&&Count[2][0]==0&&Count[2][2]>Count[2][1]&&Count[2][2]>Count[2][3]&&Count[3][0]==0&&Count[3][1]==0&&Count[3][3]>0&&Count[3][4]>0,
   FString::Printf(TEXT("week 1 mostly where they stood (%d of 1000), week 2 mostly a floor (%d), week 3 mostly a back room (%d), week 4 a back room, the graves or room 6 (%d, %d, %d)"),Count[0][0],Count[1][1],Count[2][2],Count[3][2],Count[3][3],Count[3][4]));
  Check(Far(0)<Far(1)&&Far(1)<Far(2)&&Far(2)<Far(3),FString::Printf(TEXT("further each week (%.2f, %.2f, %.2f, %.2f)"),Far(0),Far(1),Far(2),Far(3)));
  Check(NoMotel[4]==0&&NoMotel[3]>0&&NoMotel[2]>0&&Crab==1000,TEXT("no room 6 where it may not be; the crab keeps to the graves"));
  Check(Nearer(EPlace::Motel)==EPlace::Cemetery&&Nearer(EPlace::Cemetery)==EPlace::Back&&Nearer(EPlace::Back)==EPlace::Floor&&Nearer(EPlace::Floor)==EPlace::Stood,TEXT("a place that cannot be had falls to the next nearer one, at last where they stood"));
 }
 // The heart slows: each beat further from the last, and the last within the ring.
 {
  bool bSlowing=true;for(int32 I=2;I<L::HeartBeats;++I)bSlowing&=L::HeartAt(I)-L::HeartAt(I-1)>L::HeartAt(I-1)-L::HeartAt(I-2)-1e-9;
  Check(bSlowing&&L::HeartAt(1)-L::HeartAt(0)>=.7&&L::HeartAt(L::HeartBeats-1)<L::RingSeconds&&L::HushSeconds<L::RingSeconds,FString::Printf(TEXT("the heart from %.0f to %.0f a minute, under the ring; the wind back after %.0f s, before the ring is gone"),60./(L::HeartAt(1)-L::HeartAt(0)),60./(L::HeartAt(L::HeartBeats-1)-L::HeartAt(L::HeartBeats-2)),L::HushSeconds));
 }
 // The rule of routes (AGENTS.md): every room used is in its building's contract, on the ground storey, not a dead end, and the contract
 // holds to the rule (two exterior doors that open, every such room out by another door with the main one blocked). Each of the four
 // has a floor and a back room. A contract not here (the building not made) is no failure.
 {
  for(const FString& Id:S47TownRemodel::Ids())
  {
   S47TownRemodelPlan::FPlan P;FString Why;bool bMissing=false;
   if(!P.Load(Id,Why,bMissing)){Check(bMissing,FString::Printf(TEXT("%s: %s"),*Id,bMissing?TEXT("no contract here, nothing to wake in"):*Why));continue;}
   TArray<FString> Fails;P.Check(Fails);
   int32 Floors=0,Backs=0;FString Bad;
   for(const FRoomRow& Row:L::RoomRows)
   {
    if(Id!=Row.Building)continue;
    const S47TownRemodelPlan::FRoom* Rm=P.Room(Row.Room);
    if(!Rm||Rm->bDeadEnd||FMath::Abs(Rm->Floor)>.05){Bad+=FString(Bad.IsEmpty()?TEXT(""):TEXT(", "))+Row.Room;continue;}
    ++(Row.bBack?Backs:Floors);
   }
   Check(Fails.IsEmpty()&&Bad.IsEmpty()&&Floors>0&&Backs>0,FString::Printf(TEXT("%s: %d floor and %d back rooms, each on the ground storey and out two ways%s%s"),*Id,Floors,Backs,
    Bad.IsEmpty()?TEXT(""):*FString::Printf(TEXT(" (NOT: %s)"),*Bad),Fails.IsEmpty()?TEXT(""):*FString::Printf(TEXT(" (the contract fails %d rules)"),Fails.Num())));
  }
 }
 // The graves: every spot inside the yard, clear of its fence, its gate and its pieces (the site's own, before the stones are dressed).
 if(const S47TownSites::FSite* C=S47TownSites::Find(TEXT("cemetery")))
 {
  TArray<FBox2D> Solid;for(const S47TownSites::FPart& Pt:C->Parts)if(Pt.bSolid)Solid.Append(S47TownSites::Footprint(*C,Pt));
  const FBox2D Yard=C->Yards.Num()?S47TownSites::ModelRect(*C,C->Yards[0]):FBox2D(ForceInit);
  int32 In=0,Clear=0;
  for(const auto& S:L::CemeterySpots)
  {
   const FVector2D At=S47TownSites::ToRoad(*C,S[0],S[1]);
   In+=Yard.bIsValid&&Yard.ExpandBy(-.5).IsInside(At)?1:0;
   Clear+=!Solid.ContainsByPredicate([&At](const FBox2D& B){return B.ExpandBy(.4).IsInside(At);})?1:0;
  }
  const int32 N=UE_ARRAY_COUNT(L::CemeterySpots);
  Check(In==N&&Clear>=N/2,FString::Printf(TEXT("the graves: %d spots, %d inside the yard, %d clear of the site's own boxes (the rest are tried in the world)"),N,In,Clear));
 }
 // The words: plain, the place only, nothing of how.
 {
  TArray<FString> All;for(const FRoomRow& Row:L::RoomRows)All.Add(Row.Words);All.Add(L::CemeteryWords);All.Add(L::CemeteryAfter);All.Add(L::Room6Words);All.Add(L::Room6After);All.Add(L::NotGoneIn);
  static const TCHAR* const Never[]={TEXT("alien"),TEXT("ufo"),TEXT("abduct"),TEXT("taken"),TEXT("beam"),TEXT("reyes"),TEXT("47")};
  FString Off;for(const FString& T:All){const FString Low=T.ToLower();for(const TCHAR* W:Never)if(Low.Contains(W))Off=FString(W)+TEXT(" in: ")+T;}
  Check(Off.IsEmpty(),Off.IsEmpty()?FString(TEXT("the waking words say where, never what or who")):TEXT("a waking word says too much: ")+Off);
  bool bPlain=true;
  TArray<FString> Toast;for(const FRoomRow& Row:L::RoomRows)Toast.Add(Row.Words);Toast.Add(L::CemeteryWords);Toast.Add(L::Room6Words);
  for(const FString& T:Toast){const FString Low=TEXT(" ")+T.ToLower()+TEXT(" ");bPlain&=!Low.Contains(TEXT(" my "))&&!Low.Contains(TEXT(" i "))&&!T.Contains(TEXT("."))&&(T.StartsWith(TEXT("on "))||T.StartsWith(TEXT("in "))||T.StartsWith(TEXT("among ")));}
  Check(bPlain,TEXT("each place reads after \"You come to\" and after \"I came to\": no first person in it, one clause"));
 }
 return bOk;
}
