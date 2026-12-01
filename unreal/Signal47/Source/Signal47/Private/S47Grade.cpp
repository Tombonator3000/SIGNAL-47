#include "S47Grade.h"
#include "S47AlienAgenda.h"
#include "S47Dossier.h"
#include "S47NightRhythm.h"
#include "S47Taken.h"
#include "S47Sneak.h"
#include "HAL/IConsoleManager.h"

// SCEN-GRADE-20261122: the pure part of scenario J (S47Grade.h). The world's part is S47GradePlay.cpp.
namespace S47GradeLocal
{
 TAutoConsoleVariable<int32> CvGrade(TEXT("s47.scen.Grade"),1,TEXT("Scenario J, the grade that was never laid (ALIEN_SCENARIOS_20261121): 1 on some nights from 31 to 40 (and with s47.scen.EarlyJN two or three of week two), from ten at night to three, a dark round thing comes down on the old grade west of the water tank (or the flat north of SARO) with a short, broad figure in a dark helmet beside it; 1420's caller before, a hum that stops dead, the lamp and the radio on its beat, the needle along the grade; nearer than 25 m on foot the legs are held (the night's dangerous meeting) and minutes go; four holes in the ground by morning. 0 never runs it."));
 constexpr uint32 SaltPlace=0x47524131u,SaltNight=0x47524e32u,SaltFirst=0x47524633u,SaltLand=0x47524c34u,SaltHeld=0x47524835u,SaltLost=0x47524c36u,SaltHum=0x47524837u;
 // The words a record may not have (the cairn's list and this one's own): no kind of being, nothing explained, never the account it is from.
 bool Plain(const FString& Text)
 {
  const FString L=Text.ToLower();
  for(const TCHAR* W:{TEXT("taken"),TEXT("47"),TEXT("alien"),TEXT("creature"),TEXT("ufo"),TEXT("visitor"),TEXT("abduct"),TEXT("quarouble"),TEXT("france"),TEXT("1954"),TEXT("railway"),TEXT("spaceship"),TEXT("astronaut"),TEXT("paralys")})if(L.Contains(W))return false;
  return true;
 }
 int32 Shown(int32 Night){return S47Dossier::ShownNight(Night);}
}

const TCHAR* const FS47Grade::Places[2]={TEXT("tank"),TEXT("land:flat_north")};

bool FS47Grade::Enabled(){return S47GradeLocal::CvGrade.GetValueOnGameThread()!=0;}

int32 FS47Grade::PlaceIndex(int32 Seed)
{
 // The doc's place first: the grade past the tank in seven games of ten, the flat north of the station (seen from SARO) in the rest.
 return FS47NightRhythm::Roll(Seed,1,S47GradeLocal::SaltPlace)<.7f?0:1;
}
FString FS47Grade::PlaceFor(int32 Seed){return Places[PlaceIndex(Seed)];}
bool FS47Grade::HisNight(int32 Seed,int32 Night,bool bEarly)
{
 // SCEN-JN-EARLY-20261122: in week two the seed's few nights (S47EarlyJN), with s47.scen.EarlyJN; after the month as before.
 if(S47EarlyJN::InWeek(ES47Jn::Grade,Night))return bEarly&&S47EarlyJN::EarlyNight(ES47Jn::Grade,Seed,Night);
 if(Night<FirstNight||Night>LastNight)return false;
 const int32 First=FirstNight+FMath::Min(2,int32(FS47NightRhythm::Roll(Seed,1,S47GradeLocal::SaltFirst)*3.f));
 return Night==First||FS47NightRhythm::Roll(Seed,Night,S47GradeLocal::SaltNight)<S47AlienAgenda::CryptidShare(NightShare,Night); // (AGENDA2-20261124: raised in the gap 31-35, S47AlienAgenda::CryptidShare; as before with s47.alien.Agenda 0)
}
double FS47Grade::LandHour(int32 Seed,int32 Night){return LandFrom+LandSpan*double(FS47NightRhythm::Roll(Seed,Night,S47GradeLocal::SaltLand));}
double FS47Grade::HeldFor(int32 Seed,int32 Night){return HeldMin+(HeldMax-HeldMin)*double(FS47NightRhythm::Roll(Seed,Night,S47GradeLocal::SaltHeld));}
int32 FS47Grade::LostFor(int32 Seed,int32 Night){return FMath::Clamp(LostMin+int32(float(LostMax-LostMin+1)*FS47NightRhythm::Roll(Seed,Night,S47GradeLocal::SaltLost)),LostMin,LostMax);}
bool FS47Grade::HumAt(uint32 Seed,double Seconds)
{
 if(!FMath::IsFinite(Seconds))return false;
 const double S=FMath::Max(0.,Seconds);
 const double Cycle=FMath::FloorToDouble(S/HumCycle);
 const double Into=S-Cycle*HumCycle;
 const double Burst=6.+5.*double(FS47NightRhythm::Roll(int32(Seed),int32(FMath::Fmod(Cycle,1000000.)),S47GradeLocal::SaltHum));
 return Into<Burst;
}
FVector2D FS47Grade::SpotOf(const FString& PlaceId,const FVector2D& Place)
{
 // The rails were never laid; the grade runs west from the tank and stops (S47Places' tank). West is -x on the land.
 if(PlaceId==Places[0])return Place+FVector2D(-GradeOffM,0);
 return Place;
}
FVector2D FS47Grade::FigureAt(const FVector2D& Spot,const FVector2D& Player)
{
 const FVector2D To=Player-Spot;const double D=To.Size();
 const FVector2D Dir=D>1?To/D:FVector2D(1,0);
 // Square to the line, a little toward the player, so that the thing does not stand in front of it.
 const FVector2D Side(-Dir.Y,Dir.X);
 return Spot+Side*FigureOffM+Dir*1.2;
}
FVector2D FS47Grade::HoleAt(const FVector2D& Spot,double Yaw,int32 Index)
{
 const double H=HoleSide*.5;
 const double Sx=(Index&1)?H:-H,Sz=(Index&2)?H:-H;
 const double C=FMath::Cos(Yaw),S=FMath::Sin(Yaw);
 return Spot+FVector2D(Sx*C+Sz*S,-Sx*S+Sz*C);
}
double FS47Grade::NearFor(double SeenK){return S47Sneak::ScenNearM(NearM,SeenK);}
double FS47Grade::TurnToward(double Yaw,double Want,double Dt)
{
 double D=FMath::Fmod(Want-Yaw+3.*UE_DOUBLE_PI,2.*UE_DOUBLE_PI)-UE_DOUBLE_PI;
 const double Step=FMath::DegreesToRadians(TurnDegPerSec)*(FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.);
 D=FMath::Clamp(D,-Step,Step);
 return Yaw+D;
}
const TCHAR* FS47Grade::PhaseName(EPhase InP)
{
 switch(InP){case EPhase::Off:return TEXT("off");case EPhase::Waiting:return TEXT("waiting");case EPhase::Standing:return TEXT("standing");case EPhase::Warn:return TEXT("warn");
  case EPhase::Held:return TEXT("held");case EPhase::Gone:return TEXT("gone");}
 return TEXT("off");
}
const TCHAR* FS47Grade::GoneName(EGone G)
{
 switch(G){case EGone::None:return TEXT("none");case EGone::Lifted:return TEXT("gone as the player came");case EGone::Held:return TEXT("gone after the legs were held");
  case EGone::Taken:return TEXT("the time did not come back");case EGone::Left:return TEXT("left standing");case EGone::Time:return TEXT("its hours over");
  case EGone::Ground:return TEXT("the ground taken by something else");}
 return TEXT("none");
}
bool FS47Grade::Box(EBox B,int32 Night)
{
 const int32 I=int32(B);
 if(I<0||I>=int32(EBox::Count)||Night<=0)return false;
 if(FileNights.Num()<64)FileNights.AddUnique(Night);
 if(BoxN[I]>0)return false;
 BoxN[I]=Night;return true;
}
int32 FS47Grade::Kinds() const{int32 N=0;for(const int32 B:BoxN)N+=B>0?1:0;return N;}
bool FS47Grade::FindHoles(int32 Night,double Metres,bool bLit,bool bOnFoot)
{
 if(!HolesLie(Night)||bUp||GroundN==HolesN||!bOnFoot||!bLit||!(Metres<=HolesFindM))return false;
 GroundN=HolesN;Box(EBox::Ground,Night);
 return true;
}
bool FS47Grade::ReadGeiger(int32 Night,double Dt,bool bOut,double Metres)
{
 if(!HolesLie(Night)||bUp||GeigerN==HolesN){GeigerT=0;return false;}
 if(bOut&&Metres<=GeigerM)GeigerT+=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.;else GeigerT=0;
 if(GeigerT<GeigerSeconds)return false;
 GeigerN=HolesN;GeigerT=0;Box(EBox::Geiger,Night);
 return true;
}

void FS47Grade::Down(FOut& O,EGone Why,int32 Night)
{
 if(!bUp)return;
 bUp=false;P=EPhase::Gone;DoneN=Night;O.Gone=Why;WarnT=HeldT=0;
}

FS47Grade::FOut FS47Grade::Step(double Dt,const FIn& In)
{
 FOut O;
 const double Dtc=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.5):0.;
 if(In.Night!=StepNight){StepNight=In.Night;bSeenTonight=bVisorTonight=bVisorWas=false;TapeT=0;}
 const bool bHis=Enabled()&&In.bLive&&NightOpen(In.Night)&&(In.bForced||HisNight(In.Seed,In.Night));
 // The warning and the held legs run to their end whatever else turns (the hour, the switch): never left half way.
 if(!Holding()&&(!bHis||!HourOpen(In.Hour)))
 {
  if(bUp)Down(O,EGone::Time,In.Night);
  P=!Enabled()||!In.bLive||!NightOpen(In.Night)?EPhase::Off:DoneN==In.Night?EPhase::Gone:bHis?EPhase::Waiting:EPhase::Off;
  if(bHumWas){bHumWas=false;O.bHumEdge=true;}
  return O;
 }
 // 1 it comes down at its hour (the test's or F10's: now), unseen or with the player far off.
 if(!bUp&&DoneN!=In.Night)
 {
  P=EPhase::Waiting;
  const bool bTime=In.bForced||In.Hour>=LandHour(In.Seed,In.Night);
  if(bTime&&In.bGroundFree&&(!In.bSpotInView||In.PlaceM>AppearFarM))
  {
   bUp=true;P=EPhase::Standing;LandH=In.Hour;O.bLand=true;ShotsWas=In.Shots;WarnT=HeldT=0;
  }
 }
 if(bUp)
 {
  if(In.bInSaro&&LogN!=In.Night){LogN=In.Night;O.bSaroLog=true;}
  const bool bNewShot=In.Shots>ShotsWas;
  ShotsWas=In.Shots;
  const double Near=FMath::Min(In.PlaceM,In.FigureM);
  if(P==EPhase::Standing)
  {
   // Something else under way (begun while the player was far off: HoldsM) ends it once the player comes near, not before.
   if(!In.bGroundFree&&Near<HoldsM)Down(O,EGone::Ground,In.Night);
   else if(In.Hour>=FMath::Min(LandH+StandHours,UntilHour))Down(O,EGone::Time,In.Night);
   else
   {
    // 3 seen; the visor's glint in a light held on it (once a night); a frame of it.
    if(In.bFigureSeen&&!bSeenTonight){bSeenTonight=true;++SeenCount;O.bSeenNow=true;Note(GotSeen,In.Night);O.bFile|=Box(EBox::Shape,In.Night);}
    if(In.bVisorLit)
    {
     if(!bVisorWas){bVisorWas=true;if(!bVisorTonight){bVisorTonight=true;O.bVisor=true;Note(GotVisor,In.Night);O.bFile|=Box(EBox::Shape,In.Night);}}
    }
    else bVisorWas=false;
    if(bNewShot&&In.bFigureSeen)
    {
     O.Photo=In.bVisorLit?2:1;
     Note(O.Photo==2?(GotPhoto|GotVisorPhoto):GotPhoto,In.Night);O.bFile|=Box(EBox::Shape,In.Night);
    }
    // 4 nearer: on foot the warning (the night's dangerous meeting) and the held legs; with no danger left tonight, or at the
    // wheel, it goes as the player comes.
    const double NoticeM=NearFor(In.SeenK); // SCEN-SNEAK-20261201
    if(Near<NoticeM&&In.bOnFoot)
    {
     if(In.bDangerOk){P=EPhase::Warn;WarnT=0;O.bWarn=true;}
     else{Note(GotLifted,In.Night);Down(O,EGone::Lifted,In.Night);}
    }
    else if(Near<NoticeM&&In.bDriving){Note(GotLifted,In.Night);Down(O,EGone::Lifted,In.Night);}
    else if(bSeenTonight&&In.PlaceM>LeaveM)Down(O,EGone::Left,In.Night);
   }
  }
  else if(P==EPhase::Warn)
  {
   WarnT+=Dtc;
   if(bNewShot&&(In.bFigureSeen||Near<NearM+5)){O.Photo=3;Note(GotPhoto|GotBlurred,In.Night);O.bFile|=Box(EBox::Shape,In.Night);}
   if(WarnT>=WarnSeconds){P=EPhase::Held;HeldT=0;HeldLen=HeldFor(In.Seed,In.Night);O.bHeld=true;Note(GotHeld,In.Night);}
  }
  else if(P==EPhase::Held)
  {
   HeldT+=Dtc;
   if(bNewShot&&(In.bFigureSeen||Near<NearM+5)){O.Photo=3;Note(GotPhoto|GotBlurred,In.Night);O.bFile|=Box(EBox::Shape,In.Night);}
   if(HeldT>=HeldLen)
   {
    if(MayTake(In.Night,In.Attention,In.bTakeOk)){O.bTake=true;Note(GotTaken,In.Night);Down(O,EGone::Taken,In.Night);}
    else{O.LostMinutes=LostFor(In.Seed,In.Night);Down(O,EGone::Held,In.Night);}
   }
  }
 }
 // 2 the hum (all through the warning and the held legs), and on the field tape near it or at the stake, once a night.
 O.bHum=bUp&&(Holding()||HumAt(uint32(In.Seed),In.Secs));
 if(bUp&&O.bHum&&In.bRecording&&TapedN!=In.Night&&(In.PlaceM<HumM||In.StakeM<StakeHumM))
 {
  TapeT+=Dtc;
  if(TapeT>=TapeSeconds){TapedN=In.Night;TapeT=0;O.bTape=true;O.bTapeStake=In.StakeM<StakeHumM&&In.StakeM<In.PlaceM;Note(GotTape,In.Night);O.bFile|=Box(EBox::Tape,In.Night);}
 }
 // The lamp on its beat, harder nearer; all at once in the warning; ragged while the legs are held.
 if(bUp&&In.PlaceM<HumM)O.Flicker=P==EPhase::Warn?1.:P==EPhase::Held?.75:O.bHum?FMath::Clamp(.2+.6*(1.-In.PlaceM/HumM),0.,.8):0.;
 if(O.bHum!=bHumWas){bHumWas=O.bHum;O.bHumEdge=true;}
 if(!bUp&&DoneN==In.Night)P=EPhase::Gone;
 return O;
}

S47J::FObj FS47Grade::Save() const
{
 auto O=S47J::New();
 if(SeenCount>0)S47J::Set(O,TEXT("seen"),SeenCount);
 // A Continue does not bring it back the same night: one standing when the game was kept is over for that night.
 const int32 Done=bUp?StepNight:DoneN;
 if(Done>0)S47J::Set(O,TEXT("done"),Done);
 if(TapedN>0)S47J::Set(O,TEXT("taped"),TapedN);
 if(LogN>0)S47J::Set(O,TEXT("log"),LogN);
 if(CallerN>0)S47J::Set(O,TEXT("caller"),CallerN);
 if(HolesN>0){S47J::Set(O,TEXT("holes"),HolesN);S47J::Set(O,TEXT("hx"),HolesX);S47J::Set(O,TEXT("hz"),HolesZ);S47J::Set(O,TEXT("hyaw"),HolesYaw);}
 if(GroundN>0)S47J::Set(O,TEXT("ground"),GroundN);
 if(GeigerN>0)S47J::Set(O,TEXT("geiger"),GeigerN);
 if(GotBits!=0){S47J::Set(O,TEXT("got"),GotBits);S47J::Set(O,TEXT("gotOn"),GotN);}
 if(ReportedN>0)S47J::Set(O,TEXT("reported"),ReportedN);
 if(bPaid)S47J::Set(O,TEXT("paid"),true);
 if(Kinds()>0)
 {
  TArray<TSharedPtr<FJsonValue>> B;for(const int32 N:BoxN)B.Add(MakeShared<FJsonValueNumber>(N));O->SetArrayField(TEXT("boxes"),B);
  TArray<TSharedPtr<FJsonValue>> Ns;for(const int32 N:FileNights)Ns.Add(MakeShared<FJsonValueNumber>(N));O->SetArrayField(TEXT("nights"),Ns);
 }
 return O;
}
void FS47Grade::Load(const S47J::FObj& O)
{
 Reset();
 if(!O.IsValid())return;
 const auto Night=[&O](const TCHAR* K){return FMath::Clamp(S47J::Int(O,K),0,100000);};
 SeenCount=Night(TEXT("seen"));DoneN=Night(TEXT("done"));TapedN=Night(TEXT("taped"));LogN=Night(TEXT("log"));CallerN=Night(TEXT("caller"));
 HolesN=Night(TEXT("holes"));
 if(HolesN>0)
 {
  HolesX=S47J::Num(O,TEXT("hx"));HolesZ=S47J::Num(O,TEXT("hz"));HolesYaw=S47J::Num(O,TEXT("hyaw"));
  if(!FMath::IsFinite(HolesX)||!FMath::IsFinite(HolesZ)||FMath::Abs(HolesX)>1e6||FMath::Abs(HolesZ)>1e6)HolesN=0;
  if(!FMath::IsFinite(HolesYaw))HolesYaw=0;
 }
 GroundN=Night(TEXT("ground"));GeigerN=Night(TEXT("geiger"));
 GotBits=FMath::Clamp(S47J::Int(O,TEXT("got")),0,1023);GotN=Night(TEXT("gotOn"));ReportedN=Night(TEXT("reported"));
 bPaid=S47J::Bool(O,TEXT("paid"));
 const TArray<TSharedPtr<FJsonValue>>* B=nullptr;
 if(O->TryGetArrayField(TEXT("boxes"),B)&&B)for(int32 I=0;I<FMath::Min(B->Num(),int32(EBox::Count));++I){double V=0;if((*B)[I].IsValid()&&(*B)[I]->TryGetNumber(V))BoxN[I]=FMath::Clamp(int32(V),0,100000);}
 const TArray<TSharedPtr<FJsonValue>>* Ns=nullptr;
 if(O->TryGetArrayField(TEXT("nights"),Ns)&&Ns)for(const TSharedPtr<FJsonValue>& V:*Ns){double D=0;if(V.IsValid()&&V->TryGetNumber(D)&&D>=1&&D<=100000&&FileNights.Num()<64)FileNights.AddUnique(int32(D));}
}

// ---- the words ----
FString FS47Grade::PlaceWords(const FString& PlaceId)
{
 if(PlaceId==Places[1])return TEXT("out on the flat north of the station");
 return TEXT("out on the old grade past the water tank");
}
FString FS47Grade::CallerLine()
{
 return TEXT("Earl, I came home the county road tonight past the old grade, the one they never laid the rails on. There's a man standing out on it. Short and wide, standing very straight, like he's waiting on a train. I didn't stop.");
}
FString FS47Grade::EarlLine(){return TEXT("Waiting on a train that never came. If you're out that way tonight, folks, you just keep driving.");}
FString FS47Grade::CbLine(){return TEXT("You hear Earl's caller? Fella says there's a man standing out on the old grade by the water tank. Standing real straight. Like he's waiting on a train.");}
FString FS47Grade::DaleLine(){return TEXT("Earl had a caller on 1420. Somebody saw a man standing out on the old grade past the water tank, very straight, very still. That's out your way.");}
FString FS47Grade::CallerRecord(const FString& Clock,bool bOn1420)
{
 if(bOn1420)return FString::Printf(TEXT("At %s, on 1420 AM: a caller said a man was standing out on the old grade past the water tank, short and wide and very straight, as if he were waiting on a train. The caller did not stop."),*Clock);
 return FString::Printf(TEXT("At %s, passed on over the radio: a caller on 1420 saw a man standing out on the old grade past the water tank, very straight and very still."),*Clock);
}
FString FS47Grade::LogLine(const FString& PlaceId)
{
 return FString::Printf(TEXT("SARO LOG / A low, even carrier toward %s. It comes in all at once and stops dead, over and over."),PlaceId==Places[1]?TEXT("the flat north of the station"):TEXT("the old grade west of the tank"));
}
FString FS47Grade::SeenRecord(const FString& PlaceId,const FString& Clock,int32 Sightings)
{
 return FString::Printf(TEXT("At %s, %s: something dark and round standing still on the ground, about the size of a truck's cab, with a soft orange-red light low all round it. Beside it a short, wide figure in something dark, its head big and round, with no face that I could see. It turned its head toward me and kept it there.%s"),
  *Clock,*PlaceWords(PlaceId),Sightings>1?TEXT(" The same as before, I think."):TEXT(""));
}
FString FS47Grade::VisorRecord(const FString& Clock,bool bSpot)
{
 return FString::Printf(TEXT("At %s, with the %s on it: the front of its head threw the light straight back at me, flat and dark, like the glass in a welder's mask. Nothing behind the glass that I could see."),*Clock,bSpot?TEXT("truck's spotlight"):TEXT("lamp"));
}
FString FS47Grade::PhotoRecord(const FString& Clock,int32 Photo)
{
 if(Photo==2)return FString::Printf(TEXT("At %s I took a picture of it with the light on the glass of its head. The glint should be on the frame."),*Clock);
 if(Photo==3)return FString::Printf(TEXT("At %s I took a picture while my legs would not move. My hands were not steady. The frame will be blurred."),*Clock);
 return FString::Printf(TEXT("At %s I took a picture of it, the light round the round thing behind it."),*Clock);
}
FString FS47Grade::NeedleToast(const FString& Dir){return FString::Printf(TEXT("NEEDLE / It will not point north. It lies %s, the way the hum comes from, and holds there while the hum lasts."),*Dir);}
FString FS47Grade::NeedleRecord(const FString& PlaceId,const FString& Clock)
{
 return FString::Printf(TEXT("At %s, the magnetometer %s: the needle would not point north. It lay along the line the hum came from and held there while it lasted, and swung back when it stopped dead."),*Clock,
  PlaceId==Places[1]?TEXT("out on the flat north of the station"):TEXT("near the old grade"));
}
FString FS47Grade::TapeRecord(const FString& Clock,bool bStake)
{
 if(bStake)return FString::Printf(TEXT("At %s, the field recorder running at the survey stake: a low, even hum that comes in all at once and stops dead, over and over. It is loudest standing on the line the stake's arrow makes, read backwards, toward the old grade."),*Clock);
 return FString::Printf(TEXT("At %s, the field recorder running out by the old grade: a low, even hum that comes in all at once and stops dead, over and over. Under it nothing: no engine, no wind in the wire."),*Clock);
}
FString FS47Grade::HeldRecord(const FString& Clock,const FString& After,int32 Minutes)
{
 return FString::Printf(TEXT("At %s, walking toward it: the hum came up and my lamp stuttered, and then my legs would not go on. I could turn my head. I could lift the camera. I could not take one step. When I could, there was nothing on the ground in front of me, and my watch said %s. About %d minutes I cannot account for."),*Clock,*After,Minutes);
}
FString FS47Grade::LiftedRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, coming toward it: the hum stopped dead, the light went out, and when I got there nothing was standing on the ground."),*Clock);
}
FString FS47Grade::LeftRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s I turned away from it and left. When I looked back it was still standing there, its light still on."),*Clock);
}
FString FS47Grade::HolesRecord(const FString& PlaceId,const FString& Clock,bool bDay)
{
 return FString::Printf(TEXT("At %s, %s%s: four holes in the ground in a square, each as deep as the others, a hand across and a hand deep. Between them the gravel is scorched and fused into a crust like glass. It breaks under the boot."),
  *Clock,*PlaceWords(PlaceId),bDay?TEXT(""):TEXT(", by the lamp"));
}
FString FS47Grade::GeigerRecord(const FString& Clock)
{
 return FString::Printf(TEXT("At %s, the counter over the four holes: a clear climb, highest over the holes themselves, and back to almost nothing a few steps off."),*Clock);
}
FString FS47Grade::FileText(const bool bBox[4],int32 Stage)
{
 FString T=TEXT("THE OLD GRADE / Kept from what I logged.");
 if(bBox[0])T+=TEXT("\nSHAPE: short and wide, a big round head, a dark glass front that throws the light back.");
 if(bBox[1])T+=TEXT("\nTAPE: a low, even hum, in all at once and a dead stop.");
 if(bBox[2])T+=TEXT("\nGROUND: four holes in a square, the gravel between them fused like glass.");
 if(bBox[3])T+=TEXT("\nGEIGER: a clear climb over the holes.");
 T+=Stage>=2?TEXT("\nMARKS. It keeps its distance. This file stays open."):TEXT("\nOUTLINE. Three kinds of evidence from two nights make MARKS.");
 return T;
}
FString FS47Grade::ReportText(int32 Night,int32 Got,const FString& PlaceId,int32 Paid)
{
 FString T=FString::Printf(TEXT("FIELD REPORT / %s, night %d.\n"),PlaceId==Places[1]?TEXT("The flat north of the station"):TEXT("The old grade past the water tank"),S47GradeLocal::Shown(Night));
 if(Got&GotSeen)T+=TEXT("Seen: something dark and round on the ground, and a short, wide figure beside it.\n");
 if(Got&GotVisor)T+=TEXT("A light on its head came straight back off a dark glass front.\n");
 if(Got&GotVisorPhoto)T+=TEXT("Photographed with the light on the glass. Register the frame at OPS.\n");
 else if(Got&GotPhoto)T+=(Got&GotBlurred)?TEXT("Photographed with the legs held: the frame is blurred.\n"):TEXT("Photographed. Register the frame at OPS.\n");
 if(Got&GotTape)T+=TEXT("The hum is on tape.\n");
 if(Got&GotHeld)T+=TEXT("Walked toward it: held where I stood. Time unaccounted for.\n");
 if(Got&GotTaken)T+=TEXT("Contact. Time unaccounted for. I came to on the grade.\n");
 if(Got&GotLifted)T+=TEXT("It went as I came.\n");
 T+=FileAs(Got)==2?TEXT("Filed."):TEXT("Filed provisional. A frame with the light on its glass would settle it.");
 if(Paid>0)T+=FString::Printf(TEXT(" $%d for the report."),Paid);
 return T;
}
const TCHAR* FS47Grade::ComeToMark(){return TEXT("My face is warm and tight, as if I had stood too long at a stove, and my coat smells of hot gravel.");}
TArray<FString> FS47Grade::Words()
{
 TArray<FString> W;
 for(const FString& P0:{FString(Places[0]),FString(Places[1])})
 {
  W.Add(PlaceWords(P0));W.Add(LogLine(P0));W.Add(SeenRecord(P0,TEXT("23:10"),1));W.Add(SeenRecord(P0,TEXT("23:12"),2));W.Add(HolesRecord(P0,TEXT("09:15"),true));W.Add(HolesRecord(P0,TEXT("02:20"),false));
  W.Add(ReportText(31,1023,P0,ReportPay));W.Add(ReportText(32,GotSeen,P0,0));W.Add(ReportText(33,GotPhoto|GotBlurred|GotHeld,P0,0));
 }
 W.Add(CallerLine());W.Add(EarlLine());W.Add(CbLine());W.Add(DaleLine());W.Add(CallerRecord(TEXT("21:10"),true));W.Add(CallerRecord(TEXT("21:40"),false));
 W.Add(VisorRecord(TEXT("23:20"),true));W.Add(VisorRecord(TEXT("23:21"),false));for(int32 I=1;I<=3;++I)W.Add(PhotoRecord(TEXT("23:22"),I));
 W.Add(NeedleToast(TEXT("toward the west")));W.Add(NeedleRecord(Places[0],TEXT("23:30")));W.Add(NeedleRecord(Places[1],TEXT("23:30")));W.Add(TapeRecord(TEXT("23:31"),true));W.Add(TapeRecord(TEXT("23:32"),false));
 W.Add(HeldRecord(TEXT("23:40"),TEXT("00:05"),25));W.Add(LiftedRecord(TEXT("23:41")));W.Add(LeftRecord(TEXT("23:42")));W.Add(GeigerRecord(TEXT("09:20")));W.Add(ComeToMark());
 const bool All[4]={true,true,true,true},One[4]={true,false,false,false};W.Add(FileText(All,2));W.Add(FileText(One,1));
 return W;
}

bool FS47Grade::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s grade: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 using namespace S47GradeLocal;
 // The place: the grade past the tank mostly, the flat north of SARO in some; the seed's.
 {
  int32 T=0,Fl=0;bool bSame=true;
  for(int32 Seed=1;Seed<=400;++Seed){const FString P0=PlaceFor(Seed);T+=P0==Places[0];Fl+=P0==Places[1];bSame&=P0==PlaceFor(Seed);}
  const FVector2D Tank(-190,1010),Spot=SpotOf(Places[0],Tank),Flat=SpotOf(Places[1],FVector2D(250,-1100));
  Check(T>Fl&&Fl>60&&T+Fl==400&&bSame&&FMath::IsNearlyEqual(Spot.X,Tank.X-GradeOffM)&&Spot.Y==Tank.Y&&Flat==FVector2D(250,-1100),
   FString::Printf(TEXT("the place is the seed's: the grade west of the tank %d, the flat north of the station %d of 400; on the grade it stands 75 m west of the tank"),T,Fl));
 }
 // Its nights from 31 to 40, about NightShare of them, always one of 31 to 33; its hours 22:00 to 03:00. SCEN-JN-EARLY-20261122: both modes of
 // s47.scen.EarlyJN: 0 nothing before the month is over; 1 also S47EarlyJN's few of week two (8 to 14), the same nights after the month.
 {
  bool bWindow=true,bEarly=true,bBoth=true;int32 His=0,Open=0;
  for(int32 Seed=1;Seed<=200;++Seed)
  {
   bool bOne=false;
   for(int32 N=1;N<=50;++N)
   {
    const bool H=HisNight(Seed,N,false),He=HisNight(Seed,N,true),bWeek2=N>=8&&N<=14;
    bWindow&=!H||(N>=31&&N<=40);if(N>=31&&N<=40){++Open;His+=H;}if(N>=31&&N<=33)bOne|=H;
    bBoth&=He==(bWeek2?S47EarlyJN::EarlyNight(ES47Jn::Grade,Seed,N):H)&&HisNight(Seed,N)==HisNight(Seed,N,S47EarlyJN::Early())
     &&NightOpen(N,false)==(N>=31&&N<=40)&&NightOpen(N,true)==(bWeek2||(N>=31&&N<=40))&&(!He||NightOpen(N,true));
   }
   bEarly&=bOne;
  }
  Check(bBoth,TEXT("s47.scen.EarlyJN 1: also its few of week two (S47EarlyJN's), the nights after the month the same; 0: from 31 to 40 only, as before"));
  const float Share=float(His)/float(FMath::Max(1,Open));
  bool bHours=true;for(double H=19;H<32;H+=.05)bHours&=HourOpen(H)==(H>=22&&H<27);
  bool bTimes=true;
  for(int32 Seed=1;Seed<=60;++Seed)for(int32 N=31;N<=40;++N)
  {
   const double L=LandHour(Seed,N),Hd=HeldFor(Seed,N);const int32 Lo=LostFor(Seed,N);
   bTimes&=L>=22.2&&L<24.6&&L>=FromHour&&Hd>=HeldMin&&Hd<=HeldMax&&Lo>=LostMin&&Lo<=LostMax;
  }
  Check(bWindow&&bEarly&&bHours&&bTimes&&Share>.3f&&Share<.65f&&FirstNight>30,FString::Printf(TEXT("its nights only from 31 to 40 (%.0f%% of them), one of 31 to 33 always; from 22:00 to 03:00; it comes down 22:12 to 00:36; the legs held 6 to 8 s; 15 to 30 minutes go"),Share*100));
 }
 // The hum: in bursts of 6 to 11 s in each 13, that set in and stop dead.
 {
  int32 On=0,Edges=0,Steps=0;bool bWas=false,bBurst=true;double RunFrom=-1;
  for(double S=0;S<1300;S+=.05)
  {
   const bool H=HumAt(7,S);++Steps;On+=H;
   if(H!=bWas){++Edges;if(H)RunFrom=S;else if(RunFrom>=0){const double Len=S-RunFrom;bBurst&=Len>=5.9&&Len<=11.1;}bWas=H;}
  }
  const float Share=float(On)/float(Steps);
  Check(bBurst&&Edges>150&&Share>.42f&&Share<.88f&&HumAt(7,3.)==HumAt(7,3.)&&!HumAt(7,std::numeric_limits<double>::quiet_NaN()),FString::Printf(TEXT("the hum comes in bursts of 6 to 11 s and stops dead (%.0f%% of the time, %d edges in 1300 s)"),Share*100,Edges));
 }
 // Where the figure and the holes are: beside it, square to the player's line; four holes in a square about the spot.
 {
  bool bFig=true,bHoles=true;
  for(double A=0;A<6.28;A+=.4)
  {
   const FVector2D Spot(100,200),Pl=Spot+FVector2D(FMath::Cos(A),FMath::Sin(A))*80.;
   const FVector2D Fg=FigureAt(Spot,Pl);
   bFig&=FMath::Abs(FVector2D::Distance(Fg,Spot)-FMath::Sqrt(FigureOffM*FigureOffM+1.44))<.01&&FVector2D::Distance(Fg,Pl)<FVector2D::Distance(Spot,Pl);
   TSet<int32> Seen;
   for(int32 I=0;I<4;++I){const FVector2D H=HoleAt(Spot,A,I);bHoles&=FMath::IsNearlyEqual(FVector2D::Distance(H,Spot),HoleSide*.5*UE_DOUBLE_SQRT_2,.001);Seen.Add(int32(H.X*100)*100000+int32(H.Y*100));}
   bHoles&=Seen.Num()==4&&FMath::IsNearlyEqual(FVector2D::Distance(HoleAt(Spot,A,0),HoleAt(Spot,A,1)),HoleSide,.001);
  }
  const double Y1=TurnToward(0,1,.5),Y2=TurnToward(0,-3.,100.); // a step is held to half a second (a hitch never swings the head round)
  Check(bFig&&bHoles&&FMath::IsNearlyEqual(Y1,FMath::DegreesToRadians(TurnDegPerSec)*.5,1e-6)&&Y2<0,TEXT("the figure stands beside it, square to the player's line and a step nearer; the four holes are the corners of a square under it; the head comes round slowly"));
 }
 const auto Base=[](int32 Night,double Hour){FIn In;In.Seed=11;In.Night=Night;In.Hour=Hour;In.bLive=true;In.bForced=true;In.PlaceM=300;In.FigureM=300;In.StakeM=400;In.bOnFoot=true;In.bDangerOk=true;In.Secs=0;return In;};
 // SCEN-SNEAK-20261201 (s47.scen.Sneak): crouched with the lamp off at a creep it notices the player on foot nearer (the held legs from
 // 15 m, not 25): a step at 20 m warns standing and not low and dark; a share of 1 (standing, lit, the rule off) is NearM to the bit.
 {
  const double Low=S47Sneak::ScenSeen(1,false,.95,true),Stand=S47Sneak::ScenSeen(0,false,.95,true),Off=S47Sneak::ScenSeen(1,false,.95,false);
  const auto WarnAt=[&Base](double Metres,double SeenK){FS47Grade G;FIn In=Base(31,23.);G.Step(.05,In);In.PlaceM=In.FigureM=Metres;In.SeenK=SeenK;return G.Step(.05,In).bWarn;};
  Check(NearFor(Stand)==NearM&&NearFor(Off)==NearM&&NearFor(Low)<NearM-8&&NearFor(Low)>=NearM*.5&&WarnAt(20,Stand)&&WarnAt(20,Off)&&!WarnAt(20,Low)&&WarnAt(NearFor(Low)-1,Low),
   FString::Printf(TEXT("SCEN-SNEAK: standing the legs are held from %.0f m, crouched with the lamp off from %.0f m (closer for the visor's frame); s47.scen.Sneak 0: %.0f m as before"),NearFor(Stand),NearFor(Low),NearFor(Off)));
 }
 // A night with it: comes down unseen; hums; seen once; the visor's glint once; a frame with the visor lit; the hum on tape at the stake.
 {
  FS47Grade G;FIn In=Base(31,23.);
  In.bSpotInView=true;In.PlaceM=200;int32 Lands=0;for(int32 I=0;I<20;++I)Lands+=G.Step(.05,In).bLand;
  const bool bUnseen=Lands==0&&!G.Up()&&G.Phase()==EPhase::Waiting;
  In.bSpotInView=false;Lands+=G.Step(.05,In).bLand;
  const bool bLanded=Lands==1&&G.Up()&&G.Phase()==EPhase::Standing&&FMath::IsNearlyEqual(G.LandedAt(),23.);
  In.bInSaro=true;int32 Logs=0;for(int32 I=0;I<5;++I)Logs+=G.Step(.05,In).bSaroLog;In.bInSaro=false;
  int32 Hums=0,Edges=0,Seen=0,Visor=0,Tapes=0,Files=0;int32 Photo=0;
  In.bFigureSeen=true;In.StakeM=20;In.PlaceM=380;In.bRecording=true;
  for(int32 I=0;I<400;++I){In.Secs=I*.05;const FOut O=G.Step(.05,In);Hums+=O.bHum;Edges+=O.bHumEdge;Seen+=O.bSeenNow;Tapes+=O.bTape&&O.bTapeStake;Files+=O.bFile;}
  In.bRecording=false;In.PlaceM=35;In.FigureM=34;In.bVisorLit=true;In.bVisorSpot=false;
  for(int32 I=0;I<10;++I)Visor+=G.Step(.05,In).bVisor;
  In.bVisorLit=false;G.Step(.05,In);In.bVisorLit=true;Visor+=G.Step(.05,In).bVisor; // (lit again: no second glint tonight)
  In.Shots=1;Photo=G.Step(.05,In).Photo;
  Check(bUnseen&&bLanded&&Logs==1&&Hums>0&&Hums<400&&Edges>1&&Seen==1&&Visor==1&&Photo==2&&Tapes==1&&G.HasBox(EBox::Shape)&&G.HasBox(EBox::Tape)&&Files>=2&&(G.Got()&GotVisorPhoto)&&G.Sightings()==1,
   TEXT("it comes down unseen, the SARO LOG has it once, it hums in bursts, it is seen once, the visor glints once a night, a frame with the light on it is the visor's, the hum goes on tape at the stake once"));
  // Nearer on foot: the warning for 1.5 s, the legs held 6 to 8 s (a frame then is blurred), then gone and the minutes with it.
  In.bVisorLit=false;In.PlaceM=20;In.FigureM=22;int32 Warns=0,Helds=0,Lost=0;FOut Last;double WarnLen=0,HeldLen0=0;int32 Blurred=0;bool bHolding=true,bHum=true;
  for(int32 I=0;I<400&&G.Up();++I)
  {
   if(I==60)In.Shots=2;
   const FOut O=G.Step(.05,In);Warns+=O.bWarn;Helds+=O.bHeld;if(O.LostMinutes>0)Lost=O.LostMinutes;if(O.Photo==3)++Blurred;
   if(G.Phase()==EPhase::Warn)WarnLen+=.05;if(G.Phase()==EPhase::Held)HeldLen0+=.05;
   if(G.Up())bHolding&=G.Holding();if(G.Holding())bHum&=O.bHum;
   Last=O;
  }
  Check(Warns==1&&Helds==1&&WarnLen>=1.4&&WarnLen<=1.6&&HeldLen0>=HeldMin-.1&&HeldLen0<=HeldMax+.1&&Lost>=LostMin&&Lost<=LostMax&&Last.Gone==EGone::Held&&!G.Up()&&G.DoneNight()==31&&bHolding&&bHum&&Blurred==1&&(G.Got()&GotHeld)&&(G.Got()&GotBlurred),
   FString::Printf(TEXT("nearer than 25 m on foot: %.1f s of warning, the legs held %.1f s (a frame then is blurred), then it is gone and %d minutes with it"),WarnLen,HeldLen0,Lost));
  int32 Again=0;In.PlaceM=300;In.FigureM=300;for(int32 I=0;I<100;++I)Again+=G.Step(.05,In).bLand;
  Check(Again==0&&G.Phase()==EPhase::Gone,TEXT("once a night: it does not come down again after it has gone"));
 }
 // No danger left tonight: it goes as the player comes, nothing held; at the wheel too. Seen and left: it stays behind. Its hours run out.
 {
  FS47Grade A;FIn In=Base(32,23.5);In.bDangerOk=false;A.Step(.05,In);In.PlaceM=15;FOut O=A.Step(.05,In);
  const bool bLift=O.Gone==EGone::Lifted&&!O.bWarn&&!A.Holding()&&(A.Got()&GotLifted);
  FS47Grade D;FIn Id=Base(32,23.5);D.Step(.05,Id);Id.bOnFoot=false;Id.bDriving=true;Id.PlaceM=18;const FOut Od=D.Step(.05,Id);
  FS47Grade L;FIn Il=Base(32,23.5);L.Step(.05,Il);Il.bFigureSeen=true;L.Step(.05,Il);Il.PlaceM=LeaveM+5;Il.FigureM=LeaveM+5;const FOut Ol=L.Step(.05,Il);
  FS47Grade T;FIn It=Base(32,23.);T.Step(.05,It);It.Hour=25.1;const FOut Ot=T.Step(.05,It);
  FS47Grade E;FIn Ie=Base(32,26.5);E.Step(.05,Ie);Ie.Hour=27.1;const FOut Oe=E.Step(.05,Ie);
  Check(bLift&&Od.Gone==EGone::Lifted&&Ol.Gone==EGone::Left&&Ot.Gone==EGone::Time&&Oe.Gone==EGone::Time&&!E.Up(),TEXT("with no danger left tonight, or at the wheel, it goes as the player comes; seen and left, it is left standing; it goes when its hours are over"));
 }
 // The taking instead of the minutes: only from night 22, with their attention at 30 or over, and the gate's yes.
 {
  const auto Run=[&Base](double Attention,bool bGate,FOut& Out,int32 Night=33){FS47Grade G;FIn In=Base(Night,23.5);G.Step(.05,In);In.PlaceM=10;In.FigureM=10;In.Attention=Attention;In.bTakeOk=bGate;
   bool bWanted=false;for(int32 I=0;I<300&&G.Up();++I){bWanted|=G.WantsTake();const FOut O=G.Step(.05,In);if(O.Gone!=EGone::None)Out=O;}return bWanted;};
  FOut A,B,C,W2;const bool bW=Run(40,true,A);Run(10,true,B);Run(40,false,C);
  // SCEN-JN-EARLY-20261122: in week two (night 10), their attention high and the gate's yes: the held legs and the minutes, never a taking.
  Run(90,true,W2,10);
  Check(!W2.bTake&&(S47EarlyJN::Early()?W2.LostMinutes>=LostMin&&W2.Gone==EGone::Held:W2.Gone==EGone::None),
   TEXT("on a night of week two (s47.scen.EarlyJN 1) the held legs are the meeting and the minutes go with them, never a taking, whatever the gate says (0: nothing comes down then)"));
  const bool bTerms=[]{const FS47TakenTerms& T=FS47Taken::Terms(ES47Taker::Grade);return T.MinMinutes==60&&T.MaxMinutes==120&&T.bLift&&T.WakeMax==0&&!T.bHome;}();
  Check(bW&&A.bTake&&A.LostMinutes==0&&A.Gone==EGone::Taken&&!B.bTake&&B.LostMinutes>0&&!C.bTake&&C.LostMinutes>0&&MayTake(22,30,true)&&!MayTake(21,90,true)&&!MayTake(35,29,true)&&bTerms,
   TEXT("the time does not come back only on a night from 22, their attention at 30 or over and the gate's yes (the Grade taker: 60 to 120 minutes, lifted, they come to on the grade); otherwise 15 to 30 minutes"));
  // Refused after all (TakeNow's no at the last moment): the report has the held legs and the minutes, never contact.
  FS47Grade R;FIn Ir=Base(33,23.5);R.Step(.05,Ir);Ir.PlaceM=10;Ir.FigureM=10;Ir.Attention=40;Ir.bTakeOk=true;
  bool bAsked=false;for(int32 I=0;I<300&&R.Up();++I)bAsked|=R.Step(.05,Ir).bTake;
  const bool bWasTaken=(R.Got()&GotTaken)!=0;R.TakeRefused();
  const FString Rt=ReportText(33,R.Got(),Places[0],0);
  Check(bAsked&&bWasTaken&&!(R.Got()&GotTaken)&&(R.Got()&GotHeld)&&!Rt.Contains(TEXT("Contact"))&&Rt.Contains(TEXT("held where I stood"))&&FCString::Strlen(ComeToMark())>0,
   TEXT("a taking refused after all is filed as the held legs and their minutes, never as contact"));
 }
 // Never off its nights or hours, nothing with the switch's game not live, nothing while something else holds the ground.
 {
  bool bNone=true;
  for(int32 N=28;N<=42;++N)for(const double H:{21.,21.9,22.,23.,25.,26.9,27.,28.})
  {
   FS47Grade G;FIn In=Base(N,H);In.bForced=false;In.Seed=5;int32 L=0;for(int32 I=0;I<4;++I)L+=G.Step(.05,In).bLand;
   bNone&=(L>0)==(HisNight(5,N)&&H>=FMath::Max(22.,LandHour(5,N))&&H<27.);
  }
  FS47Grade Nl;FIn In1=Base(31,23.);In1.bLive=false;Nl.Step(.05,In1);
  FS47Grade Ng;FIn In2=Base(31,23.);In2.bGroundFree=false;Ng.Step(.05,In2);
  FS47Grade Ug;FIn In3=Base(31,23.);Ug.Step(.05,In3);In3.bGroundFree=false;const FOut O3=Ug.Step(.05,In3);
  // Something else begun with the player far off (HoldsM): it stands on until the player comes near, then it goes.
  FS47Grade Fg;FIn In4=Base(31,23.);Fg.Step(.05,In4);In4.bGroundFree=false;In4.PlaceM=In4.FigureM=HoldsM+100;const FOut O4=Fg.Step(.05,In4);
  const bool bFarKeeps=O4.Gone==EGone::None&&Fg.Up();In4.PlaceM=In4.FigureM=HoldsM-50;const FOut O5=Fg.Step(.05,In4);
  Check(bNone&&!Nl.Up()&&Nl.Phase()==EPhase::Off&&!Ng.Up()&&O3.Gone==EGone::Ground&&bFarKeeps&&O5.Gone==EGone::Ground,TEXT("only on its nights and hours, from its landing hour; nothing outside a live game or while something else holds the ground, and gone when something else comes with the player near (far off it stands on)"));
 }
 // The four holes: under it from the landing, found once by day or by the lamp on foot, the counter's climb once; they lie three nights.
 {
  FS47Grade G;G.LayHoles(31,FVector2D(10,20),.3);
  const bool bLie=G.HolesLie(31)&&G.HolesLie(34)&&!G.HolesLie(35)&&!G.HolesLie(30);
  const bool bDark=!G.FindHoles(32,3,false,true),bFar=!G.FindHoles(32,HolesFindM+1,true,true),bCab=!G.FindHoles(32,3,true,false);
  const bool bFound=G.FindHoles(32,3,true,true),bOnce=!G.FindHoles(32,2,true,true);
  bool bRead=false;int32 Reads=0;for(int32 I=0;I<100;++I){const bool R=G.ReadGeiger(32,.05,true,5);Reads+=R;bRead|=R;}
  const bool bNoCounter=[]{FS47Grade H;H.LayHoles(31,FVector2D(0,0),0);bool Any=false;for(int32 I=0;I<100;++I)Any|=H.ReadGeiger(32,.05,false,2)||H.ReadGeiger(32,.05,true,GeigerM+3);return !Any;}();
  Check(bLie&&bDark&&bFar&&bCab&&bFound&&bOnce&&bRead&&Reads==1&&bNoCounter&&G.HasBox(EBox::Ground)&&G.HasBox(EBox::Geiger),TEXT("the four holes lie three nights; found once on foot within 7 m by day or the lamp; the counter held over them climbs once"));
 }
 // Its own file: OUTLINE from one kind, MARKS at three kinds from two nights, never further; the report; kept across a Continue.
 {
  FS47Grade G;G.Box(EBox::Shape,31);const int32 S1=G.Stage();G.Box(EBox::Tape,31);G.Box(EBox::Ground,31);const int32 S2=G.Stage();G.Box(EBox::Geiger,32);const int32 S3=G.Stage();
  const bool bNoNew=!G.Box(EBox::Shape,33);
  const bool bFile=FileAs(GotVisorPhoto|GotSeen)==2&&FileAs(GotSeen|GotPhoto|GotBlurred)==1&&FileAs(GotHeld)==1&&FileAs(0)==0;
  FS47Grade R;R.LayHoles(31,FVector2D(-265,1010),.7);R.CallerSaid(31);FIn In=Base(31,23.);R.Step(.05,In);In.bFigureSeen=true;R.Step(.05,In);
  const bool bNotUp=!R.ReportDue(true);In.PlaceM=LeaveM+50;In.FigureM=LeaveM+50;R.Step(.05,In);
  const bool bDue=R.ReportDue(true)&&!R.ReportDue(false);R.Reported(31);const bool bDone=!R.ReportDue(true)&&R.Got()==0;
  R.Box(EBox::Shape,31);R.Box(EBox::Ground,32);R.SetPaid();
  FS47Grade L;L.Load(S47J::Read(S47J::Write(R.Save())));
  FS47Grade Mid;FIn Im=Base(31,23.);Mid.Step(.05,Im);FS47Grade Back;Back.Load(S47J::Read(S47J::Write(Mid.Save())));int32 Again=0;for(int32 I=0;I<10;++I)Again+=Back.Step(.05,Im).bLand;
  Check(S1==1&&S2==1&&S3==2&&G.Kinds()==4&&G.Nights()==3&&bNoNew&&bFile&&bNotUp&&bDue&&bDone&&L.HolesNight()==31&&L.HolesAt().Equals(FVector2D(-265,1010))&&FMath::IsNearlyEqual(L.HolesTurn(),.7)&&L.HasBox(EBox::Shape)&&L.HasBox(EBox::Ground)
   &&!L.HasBox(EBox::Tape)&&L.Nights()==2&&L.Paid()&&!L.CallerDue(31)&&L.CallerDue(32)&&L.Sightings()==1&&Again==0,
   TEXT("its file: OUTLINE, MARKS at three kinds from two nights and no further; the report is due at SARO once it has gone, complete only with the visor on film; all of it kept across a Continue, and one standing at the save does not come back that night"));
 }
 // The words: when, where and what was there to see, hear or measure; never what it is, never the account it comes from.
 {
  const TArray<FString> W=Words();
  bool bPlain=true;for(const FString& T:W)bPlain&=Plain(T)&&!T.IsEmpty();
  const FString Bad=S47Dossier::LintWords(W);
  Check(bPlain&&Bad.IsEmpty()&&SeenRecord(Places[1],TEXT("23:10"),1).Contains(TEXT("north of the station"))&&!HolesRecord(Places[0],TEXT("09:00"),true).Contains(TEXT("lamp")),TEXT("the records say when, where and what was there, and name nothing")+(Bad.IsEmpty()?FString():TEXT(": ")+Bad.Left(300)));
 }
 return OK;
}
