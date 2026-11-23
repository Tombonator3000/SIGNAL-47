#include "S47SaroMoved.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47CameraMoment.h"
#include "S47EncounterSound.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47GreyErrand.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Office.h"
#include "S47RoomLights.h"
#include "S47SaroDisturbed.h"
#include "S47Seen.h"
#include "S47Taken.h"
#include "S47Thoughts.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/StaticMeshComponent.h"
#include "CoreGlobals.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"
#include "UObject/GarbageCollection.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroMoved,Log,All);

// HORROR-IDEAS-20261106-11 (S47SaroMoved.h): a chair turned, a drawer open or bare prints in the dust, in a SARO room the player left.
static TAutoConsoleVariable<int32> CVarHorrorMoved(TEXT("s47.horror.Moved"),1,TEXT("HORROR-IDEAS-11: at SARO, now and then, a console chair turned round, the hall's service drawer open or faint bare prints along the way you walked, in a room you left (never while you look; rising week by week, never dangerous). 1 on, 0 off (what stands is put back), 2 every night after five seconds out of the room, any hour of the dark (for a look)."),ECVF_Default);

bool FS47SaroMoved::On(){return CVarHorrorMoved.GetValueOnAnyThread()!=0;}
bool FS47SaroMoved::EveryNight(){return CVarHorrorMoved.GetValueOnAnyThread()==2;}

namespace S47SaroMovedLocal
{
 // The console chairs' scene nodes and where they stand in room.group's frame, as S47SaroPeriodProps finds them before it dresses them
 // (its brown vinyl chairs are children of these nodes, so turning a node turns whichever chair is drawn).
 constexpr int32 ChairNodes[3]={193,206,219};
 const FVector ChairSpots[3]={FVector(-2.23,0,-2.95),FVector(.05,0,-2.95),FVector(2.07,0,-2.95)};
 const TCHAR* const RoomRects[3]={TEXT("room.bounds"),TEXT("annex.zone.corridor"),TEXT("annex.zone.records")};
 const TCHAR* const FirstKey=TEXT("saro_moved_first");
 // Pale dust on the floor: the print's map darkens it where the foot pressed.
 const FLinearColor Dust(.84f,.80f,.72f);
 uint32 Mix(uint32 H){H^=H>>16;H*=0x7feb352dU;H^=H>>15;H*=0x846ca68bU;H^=H>>16;return H;}
 FString ClockOf(double Clock){const int32 S=int32(FMath::Fmod(FMath::Max(0.,Clock),86400.));return FString::Printf(TEXT("%02d:%02d"),S/3600,(S/60)%60);}
 bool AtSaro(const US47Main* M){return M&&M->World&&M->World->Area==TEXT("saro");}
}

FS47SaroMoved::~FS47SaroMoved()=default;

// ---------------------------------------------------------------- the pure rules
double FS47SaroMoved::Roll(int32 Seed,int32 N,uint32 Salt)
{
 using namespace S47SaroMovedLocal;
 const uint32 H=Mix(uint32(Seed)*0x9E3779B1U^Mix(uint32(N)*0x85EBCA77U+Salt*0xC2B2AE3DU+0x5A17U));
 return double(H)/4294967296.;
}
bool FS47SaroMoved::Tonight(int32 Seed,int32 N,int32 DoneThisWeek,bool bCalm)
{
 if(N<FirstNight||bCalm)return false;
 const int32 W=WeekOf(N),Left=WeekBudget(W)-DoneThisWeek;
 if(Left<=0)return false;
 // what is left of the week's spread over tonight and the week's nights still to come; the first week only most of the way (rare)
 const int32 NightsLeft=FMath::Max(1,W*7-N+1);
 const double Share=FMath::Min(1.,double(Left)/double(NightsLeft))*(W==1?.8:1.);
 return Roll(Seed,N,1)<Share;
}
int32 FS47SaroMoved::DoneInWeek(const TArray<int32>& Nights,int32 N)
{
 const int32 W=WeekOf(N);int32 C=0;
 for(const int32 X:Nights)C+=WeekOf(X)==W?1:0;
 return C;
}
double FS47SaroMoved::AwayFor(int32 Seed,int32 N){return 35.+45.*Roll(Seed,N,2);}
const TCHAR* FS47SaroMoved::KindId(EKind K){return K==EKind::Chair?TEXT("chair"):K==EKind::Drawer?TEXT("drawer"):K==EKind::Prints?TEXT("prints"):TEXT("none");}
const TCHAR* FS47SaroMoved::RoomWords(ERoom R){return R==ERoom::Corridor?TEXT("the hall"):R==ERoom::Records?TEXT("the records room"):TEXT("the control room");}
const TCHAR* FS47SaroMoved::ChairWords(int32 C){return C==0?TEXT("left"):C==2?TEXT("right"):TEXT("middle");}
FString FS47SaroMoved::SeenText(EKind K,int32 C,ERoom R)
{
 if(K==EKind::Chair)return FString::Printf(TEXT("The %s chair at the console has been turned round to face the room. It was pushed in when you went out."),ChairWords(C));
 if(K==EKind::Drawer)return TEXT("The service drawer in the hall is standing open. It was shut when you went through.");
 return FString::Printf(TEXT("Prints in the dust on the floor of %s, faint, along the way you walked: small and bare, and too narrow for a man's."),RoomWords(R));
}
FString FS47SaroMoved::NoteText(EKind K,int32 C,ERoom R,const FString& Clock)
{
 // The finding first: the notebook names an entry by its first sentence (FS47FreeformSession::RecordEvidence, up to the first '.',
 // 60 letters at most), so that sentence is what was found and the clock comes after it, never "Field record: SARO, 01:12".
 const FString What=K==EKind::Chair?FString::Printf(TEXT("The %s chair at the console had been turned round. It faced the room."),ChairWords(C))
  :K==EKind::Drawer?FString(TEXT("The service drawer in the hall stood open."))
  :FString::Printf(TEXT("Small bare prints in the dust of %s. They went along the way I had walked."),RoomWords(R));
 return FString::Printf(TEXT("%s SARO, %s. I had left that room a little while before. There is nobody else at the station."),*What,*Clock);
}
FString FS47SaroMoved::AfterNoteText(EKind K,int32 C,ERoom R,const FString& Clock)
{
 // As NoteText: the finding first (the entry's name), then the clock; then the night it follows.
 const FString Note=NoteText(K,C,R,Clock);
 int32 Dot=INDEX_NONE;Note.FindChar(TEXT('.'),Dot);
 const FString What=Dot>0?Note.Left(Dot+1):Note;
 return FString::Printf(TEXT("%s SARO, %s. It was like that when I came back to it, after the night something came over the station. Nobody else has been here."),*What,*Clock);
}
const TCHAR* FS47SaroMoved::ThoughtOf(EKind K){return K==EKind::Chair?TEXT("I didn't leave it like that."):K==EKind::Drawer?TEXT("That was shut."):TEXT("Those aren't mine.");}

// ---------------------------------------------------------------- the game
void FS47SaroMoved::Begin(const S47J::FObj& Saved)
{
 Stop();
 Done.Reset();Kind=EKind::None;Room=ERoom::Control;Night=0;Chair=-1;bSeen=false;ChairBase=FQuat::Identity;Turn=0;Prints.Reset();
 DrawNight=0;bDrawTonight=false;InRoom=-1;CrumbHead=CrumbCount=0;TryT=LookT=SeenFor=EnsureT=0;
 for(int32 I=0;I<3;++I){Away[I]=Inside[I]=0;bBeen[I]=false;}
 Owed=0;SeenVisits=-1;bAfter=bOwedDev=false;Until=OutFor=OwedT=0;
 if(!Saved.IsValid())return;
 for(const double V:S47J::Nums(Saved,TEXT("nights")))if(FMath::IsFinite(V)&&V>=1&&V<100000&&Done.Num()<64)Done.Add(int32(V));
 // S47SaroDisturbed (all optional: an older save owes nothing, and the visits are counted from where they stand)
 Owed=FMath::Clamp(S47J::Int(Saved,TEXT("owed")),0,100000);
 SeenVisits=S47J::Has(Saved,TEXT("visits"))?FMath::Max(0,S47J::Int(Saved,TEXT("visits"))):-1;
 const int32 K=S47J::Int(Saved,TEXT("kind"));
 if(K<=int32(EKind::None)||K>int32(EKind::Prints))return;
 const int32 R=S47J::Int(Saved,TEXT("room"));
 if(R<0||R>=int32(ERoom::Num))return;
 Kind=EKind(K);Room=ERoom(R);Night=FMath::Max(0,S47J::Int(Saved,TEXT("night")));bSeen=S47J::Bool(Saved,TEXT("seen"));
 Until=S47J::Num(Saved,TEXT("until"));bAfter=S47J::Bool(Saved,TEXT("after"))&&FMath::IsFinite(Until)&&Until>0;
 if(!bAfter)Until=0;
 if(Kind==EKind::Chair)
 {
  Chair=S47J::Int(Saved,TEXT("chair"),-1);Turn=S47J::Num(Saved,TEXT("turn"));
  const TArray<double> B=S47J::Nums(Saved,TEXT("base"));
  bool bGood=Chair>=0&&Chair<3&&B.Num()==4&&FMath::IsFinite(Turn);
  for(const double V:B)bGood&=FMath::IsFinite(V);
  if(!bGood){Kind=EKind::None;Chair=-1;return;}
  ChairBase=FQuat(B[0],B[1],B[2],B[3]);ChairBase.Normalize();
 }
 else if(Kind==EKind::Prints)
 {
  const TArray<double> P=S47J::Nums(Saved,TEXT("prints"));
  for(int32 I=0;I+6<=P.Num()&&Prints.Num()<MaxPrints;I+=6)
  {
   FPrint X;X.At=FVector(P[I],P[I+1],P[I+2]);X.Heading=P[I+3];X.Fade=FMath::Clamp(P[I+4],0.,1.);X.Long=FMath::Clamp(P[I+5],.5,1.5);
   if(!X.At.ContainsNaN()&&FMath::IsFinite(X.Heading))Prints.Add(X);
  }
  if(Prints.Num()<2){Kind=EKind::None;Prints.Reset();}
 }
}

void FS47SaroMoved::Stop()
{
 using namespace S47SaroMovedLocal;
 const bool bLive=!IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(M)&&!M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed);
 // The scene as it was before (a load reads the state again and turns it back if it still stands).
 if(bLive&&Kind==EKind::Chair&&bChairsOk&&Scene.IsValid()&&Scene.Get()==M->Web.Get())M->Web->ObjAt(ChairNodes[Chair]).SetQuaternion(ChairBase);
 if(bLive)ShowCards(false);else bCardsShown=false;
 if(bLive&&Snap)Snap->Stop();
}

S47J::FObj FS47SaroMoved::Save() const
{
 const auto O=S47J::New();
 if(!Done.IsEmpty()){TArray<double> D;for(const int32 X:Done)D.Add(X);S47J::Set(O,TEXT("nights"),D);}
 if(Owed>0)S47J::Set(O,TEXT("owed"),Owed);
 if(SeenVisits>0)S47J::Set(O,TEXT("visits"),SeenVisits);
 if(Kind==EKind::None)return O;
 S47J::Set(O,TEXT("kind"),int32(Kind));S47J::Set(O,TEXT("room"),int32(Room));S47J::Set(O,TEXT("night"),Night);
 if(bSeen)S47J::Set(O,TEXT("seen"),true);
 if(bAfter){S47J::Set(O,TEXT("after"),true);S47J::Set(O,TEXT("until"),Until);}
 if(Kind==EKind::Chair){S47J::Set(O,TEXT("chair"),Chair);S47J::Set(O,TEXT("turn"),Turn);S47J::Set(O,TEXT("base"),TArray<double>{ChairBase.X,ChairBase.Y,ChairBase.Z,ChairBase.W});}
 if(Kind==EKind::Prints){TArray<double> P;for(const FPrint& X:Prints)P.Append({X.At.X,X.At.Y,X.At.Z,X.Heading,X.Fade,X.Long});S47J::Set(O,TEXT("prints"),P);}
 return O;
}

bool FS47SaroMoved::Live() const
{
 return M&&M->IsFreeform()&&M->Freeform&&M->Freeform->Active()&&M->Web&&M->Web->IsLoaded()&&M->Player&&M->Mode==US47Main::EMode::Play
  &&(M->Freeform->RulesLive()||EveryNight());
}

void FS47SaroMoved::CacheScene()
{
 using namespace S47SaroMovedLocal;
 AS47Web* W=M->Web.Get();
 if(Scene.Get()!=W){Scene=W;bRooms=bChairsOk=bDrawerAt=false;Cards.Reset();PrintTex.Reset();bCardsShown=false;}
 if(bRooms||!AtSaro(M))return;
 bRooms=true;
 for(int32 I=0;I<3;++I){Rooms[I]=W->Rect(RoomRects[I]);bRooms&=Rooms[I].bValid;}
 const int32 Group=W->Handle(TEXT("room.group"));
 bChairsOk=Group>=0;
 for(int32 I=0;I<3&&bChairsOk;++I){const FS47WebNode* Nd=W->Node(ChairNodes[I]);bChairsOk=Nd&&Nd->Parent==Group&&Nd->Comp.IsValid()&&Nd->P.Equals(ChairSpots[I],.01);}
 UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro moved: rooms %s, console chairs %s"),bRooms?TEXT("measured"):TEXT("missing"),bChairsOk?TEXT("found"):TEXT("not as expected (no chair turns)"));
}

int32 FS47SaroMoved::RoomAt(const FVector& P) const
{
 if(!bRooms)return -1;
 for(int32 I=0;I<3;++I)if(Rooms[I].Contains(P))return I;
 return -1;
}

void FS47SaroMoved::TrackRooms(double Dt)
{
 const int32 R=S47SaroMovedLocal::AtSaro(M)?RoomAt(M->Player->Pos):-1;
 InRoom=R;
 for(int32 I=0;I<3;++I)
 {
  if(I==R){Inside[I]+=Dt;Away[I]=0;if(Inside[I]>=MinInside)bBeen[I]=true;}
  else{Inside[I]=0;Away[I]+=Dt;}
 }
 if(R>=0)Crumb(R,FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z));
}

void FS47SaroMoved::Crumb(int32 R,const FVector& Feet)
{
 if(CrumbCount>0)
 {
  const FCrumb& L=Crumbs[(CrumbHead+CrumbCap-1)%CrumbCap];
  if(L.Room==R&&FVector2D(L.Feet.X-Feet.X,L.Feet.Z-Feet.Z).SizeSquared()<.45*.45)return;
 }
 Crumbs[CrumbHead].Feet=Feet;Crumbs[CrumbHead].Room=R;
 CrumbHead=(CrumbHead+1)%CrumbCap;CrumbCount=FMath::Min(CrumbCount+1,CrumbCap);
}

bool FS47SaroMoved::LayFromCrumbs(int32 R,int32 Seed,int32 N)
{
 // The last way the player walked through the room, in the order walked: the newest run of crumbs in it.
 FVector Path[CrumbCap];int32 Len=0;bool bIn=false;
 for(int32 J=0;J<CrumbCount;++J)
 {
  const FCrumb& C=Crumbs[(CrumbHead-1-J+2*CrumbCap)%CrumbCap];
  if(C.Room==R){bIn=true;Path[Len++]=C.Feet;}
  else if(bIn)break;
 }
 Prints.Reset();
 if(Len<4)return false;
 for(int32 I=0;I<Len/2;++I)Swap(Path[I],Path[Len-1-I]);
 // Two feet a little either side of the line, a short stride, toed out, some half gone: the grey's own prints (S47GreyErrand), on a floor.
 FRandomStream Rs(int32(uint32(Seed)*2654435761U^uint32(N)*40503U^0x47U)&0x7fffffff);
 double Next=.2,Walked=0;bool bLeft=Rs.FRand()<.5f;
 for(int32 I=1;I<Len;++I)
 {
  const FVector A=Path[I-1],B=Path[I];
  const FVector2D D(B.X-A.X,B.Z-A.Z);const double Seg=D.Size();
  if(Seg<.01)continue;
  const FVector2D Dir=D/Seg,Side(-Dir.Y,Dir.X);
  while(Next<=Walked+Seg)
  {
   const double T=(Next-Walked)/Seg;
   const FVector2D Foot=FVector2D(A.X,A.Z)+D*T+Side*((bLeft?1.:-1.)*Rs.FRandRange(.055f,.085f));
   FPrint P;P.At=FVector(Foot.X,FMath::Lerp(A.Y,B.Y,T)+.004,Foot.Y);
   P.Heading=FMath::Atan2(Dir.X,Dir.Y)+FMath::DegreesToRadians((bLeft?-1.:1.)*Rs.FRandRange(5.f,13.f));
   P.Fade=Rs.FRandRange(.30f,.50f);P.Long=Rs.FRandRange(.88f,1.04f);
   if(Rs.FRand()<.2f){P.Fade*=.5;P.Long*=1.15;}
   Prints.Add(P);bLeft=!bLeft;Next+=Rs.FRandRange(.38f,.48f);
  }
  Walked+=Seg;
 }
 // the last of them: up to where the player went out
 if(Prints.Num()>MaxPrints)Prints.RemoveAt(0,Prints.Num()-MaxPrints);
 if(Prints.Num()<4){Prints.Reset();return false;}
 return true;
}

bool FS47SaroMoved::Clear(const FVector& From,const FVector& To) const
{
 UWorld* World=M&&M->Web?M->Web->GetWorld():nullptr;
 if(!World)return true;
 const double D=FVector::Dist(From,To);
 if(D<.05)return true;
 FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47SaroMovedSight),true);
 if(M->Player)Q.AddIgnoredActor(M->Player);
 if(!World->LineTraceSingleByChannel(Hit,S47Three::ToUE(From),S47Three::ToUE(To),ECC_Visibility,Q))return true;
 // what stops the line at the thing itself (the chair, the cabinet) is the thing
 return Hit.Distance/100.>=D-.45;
}

bool FS47SaroMoved::Looking(const FVector& At) const
{
 // The Director's own test, a little wider: anywhere near the middle of the view with a line of sight to it, out to 40 m.
 const FS47Cam Cam=FS47Cam::Of(M->Player.Get());
 return S47Facing(Cam,At,40.,55.)&&Clear(Cam.Pos,At);
}

bool FS47SaroMoved::Lit() const
{
 static const FString Names[3]={TEXT("control"),TEXT("corridor"),TEXT("records")};
 if(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn)return true;
 if(!M->Freeform->HasPowerForReactiveLight())return false;
 return !M->RoomLights||M->RoomLights->RoomEnabled(Names[FMath::Clamp(int32(Room),0,2)]);
}

FVector FS47SaroMoved::ChairAt(int32 I) const
{
 return M->Web->ObjAt(S47SaroMovedLocal::ChairNodes[FMath::Clamp(I,0,2)]).WorldPosition()+FVector(0,.55,0);
}

FVector FS47SaroMoved::PointOf() const
{
 if(Kind==EKind::Chair)return ChairAt(Chair);
 if(Kind==EKind::Drawer)return DrawerAt;
 return Prints.IsEmpty()?FVector::ZeroVector:Prints[Prints.Num()/2].At+FVector(0,.03,0);
}

bool FS47SaroMoved::LookingAtPlaced() const
{
 if(Kind==EKind::Prints&&!Prints.IsEmpty())return Looking(Prints[0].At)||Looking(PointOf())||Looking(Prints.Last().At);
 return Looking(PointOf());
}

bool FS47SaroMoved::TryPlace(int32 R,int32 Seed,int32 N,bool bUnseen)
{
 // The room's own thing first (its chair, its drawer), or now and then the prints first.
 EKind Order[2]={EKind::Prints,EKind::None};
 if(R==int32(ERoom::Control)){Order[0]=EKind::Chair;Order[1]=EKind::Prints;}
 else if(R==int32(ERoom::Corridor)){Order[0]=EKind::Drawer;Order[1]=EKind::Prints;}
 if(Order[1]!=EKind::None&&Roll(Seed,N,3)<.35)Swap(Order[0],Order[1]);
 const FVector2D Eye(M->Player->Pos.X,M->Player->Pos.Z);
 const auto Far=[&Eye](const FVector& At){return FVector2D::Distance(Eye,FVector2D(At.X,At.Z))>=NearM;};
 const auto Seen=[this,bUnseen](const FVector& At){return !bUnseen&&Looking(At);};
 for(const EKind K:Order)
 {
  if(K==EKind::Chair)
  {
   const int32 C=FMath::Clamp(int32(Roll(Seed,N,4)*3.),0,2);
   if(!bChairsOk)continue;
   const FVector At=ChairAt(C);
   if(!Far(At)||Seen(At))continue;
   Chair=C;Place(K,R,N);return Kind!=EKind::None;
  }
  if(K==EKind::Drawer)
  {
   if(!bDrawerAt||!M->Office||!M->Office->Ready()||M->Office->DrawerOpen()||!Far(DrawerAt)||Seen(DrawerAt))continue;
   Place(K,R,N);return Kind!=EKind::None;
  }
  if(K==EKind::Prints)
  {
   if(!LayFromCrumbs(R,Seed,N))continue;
   bool bOk=true;
   for(const FPrint& P:Prints)if(!Far(P.At)||Seen(P.At+FVector(0,.03,0))){bOk=false;break;}
   if(!bOk){Prints.Reset();continue;}
   Place(K,R,N);return Kind!=EKind::None;
  }
 }
 return false;
}

void FS47SaroMoved::Place(EKind K,int32 R,int32 N)
{
 using namespace S47SaroMovedLocal;
 Kind=K;Room=ERoom(R);Night=N;bSeen=false;SeenFor=0;bAfter=false;Until=0;
 const int32 Seed=M->Freeform->Seed();
 if(K==EKind::Chair)
 {
  // turned round on its own spot, a little off square, as if someone had sat in it facing the room
  FS47Obj O=M->Web->ObjAt(ChairNodes[Chair]);
  ChairBase=O.Quaternion();
  Turn=(Roll(Seed,N,5)<.5?-1.:1.)*(2.4+.5*Roll(Seed,N,6));
  O.SetQuaternion(FQuat(FVector(0,1,0),Turn)*ChairBase);
 }
 else if(K==EKind::Drawer)
 {
  if(!M->Office->OpenDrawerUnseen()){Kind=EKind::None;return;}
 }
 else ShowCards(true);
 Done.AddUnique(N);
 while(Done.Num()>64)Done.RemoveAt(0);
 UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro moved: %s in %s, night %d (week %d, %d this week), the player out of it %.0f s"),KindId(K),RoomWords(Room),N,WeekOf(N),DoneInWeek(Done,N),Away[FMath::Clamp(R,0,2)]);
 M->RequestAutosave();
}

void FS47SaroMoved::StepSeen(double Dt)
{
 LookT-=Dt;if(LookT>0)return;
 LookT=.1;
 if(!S47SaroMovedLocal::AtSaro(M))return;
 const FS47Cam Cam=FS47Cam::Of(M->Player.Get());
 const FVector P=PointOf();
 const bool bNear=InRoom==int32(Room)||FVector::Dist(Cam.Pos,P)<SeeM;
 bool bSees=false;
 if(bNear&&Lit())
 {
  if(Kind==EKind::Prints)
  {
   // on the floor: a little lower in the view than a thing on a desk
   for(const int32 I:{0,Prints.Num()/2,Prints.Num()-1})
   {
    if(!Prints.IsValidIndex(I))continue;
    const FVector A=Prints[I].At+FVector(0,.03,0);
    if(S47Facing(Cam,A,SeeM,38.)&&Clear(Cam.Pos,A)){bSees=true;break;}
   }
  }
  else bSees=S47Facing(Cam,P,SeeM,28.)&&Clear(Cam.Pos,P);
 }
 SeenFor=bSees?SeenFor+.1:FMath::Max(0.,SeenFor-.1);
 if(SeenFor>=.35)Noticed();
}

void FS47SaroMoved::Noticed()
{
 using namespace S47SaroMovedLocal;
 bSeen=true;
 FS47FreeformSession* F=M->Freeform.Get();
 // a small thing noticed tonight: the night's tally (M1-MEASURE) and the floor's
 FS47Happenings::TellOther(M,TEXT("moved"),FString::Printf(TEXT("%s d%d"),KindId(Kind),Night));
 if(F->Happenings)F->Happenings->FloorNoticed(Night);
 // theatrical: said, thought, the soft hit and the view drawn to it for a moment
 if(M->UI)M->UI->Toast(SeenText(Kind,Chair,Room),6.f);
 S47Thoughts::ThinkLine(M,ThoughtOf(Kind),TEXT("moved"));
 if(M->FieldRadio)M->FieldRadio->Scare(int32(FS47EncounterSound::EScare::Soft),.55);
 if(!Snap)Snap=MakeShared<FS47CameraMoment>(M);
 {
  FS47CameraSnap S;S.At=PointOf();S.Fov=50;S.In=.35;S.Hold=1.;S.Out=.9;
  FString Why;if(!Snap->Start(S,Why))UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro moved: no snap of the view (%s)"),*Why);
 }
 // the first time ever: one line in the notebook
 const bool bFirstEver=!F->HasFinding(FirstKey);
 const FString Clock=ClockOf(F->Clock());
 if(bFirstEver)F->RecordEvidence(FirstKey,bAfter?AfterNoteText(Kind,Chair,Room,Clock):NoteText(Kind,Chair,Room,Clock));
 // S47SaroDisturbed: a creak at it, a line every night it is found after the first, and a little of their attention
 if(S47SaroDisturbed::On())
 {
  const FString Key=S47SaroDisturbed::NoteKey(Night);
  if(!bFirstEver&&!F->HasFinding(Key))F->RecordEvidence(Key,bAfter?AfterNoteText(Kind,Chair,Room,Clock):NoteText(Kind,Chair,Room,Clock));
  if(F->Attention)F->Attention->Add(S47SaroDisturbed::AttentionPoints,TEXT("SARO found disturbed"));
  if(M->Audio)M->Audio->Play(Kind==EKind::Drawer?TEXT("door_creak1"):TEXT("door_creak0"),.14f,S47Three::ToUE(PointOf()),Kind==EKind::Prints?.55f:.68f);
 }
 UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro moved: %s in %s seen at %s, night %d, counted as noticed"),KindId(Kind),RoomWords(Room),*ClockOf(F->Clock()),Night);
 M->RequestAutosave();
}

void FS47SaroMoved::Undo()
{
 using namespace S47SaroMovedLocal;
 if(Kind==EKind::Chair&&bChairsOk&&M&&M->Web)M->Web->ObjAt(ChairNodes[Chair]).SetQuaternion(ChairBase);
 if(Kind==EKind::Prints)ShowCards(false);
 UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro moved: the %s of night %d put back (%s)"),KindId(Kind),Night,bSeen?TEXT("it was seen"):TEXT("never seen"));
 Kind=EKind::None;Chair=-1;Prints.Reset();bSeen=false;SeenFor=0;bAfter=false;Until=0;
 if(M)M->RequestAutosave();
}

void FS47SaroMoved::Ensure()
{
 using namespace S47SaroMovedLocal;
 // after a load, or the scene built again: the chair still turned, the prints still there (and only drawn at SARO)
 if(Kind==EKind::Chair&&bChairsOk)
 {
  FS47Obj O=M->Web->ObjAt(ChairNodes[Chair]);
  const FQuat Want=FQuat(FVector(0,1,0),Turn)*ChairBase;
  if(O.Quaternion().AngularDistance(Want)>.01)O.SetQuaternion(Want);
 }
 if(Kind==EKind::Prints)
 {
  const bool bSaro=AtSaro(M);
  if(bSaro&&!bCardsShown)ShowCards(true);
  else if(!bSaro&&bCardsShown)ShowCards(false);
 }
}

UTexture2D* FS47SaroMoved::PrintMap()
{
 if(UTexture2D* T=PrintTex.Get())return T;
 using namespace S47GreyErrand;
 UTexture2D* T=UTexture2D::CreateTransient(PrintMapW,PrintMapH,PF_B8G8R8A8);
 if(!T)return nullptr;
 T->SRGB=false;T->Filter=TF_Bilinear;T->AddressX=TA_Clamp;T->AddressY=TA_Clamp;
 TArray<FColor> Px;Px.SetNumUninitialized(PrintMapW*PrintMapH);
 for(int32 Y=0;Y<PrintMapH;++Y)for(int32 X=0;X<PrintMapW;++X)Px[Y*PrintMapW+X]=BarePrintTexel((X+.5)/PrintMapW,(Y+.5)/PrintMapH);
 void* Data=T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
 FMemory::Memcpy(Data,Px.GetData(),Px.Num()*sizeof(FColor));
 T->GetPlatformData()->Mips[0].BulkData.Unlock();
 T->UpdateResource();
 PrintTex=T;return T;
}

UStaticMeshComponent* FS47SaroMoved::Card(int32 I)
{
 while(Cards.Num()<=I)Cards.Add(nullptr);
 if(UStaticMeshComponent* C=Cards[I].Get())return C;
 AS47Web* W=M&&M->Web?M->Web.Get():nullptr;
 if(!W)return nullptr;
 auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Trans.M_Web_Lit_Trans"));
 UTexture2D* Map=PrintMap();
 if(!Plane||!Base||!Map)return nullptr;
 // the grey errand's print card (S47GreyErrand): the lit translucent web material, the map linear (a shade), u along +X, v along +Y
 auto* Mat=UMaterialInstanceDynamic::Create(Base,W);
 Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);Mat->SetScalarParameterValue(TEXT("Roughness"),.95f);Mat->SetScalarParameterValue(TEXT("Specular"),.2f);
 Mat->SetScalarParameterValue(TEXT("MapIsLinear"),1);Mat->SetTextureParameterValue(TEXT("MapLinear"),Map);
 Mat->SetScalarParameterValue(TEXT("UseMap"),1);
 Mat->SetVectorParameterValue(TEXT("MapU"),FLinearColor(1,0,0,0));Mat->SetVectorParameterValue(TEXT("MapV"),FLinearColor(0,1,0,0));
 auto* C=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(TEXT("S47SaroMovedPrint"))));
 C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(W->GetRootComponent());C->SetStaticMesh(Plane);C->SetMaterial(0,Mat);
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetVisibility(false);C->RegisterComponent();
 Cards[I]=C;return C;
}

void FS47SaroMoved::ShowCards(bool bOn)
{
 if(!bOn||Kind!=EKind::Prints)
 {
  for(const TWeakObjectPtr<UStaticMeshComponent>& C:Cards)if(UStaticMeshComponent* X=C.Get())X->SetVisibility(false);
  bCardsShown=false;return;
 }
 if(!M||!M->Web)return;
 for(int32 I=0;I<Prints.Num();++I)if(UStaticMeshComponent* C=Card(I))
 {
  const FPrint& P=Prints[I];
  const FVector Fw=S47Three::DirToUE(FVector(FMath::Sin(P.Heading),0,FMath::Cos(P.Heading))).GetSafeNormal2D();
  // the card's local -Y is the toe
  C->SetWorldLocationAndRotation(S47Three::ToUE(P.At),FRotationMatrix::MakeFromYZ(-Fw,FVector::UpVector).Rotator());
  C->SetWorldScale3D(FVector(S47GreyErrand::PrintCardWideM,S47GreyErrand::PrintCardLongM*P.Long,1.));
  if(auto* Mid=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0))){Mid->SetVectorParameterValue(TEXT("Color"),S47SaroMovedLocal::Dust);Mid->SetScalarParameterValue(TEXT("Opacity"),float(P.Fade));}
  C->SetVisibility(true);
 }
 for(int32 I=Prints.Num();I<Cards.Num();++I)if(UStaticMeshComponent* C=Cards[I].Get())C->SetVisibility(false);
 bCardsShown=true;
}

void FS47SaroMoved::Step(double Dt,TFunctionRef<bool()> QuietNow,bool bBusy)
{
 using namespace S47SaroMovedLocal;
 if(!FMath::IsFinite(Dt)||Dt<=0||!Live())return;
 CacheScene();
 if(!On()){if(Kind!=EKind::None)Undo();return;}
 FS47FreeformSession* F=M->Freeform.Get();
 const double Clock=F->Clock();
 const int32 N=FS47FreeformSession::NightOf(Clock);
 TrackRooms(Dt);
 EnsureT-=Dt;
 if(EnsureT<=0)
 {
  EnsureT=1;
  // the next shift day (from 08:00): what still stands is put back where nobody sees it
  // (one laid after a visit: by the next evening, S47SaroDisturbed::RestoreAt)
  if(Kind!=EKind::None&&(bAfter?Clock>=Until:N>Night)){if(!LookingAtPlaced())Undo();}
  else if(Kind!=EKind::None)Ensure();
  if(!bDrawerAt&&M->Office&&M->Office->Ready())
  {
   const FS47Obj D=M->Office->Object(TEXT("office:drawer"));
   const FBox B=D?D.WorldBox():FBox(ForceInit);
   if(B.IsValid){DrawerAt=B.GetCenter();bDrawerAt=true;}
  }
 }
 if(Kind!=EKind::None&&!bSeen)StepSeen(Dt);
 if(S47SaroDisturbed::On())StepOwed(Dt,bBusy); // a visit at SARO owes one (S47SaroDisturbed)
 // one a night, never with something else of the night under way
 if(bBusy||Kind!=EKind::None||Done.Contains(N))return;
 // S47SaroDisturbed: never before night 4, never the night after one
 if(S47SaroDisturbed::On()&&!EveryNight()&&!S47SaroDisturbed::AnyMay(N,S47SaroDisturbed::LastOf(Done)))return;
 TryT-=Dt;if(TryT>0)return;
 TryT=.5;
 if(!QuietNow())return;
 const int32 Seed=F->Seed();
 if(DrawNight!=N)
 {
  DrawNight=N;
  const int32 This=DoneInWeek(Done,N);
  bDrawTonight=EveryNight()||Tonight(Seed,N,This,F->QuietNight(N));
  UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro moved: night %d draw %d (week %d, %d of %d this week)"),N,bDrawTonight?1:0,WeekOf(N),This,WeekBudget(WeekOf(N)));
 }
 if(!bDrawTonight||!AtSaro(M))return;
 if(!EveryNight()&&!HourFits(N,FS47Happenings::NightHour(Clock)))return;
 const double Wait=EveryNight()?5.:AwayFor(Seed,N);
 // the room left last first
 int32 Order[3]={0,1,2};
 for(int32 A=0;A<3;++A)for(int32 B=A+1;B<3;++B)if(Away[Order[B]]<Away[Order[A]])Swap(Order[A],Order[B]);
 for(const int32 R:Order)if(bBeen[R]&&R!=InRoom&&Away[R]>=Wait&&TryPlace(R,Seed,N))return;
}

// ---------------------------------------------------------------- S47SaroDisturbed: after a visit at SARO
void FS47SaroMoved::StepOwed(double Dt,bool bBusy)
{
 using namespace S47SaroMovedLocal;
 FS47FreeformSession* F=M->Freeform.Get();
 const int32 N=FS47FreeformSession::NightOf(F->Clock());
 // A visit at SARO is over (FS47Attention counts it at its end, whatever came of it): one is owed. The count is read once first.
 if(F->Attention)
 {
  const int32 V=F->Attention->Visits();
  if(SeenVisits<0||V<SeenVisits)SeenVisits=V;
  else if(V>SeenVisits&&!F->Attention->Visiting())
  {
   SeenVisits=V;Owed=N;bOwedDev=false;OwedT=0;
   UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro disturbed: a visit at SARO on night %d is over, one is owed (the last laid on night %d)"),N,S47SaroDisturbed::LastOf(Done));
   M->RequestAutosave();
  }
 }
 // at SARO, out of its rooms, on foot: coming back from the yard or from town
 OutFor=AtSaro(M)&&InRoom<0&&M->World&&!M->World->bDriving?OutFor+Dt:0.;
 if(Owed<=0)return;
 if(N>Owed+1&&!bOwedDev){UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro disturbed: the visit of night %d owed nothing past the next night"),Owed);Owed=0;M->RequestAutosave();return;}
 if(bBusy||Kind!=EKind::None||(F->Taken&&F->Taken->Busy())||(F->Attention&&F->Attention->Visiting())||!AtSaro(M))return;
 if(!bOwedDev&&OutFor<S47SaroDisturbed::AwayFor)return;
 OwedT-=Dt;if(OwedT>0)return;
 OwedT=.5;
 TryOwed(false);
}

bool FS47SaroMoved::TryOwed(bool bAsleep)
{
 using namespace S47SaroMovedLocal;
 FS47FreeformSession* F=M->Freeform.Get();
 const double Clock=F->Clock();
 const int32 Seed=F->Seed(),N=FS47FreeformSession::NightOf(Clock);
 if(!bOwedDev&&(Done.Contains(N)||!S47SaroDisturbed::After(Seed,Owed,N,S47SaroDisturbed::LastOf(Done))))
 {
  UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro disturbed: the visit of night %d leaves nothing on night %d (week %d, the last on night %d)"),Owed,N,WeekOf(N),S47SaroDisturbed::LastOf(Done));
  Owed=0;M->RequestAutosave();return false;
 }
 // The console's room or the hall first (the chair, the drawer, or the prints to the console), the records room last; never the room
 // the player is in unless they slept.
 int32 Order[3]={int32(ERoom::Control),int32(ERoom::Corridor),int32(ERoom::Records)};
 if(Roll(Seed,FMath::Max(1,Owed),11)<.4)Swap(Order[0],Order[1]);
 for(const int32 R:Order)
 {
  if(!bAsleep&&R==InRoom)continue;
  if(!TryPlace(R,Seed,N,bAsleep))continue;
  bAfter=true;Until=S47SaroDisturbed::RestoreAt(Clock);
  UE_LOG(LogS47SaroMoved,Display,TEXT("S47: saro disturbed: after the visit of night %d, %s in %s%s, put back from %s on day %d"),Owed,KindId(Kind),RoomWords(Room),bAsleep?TEXT(" while the player slept"):TEXT(""),*ClockOf(Until),int32(Until/86400.)+1);
  Owed=0;bOwedDev=false;M->RequestAutosave();
  return true;
 }
 return false; // still owed: the next try
}

void FS47SaroMoved::Slept()
{
 if(!S47SaroDisturbed::On()||Owed<=0||Kind!=EKind::None||!Live())return;
 CacheScene();
 if(!S47SaroMovedLocal::AtSaro(M))return;
 TryOwed(true);
}

FString FS47SaroMoved::DevDisturb()
{
 using namespace S47SaroMovedLocal;
 if(!Live())return TEXT("Freeform in play only");
 CacheScene();
 if(!AtSaro(M))return TEXT("At SARO only: come back to the station and try again");
 if(Kind!=EKind::None)Undo();
 Owed=FS47FreeformSession::NightOf(M->Freeform->Clock());bOwedDev=true;OwedT=0;
 if(TryOwed(false))return FString::Printf(TEXT("Laid: %s in %s. Go and look, with the room lit or the lamp on."),KindId(Kind),RoomWords(Room));
 return TEXT("Owed tonight: it is laid as soon as you are out of a SARO room and not looking at what it would move.");
}

// ---------------------------------------------------------------- self-test
bool FS47SaroMoved::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s saro moved: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // The weeks, for a player at SARO every night who meets each drawn night.
 constexpr int32 Games=400;
 int32 Most[6]={0,0,0,0,0,0};double Sum[6]={0,0,0,0,0,0};bool bEarly=false,bCalm=true,bTwice=false;
 for(int32 G=0;G<Games;++G)
 {
  const int32 Seed=G*7919+13;TArray<int32> Nights;int32 Per[6]={0,0,0,0,0,0};
  for(int32 N=1;N<=35;++N)
  {
   bCalm&=!Tonight(Seed,N,DoneInWeek(Nights,N),true);
   if(!Tonight(Seed,N,DoneInWeek(Nights,N),false))continue;
   bEarly|=N<FirstNight;bTwice|=Nights.Contains(N);
   Nights.Add(N);++Per[FMath::Min(WeekOf(N),5)];
  }
  for(int32 W=1;W<=5;++W){Most[W]=FMath::Max(Most[W],Per[W]);Sum[W]+=Per[W];}
 }
 Check(!bEarly,TEXT("never before night 3"));
 Check(bCalm,TEXT("never on a calm night"));
 Check(!bTwice,TEXT("at most one a night"));
 Check(Most[1]<=1&&Most[2]<=2&&Most[3]<=3&&Most[4]<=4&&Most[5]<=4,FString::Printf(TEXT("at most once in week 1, two in week 2, three in week 3, four a week after (most %d %d %d %d %d)"),Most[1],Most[2],Most[3],Most[4],Most[5]));
 const double A1=Sum[1]/Games,A2=Sum[2]/Games,A3=Sum[3]/Games,A4=Sum[4]/Games;
 Check(A1>.5&&A1<=1.&&A2>A1&&A3>A2&&A4>A3,FString::Printf(TEXT("rising week by week (on average %.2f %.2f %.2f %.2f)"),A1,A2,A3,A4));
 {
  TArray<int32> Two={9,12};
  Check(!Tonight(47,13,DoneInWeek(Two,13),false)&&DoneInWeek(Two,13)==2&&DoneInWeek(Two,15)==0,TEXT("a week's budget spent: no more that week, and the next week starts again"));
 }
 Check(!HourFits(4,22.5)&&HourFits(4,23.5)&&HourFits(4,29.)&&!HourFits(4,29.6)&&!HourFits(10,21.9)&&HourFits(10,22.2)&&HourFits(16,21.2)&&HourFits(30,21.2),
  TEXT("from 23:00 in week 1, 22:00 in week 2, 21:00 from week 3, until 05:30"));
 bool bAway=true;for(int32 S=0;S<200;++S){const double A=AwayFor(S*31+7,S%40+1);bAway&=A>=35.&&A<80.;}
 Check(bAway,TEXT("only after 35 to 80 seconds out of the room"));
 bool bWords=true,bTitle=true;
 for(const EKind K:{EKind::Chair,EKind::Drawer,EKind::Prints})for(int32 R=0;R<3;++R)
 {
  const FString Seen=SeenText(K,1,ERoom(R)),Note=NoteText(K,1,ERoom(R),TEXT("01:12"));
  bWords&=FCString::Strlen(ThoughtOf(K))<=S47Thoughts::MaxLen&&!Seen.IsEmpty()&&Note.Contains(TEXT("01:12"));
  for(const TCHAR* No:{TEXT("alien"),TEXT("Roswell"),TEXT("grey"),TEXT("UFO")})bWords&=!Seen.Contains(No)&&!Note.Contains(No);
  // the notebook's title for it (its first sentence, as RecordEvidence cuts it): what was found, whole, without the clock or the station
  for(int32 C=0;C<3;++C)
  {
   const FString Each=NoteText(K,C,ERoom(R),TEXT("01:12"));
   int32 Dot=INDEX_NONE;Each.FindChar(TEXT('.'),Dot);
   const FString Title=Dot>0?Each.Left(Dot):FString();
   bTitle&=Title.Len()>=20&&Title.Len()<=60&&!Title.Contains(TEXT("01:12"))&&!Title.StartsWith(TEXT("SARO"));
  }
 }
 Check(bWords,TEXT("what is said and thought is short and plain, and never names a thing"));
 Check(bTitle,TEXT("the notebook entry is named by what was found (its first sentence, whole), not by the clock"));
 // Continue
 FS47SaroMoved Old(nullptr);Old.Begin(nullptr);
 Check(Old.Save()->Values.Num()==0&&Old.PlacedKind()==EKind::None,TEXT("an older save has nothing moved and nothing to save"));
 {
  const auto S=S47J::New();
  S47J::Set(S,TEXT("nights"),TArray<double>{4.,9.});S47J::Set(S,TEXT("kind"),int32(EKind::Chair));S47J::Set(S,TEXT("room"),0);S47J::Set(S,TEXT("night"),9);
  S47J::Set(S,TEXT("chair"),2);S47J::Set(S,TEXT("turn"),2.6);S47J::Set(S,TEXT("base"),TArray<double>{0.,0.,0.,1.});
  FS47SaroMoved A(nullptr);A.Begin(S47J::Read(S47J::Write(S)));
  FS47SaroMoved B(nullptr);B.Begin(A.Save());
  Check(A.PlacedKind()==EKind::Chair&&A.PlacedNight()==9&&!A.PlacedSeen()&&A.DoneNights().Num()==2&&S47J::Write(A.Save())==S47J::Write(B.Save()),TEXT("a turned chair and the nights done survive a Continue, and saving again changes nothing"));
  const auto P=S47J::New();
  S47J::Set(P,TEXT("kind"),int32(EKind::Prints));S47J::Set(P,TEXT("room"),1);S47J::Set(P,TEXT("night"),15);S47J::Set(P,TEXT("seen"),true);
  S47J::Set(P,TEXT("prints"),TArray<double>{1.,0.,5.6,1.5,.4,1.,1.4,0.,5.6,1.5,.35,.95,1.8,0.,5.7,1.5,.3,1.});
  FS47SaroMoved C(nullptr);C.Begin(P);FS47SaroMoved D(nullptr);D.Begin(C.Save());
  Check(C.PlacedKind()==EKind::Prints&&C.PlacedSeen()&&S47J::Write(C.Save())==S47J::Write(D.Save()),TEXT("prints in the hall survive a Continue"));
  const auto Bad=S47J::New();
  S47J::Set(Bad,TEXT("nights"),TArray<double>{3.});S47J::Set(Bad,TEXT("kind"),7);S47J::Set(Bad,TEXT("chair"),5);
  FS47SaroMoved E(nullptr);E.Begin(Bad);
  Check(E.PlacedKind()==EKind::None&&E.DoneNights().Num()==1,TEXT("a save that makes no sense moves nothing (and keeps the nights done)"));
 }
  // S47SaroDisturbed: what a visit owes and the one it laid survive a Continue; an older save owes nothing
 {
  const auto S=S47J::New();
  S47J::Set(S,TEXT("nights"),TArray<double>{8.});S47J::Set(S,TEXT("owed"),12);S47J::Set(S,TEXT("visits"),3);
  S47J::Set(S,TEXT("kind"),int32(EKind::Drawer));S47J::Set(S,TEXT("room"),1);S47J::Set(S,TEXT("night"),12);
  S47J::Set(S,TEXT("after"),true);S47J::Set(S,TEXT("until"),12*86400.+18*3600.);
  FS47SaroMoved A(nullptr);A.Begin(S47J::Read(S47J::Write(S)));
  FS47SaroMoved B(nullptr);B.Begin(A.Save());
  Check(A.OwedNight()==12&&A.PlacedAfter()&&FMath::IsNearlyEqual(A.PlacedUntil(),12*86400.+18*3600.)&&A.PlacedKind()==EKind::Drawer&&S47J::Write(A.Save())==S47J::Write(B.Save()),
   TEXT("disturbed: an owed visit and a drawer left open after one survive a Continue, and saving again changes nothing"));
  const auto D181=S47J::New();
  S47J::Set(D181,TEXT("nights"),TArray<double>{4.});S47J::Set(D181,TEXT("kind"),int32(EKind::Chair));S47J::Set(D181,TEXT("room"),0);S47J::Set(D181,TEXT("night"),4);
  S47J::Set(D181,TEXT("chair"),1);S47J::Set(D181,TEXT("turn"),2.6);S47J::Set(D181,TEXT("base"),TArray<double>{0.,0.,0.,1.});
  FS47SaroMoved C(nullptr);C.Begin(D181);
  Check(C.OwedNight()==0&&!C.PlacedAfter()&&C.PlacedKind()==EKind::Chair&&!S47J::Write(C.Save()).Contains(TEXT("owed")),TEXT("disturbed: a d181 save owes nothing and its chair stays a room-left one"));
  const FString Note=AfterNoteText(EKind::Chair,0,ERoom::Control,TEXT("10:40"));
  int32 Dot=INDEX_NONE;Note.FindChar(TEXT('.'),Dot);
  bool bPlain=Dot>=20&&Dot<=60&&Note.Contains(TEXT("10:40"));
  for(const TCHAR* No:{TEXT("alien"),TEXT("Roswell"),TEXT("grey"),TEXT("UFO")})bPlain&=!Note.Contains(No);
  Check(bPlain,TEXT("disturbed: the notebook line after a visit is named by what was found and never names a thing"));
 }
 OK&=S47SaroDisturbed::SelfTest(Lines);
 return OK;
}
