#include "S47Happenings.h"
#include "S47HappeningsInternal.h"

DEFINE_LOG_CATEGORY(LogS47Happen);

namespace S47Hap
{
 bool Exists(const TCHAR* Path){return Path&&*Path&&FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path)));}
 const TCHAR* Either(const TCHAR* Own,const TCHAR* StandIn){return Exists(Own)?Own:Exists(StandIn)?StandIn:nullptr;}
 double HourOf(double Clock){return FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;}
 // Due: from its hour until it is gone, and never after six. Stale: in the night's own hours, an hour past its time.
 bool DueAt(double H,double From,double Until){return H>=From&&H<FMath::Min(30.,Until);}
 const TCHAR* SpineLeadId(int32 Night)
 {
  if(!S47Tension::NightSpineOn())return nullptr;
  return Night==6?TEXT("landing"):Night==7?TEXT("road_glimpse"):nullptr;
 }
 bool StaleAt(double H,double From){return H>=19&&H<29.5&&H>=From+1.;}
 FString ClockText(double Clock){const int32 S=int32(FMath::Fmod(FMath::Max(0.,Clock),86400.));return FString::Printf(TEXT("%02d:%02d"),S/3600,(S/60)%60);}
 FString Compass(double Az)
 {
  static const TCHAR* const Names[]={TEXT("north"),TEXT("north-east"),TEXT("east"),TEXT("south-east"),TEXT("south"),TEXT("south-west"),TEXT("west"),TEXT("north-west")};
  return Names[int32(FMath::FloorToDouble((FMath::Fmod(Az+360.,360.)+22.5)/45.))%8];
 }
 uint32 SaltOf(const FString& Id){return FCrc::StrCrc32(*Id);}
 double LeadSit(double SaroM){return FMath::Clamp(90.+FMath::Max(0.,SaroM)/10.,180.,360.);}
 // Sitting, it goes as the player comes up to it: far off before midnight (a light out there, nothing more), nearer only later.
 double LeadSitGone(ES47Allowed Tier){return Tier==ES47Allowed::Full?120.:Tier==ES47Allowed::Glimpse?200.:300.;}
 // Out near its place (not sitting in the station), the player need not wait for its drawn hour: its own hours still hold (the rhythm).
 bool LeadEarly(double AwayM,bool bInSaro,double HourOfNight){return !bInSaro&&HourOfNight>=19&&AwayM>=0&&AwayM<=LeadEarlyM;}
 // Too near its place: put out along the line from the player through it, past the least distance its kind keeps. Still out by that
 // place and never on top of the player, instead of drawn somewhere else (as it was: the slip then pointed at nothing).
 FVector2D LeadOut(const FVector2D& Player,const FVector2D& Place,const FVector2D& Saro,double MinM,double Way)
 {
  const FVector2D To=Place-Player;const double D=To.Size();
  if(D>=MinM)return Place;
  // LEAD-FIX-20261110: out along SARO's own line through the place, past it, to the first point the least distance and fifty metres
  // from the player: the bearing the slip printed then still holds (moved sideways from the player it could fall outside the slip's
  // ±N, and so could the ring's logged bearing). The slip says which way, not how far. Way -1: on the same line, back toward SARO.
  const FVector2D Ray=(Place-Saro).GetSafeNormal();
  if(!Ray.IsNearlyZero()){const double Along=FVector2D::DotProduct(To,Ray),R=MinM+50.;return Place+Ray*(-Along+Way*FMath::Sqrt(FMath::Max(0.,Along*Along-(D*D-R*R))));}
  FVector2D Dir=D>1.?To/D:FVector2D(1,0);
  return Player+Dir*(MinM+50.);
 }
 // LEAD-FIX-20261110: hours of the night since the clock last counted, while a pointed landing sits and holds a draw back (none at
 // the first count; a minute of the night at most at once, so a skip or a sleep is not counted as held).
 double SitHold(double LastClock,double ClockNow){return LastClock<0?0.:FMath::Clamp(ClockNow-LastClock,0.,60.)/3600.;}
 // What does not hold the ground: lasting things out on the land, the clock, a word on the radio.
 bool Background(const FString& Id)
 {
  static const TCHAR* const L[]={TEXT("clock_ahead"),TEXT("cattle_ring"),TEXT("stranded_rv"),TEXT("carcass"),TEXT("house_lit"),TEXT("cinema_film"),TEXT("missing_person"),TEXT("truck_tracks"),TEXT("hood_warm"),TEXT("am_caller"),
   TEXT("cairn_stones"),TEXT("trough_birds")}; // (NIGHT31-PLACES-20261114: the marks left out there)
  for(const TCHAR* X:L)if(Id==X)return true;
  return false;
 }
 // The site each lasting one leaves behind it.
 const TCHAR* SiteKindOf(const FString& Id)
 {
  return Id==TEXT("cattle_ring")?TEXT("cattle"):Id==TEXT("stranded_rv")?TEXT("rv"):Id==TEXT("carcass")?TEXT("carcass"):Id==TEXT("house_lit")?TEXT("houselit")
   :Id==TEXT("cinema_film")?TEXT("cinema"):Id==TEXT("missing_person")?TEXT("missing"):Id==TEXT("truck_tracks")?TEXT("tracks")
   :Id==TEXT("cairn_stones")?TEXT("cairnring"):Id==TEXT("trough_birds")?TEXT("deadbirds"):TEXT("");
 }
 // HIVE-NEXT-20261203: a landing sets down on the fresh marks only with this much clear round them
 double Bearing(double Az)
 {
  int32 D=FMath::RoundToInt(FMath::Fmod(FMath::Fmod(Az,360.)+360.,360.))%360;
  if(FString::FromInt(D).Contains(TEXT("47")))D=(D+1)%360;
  return double(D);
 }
 // FIX10-9 (→ M3): the figure on the rise seen from inside SARO: its way as the record says it, with the bearing from the station, so
 // that the line on the map and the words agree ("east-southeast, about 110 degrees from SARO").
 FString PaneWay(const FString& Way,double Az){return FString::Printf(TEXT("%s, about %.0f degrees from SARO"),*Way,Bearing(Az));}
 // ANYWHERE-20261108: what a landing asks of the shared place list: open ground or a dry wash, never in town, at SARO, indoors, on
 // the array or where people live; nearer as the weeks go (NearK). One need for the dusk lead (DrawLead) and the landing itself.
 FS47PlaceNeed LandingNeed(double NearK,bool bForced)
 {
  FS47PlaceNeed N;N.Kind=TEXT("landing");
  N.Any=ES47PlaceTrait(Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Wash));
  N.Not=ES47PlaceTrait(Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::Indoors)|Bit(ES47PlaceTrait::Array)|Bit(ES47PlaceTrait::People));
  N.MinM=bForced?250.:FMath::Max(180.,350.*NearK);N.MaxM=FMath::Max(900.,2800.*NearK);N.FarShare=.3f*float(NearK);
  return N;
 }
 // One generation of calls a session (FS47Happenings::HeardHook): a call heard after a Continue or a new game is let go.
 uint32 NextCallGen(){static uint32 Gen=0;return ++Gen;}
bool WholeWord(const FString& L,const TCHAR* W)
{
 const int32 N=FCString::Strlen(W);
 for(int32 At=L.Find(W,ESearchCase::CaseSensitive);At!=INDEX_NONE;At=L.Find(W,ESearchCase::CaseSensitive,ESearchDir::FromStart,At+1))
 {
  const bool bBefore=At>0&&FChar::IsAlpha(L[At-1]),bAfter=At+N<L.Len()&&FChar::IsAlpha(L[At+N]);
  if(!bBefore&&!bAfter)return true;
 }
 return false;
}
bool Clean(const FString& Text)
{
 const FString L=Text.ToLower();
 for(const TCHAR* W:FarSide)if(L.Contains(W))return false;
 for(const TCHAR* W:NotSaid)if(WholeWord(L,W))return false;
 return true;
}
// What may carry on after a Continue: it stands where it stood and needs nothing else of the world. The rest can be drawn again.
bool Resumable(const FString& Id,const FString& Variant)
{
 return Id==TEXT("landing")||Id==TEXT("horizon_figure")||Id==TEXT("dust_devil")||Id==TEXT("room6_tv")||Id==TEXT("phone_empty")||(Id==TEXT("humor")&&Variant!=TEXT("crossing"));
}
// M1-REACH-20261121: the keys that are night records only with s47.m1.Reach.
bool ReachKey(const TCHAR* K){return FCString::Strncmp(K,TEXT("humor_"),6)==0||FCString::Strncmp(K,TEXT("am_caller_"),10)==0;}
bool Concluding(const FString& Text){const FString L=Text.ToLower();for(const TCHAR* W:Concludes)if(L.Contains(W))return true;return false;}
 FPiece ShadePiece(const TCHAR* Path){return {Path,FVector::ZeroVector,FVector(1),0,0,0,S47RoadGlimpse::IsOldShade(Path)?OldShadePaint:0u,0,false};}
 // Seven head standing close in a ring, every one facing -z (the herd's own way round: S47Herd, yaw 0 faces -z).
 TArray<FPiece> CattleParts()
 {
  TArray<FPiece> Out;
  for(int32 I=0;I<7;++I)
  {
   const double A=I*2.*UE_DOUBLE_PI/7.+.3,R=4.6+.5*FMath::Sin(I*2.3);
   const FVector C(FMath::Cos(A)*R,0,FMath::Sin(A)*R);
   const double Lean=.05*FMath::Sin(I*1.7);
   Out.Add({CowBody,C,FVector(1),Lean,0,0,0,0,true});
   Out.Add({CowHead,C+S47Herd::NECK,FVector(1),Lean,.07,0,0,0,true});
  }
  return Out;
 }
 // Scorched ground about nine yards across, four marks pressed into it, dead beetles and a lizard inside, and the brush burnt brown.
 TArray<FPiece> RingParts()
 {
  // Seen 8 November: a pale inner disc read as a white platform and the brush as traffic cones. Ground tones, and brush as low clumps.
  const uint32 Burnt=0x15110e,Ash=0x332f2b,Pale=0x6a604f,Bug=0x16140f,Dry=0x3a2e22;
  TArray<FPiece> Out={
   {Cyl,FVector(0,.012,0),FVector(8.6,.02,8.6),0,0,0,Burnt,0,true},
   {Cyl,FVector(0,.018,0),FVector(6.4,.02,6.4),0,0,0,Pale,0,true},
   {Cyl,FVector(.3,.022,-.2),FVector(2.2,.015,2.2),0,0,0,Ash,0,false},
  };
  const FVector Feet[4]={FVector(-2.1,0,-1.8),FVector(2.1,0,-1.9),FVector(2.2,0,2.0),FVector(-2.0,0,2.1)};
  for(int32 I=0;I<4;++I)Out.Add({Cube,Feet[I]+FVector(0,.02,0),FVector(.55,.03,.75),.15*I,0,0,Burnt,0,true});
  for(int32 I=0;I<9;++I){const double A=I*.83+.4,R=.9+(I%4)*.55;Out.Add({Ball,FVector(FMath::Cos(A)*R,.03,FMath::Sin(A)*R),FVector(.045,.025,.06),A,0,0,Bug,0,false});}
  Out.Add({Cube,FVector(1.3,.03,.6),FVector(.05,.03,.22),.7,0,0,Bug,0,false});
  for(int32 I=0;I<6;++I){const double A=I*1.05+.2,R=3.3+(I%2)*.4;Out.Add({Ball,FVector(FMath::Cos(A)*R,.12,FMath::Sin(A)*R),FVector(.8,.3,.7),A,0,0,Dry,0,false});}
  return Out;
 }
 // An old camper from basic shapes until Tom's model is in: cream with a brown stripe, its windows lit from inside.
 TArray<FPiece> RvParts()
 {
  const uint32 Cream=0xd8ccb0,Brown=0x6a4a2e,Dark=0x1c1a18,Lit=0xffd59a,Chrome=0x9a9890;
  return {
   {Cube,FVector(0,1.75,.4),FVector(2.4,2.5,6.2),0,0,0,Cream,0,true},
   {Cube,FVector(0,1.05,-3.25),FVector(2.3,1.5,1.5),0,0,0,Cream,0,true},
   {Cube,FVector(0,.95,-3.95),FVector(2.2,.55,.12),0,0,0,Chrome,0,false},
   {Cube,FVector(0,1.65,-3.62),FVector(2.0,.6,.6),0,-.5,0,Dark,0,false},
   {Cube,FVector(0,1.45,.4),FVector(2.42,.22,6.22),0,0,0,Brown,0,false},
   {Cube,FVector(1.21,2.15,-.9),FVector(.02,.55,1.1),0,0,0,Lit,3.5f,false},
   {Cube,FVector(1.21,2.15,1.6),FVector(.02,.55,1.0),0,0,0,Lit,3.5f,false},
   {Cube,FVector(-1.21,2.15,.2),FVector(.02,.55,1.6),0,0,0,Lit,3.5f,false},
   {Cube,FVector(1.215,1.4,.45),FVector(.02,1.8,.7),0,0,0,Brown,0,true},
   {Cube,FVector(1.22,1.95,.45),FVector(.02,.35,.4),0,0,0,Lit,2.5f,false},
   {Cyl,FVector(1.0,.42,-2.9),FVector(.84,.3,.84),0,0,UE_DOUBLE_PI/2,Dark,0,false},
   {Cyl,FVector(-1.0,.42,-2.9),FVector(.84,.3,.84),0,0,UE_DOUBLE_PI/2,Dark,0,false},
   {Cyl,FVector(1.0,.42,2.1),FVector(.84,.3,.84),0,0,UE_DOUBLE_PI/2,Dark,0,false},
   {Cyl,FVector(-1.0,.42,2.1),FVector(.84,.3,.84),0,0,UE_DOUBLE_PI/2,Dark,0,false},
  };
 }
 // A small gray man in a short-sleeved shirt and a hat, from basic shapes until Tom's Zet is in.
 TArray<FPiece> ZetParts()
 {
  const uint32 Grey=0x8c938d,Shirt=0xc8743a,Trousers=0x3a3d44,Black=0x050505,Straw=0xc9b27a;
  return {
   {Cyl,FVector(-.09,.3,0),FVector(.1,.6,.1),0,0,0,Trousers,0,true},
   {Cyl,FVector(.09,.3,0),FVector(.1,.6,.1),0,0,0,Trousers,0,true},
   {Cube,FVector(0,.78,0),FVector(.36,.38,.22),0,0,0,Shirt,0,true},
   {Cyl,FVector(-.24,.74,0),FVector(.07,.42,.07),0,0,.15,Grey,0,false},
   {Cyl,FVector(.24,.74,0),FVector(.07,.42,.07),0,0,-.15,Grey,0,false},
   {Ball,FVector(0,1.14,0),FVector(.34,.42,.34),0,0,0,Grey,0,true},
   {Ball,FVector(-.075,1.16,.15),FVector(.09,.05,.04),0,0,-.3,Black,0,false},
   {Ball,FVector(.075,1.16,.15),FVector(.09,.05,.04),0,0,.3,Black,0,false},
   {Cyl,FVector(0,1.36,0),FVector(.44,.02,.44),0,0,0,Straw,0,false},
   {Cyl,FVector(0,1.42,0),FVector(.26,.12,.26),0,0,0,Straw,0,false},
  };
 }
 TArray<FPiece> HandsetParts()
 {
  const uint32 Wood=0x5b4733,Black=0x101010;
  return {
   {Cube,FVector(0,.75,0),FVector(.12,1.5,.12),0,0,0,Wood,0,true},
   {Cube,FVector(.1,1.42,0),FVector(.04,.02,.02),0,0,0,Black,0,false},
   {Cube,FVector(.13,1.2,0),FVector(.012,.4,.012),0,0,0,Black,0,false},
   {Cube,FVector(.13,.98,0),FVector(.06,.11,.035),0,0,0,Black,0,true},
  };
 }
 // Unease (URO.md): what a few of them need drawn. Basic shapes; nothing here is a reward or a thing to use.
 TArray<FPiece> ChairParts()
 {
  const uint32 Wood=0x4a3a2a;
  TArray<FPiece> Out={{Cube,FVector(0,.45,0),FVector(.44,.04,.42),0,0,0,Wood,0,false},{Cube,FVector(0,.72,.2),FVector(.44,.5,.04),0,-.08,0,Wood,0,false}};
  for(const FVector2D L:{FVector2D(-.19,-.18),FVector2D(.19,-.18),FVector2D(-.19,.18),FVector2D(.19,.18)})Out.Add({Cube,FVector(L.X,.22,L.Y),FVector(.035,.44,.035),0,0,0,Wood,0,false});
  return Out;
 }
 TArray<FPiece> StareParts()
 {
  TArray<FPiece> Out;
  const FVector At[4]={FVector(-3.2,0,.4),FVector(-.9,0,-.6),FVector(1.6,0,.3),FVector(3.8,0,-.4)};
  for(const FVector& C:At){Out.Add({CowBody,C,FVector(1),0,0,0,0,0,false});Out.Add({CowHead,C+S47Herd::NECK,FVector(1),0,.08,0,0,0,false});}
  return Out;
 }
 // A coyote on its side in the lane.
 TArray<FPiece> CarcassParts()
 {
  const uint32 Fur=0x6b5a44,Dark=0x2a231c;
  return {{Ball,FVector(0,.16,0),FVector(.34,.3,.95),0,0,1.4,Fur,0,false},{Ball,FVector(0,.14,-.58),FVector(.22,.2,.3),0,0,1.2,Fur,0,false},
   {Cone,FVector(.05,.2,-.72),FVector(.06,.12,.06),0,0,0,Dark,0,false},{Cube,FVector(.1,.08,.62),FVector(.07,.07,.45),0,.3,0,Fur,0,false},
   {Cube,FVector(.22,.06,.15),FVector(.05,.05,.42),0,0,.9,Dark,0,false},{Cube,FVector(.22,.06,-.25),FVector(.05,.05,.4),0,0,.9,Dark,0,false}};
 }
 // SCEN-CATTLEGUARD-20261121: two coyotes at a run, one behind the other (forward +z), and a fence post with a pale strand caught low
 // on its wire.
 TArray<FPiece> CoyoteParts()
 {
  const uint32 Fur=0x7a6a52,Dark=0x2a231c;
  TArray<FPiece> Out;
  for(const FVector O:{FVector(0,0,0),FVector(-.9,0,-2.4)})
  {
   Out.Add({Ball,O+FVector(0,.5,0),FVector(.26,.26,.62),0,-.05,0,Fur,0,false});
   Out.Add({Ball,O+FVector(0,.62,.52),FVector(.16,.15,.2),0,.1,0,Fur,0,false});
   Out.Add({Cone,O+FVector(0,.6,.72),FVector(.06,.14,.06),0,UE_DOUBLE_PI/2,0,Dark,0,false});
   Out.Add({Cube,O+FVector(0,.52,-.62),FVector(.07,.07,.4),0,-.5,0,Fur,0,false});
   for(const FVector2D L:{FVector2D(-.1,.3),FVector2D(.1,.36),FVector2D(-.1,-.32),FVector2D(.1,-.26)})Out.Add({Cube,O+FVector(L.X,.22,L.Y),FVector(.05,.44,.05),0,L.Y>0?.5:-.5,0,Dark,0,false});
  }
  return Out;
 }
 TArray<FPiece> StrandParts()
 {
  return {{Cube,FVector(0,.6,0),FVector(.1,1.2,.1),0,0,0,0x5b4a36,0,false},{Cube,FVector(0,.32,.9),FVector(.012,.012,1.8),0,0,0,0x4a4a4a,0,false},{Cube,FVector(0,.8,.9),FVector(.012,.012,1.8),0,0,0,0x4a4a4a,0,false},
   {Cube,FVector(.02,.3,.55),FVector(.02,.16,.32),0,.4,.2,0xe9e6dc,1.5f,false}};
 }
 // SCEN-SCHOOLYARD-20261121: the schoolyard's own drawn things. Chalk on the asphalt: four figures holding hands, the heads too big with two dark
 // ovals for eyes, a swing drawn beside them with nobody in it, a sun. Flat on the ground (the pieces .008 m thick, a faint glow so that the chalk
 // reads in the yard lamp's light); local +z toward the viewer.
 TArray<FPiece> YardChalkParts()
 {
  const uint32 White=0xe9e6d8,Yellow=0xe3cf74,Dark=0x161616;
  TArray<FPiece> Out;
  const auto Line=[&Out](double X,double Z,double W,double D,uint32 C,double Yaw=0.){Out.Add({Cube,FVector(X,.006,Z),FVector(W,.008,D),Yaw,0,0,C,.12f,false});};
  for(int32 I=0;I<4;++I)
  {
   const double X=-1.5+I*1.;
   Out.Add({Ball,FVector(X,.006,-.5),FVector(.42,.008,.34),0,0,0,White,.12f,false});            // the head, too big
   for(const double Sx:{-1.,1.})Out.Add({Ball,FVector(X+Sx*.09,.0075,-.5),FVector(.09,.009,.07),0,0,0,Dark,0,false}); // two dark ovals
   Line(X,-.04,.05,.6,White);                                                                      // the body
   Line(X-.1,.38,.05,.42,White,.3);Line(X+.1,.38,.05,.42,White,-.3);                              // the legs
   if(I<3)Line(X+.5,-.2,1.,.05,White);                                                             // holding hands
  }
  Line(3.2,-.7,1.25,.05,Yellow);Line(2.6,0,.05,1.4,Yellow);Line(3.8,0,.05,1.4,Yellow);          // the swing drawn: the bar and the frame
  Line(3.05,0,.03,.9,White);Line(3.35,0,.03,.9,White);Line(3.2,.5,.4,.06,Yellow);               // its ropes and its seat, empty
  Out.Add({Ball,FVector(-3.3,.006,-.3),FVector(.5,.008,.5),0,0,0,Yellow,.12f,false});           // a sun
  for(int32 I=0;I<4;++I)Line(-3.3,-.3,.9,.04,Yellow,I*UE_DOUBLE_PI/4.);
  return Out;
 }
 // Small bare prints in sand: a sole and four long toes, in a ring round the middle, going in (FS47SchoolYard::PrintAt).
 TArray<FPiece> YardPrintParts()
 {
  const uint32 Sand=0x4d4232;
  TArray<FPiece> Out;
  for(int32 I=0;I<FS47SchoolYard::PrintCount;++I)
  {
   double Yaw=0;const FVector2D A=FS47SchoolYard::PrintAt(I,&Yaw);
   const FVector2D Fwd(FMath::Sin(Yaw),FMath::Cos(Yaw)),Side(Fwd.Y,-Fwd.X);
   Out.Add({Ball,FVector(A.X,.004,A.Y),FVector(.075,.012,.17),Yaw,0,0,Sand,0,false});
   for(int32 K=0;K<4;++K){const FVector2D T=A+Fwd*.15+Side*((K-1.5)*.032);Out.Add({Ball,FVector(T.X,.004,T.Y),FVector(.02,.012,.07),Yaw,0,0,Sand,0,false});}
  }
  return Out;
 }
 // The seat in the middle of the three, hung from the top bar: the foot is the bar (2.47 m up), the chains and the seat below it.
 TArray<FPiece> YardSwingParts()
 {
  const uint32 Galv=0x9a9d99,Rubber=0x2a2a2a;
  return {{Cube,FVector(0,-.995,-.2),FVector(.03,1.85,.03),0,0,0,Galv,0,false},{Cube,FVector(0,-.995,.2),FVector(.03,1.85,.03),0,0,0,Galv,0,false},
   {Cube,FVector(0,-1.97,0),FVector(.5,.05,.22),0,0,0,Rubber,0,false}};
 }
 // The school bell: the foot is where it hangs from the post's arm; the bell, its lip, its clapper.
 TArray<FPiece> YardBellParts()
 {
  const uint32 Brass=0x9a7b3a,Iron=0x2a2a28;
  return {{Cube,FVector(0,.06,0),FVector(.03,.12,.03),0,0,0,Iron,0,false},{Ball,FVector(0,-.06,0),FVector(.3,.2,.3),0,0,0,Brass,0,false},
   {Cyl,FVector(0,-.2,0),FVector(.3,.26,.3),0,0,0,Brass,0,false},{Cyl,FVector(0,-.34,0),FVector(.35,.03,.35),0,0,0,Brass,0,false},{Ball,FVector(0,-.38,0),FVector(.07),0,0,0,Iron,0,false}};
 }
 // The bell's post, at the school's steps: the foot is the ground, the arm out to the bell.
 TArray<FPiece> YardBellPostParts()
 {
  const uint32 Wood=0x5a4a3a;
  return {{Cube,FVector(0,1.15,0),FVector(.1,2.3,.1),0,0,0,Wood,0,false},{Cube,FVector(.25,2.2,0),FVector(.6,.07,.07),0,0,0,Wood,0,false}};
 }
 // The yard lamp: a pole with a cobra head, a hot bulb in it (the light itself is the prop's lamp).
 TArray<FPiece> YardLampParts()
 {
  const uint32 Pole=0x2d2f2d,Head=0x3a3a3a;
  return {{Cyl,FVector(0,2.3,0),FVector(.1,4.6,.1),0,0,0,Pole,0,false},{Cube,FVector(.45,4.55,0),FVector(.9,.06,.06),0,0,0,Pole,0,false},
   {Cube,FVector(.9,4.5,0),FVector(.4,.08,.24),0,0,0,Head,0,false},{Cube,FVector(.9,4.45,0),FVector(.3,.02,.18),0,0,0,0xffd9a0,6.f,false}};
 }
 // A lit window far off: warm glass in a dark frame.
 TArray<FPiece> WindowParts()
 {
  return {{Cube,FVector(0,0,0),FVector(1.1,.9,.05),0,0,0,0xffc27a,9.f,false},{Cube,FVector(0,0,-.03),FVector(1.25,1.05,.04),0,0,0,0x1a1612,0,false}};
 }
 // The rest of the 31: what a few of them need drawn.
 TArray<FPiece> PhoneParts(){return {{Cube,FVector(0,0,0),FVector(.22,.3,.12),0,0,0,0x2b2b2b,0,true},{Cube,FVector(0,.05,.07),FVector(.06,.2,.05),0,0,0,0x101010,0,true}};}
 // A cow on her side in a ring of flattened grass.
 TArray<FPiece> DeadCowParts()
 {
  return {{Cyl,FVector(0,.01,0),FVector(7,.02,7),0,0,0,0x4f4535,0,false},{CowBody,FVector(0,.42,0),FVector(1),0,0,1.5,0,0,true},{CowHead,FVector(0,.42,0)+FVector(0,-.3,-.74),FVector(1),0,0,1.5,0,0,true}};
 }
 TArray<FPiece> RabbitParts()
 {
  TArray<FPiece> Out;
  const uint32 Coat=0x6e604c,Pale=0xcfc6b4,Ear=0x5a4c3c;
  const FVector Where[Hares]={FVector(0,0,0),FVector(-1.4,0,-2.7),FVector(1.2,0,-4.6)};
  for(int32 H=0;H<Hares;++H)
  {
   const FVector O=Where[H];
   Out.Add({Ball,O+FVector(0,.2,.02),FVector(.19,.2,.44),0,-.12,0,Coat,0,false});      // body
   Out.Add({Ball,O+FVector(0,.18,-.13),FVector(.23,.22,.25),0,0,0,Coat,0,false});      // haunch
   Out.Add({Ball,O+FVector(0,.29,.25),FVector(.11,.12,.16),0,.15,0,Coat,0,false});     // head
   Out.Add({Cube,O+FVector(-.03,.38,.18),FVector(.025,.05,.2),0,.55,0,Ear,0,false});   // ears, laid back as it runs
   Out.Add({Cube,O+FVector(.03,.38,.18),FVector(.025,.05,.2),0,.55,0,Ear,0,false});
   Out.Add({Ball,O+FVector(0,.25,-.27),FVector(.08),0,0,0,Pale,0,false});              // the scut
   Out.Add({Ball,O+FVector(0,.1,.17),FVector(.06,.12,.06),0,0,0,Ear,0,false});         // the forelegs tucked
  }
  return Out;
 }
 // Pure: hare H's height off the ground (m) and its body's tilt at Age, and whether it came down between Prev and Age.
 double HarePhase(double Age,int32 H){return FMath::Max(0.,Age)*HareRate+H*.37;}
 double HareHop(double Age,int32 H){const double F=FMath::Frac(HarePhase(Age,H));return HareLift*FMath::Sin(UE_DOUBLE_PI*F);}
 double HareTilt(double Age,int32 H){const double F=FMath::Frac(HarePhase(Age,H));return .3*FMath::Cos(UE_DOUBLE_PI*F);}
 bool HareLanded(double Prev,double Age,int32 H){return Age>Prev&&Prev>=0&&FMath::FloorToDouble(HarePhase(Prev,H))!=FMath::FloorToDouble(HarePhase(Age,H));}
 FDevilPuff DevilPuff(int32 I,double Turn)
 {
  const double Y=1.6+I*2.9,R=1.1+I*.75;
  return {FVector(FMath::Sin(Turn*.35+I*1.1)*(.25+.18*I),Y,FMath::Cos(Turn*.31+I*1.1)*(.25+.18*I)),R,2.2+.35*I};
 }
 TArray<FPiece> DevilParts(){return {};}
 // NIAGARA-PASS-20261116: the props that are a figure's body (the shade's stand-in and the glimpse bodies), the ones a rift is for.
 bool IsFigureBody(const FString& Kind){return Kind==TEXT("shade")||Kind.StartsWith(TEXT("glimpse_"));}
 // The nests: three of RingParts' brush clumps (I = 0, 2, 4 there), at the foot of each, in three's metres from the ring's foot.
 FVector EmberNest(int32 I)
 {
  const int32 K=FMath::Clamp(I,0,EmberNests-1)*2;const double A=K*1.05+.2,R=3.3+(K%2)*.4;
  return FVector(FMath::Cos(A)*R,.02,FMath::Sin(A)*R);
 }
 TArray<FPiece> EmberParts()
 {
  TArray<FPiece> Out;
  for(int32 N=0;N<EmberNests;++N)for(int32 I=0;I<7;++I)
  {
   const double A=I*2.4+N*1.3,R=.12+.09*(I%4);
   const uint32 Col=I%3==0?EmberBright:I%3==1?EmberWarm:EmberDull;
   Out.Add({Ball,EmberNest(N)+FVector(FMath::Cos(A)*R,.012*(I%2),FMath::Sin(A)*R),FVector(.05+.02*(I%3),.022,.035+.025*((I+N)%3)),A,0,0,Col,I%3==0?9.f:I%3==1?5.f:2.5f,false});
  }
  // A few strays on the burnt band, dull, as brush that went out.
  for(int32 I=0;I<6;++I){const double A=I*1.07+.75,R=3.55+.25*(I%3);Out.Add({Ball,FVector(FMath::Cos(A)*R,.015,FMath::Sin(A)*R),FVector(.04,.018,.03),A,0,0,I%2?EmberDull:EmberWarm,I%2?2.5f:5.f,false});}
  return Out;
 }
 // How hot the coals are, seconds after it came down: glowing the first twenty minutes, fading over the hours after, gone by seven.
 double EmberHeat(double AfterS)
 {
  if(!FMath::IsFinite(AfterS)||AfterS<0)return 0;
  const double H=AfterS/3600.;
  if(H<1./3)return 1;
  const double K=FMath::Exp(-(H-1./3)/1.8);
  return H>=7?0.:FMath::Max(0.,K-.03*(H/7.));
 }
 // Smoke the first half hour, thinning to nothing by three hours.
 double SmokeOf(double AfterS)
 {
  if(!FMath::IsFinite(AfterS)||AfterS<0)return 0;
  const double H=AfterS/3600.;
  return H<.5?1.:H>=3?0.:FMath::Square(1.-(H-.5)/2.5);
 }
 FWisp Wisp(int32 I,int32 J,double T,double Smoke)
 {
  const double Period=5.5+.9*I;
  const double Ph=FMath::Frac(T/Period+double(J)/WispPuffs+.37*I);
  const double Lean=.9*Ph*Ph,Wob=.07*FMath::Sin(T*1.3+I*2.1+J);
  const FVector At=EmberNest(I)+FVector(Lean+Wob,.25+2.4*Ph,.35*Lean-Wob*.5);
  const double Ext=FMath::Clamp(Smoke,0.,1.)*2.2*FMath::Pow(FMath::Sin(UE_DOUBLE_PI*Ph),1.5)*(1.-.5*Ph);
  return {At,.12+.32*Ph,.22+.35*Ph,float(Ext)};
 }
 // D45-20261110 (Tom, d45: "the Geiger counter needs a more real Geiger sound"). A Geiger-Muller counter: every count is one sharp
 // tick, the tube's pulse of a few microseconds made into a click by the counter's little speaker, and the counts come when they come
 // (a Poisson process: no beat, bunched and then gaps), the odd one at background, a rattle over burnt ground, a hiss where it pegs.
 // Counts a second at a dose: under one at background, a few as the dial comes up, about two hundred pegged, more in the middle.
 double GeigerCps(float Dose)
 {
  return S47Geiger::Cps(Dose); // GEIGER-USE-20261114: one curve for the sound, the dial and the notebook's counts
 }
 // How many counts fall in a step that expects Lambda of them (U: a uniform draw in [0,1)). Each count of a Poisson process, whatever
 // the rate is, is as likely at any moment as at any other: so many in the step, each at a uniform time within it.
 int32 PoissonCount(double Lambda,TFunctionRef<double()> U)
 {
  if(!(Lambda>0))return 0;
  if(Lambda<30)
  {
   const double L=FMath::Exp(-Lambda);int32 K=0;double Pr=1;
   do{++K;Pr*=U();}while(Pr>L&&K<200);
   return K-1;
  }
  const double U1=FMath::Max(1e-12,U()),U2=U();
  const double G=FMath::Sqrt(-2.*FMath::Loge(U1))*FMath::Cos(2.*UE_DOUBLE_PI*U2);
  return FMath::Max(0,FMath::RoundToInt(Lambda+FMath::Sqrt(Lambda)*G));
 }
 // A count played on the effects bus as the old beep was (US47Audio::Beep), past the tape's microphone (US47Audio::Tap): two hundred
 // a second would fill a tape's list of what it heard and leave no room for what it was there for.
 void GmPlay(US47Audio* A,const FString& Key,float Gain,float Rate,double When)
 {
  if(!A||!A->Ctx.IsValid()||!A->SfxBus.IsValid())return;
  const TSharedPtr<FS47AudioBuffer> B=A->Buf.FindRef(Key);
  if(!B.IsValid())return;
  FS47AudioContext::FBatch Batch(*A->Ctx);
  const TSharedRef<FS47BufferSourceNode> Src=A->Ctx->CreateBufferSource();Src->Buffer=B;Src->PlaybackRate.SetValue(Rate);
  const TSharedRef<FS47GainNode> G=A->Ctx->CreateGain();G->Gain.SetValue(Gain);
  Src->Connect(G);G->Connect(A->SfxBus);Src->Start(A->Ctx->CurrentTime()+FMath::Max(0.,When));
 }
 // One count into S from sample From (wrapping round the end when bWrap, for a loop): the tube's pulse, a quarter of a millisecond,
 // then the speaker's cone ringing high for a moment and the case under it a little lower. Thirty milliseconds, nearly all of it in
 // the first two: a tick, not a tone.
 void GmCount(TArray<float>& S,int32 From,float Hz,FRandomStream& Rng,double Amp,bool bWrap)
 {
  if(S.IsEmpty())return;
  const double F1=Rng.FRandRange(3400.f,4600.f),F2=Rng.FRandRange(1300.f,1900.f),F3=FMath::Min(double(Rng.FRandRange(7000.f,8500.f)),.4*Hz);
  const int32 Len=int32(Hz*.03);double Hp=0,Prev=0;
  for(int32 I=0;I<Len;++I)
  {
   int32 Into=From+I;
   if(Into>=S.Num()){if(!bWrap)break;Into%=S.Num();}
   const double T=I/double(Hz);
   const double Pulse=T<.00025?1.-T/.00025:0.;
   const double V=Pulse*.9+FMath::Sin(2*UE_DOUBLE_PI*F1*T)*FMath::Exp(-T*1400.)*.55+FMath::Sin(2*UE_DOUBLE_PI*F2*T)*FMath::Exp(-T*450.)*.25
    +FMath::Sin(2*UE_DOUBLE_PI*F3*T)*FMath::Exp(-T*3000.)*.2+Rng.FRandRange(-1.f,1.f)*FMath::Exp(-T*4000.)*.3;
   // A speaker that small moves no air at DC: the pulse's own step is taken out.
   Hp=.995*(Hp+V-Prev);Prev=V;
   S[Into]+=float(Hp*Amp);
  }
 }
 // Small bare prints in a ring round the truck, stopping.
 TArray<FPiece> TrackParts()
 {
  TArray<FPiece> Out;
  for(int32 I=0;I<22;++I){const double A=I*2.*UE_DOUBLE_PI/26.,R=3.7+(I%2)*.25;Out.Add({Ball,FVector(FMath::Cos(A)*R,.015,FMath::Sin(A)*R),FVector(.11,.02,.24),-A,0,0,0x2a241c,0,false});}
  return Out;
 }
 // GLIMPSE-ROAD-20261109: what crossed the road far ahead leaves prints going off the far shoulder into the brush, along +z from the
 // edge: the tall one's long and narrow, a long stride apart; the low one's small and round, in fours, close together.
 TArray<FPiece> RoadTrackParts(bool bLow)
 {
  TArray<FPiece> Out;const uint32 Print=0x2a241c;
  if(bLow){for(int32 I=0;I<7;++I)for(int32 K=0;K<4;++K)Out.Add({Ball,FVector((K%2)*.2-.1,.015,.2+I*.75+(K/2)*.28),FVector(.08,.02,.09),0,0,0,Print,0,false});}
  else for(int32 I=0;I<6;++I)Out.Add({Ball,FVector((I%2)*.26-.13,.015,.3+I*1.15),FVector(.1,.02,.32),0,0,0,Print,0,false});
  return Out;
 }
 // The figure on the rise or on foot: the shade as before, or Tom's Nordic or Cosmic (its Variant, S47RoadGlimpse::FigureFor).
 FString ShadeKind(const FString& Body){return Body.IsEmpty()?FString(TEXT("shade")):TEXT("glimpse_")+Body;}
 // NIGHT31-PLACES-20261114: eight stones laid on the ground in a ring round the cairn, evenly, each a little different; and fourteen small
 // birds dead round the trough, on their backs, a wing out on some. Both from the thing's own middle, flat on the ground.
 TArray<FPiece> CairnRingParts()
 {
  TArray<FPiece> Out;
  for(int32 I=0;I<8;++I)
  {
   const double A=I*2.*UE_DOUBLE_PI/8.,R=2.6;
   const double Sz=.22+.05*FMath::Sin(I*2.1);
   Out.Add({Ball,FVector(FMath::Cos(A)*R,Sz*.32,FMath::Sin(A)*R),FVector(Sz*1.2,Sz*.7,Sz),A*.7,0,0,I%2?0x77716au:0x6a645cu,0,false});
  }
  return Out;
 }
 // SCEN-CE5-20261121: eight head in a ring about nine metres across... nine metres out, every head to the middle (where the player
 // is); twenty-two long narrow prints going round two and a half metres out, each a dark print in a paler scuff; a ring pressed in the
 // dust where somebody stood.
 TArray<FPiece> ExCattleParts()
 {
  TArray<FPiece> Out;
  for(int32 I=0;I<8;++I)
  {
   const double A=I*2.*UE_DOUBLE_PI/8.+.2,R=9.+.7*FMath::Sin(I*2.1);
   const FVector C(FMath::Cos(A)*R,0,FMath::Sin(A)*R);
   const double Yaw=FMath::Atan2(C.X,C.Z); // yaw 0 faces -z: this one faces -C, the middle
   Out.Add({CowBody,C,FVector(1),Yaw,0,0,0,0,false});
   Out.Add({CowHead,C+S47Three::Euler(0,Yaw,0).RotateVector(S47Herd::NECK),FVector(1),Yaw,.05,0,0,0,false});
  }
  return Out;
 }
 TArray<FPiece> ExPrintParts()
 {
  TArray<FPiece> Out;
  for(int32 I=0;I<22;++I)
  {
   const double A=I*2.*UE_DOUBLE_PI/22.,R=2.3+(I%2)*.28;
   const FVector C(FMath::Cos(A)*R,0,FMath::Sin(A)*R);
   Out.Add({Ball,C+FVector(0,.010,0),FVector(.22,.02,.42),-A,0,0,0x9a8a70u,0,false});
   Out.Add({Ball,C+FVector(0,.016,0),FVector(.13,.02,.33),-A,0,0,0x1c1712u,0,false});
  }
  return Out;
 }
 TArray<FPiece> ExRingParts()
 {
  return {{Cyl,FVector(0,.010,0),FVector(3.2,.02,3.2),0,0,0,0x2e261du,0,false},{Cyl,FVector(0,.016,0),FVector(2.5,.02,2.5),0,0,0,0x8f7f66u,0,false},
   {Cube,FVector(0,.02,1.05),FVector(.18,.02,.3),0,0,0,0x2e261du,0,false},{Cube,FVector(.95,.02,-.5),FVector(.18,.02,.3),1.1,0,0,0x2e261du,0,false},{Cube,FVector(-.95,.02,-.5),FVector(.18,.02,.3),-1.1,0,0,0x2e261du,0,false}};
 }
 TArray<FPiece> DeadBirdParts()
 {
  TArray<FPiece> Out;const uint32 Body=0x3d342b,Belly=0x8a7a63,Wing=0x2c2620;
  for(int32 I=0;I<14;++I)
  {
   const double A=I*2.*UE_DOUBLE_PI/14.+.4*FMath::Sin(I*1.3),R=2.3+.9*FMath::Abs(FMath::Sin(I*2.7));
   const FVector C(FMath::Cos(A)*R,.035,FMath::Sin(A)*R);const double Yaw=I*1.9;
   Out.Add({Ball,C,FVector(.07,.045,.12),Yaw,0,0,Belly,0,false});
   Out.Add({Ball,C+FVector(0,.012,.07*FMath::Cos(Yaw)),FVector(.045,.04,.045),Yaw,0,0,Body,0,false});
   if(I%3==0)Out.Add({Cube,C+FVector(.07,-.02,0),FVector(.13,.006,.05),Yaw+.6,0,0,Wing,0,false});
  }
  return Out;
 }
 // PHOTO-LOOP-20261122 (S47DriveOut.cpp, s47.photo.DriveOut): the harmless thing out by a far gate. A pickup and the slatted stock trailer
 // it backs, of basic shapes (local +z the pickup's nose, the trailer's tail at z -7.3): its headlamps, and the two red lamps the caller saw.
 TArray<FPiece> DriveOutRigParts()
 {
  TArray<FPiece> Out;const uint32 Body=0x2c4a7au,Under=0x1a1b1du,Tire=0x101012u,Alu=0x8b8e8fu,Slat=0x34363au,Chrome=0xb8bcbeu,Glass=0x1c262eu;
  Out.Add({Cube,FVector(0,.52,.45),FVector(1.86,.26,5.2),0,0,0,Under,0,true});    // the frame under it all
  Out.Add({Cube,FVector(0,.98,2.3),FVector(1.86,.62,1.5),0,0,0,Body,0,true});      // the hood
  Out.Add({Cube,FVector(0,1.32,.95),FVector(1.86,1.24,1.25),0,0,0,Body,0,true});   // the cab
  Out.Add({Cube,FVector(0,1.66,1.585),FVector(1.7,.5,.02),0,0,0,Glass,0,false});   // the windshield
  Out.Add({Cube,FVector(0,.98,-1.0),FVector(1.86,.7,2.4),0,0,0,Body,0,true});      // the bed
  Out.Add({Cube,FVector(0,.68,3.08),FVector(1.9,.22,.12),0,0,0,Chrome,0,false});   // the bumper
  for(const double Wx:{-.93,.93})for(const double Wz:{2.0,-1.3})Out.Add({Cyl,FVector(Wx,.38,Wz),FVector(.76,.24,.76),0,0,HALF_PI,Tire,0,false});
  Out.Add({Cube,FVector(0,.5,-2.55),FVector(.14,.12,1.1),0,0,0,Under,0,true});     // the trailer's tongue
  Out.Add({Cube,FVector(0,1.33,-5.0),FVector(2.0,1.66,4.6),0,0,0,Alu,0,true});      // the stock trailer
  for(const double Sy:{1.05,1.45,1.85})for(const double Sx:{-1.012,1.012})Out.Add({Cube,FVector(Sx,Sy,-5.0),FVector(.02,.1,4.4),0,0,0,Slat,0,false});
  for(const double Wx:{-1.02,1.02})for(const double Wz:{-4.55,-5.45})Out.Add({Cyl,FVector(Wx,.36,Wz),FVector(.72,.22,.72),0,0,HALF_PI,Tire,0,false});
  for(const double Lx:{-.85,.85})Out.Add({Ball,FVector(Lx,.95,-7.32),FVector(.16),0,0,0,0xff2a18u,60.f,false}); // the two red lamps
  for(const double Lx:{-.62,.62})Out.Add({Ball,FVector(Lx,1.0,3.06),FVector(.17),0,0,0,0xfff0d2u,50.f,false}); // the headlamps
  return Out;
 }
 TArray<FPiece> DriveOutRig2Parts()
 {
  TArray<FPiece> Out;
  if(!Exists(PickupModel)||!Exists(StockTrailerModel))return Out;
  Out.Add({PickupModel,FVector(0,0,Rig2PickupZ),FVector(1),Rig2PickupYaw,0,0,0,0,true});
  Out.Add({StockTrailerModel,FVector(0,0,Rig2TrailerZ),FVector(1),Rig2TrailerYaw,0,0,0,0,true});
  // lit glass over the lamps of both (the models' own lenses are not lit): the C10's two round headlamps, the trailer's two red tail lamps
  for(const double Lx:{-.68,.68})Out.Add({Ball,FVector(Lx,.95,Rig2PickupZ+2.42),FVector(.16),0,0,0,0xfff0d2u,50.f,false});
  for(const double Lx:{-.82,.82})Out.Add({Ball,FVector(Lx,.78,-7.33),FVector(.13),0,0,0,0xff2a18u,60.f,false});
  return Out;
 }
 // The pipe gate it backs up to (local x across it), its two posts, and the wire of the fence running off either side to the next post.
 TArray<FPiece> DriveOutGateParts()
 {
  TArray<FPiece> Out;const uint32 Post=0x4e4234u,Pipe=0x8f918cu,Wire=0x3a3a38u;
  for(const double Px:{-2.45,2.45})Out.Add({Cyl,FVector(Px,.75,0),FVector(.16,1.5,.16),0,0,0,Post,0,true});
  for(const double Ry:{.42,.78,1.14})Out.Add({Cube,FVector(0,Ry,0),FVector(4.7,.06,.06),0,0,0,Pipe,0,false});
  for(const double Side:{-1.,1.})
  {
   for(const double Wy:{.55,.95,1.3})Out.Add({Cube,FVector(Side*8.45,Wy,0),FVector(12.,.02,.02),0,0,0,Wire,0,false});
   Out.Add({Cyl,FVector(Side*14.45,.6,0),FVector(.1,1.2,.1),0,0,0,Post,0,false});
  }
  return Out;
 }
 // M7, the big night (S47BigNight.cpp). A column of pale light some nine hundred metres high, a brighter core in it, and the ground
 // lit white where it stands; the parts are placed from its foot so that it grows up off the land as its height is scaled.
 TArray<FPiece> BigColumnParts()
 {
  return {{Cyl,FVector(0,450,0),FVector(44,900,44),0,0,0,0xcfdcf4,22.f,false},{Cyl,FVector(0,450,0),FVector(14,900,14),0,0,0,0xffffff,80.f,false},
   {Cyl,FVector(0,.6,0),FVector(70,1.2,70),0,0,0,0xe6eeff,18.f,false}};
 }
 // A dozen small lights close together, at uneven heights, that rise as one.
 TArray<FPiece> BigRiseParts()
 {
  TArray<FPiece> Out;
  for(int32 I=0;I<12;++I){const double A=I*2.4+.3,R=22.+(I%4)*14.;Out.Add({Ball,FVector(FMath::Cos(A)*R,(I%3)*12.-12.,FMath::Sin(A)*R),FVector(16),0,0,0,0xfff2d8,80.f,false});}
  return Out;
 }
 // What it leaves. Glassed ground: a dark disc gone to glass in a ring of pale ash, and small bare prints round it twice and off.
 TArray<FPiece> BigMarkColumn()
 {
  const uint32 Ash=0x4e483e,Glass=0x08090a,Crack=0x2a2824,Print=0x2b251d;
  TArray<FPiece> Out={{Cyl,FVector(0,.006,0),FVector(6.6,.01,6.6),0,0,0,Ash,0,true},{Cyl,FVector(0,.012,0),FVector(2.1,.012,2.1),0,0,0,Glass,0,true}};
  for(int32 I=0;I<5;++I)Out.Add({Cube,FVector(0,.02,0),FVector(.025,.004,1.9-.2*I),I*.63,0,0,Crack,0,false});
  for(int32 I=0;I<26;++I){const double A=I*2.*UE_DOUBLE_PI/13.,R=2.55+(I/13)*.32;Out.Add({Ball,FVector(FMath::Cos(A)*R,.02,FMath::Sin(A)*R),FVector(.1,.02,.22),-A,0,0,Print,0,false});}
  for(int32 I=0;I<10;++I)Out.Add({Ball,FVector((I%2)*.28-.14,.02,-3.4-I*.8),FVector(.1,.02,.22),0,0,0,Print,0,false});
  return Out;
 }
 // The furrow: burnt along its bottom, a lip of thrown caliche either side, deepest at its end with nothing there, the brush laid flat.
 // IMPACT-SITE-20261117 (Tom: two tan capsules and flat ovals on a black disc read as a placeholder): the lips, the laid brush, the
 // rim, the scorch and the heat are S47ImpactSite's now, laid on the ground under themselves. Left here: the hollow's floor (the part
 // E finds) and the burnt line along the furrow's bottom, both under the scorch, so that the camera's subject is as long as it was.
 TArray<FPiece> BigMarkFall()
 {
  const uint32 Floor=0x16120e,Pit=0x0c0a09;
  return {{Cube,FVector(0,.008,9),FVector(.5,.016,18),0,0,0,Floor,0,false},{Cyl,FVector(0,.01,0),FVector(2.6,.014,2.6),0,0,0,Pit,0,true}};
 }
 // Stones turned over: a ring of them dark side up round a middle swept bare, and cattle tracks running out of it every way.
 TArray<FPiece> BigMarkRise()
 {
  const uint32 Bare=0x5e5444,Stone=0x231e18,Track=0x2a241c;
  TArray<FPiece> Out={{Cyl,FVector(0,.006,0),FVector(6.2,.008,6.2),0,0,0,Bare,0,true}};
  for(int32 I=0;I<28;++I){const double A=I*.9+.2,R=3.3+(I%5)*.45;Out.Add({Ball,FVector(FMath::Cos(A)*R,.02,FMath::Sin(A)*R),FVector(.28,.08,.22),A,0,0,Stone,0,false});}
  for(int32 D=0;D<8;++D)for(int32 I=0;I<5;++I){const double A=D*UE_DOUBLE_PI/4.+.2,R=5.8+I*.9;Out.Add({Ball,FVector(FMath::Cos(A)*R,.02,FMath::Sin(A)*R),FVector(.16,.02,.2),-A,0,0,Track,0,false});}
  return Out;
 }
 // The passing over the truck, and the lights that come down: lamps, each with its own point light.
 TArray<FPiece> GlowParts(double Size,int32 Count,double Spread,uint32 Colour,float Glow)
 {
  TArray<FPiece> Out;
  for(int32 I=0;I<Count;++I)
  {
   const double A=I*2.*UE_DOUBLE_PI/FMath::Max(1,Count);
   Out.Add({Ball,Count>1?FVector(FMath::Cos(A)*Spread,0,FMath::Sin(A)*Spread):FVector::ZeroVector,FVector(Size),0,0,0,Colour,Glow,false});
  }
  return Out;
 }
}
namespace S47Hap
{
 void Normalise(TArray<float>& S,float Peak)
 {
  float Top=0;for(const float V:S)Top=FMath::Max(Top,FMath::Abs(V));
  if(Top>1e-6f)for(float& V:S)V*=Peak/Top;
 }
 TArray<float> Make(const FString& Name,float Hz)
 {
  TArray<float> S;
  if(Hz<8000)return S;
  FRandomStream Rng(int32(FCrc::StrCrc32(*Name)));
  const auto Noise=[&Rng]{return Rng.FRandRange(-1.f,1.f);};
  if(Name==TEXT("whisper"))
  {
   // Two unvoiced syllables, the first falling, the second round, with a little hiss between: a word, or not.
   const int32 Count=int32(Hz*.8);S.SetNumZeroed(Count);
   FReso F1,F2,F3;double Hp=0,Prev=0;
   for(int32 I=0;I<Count;++I)
   {
    const double T=I/double(Hz);
    const bool bSecond=T>=.36;
    const double In=bSecond?(T-.36)/.32:(T-.04)/.28;
    const double Env=In<0||In>1?0.:FMath::Sin(UE_DOUBLE_PI*FMath::Pow(In,.7));
    F1.Set(bSecond?480:FMath::Lerp(720.,520.,FMath::Clamp(In,0.,1.)),180,Hz);F2.Set(bSecond?950:FMath::Lerp(1850.,1500.,FMath::Clamp(In,0.,1.)),240,Hz);F3.Set(2600,400,Hz);
    const double X=Noise();
    double V=(F1.Step(X)*1.0+F2.Step(X)*.8+F3.Step(X)*.35)*Env;
    // The hiss between them.
    const double Sh=T>.31&&T<.39?FMath::Sin(UE_DOUBLE_PI*(T-.31)/.08):0.;
    Hp=.92*(Hp+X-Prev);Prev=X;V+=Hp*Sh*.18;
    S[I]=float(V);
   }
   Normalise(S,.6f);
  }
  else if(Name==TEXT("laugh"))
  {
   // Five short "ha"s, high and thin, each a breath then a voice, falling a little; far off it is a laugh, a bird, or wind.
   const int32 Count=int32(Hz*1.25);S.SetNumZeroed(Count);
   FReso F1,F2,F3;F1.Set(980,160,Hz);F2.Set(1650,200,Hz);F3.Set(2900,300,Hz);
   double Phase=0;
   for(int32 I=0;I<Count;++I)
   {
    const double T=I/double(Hz);
    const int32 K=FMath::Min(4,int32(T/.19));const double In=(T-K*.19)/.19;
    const double Amp=FMath::Pow(.82,K);
    const double Pitch=FMath::Lerp(390.,330.,T/1.25)*(1+.02*FMath::Sin(T*31.));
    Phase+=Pitch/Hz;Phase-=FMath::FloorToDouble(Phase);
    const double Voice=In>.12&&In<.62?FMath::Sin(UE_DOUBLE_PI*(In-.12)/.5):0.;
    const double Breath=In<.16?FMath::Sin(UE_DOUBLE_PI*In/.16):0.;
    const double Src=(2*Phase-1)*Voice*.9+Noise()*(Breath*.6+Voice*.08);
    S[I]=float((F1.Step(Src)+F2.Step(Src)*.7+F3.Step(Src)*.3)*Amp);
   }
   Normalise(S,.6f);
  }
  else if(Name==TEXT("wings"))
  {
   // A dozen birds off the ground at once: each a run of wingbeats, quick and fading, all of it in the air's hiss.
   const int32 Count=int32(Hz*1.9);S.SetNumZeroed(Count);
   for(int32 B=0;B<12;++B)
   {
    const double T0=Rng.FRandRange(0.f,.28f),Beat=Rng.FRandRange(9.f,16.f),Len=Rng.FRandRange(.7f,1.5f),Gain=Rng.FRandRange(.5f,1.f);
    double Lo=0,Hi=0,Prev=0;const double ALo=1-FMath::Exp(-2*UE_DOUBLE_PI*Rng.FRandRange(2500.f,4200.f)/Hz);
    for(int32 I=int32(T0*Hz);I<Count&&I<int32((T0+Len)*Hz);++I)
    {
     const double T=I/double(Hz)-T0;
     const double Flap=FMath::Pow(FMath::Abs(FMath::Sin(UE_DOUBLE_PI*Beat*T)),4.);
     const double Fade=FMath::Exp(-2.2*T/Len);
     const double X=Noise();Lo+=ALo*(X-Lo);Hi=.95*(Hi+Lo-Prev);Prev=Lo;
     S[I]+=float(Hi*Flap*Fade*Gain);
    }
   }
   Normalise(S,.7f);
  }
  else if(Name==TEXT("alarm"))
  {
   // Two notes, over and over: a horn's square, softened, one loop of both.
   const int32 Count=int32(Hz*.84);S.SetNumZeroed(Count);
   double Phase=0,Lo=0;const double A=1-FMath::Exp(-2*UE_DOUBLE_PI*2200./Hz);
   for(int32 I=0;I<Count;++I)
   {
    const double T=I/double(Hz);
    Phase+=(T<.42?440.:540.)/Hz;Phase-=FMath::FloorToDouble(Phase);
    const double Sq=Phase<.5?1.:-1.;Lo+=A*(Sq-Lo);
    const double Ramp=FMath::Min(1.,FMath::Min(FMath::Fmod(T,.42),.42-FMath::Fmod(T,.42))/.006);
    S[I]=float(Lo*1.6/(1.+FMath::Abs(Lo*1.6))*Ramp);
   }
   Normalise(S,.55f);
  }
  else if(Name==TEXT("low"))
  {
   // A cow's low, far off: a voice that rises and falls through two formants, an open "m" closing at the end.
   const int32 Count=int32(Hz*1.7);S.SetNumZeroed(Count);
   FReso F1,F2,F3;double Phase=0;
   for(int32 I=0;I<Count;++I)
   {
    const double T=I/double(Hz),In=T/1.7;
    const double Pitch=In<.35?FMath::Lerp(105.,148.,In/.35):FMath::Lerp(148.,96.,(In-.35)/.65);
    Phase+=Pitch/Hz;Phase-=FMath::FloorToDouble(Phase);
    const double Open=FMath::Sin(UE_DOUBLE_PI*FMath::Clamp(In*1.15,0.,1.));
    F1.Set(FMath::Lerp(320.,620.,Open),140,Hz);F2.Set(FMath::Lerp(820.,1050.,Open),180,Hz);F3.Set(2350,300,Hz);
    const double Env=FMath::Min(1.,T/.16)*FMath::Min(1.,(1.7-T)/.42);
    const double Src=(2*Phase-1)*.9+Noise()*.12;
    S[I]=float((F1.Step(Src)+F2.Step(Src)*.55+F3.Step(Src)*.12)*Env);
   }
   Normalise(S,.6f);
  }
  else if(Name==TEXT("bell"))
  {
   // A cowbell knocked twice as she shifts: a dull clank, the partials of a bent sheet of iron, gone quickly.
   const int32 Count=int32(Hz*1.3);S.SetNumZeroed(Count);
   const double Parts[5][2]={{540,1.},{812,.7},{1271,.45},{1718,.3},{2390,.18}};
   for(const double Strike:{0.,.42})
   {
    const double Gain=Strike>0?.6:1.;
    for(int32 I=int32(Strike*Hz);I<Count;++I)
    {
     const double T=I/double(Hz)-Strike;
     double V=0;for(const auto& P:Parts)V+=P[1]*FMath::Sin(2*UE_DOUBLE_PI*P[0]*T)*FMath::Exp(-T*(6.+P[0]/400.));
     if(T<.012)V+=Noise()*(1.-T/.012)*.8;
     S[I]+=float(V*Gain);
    }
   }
   Normalise(S,.5f);
  }
  else if(Name==TEXT("projector"))
  {
   // A projector through a wall: the claw at twenty-four a second, the motor's hum, the fan. One second, to loop.
   const int32 Count=int32(Hz);S.SetNumZeroed(Count);
   double Lo=0,Band=0,Prev=0;const double ALo=1-FMath::Exp(-2*UE_DOUBLE_PI*1800./Hz);
   for(int32 I=0;I<Count;++I)
   {
    const double T=I/double(Hz);
    const double Claw=FMath::Fmod(T*24.,1.);
    const double X=Noise();Lo+=ALo*(X-Lo);Band=.9*(Band+Lo-Prev);Prev=Lo;
    S[I]=float((Claw<.08?Band*(1.-Claw/.08)*1.4:0.)+FMath::Sin(2*UE_DOUBLE_PI*120.*T)*.12+FMath::Sin(2*UE_DOUBLE_PI*240.*T)*.05+Band*.18);
   }
   Normalise(S,.45f);
  }
  else if(Name==TEXT("croon"))
  {
   // A man humming low and slow by an empty pool: six notes with a slide between, a little vibrato, no words.
   const int32 Count=int32(Hz*3.6);S.SetNumZeroed(Count);
   const double Notes[]={196.,246.9,293.7,246.9,220.,196.};
   FReso F1,F2,F3;F1.Set(330,120,Hz);F2.Set(820,160,Hz);F3.Set(2500,350,Hz);
   double Phase=0;
   for(int32 I=0;I<Count;++I)
   {
    const double T=I/double(Hz);
    const int32 K=FMath::Min(5,int32(T/.6));const double In=(T-K*.6)/.6;
    const double From=Notes[FMath::Max(0,K-1)],To=Notes[K];
    const double Pitch=FMath::Lerp(From,To,FMath::Min(1.,In/.18))*(1+.012*FMath::Sin(2*UE_DOUBLE_PI*5.4*T));
    Phase+=Pitch/Hz;Phase-=FMath::FloorToDouble(Phase);
    const double Env=FMath::Min(1.,T/.25)*FMath::Min(1.,(3.6-T)/.5);
    const double Src=(2*Phase-1)*.8+Noise()*.03;
    S[I]=float((F1.Step(Src)+F2.Step(Src)*.4+F3.Step(Src)*.08)*Env);
   }
   Normalise(S,.5f);
  }
  else if(Name==TEXT("tick"))
  {
   // Metal cooling: a few small ticks, uneven, a ring to each.
   const int32 Count=int32(Hz*2.4);S.SetNumZeroed(Count);
   for(const double At:{.05,.61,.83,1.52,2.1})
   {
    const double F=Rng.FRandRange(2600.f,3900.f);
    for(int32 I=int32(At*Hz);I<Count&&I<int32((At+.09)*Hz);++I){const double T=I/double(Hz)-At;S[I]+=float(FMath::Sin(2*UE_DOUBLE_PI*F*T)*FMath::Exp(-T*70.)+(T<.002?Noise()*.6:0.));}
   }
   Normalise(S,.5f);
  }
  else if(Name==TEXT("lowtone"))
  {
   // M7, the big night: a low note up out of the ground, two tones three cycles apart that beat, and one an octave over. One
   // second, whole cycles of each, to loop without a seam.
   const int32 Count=int32(Hz);S.SetNumZeroed(Count);
   for(int32 I=0;I<Count;++I)
   {
    const double T=I/double(Hz);
    S[I]=float(FMath::Sin(2*UE_DOUBLE_PI*52.*T)*1.+FMath::Sin(2*UE_DOUBLE_PI*55.*T)*.8+FMath::Sin(2*UE_DOUBLE_PI*104.*T)*.3);
   }
   Normalise(S,.7f);
  }
  else if(Name.StartsWith(TEXT("gmclick")))
  {
   // D45-20261110: one Geiger count (gmclick0 to gmclick3, each its own seed, so that no two counts in a row are quite alike).
   S.SetNumZeroed(int32(Hz*.032));GmCount(S,0,Hz,Rng,1.,false);
   Normalise(S,.8f);
  }
  else if(Name==TEXT("gmroar"))
  {
   // D45-20261110: where it pegs, more counts than can be played one by one: two seconds of them at GmRoarCps, at random (exponential
   // gaps), each wrapping into the start so that it loops with no seam. Heard as the counter's hiss far over its scale.
   const int32 Count=int32(Hz*2.);S.SetNumZeroed(Count);
   double At=Rng.FRand()*.004;
   while(At<2.){GmCount(S,int32(At*Hz),Hz,Rng,Rng.FRandRange(.85f,1.15f),true);At+=-FMath::Loge(FMath::Max(1e-9,double(Rng.FRand())))/GmRoarCps;}
   Normalise(S,.8f);
  }
  else if(Name==TEXT("crackle"))
  {
   // D45-20261110: coals at a ring's edge, close to. A faint hiss of smoulder, small pops at random (most of them tiny, some in pairs),
   // now and then the snap of a twig going. Four seconds; the pops wrap into the start and the hiss is faded round, to loop.
   const int32 Count=int32(Hz*4.),Fade=int32(Hz*.05);S.SetNumZeroed(Count);
   TArray<float> Bed;Bed.SetNumZeroed(Count+Fade);
   double Lo=0,Band=0,Prev=0;const double ALo=1-FMath::Exp(-2*UE_DOUBLE_PI*900./Hz);
   for(int32 I=0;I<Bed.Num();++I){const double X=Noise();Lo+=ALo*(X-Lo);Band=.97*(Band+Lo-Prev);Prev=Lo;Bed[I]=float(Band*.06);}
   for(int32 I=0;I<Count;++I)S[I]=I<Fade?Bed[I]*float(I)/Fade+Bed[Count+I]*(1.f-float(I)/Fade):Bed[I];
   const auto Pop=[&S,&Rng,Hz,Count](double When,double Len,double Amp,double Body)
   {
    double Hi=0,Was=0;FReso Res;if(Body>0)Res.Set(Body,Body*.25,Hz);
    const int32 Start=int32(When*Hz),Most=int32((Len+.01)*Hz);
    for(int32 I=0;I<Most;++I)
    {
     const double T=I/double(Hz);
     const double X=T<Len?Rng.FRandRange(-1.f,1.f)*FMath::Exp(-T/(Len*.35)):0.;
     Hi=.6*(Hi+X-Was);Was=X;
     S[(Start+I)%Count]+=float((Hi+(Body>0?Res.Step(X)*6.:0.))*Amp);
    }
   };
   double At=Rng.FRand()*.1;
   while(At<4.)
   {
    const float Roll=Rng.FRand();
    if(Roll<.07f)Pop(At,Rng.FRandRange(.006f,.014f),Rng.FRandRange(.7f,1.f),Rng.FRandRange(550.f,900.f));
    else
    {
     const double Amp=.12+.88*FMath::Pow(double(Rng.FRand()),4.);
     Pop(At,Rng.FRandRange(.0004f,.003f),Amp,0);
     if(Rng.FRand()<.25f)Pop(At+Rng.FRandRange(.005f,.03f),.0008,Amp*.6,0);
    }
    At+=-FMath::Loge(FMath::Max(1e-9,double(Rng.FRand())))/5.;
   }
   Normalise(S,.6f);
  }
  return S;
 }
}
namespace S47HapPay
{
 // Empty when it was paid in full.
 FString Short(int32 Paid,int32 Offered,const TCHAR* What)
 {
  if(Paid>=Offered)return FString();
  return Paid>0?FString::Printf(TEXT("FIELD ALLOWANCE / $%d of the $%d for %s: with that, this week's field allowance is used up."),Paid,Offered,What)
   :FString::Printf(TEXT("FIELD ALLOWANCE / Nothing for %s: this week's field allowance is used up."),What);
 }
 FString ReportCb(int32 Paid,const FString& Named)
 {
  return FString::Printf(TEXT("County copies, the blue half-ton by %s. I'll send a unit when I've got one. His family put up twenty dollars for word of that truck%s"),*Named,
   Paid>0?TEXT("; it'll come through your station."):TEXT("."));
 }
 FString ReportFound(int32 Paid,const FString& Title)
 {
  const FString Head=FString::Printf(TEXT("Called in the missing man's pickup out by %s to the county. They are sending a unit. "),*Title);
  return Head+(Paid>=20?FString(TEXT("His family's twenty dollars for word of it came through the station."))
   :Paid>0?FString::Printf(TEXT("$%d of his family's twenty dollars came through the station; this week's field allowance took no more."),Paid)
   :FString(TEXT("His family's twenty dollars stayed with them: this week's field allowance was used up.")));
 }
 FString JarFound(int32 Paid,const FString& Title)
 {
  return FString::Printf(TEXT("A jar of soil from the middle of the scorched ring out by %s, where the counter pegged. Sent to Dr. Ward; %s"),*Title,
   *(Paid>0?FString::Printf(TEXT("$%d for it on the sheet."),Paid):FString(TEXT("this week's field allowance is used up: no payment."))));
 }
 FString JarToast(int32 Paid)
 {
  return Paid>0?FString::Printf(TEXT("COUNTER / Pegged. A jar of the soil goes in the kit: Dr. Ward pays $%d for it."),Paid)
   :FString(TEXT("COUNTER / Pegged. A jar of the soil goes in the kit for Dr. Ward. This week's field allowance is used up: no payment."));
 }
 // The start of the stuck rig's page; the lead that follows starts "says ...".
 FString RigPaid(int32 Paid)
 {
  return Paid>=15?FString(TEXT("He counts fifteen dollars into your hand, and "))
   :Paid>0?FString::Printf(TEXT("He counts fifteen dollars into your hand. This week's field allowance has room for $%d of it, and you give him the rest back. He "),Paid)
   :FString(TEXT("He holds out fifteen dollars. This week's field allowance is used up, so you wave it off. He "));
 }
 FString RigFound(int32 Paid,const FString& Title)
 {
  return FString::Printf(TEXT("Helped a driver dig his rig out of the sand by %s, after his call on the CB. %s"),*Title,
   *(Paid>0?FString::Printf(TEXT("Paid $%d for the trouble."),Paid):FString(TEXT("Nothing paid: this week's field allowance was used up."))));
 }
}
// TOM-BURST-20261117 (Tom, d98: «ARRAY / ... On your map (M).», the map opened twice, nothing to be seen): the burst's place was only a
// small pencil pin and a pale wedge; the sheet opens on the player and frames only a red circle (SS47FieldMap::Construct), and a pin
// off the sheet has no arrow toward it. So whatever the toast promises is a red circle too, round the place, until the noon after:
// framed on the next opening, an arrow at the edge when off it, ticked once its mark is found. Its middle is a step toward SARO, so
// that the place's own question mark is not under the circle's. Pure: false (nothing drawn) outside [At, the noon after) or off the land.
bool S47HapBurstCircle(double SaroX,double SaroZ,double X,double Z,int32 Night,double At,double Now,bool bDone,S47FieldMap::FSlipCircle& Out,double DoneAt)
{
 Out=S47FieldMap::FSlipCircle();
 if(!FMath::IsFinite(X)||!FMath::IsFinite(Z)||!FMath::IsFinite(Now)||Now<At)return false;
 // MAP-DONE-CIRCLES-20261124 (s47.map.DoneCircles): its mark found (DoneAt; unknown: the burst's own clock), a grey ring (drawn by the
 // sheet) to the 08:00 after it was found, past the burst's noon if need be, then none; not found, red until the noon after
 if(bDone&&S47FieldMap::DoneCirclesOn()){if(S47FieldMap::CircleState(true,DoneAt>=At?DoneAt:At,Now,FS47Happenings::BurstNoon(At))==S47FieldMap::ECircleState::Gone)return false;}
 else if(Now>=FS47Happenings::BurstNoon(At))return false;
 constexpr double BurstRingR=140.; // the narrowest slip's circle (FS47Places::RingFor): the place itself is known
 const FVector2D BurstTo(X,Z),BurstFrom(SaroX,SaroZ);
 const FVector2D BurstMid=BurstTo+(BurstFrom-BurstTo).GetSafeNormal()*FMath::Min(BurstRingR*.4,FVector2D::Distance(BurstFrom,BurstTo));
 FS47Places::FBearing B;B.bTo=B.bRing=true;B.ToX=X;B.ToZ=Z;B.RingX=BurstMid.X;B.RingZ=BurstMid.Y;B.RingR=BurstRingR;
 Out.X=BurstMid.X;Out.Z=BurstMid.Y;Out.R=BurstRingR;Out.bChecked=bDone;Out.Where=FS47Places::SlipWhere(B);
 Out.Label=FString::Printf(TEXT("Night %d array, %s"),Night,*S47Hap::ClockText(At));
 return true;
}
// MILITARY-20261108: the morning after, they got to a landing's ring first and went over the ground (S47Visitors::Cleared).
bool S47HapRakedSite(const US47Main* M,const FString& Place,int32 Night)
{
 return M&&M->Freeform&&M->Freeform->Visitors&&!Place.IsEmpty()&&M->Freeform->Visitors->Cleared(Place,Night);
}
namespace S47HapOmen
{
 // M2: a forewarning goes through the one owner of the night's signs (FS47Omen::Post), so that the crickets, the animals and the gear
 // answer it as they answer everything else, and each may miss it. Out at Dist metres (in a random way, or at the place given): near
 // enough for the night to go quiet (FS47Soundscape::HushReach), too far for the lamp or the player's strain to feel it yet.
 void Forewarn(US47Main* M,const FString& Id,const FVector& Eye,const FVector* At,double Dist,double Severity,double Seconds)
 {
  if(!M||!M->Omen)return;
  FS47OmenSource S;S.Id=Id;S.Severity=Severity;S.bComing=true;
  if(At)S.At=*At;
  else{const double A=FMath::FRand()*2*UE_DOUBLE_PI;S.At=Eye+FVector(FMath::Cos(A)*Dist,0,FMath::Sin(A)*Dist);}
  S.Reach=FMath::Max(1.,FVector2D::Distance(FVector2D(Eye.X,Eye.Z),FVector2D(S.At.X,S.At.Z))*.8);
  M->Omen->Post(S,Seconds);
 }
}
namespace S47HapTiers
{
 // TIERS-20261109: the moment holds a glimpse but not yet a full meeting (S47NightTiers, on the night the clock belongs to).
 // DARK-OUT-20261117: bAway, out in the county (FS47FreeformSession::AwayOutdoorsNow): the county's tiers.
 bool GlimpseOnly(double Clock,bool bAway){return S47NightTiers::AtClockPlace(Clock,FS47FreeformSession::NightOf(Clock),bAway)==ES47Allowed::Glimpse;}
 // CHAIN-5B-20261109 (SAMMENFLETTING, dead time at SARO): the way out through the nearest of the control room's windows (the peeker's,
 // FS47Glimpses::SaroWindowSpots), for one standing in the room and looking toward it, within forty degrees. False anywhere else.
 // N1110: as WindowLine, and where that window is (its spot on the floor plan, FS47Glimpses::SaroWindowSpots).
 bool WindowSpot(const US47Main* M,const FVector& Feet,const FVector& Fwd,FVector& Out,FVector2D& Pane)
 {
  if(!M||!M->Web||!M->Player||!FS47FieldRadio::InSaroBuilding(M)||!M->Web->Rect(TEXT("room.bounds")).Contains(M->Player->Pos))return false;
  double Nearest=1e9;
  for(const FVector2D& Spot:FS47Glimpses::SaroWindowSpots())
  {
   const FVector To(Spot.X-Feet.X,0,Spot.Y-Feet.Z);const double D=To.Size();
   if(D<.3||D>=Nearest||FVector::DotProduct(To/D,Fwd)<.766)continue;
   Nearest=D;Out=To/D;Pane=Spot;
  }
  return Nearest<1e9;
 }
 bool WindowLine(const US47Main* M,const FVector& Feet,const FVector& Fwd,FVector& Out){FVector2D Pane;return WindowSpot(M,Feet,Fwd,Out,Pane);}
}
namespace S47HapGeiger
{
 // A fresh draw each time it is asked (the counts are never twice the same), from the seed and the clock.
 FRandomStream Draw(int32 Seed,double Clock,int32 Salt){return FRandomStream(int32(uint32(Seed)*2654435761U^uint32(FMath::Fmod(FMath::Abs(Clock)*16.,2e9))^uint32(Salt)*40503U));}
}

FS47Happenings::FS47Happenings(US47Main* Main):M(Main){}
FString FS47Happenings::Synth(const TCHAR* Name)
{
 const FString Key=FString(TEXT("hap:"))+Name;
 US47Audio* A=M&&IsValid(M->Audio)?M->Audio.Get():nullptr;
 if(!A||!A->Ctx.IsValid()||A->Buf.Contains(Key))return Key;
 // FREE-SFX-20261117: a recording where this build has one (Content/Audio/Raw/night, CC0, Docs/Research/Assets/FREE_SFX_20261117.md), none
 // louder than the made sound: the truck's alarm (caralarm0, Freesound 513942), the Geiger counter's four counts and its pegged roar (gmclick0-3,
 // geigerroar0: a Lionel 6B civil defence counter, Freesound 417424). Otherwise, and in the tests (S47Hap::Make), the sound is made.
 {
  const FString Nm(Name);
  TSharedPtr<FS47AudioBuffer> Rec;
  if(Nm==TEXT("alarm"))Rec=FS47Ambience::NightClip(TEXT("caralarm"));
  else if(Nm==TEXT("gmroar"))Rec=FS47Ambience::NightClip(TEXT("geigerroar"));
  else if(Nm.StartsWith(TEXT("gmclick")))Rec=FS47Ambience::NightClipAt(TEXT("gmclick"),FCString::Atoi(*Nm.RightChop(7)));
  if(Rec.IsValid()){A->Buf.Add(Key,Rec);UE_LOG(LogS47Happen,Display,TEXT("S47: happening sound %s recorded, %.2f s"),*Key,Rec->Duration());return Key;}
 }
 const float Hz=A->Ctx->SampleRate;
 const TArray<float> S=S47Hap::Make(Name,Hz);
 if(S.IsEmpty())return Key;
 TSharedRef<FS47AudioBuffer> B=A->Ctx->CreateBuffer(1,S.Num(),Hz);
 FMemory::Memcpy(B->GetChannelData(0),S.GetData(),S.Num()*sizeof(float));
 A->Buf.Add(Key,B);
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening sound %s made, %.2f s"),*Key,S.Num()/Hz);
 return Key;
}
// N1110 (dev, -S47ExportSounds): the Geiger counter and the coals' crackle as the game plays them, offline on a shadow of the audio. The counter's
// loop is FS47Happenings' own (the same Poisson counts, the singles played one by one up to GmSingleTop a second, the rest as the roar loop).
void S47SoundExport::HappeningClips(const US47Audio& Live,TArray<FClip>& Out)
{
 const auto Put=[](US47Audio* Au,const TCHAR* Name)
 {
  const float Hz=Au->Ctx->SampleRate;const TArray<float> S=S47Hap::Make(Name,Hz);
  if(S.IsEmpty())return FString();
  const FString Key=FString(TEXT("hap:"))+Name;
  TSharedRef<FS47AudioBuffer> B=Au->Ctx->CreateBuffer(1,S.Num(),Hz);FMemory::Memcpy(B->GetChannelData(0),S.GetData(),S.Num()*sizeof(float));
  Au->Buf.Add(Key,B);return Key;
 };
 const auto Geiger=[&](float Dose,double Secs,const TCHAR* File,const TCHAR* Where)
 {
  FRun R(Live);US47Audio* Au=R.Audio();
  FString Ticks[4];for(int32 I=0;I<4;++I)Ticks[I]=Put(Au,*FString::Printf(TEXT("gmclick%d"),I));
  const FString RoarSound=Put(Au,TEXT("gmroar"));
  const double Cps=S47Hap::GeigerCps(Dose),Dt=1./60.,Keep=FMath::Min(1.,S47Hap::GmSingleTop/FMath::Max(1e-6,Cps));
  const float Roar=float(FMath::Clamp((Cps-S47Hap::GmSingleTop)/S47Hap::GmRoarCps,0.,1.));
  FRandomStream Rs(1110+int32(Dose*100.f));bool bRoar=false;
  for(int32 F=0;F<int32(Secs/Dt+.5);++F)
  {
   const int32 Counts=S47Hap::PoissonCount(Cps*Dt,[&Rs]{return double(Rs.FRand());});
   int32 Played=0;
   for(int32 I=0;I<Counts&&Played<24;++I)if(Keep>=1.||Rs.FRand()<Keep)
   {
    ++Played;FS47Sound O;O.Gain=.16f*Rs.FRandRange(.8f,1.15f);O.Rate=Rs.FRandRange(.95f,1.05f);O.When=float(Rs.FRand()*Dt);
    Au->Sfx(Ticks[Rs.RandRange(0,3)],O);
   }
   if(Roar>.01f)
   {
    if(!bRoar){FS47Sound O;O.Gain=0;O.bLoop=true;bRoar=Au->LoopSfx(S47Hap::GmRoarKey,RoarSound,O).IsValid();}
    if(bRoar)Au->LoopLevel(S47Hap::GmRoarKey,.22f*Roar,1.f);
   }
   R.Go(Dt);
  }
  Out.Add({File,Where,MoveTemp(R.Pcm)});
 };
 Geiger(.1f,8.,TEXT("geiger_low"),TEXT("Geiger counter (the Freeform field kit) on near-background ground, dose 0.10: about 5 counts a second, every one played as its own tick."));
 Geiger(.5f,8.,TEXT("geiger_high"),TEXT("Geiger counter over hot ground, dose 0.50: about 75 counts a second, 40 a second played as ticks and a quiet roar under them."));
 {
  FRun R(Live);US47Audio* Au=R.Audio();const FString Key=Put(Au,TEXT("crackle"));
  if(!Key.IsEmpty())
  {
   FS47Sound O;O.Gain=.28f;O.bLoop=true;Au->LoopSfx(TEXT("n1110Crackle"),Key,O);R.Go(8.);
   Out.Add({TEXT("scorch_crackle"),TEXT("A fresh scorched landing ring, close to (within 22 m): the coals' faint crackle at full heat (gain .28 unplaced; the panner's falloff takes it down with distance, and it dies away with the heat). One 4 s loop, played twice."),MoveTemp(R.Pcm)});
  }
 }
 Geiger(.9f,6.,TEXT("geiger_pegged"),TEXT("Geiger counter pegged, dose 0.90: 229 counts a second, the ticks and the roar of the dense train at its loudest."));
}
// The missing man's pickup, noted, is called in at the next CB or the station's phone: the county sends a unit, and his people's
// twenty dollars for word of it comes through the station (FS47FreeformSession::SheriffTrust counts it), inside the week's cap.
void FS47Happenings::StepReport()
{
 if(!Now.Id.IsEmpty()||!M->Freeform||M->ModalOpen())return;
 FSite* S=nullptr;for(FSite& X:Sites)if(X.Kind==TEXT("missing")&&X.Variant==TEXT("noted"))S=&X;
 if(!S||!CanHearCb()||(M->CB.IsValid()&&M->CB->bBusy))return;
 auto* F=M->Freeform.Get();
 S->Variant=TEXT("reported");S->bDone=true;
 const FString Named=Spoken(S->Title);
 if(M->UI)M->UI->Toast(FString::Printf(TEXT("You call it in on channel nine: the blue pickup by %s."),*Named),5);
 const int32 Paid=F->EarnSide(20,TEXT("pickup reward"));
 Cb({S47HapPay::ReportCb(Paid,Named)},TEXT("woman"),false);
 if(M->UI){const FString Cap=S47HapPay::Short(Paid,20,TEXT("word of the pickup"));if(!Cap.IsEmpty())M->UI->Toast(Cap,5);}
 F->RecordEvidence(FString::Printf(TEXT("missing_reported_d%d"),S->Night),S47HapPay::ReportFound(Paid,S->Title));
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening missing_person: called in to the county, $%d"),Paid);
 M->RequestAutosave();
}
// The scene owns what was drawn, and may be gone already: nothing in the world is touched here.
FS47Happenings::~FS47Happenings(){Life.Reset();Alive.Reset();SpineFencePale.Body.Reset();SpineFencePale.Web.Reset();SpineFencePale.bActive=false;}
const TArray<FString>& FS47Happenings::Ids()
{
 static const TArray<FString> L={TEXT("car_dies"),TEXT("clock_ahead"),TEXT("cattle_ring"),TEXT("cb_stranded"),TEXT("cb_echo"),TEXT("landing"),TEXT("hitchhiker"),TEXT("stranded_rv"),TEXT("humor"),
  // The rest of NATTHENDELSER-31 (2, 6, 10, 12, 14 to 22, 24 to 26): Tom 8 November, all 31.
  TEXT("dogs_hush"),TEXT("phone_empty"),TEXT("carcass"),TEXT("house_lit"),TEXT("horizon_figure"),TEXT("cinema_film"),TEXT("room6_tv"),TEXT("town_blackout"),
  TEXT("array_burst"),TEXT("am_caller"),TEXT("hood_warm"),TEXT("truck_tracks"),TEXT("animals_flee"),TEXT("car_light"),TEXT("dust_devil"),TEXT("missing_person"),
  // On foot, a danger (Tom's critics, 8 November: M1 had none for a player on foot).
  TEXT("figure_near"),
  // N1110 (N1110-3): the three camera moments (their scripts: eyes_window, beam_figure, dish_lights in Content/Director/Events).
  TEXT("eyes_window"),TEXT("beam_figure"),TEXT("dish_lights"),
  // GLIMPSE-ROAD-20261109: at the wheel, something crosses the road far ahead in the lights (S47RoadGlimpse).
  TEXT("road_glimpse"),
  // M7: the first big night, once in a game on night 2 or 3 (S47BigNight.cpp).
  TEXT("big_night"),
  // NIGHT31-PLACES-20261114: the nine at their places beyond the farm (S47NightPlaces.cpp).
  TEXT("windmill_knock"),TEXT("school_swing"),TEXT("mine_knock"),TEXT("bay_door"),TEXT("cemetery_lamp"),TEXT("shack_lamp"),TEXT("road_flare"),TEXT("cairn_stones"),TEXT("trough_birds"),
  // ARCADE-WAKES-20261122: the cabinet outside the Mesa Diner wakes (S47ArcadeWakes.cpp).
  S47ArcadeWakes::Id};
 return L;
}
double FS47Happenings::LastFalseAlarmAt() const{return Calm.IsValid()?Calm->LastAlarmAt():-1e9;}
bool FS47Happenings::LiveHere(double Radius,FString& OutId,FString& OutKey) const
{
 if(!Now.Id.IsEmpty()&&!Now.bDone)
 {
  double X=0,Z=0;
  if(Now.bSeen||(PlayerRoad(X,Z)&&FVector2D::Distance(FVector2D(X,Z),FVector2D(Now.X,Now.Z))<=Radius))
  {OutId=Now.Id;OutKey=FString::Printf(TEXT("%s#%d@%.0f"),*Now.Id,Now.Serial,Now.Clock);return true;}
 }
 if(Uneasy.I>=0){if(const TCHAR* U=UneaseId(Uneasy.I)){OutId=U;OutKey=FString::Printf(TEXT("%s@%.0f"),U,Uneasy.Clock);return true;}}
 return false;
}
bool FS47Happenings::IsDanger(const FString& Id){return Id==TEXT("cb_echo")||Id==TEXT("hitchhiker")||Id==TEXT("car_light")||Id==TEXT("figure_near");}
// ---------------------------------------------------------------- saving
void FS47Happenings::Begin(const S47J::FObj& Saved)
{
 Stop();Life=MakeShared<uint8>(0);
 Now=FActive();Sites.Reset();Past.Reset();LastDays.Reset();Deeds.Reset();Plan.Reset();Says.Reset();GeigerNoted.Reset();TryAt.Reset();LateTryClock=0;
 SitHeld.Reset();SitHeldClock=-1; // LEAD-FIX-20261110
 LeadNow=FLead();WordNight=0;WordTry=0; // CHAIN-5B-20261109
 PlaceWordNight.Reset(); // NIGHT31-PLACES review
 FloorNight=NoticedNight=FloorNoneNight=0;FloorTryClock=0;bFloorTry=false;FloorWarned.Empty(); // M1-FLOOR-20261112
 HoodNight=0;Uneasy=FUneasy();UneaseOnce.Reset();UneaseDone.Reset();UneasePool.Reset();UneaseAt.Reset();UneaseNight=UneaseWant=DangerSeen=0;DangerClock=-1e9;UneaseTry=0;UneaseClock=-1e9;UneaseWarn=FUneaseWarn();UneaseWarnTry=0;bWarnTry=false;UneaseWarnedNight=0;WarnFollowEvent.Reset();WarnFollowAt=-1;WarnFollowTry=0;WarnFollowNight=0;OutsideSince=TruckAwaySince=-1;bWasDriving=bWasIndoors=bChairUp=false;
 Serial=0;HumorNight=-100;EchoFrom=0;LateNight=0;PlanNight=0;AheadNight=0;AheadSeconds=0;bLate=false;bEchoArmed=false;HumorKind.Empty();LastArea.Empty();
 MetTotal=0;HumorSeen.Reset();GhostNight=0;UneaseLast.Reset();Cues.Reset();LateAt=24.5;bLateHush=false;ReturnedAt=-1e9;ReturnedAway=0;
 Glimpse=S47RoadGlimpse::FPlan();Paced=0;NearK=1;DangerAt=-1;Tally=FTally();NoticedSerials.Reset();RefusedSaid.Reset();LateDrawSaid.Reset();LoopsOn.Reset();SoundNext=0;HeldTips.Reset();ReachAsked.Reset();ReachDueAt.Reset();ReachToldTonight=0;ReachNight=0;ReachTryAt=0;AmWordNight=0;CallsDue.Reset();CallGen=S47Hap::NextCallGen();FigureSeen.Reset();FigureSeenFor=0;SwapTry=0;RumorTry=0;RedrawNight=RedrawCount=0;FigureNudgeAt=0;SiteRefused.Reset(); // M1-WHEREIAM-20261122
 LullNight=0;LullCount=0;LullBaseH=-1;LullLastNight=0;LullLastH=-1;LullTryClock=0;LullHoldH=-1; // M1-LULL-20261122
 TapeLullNight=TapeLullDone=0;TapeFromH=-1; // TAPE-LULL-20261124
 DimLeft=0;bDimmed=false;Dose=0;Needle=0;GmMeter=0;GeigerUpFor=0;GeigerNoteIn=0;bGeigerUp=false;bGeigerHeld=false;bDevGeiger=false;bGeigerAway=false;bGmRoar=false;GeigerLevel=GeigerSaid=0;
 Survey.Reset();TakenSeen=-1;bSleeveSaid=false; // GEIGER-USE-20261114
 QGrade.Reset();GradeRelease();bGradeForce=bGradeAlone=false;GradeDevPlace.Empty();bGradeShown=bGradeVisorShown=bGradeHolesShown=false;GradeFileKinds=GradeNeedleNight=0;GradeCallTry=GradeNeedleIn=0;GradeNearM=1e9;bGradeTaking=false; // SCEN-GRADE-20261122
 CGuard.Reset();bGuardStart=bGuardLive=bGuardHiss=false;GuardBeatAt=GuardTry=GuardCallTry=0;CoyAge=-1;GuardRefusedNight=0; // SCEN-CATTLEGUARD-20261121
 SiegeS.Load(S47J::Obj(Saved,TEXT("siege")));bSiegeTaking=false; // SCEN-SIEGE-20261122 (optional: an older save, or none, starts it afresh)
 SiegeReset(); // SCEN-SIEGE-20261122: its try-timers run on Paced, begun again at 0 above
 PumpStop();PumpS.Reset();PumpW.Reset(); // SCEN-PUMP-20261122
 CMan.Reset();bCairnShown=bCairnChord=false;CairnAtX=CairnAtZ=CairnChordAt=0; // SCEN-CAIRN-20261121
 SYard.Reset();bYardEnded=YardSawBody=false;YardGroupNight=YardGroupCount=YardSwingDir=YardSwingBeat=0;YardUp=0;YardCallTry=YardSwingAge=YardSwingPrev=YardBellKick=0; // SCEN-SCHOOLYARD-20261121
 SMan.Reset();bShadowShown=bShadowLoop=bShadowProj=false;ShadowTipNight=0;ShadowRaggedNext=0; // SCEN-SHADOWMAN-20261121
 Haul.Reset();bHaulTest=false;HaulW.Reset(); // SCEN-HAULROAD-20261122
 Ce5L.Reset();ExN.Reset();bCe5Shown=false;Ce5Blink=0;Ce5Pip=0;ExShown=ExPhase=ExTimes=ExBlink=ExDish=ExVariant=0;ExArea.Empty();bExTruckLit=bExCattle=bExPrints=bExMorning=false;ExNoteClock=0; // SCEN-CE5-20261121
 RedHillStop();RHill.Reset(); // SCEN-REDHILL-20261122
 ResetBig();
 SpineDone.Reset();SpineSlipsRead.Reset();SpineMissed.Reset();SpineOpen.Reset();SpineBigKeyNight=-1; // TOM-1127-22
 SpineBeats=S47SpineBeats::FState();SpineSeesFor=SpineDrownTry=SpineVisitTry=0;SpineCacheNight=-1;SpineLiveBits=SpineRefusedBits=0;SpineCacheAt=-1;SpinePaleSaid=false;StopSpineFencePale();N3AwayPrevClock=-1.; // TOM-1127-22 (s47.spine.Weeks24b): a new game has none
 PlaceWaits.Reset();WaitsLoaded.Reset();WaitsLoadedNight=0; // INTEG-FIX-20261201
 FirstDay=FFirstDayNow();FirstDay.bLoaded=Saved.IsValid(); // D46-20261110 (D46-3)
 FirstHourLog.Reset();FirstHourLog.Reserve(64);FhBlinkN=FhClacks=0;bFhFigure=false;FhHow=EFirstHow::Heard; // FIRSTHOUR-20261122
 LoadFirstHour(Saved); // FIRSTHOUR-20261122 (review): the held chores' pay and the morning's steps (optional: an older save has neither)
 if(Saved.IsValid())
 {
  Survey.Load(S47J::Obj(Saved,TEXT("geiger"))); // GEIGER-USE-20261114 (optional)
  QGrade.Load(S47J::Obj(Saved,TEXT("grade")));GradeFileKinds=QGrade.Kinds(); // SCEN-GRADE-20261122 (optional: an older save has none)
  CGuard.Load(S47J::Obj(Saved,TEXT("cguard"))); // SCEN-CATTLEGUARD-20261121 (optional: an older save has none)
  PumpS.Load(S47J::Obj(Saved,TEXT("pump"))); // SCEN-PUMP-20261122 (optional: an older save has none)
  CMan.Load(S47J::Obj(Saved,TEXT("cairnman"))); // SCEN-CAIRN-20261121 (optional: an older save has none)
  SYard.Load(S47J::Obj(Saved,TEXT("schoolyard"))); // SCEN-SCHOOLYARD-20261121 (optional)
  SMan.Load(S47J::Obj(Saved,TEXT("shadowman"))); // SCEN-SHADOWMAN-20261121 (optional)
  Haul.Load(S47J::Obj(Saved,TEXT("haulroad"))); // SCEN-HAULROAD-20261122 (optional)
  Ce5L.Load(S47J::Obj(Saved,TEXT("ce5")));ExN.Load(S47J::Obj(Saved,TEXT("exposed"))); // SCEN-CE5-20261121 (optional)
  RHill.Load(S47J::Obj(Saved,TEXT("redhill"))); // SCEN-REDHILL-20261122 (optional)
  LoadBig(S47J::Obj(Saved,TEXT("big")));
  // TOM-1127-22: the spine's own rows (optional: an older save has none)
  for(const double D:S47J::Nums(Saved,TEXT("spineDone")))if(D>=1&&D<=30)SpineDone.Add(int32(D));
  for(const double D:S47J::Nums(Saved,TEXT("spineSlips")))if(D>=1&&D<=30)SpineSlipsRead.Add(int32(D));
  for(const double D:S47J::Nums(Saved,TEXT("spineOpen")))if(D>=1&&D<=30)SpineOpen.Add(int32(D));
  {
   const TArray<double> MissN=S47J::Nums(Saved,TEXT("spineMissN"));const TArray<FString> MissT=S47J::Strs(Saved,TEXT("spineMissT"));
   for(int32 I=0;I<MissN.Num();++I)if(MissN[I]>=1&&MissN[I]<=30)SpineMissed.Add(int32(MissN[I]),MissT.IsValidIndex(I)?MissT[I].Left(120):FString());
  }
  SpineBeats=S47SpineBeats::Load(S47J::Obj(Saved,TEXT("spineBeats"))); // TOM-1127-22 (s47.spine.Weeks24b; optional: an older save has none)
  // INTEG-FIX-20261201 (s47.tension.Triggers): tonight's offers waiting at their place (optional)
  WaitsLoadedNight=FMath::Clamp(S47J::Int(Saved,TEXT("placeWaitsNight")),0,100000);
  for(const FString& W:S47J::Strs(Saved,TEXT("placeWaits")))if(Ids().Contains(W)&&WaitsLoaded.Num()<32)WaitsLoaded.AddUnique(W);
  const S47J::FObj Last=S47J::Obj(Saved,TEXT("last"));
  for(const FString& Id:Ids()){const int32 D=S47J::Int(Last,*Id,0);if(D>=1&&D<100000)LastDays.Add(Id,D);}
  Serial=FMath::Clamp(S47J::Int(Saved,TEXT("serial")),0,1000000);
  HumorNight=S47J::Int(Saved,TEXT("humor"),-100);
  bEchoArmed=S47J::Bool(Saved,TEXT("echo"));EchoFrom=FMath::Max(0,S47J::Int(Saved,TEXT("echoFrom")));
  AheadNight=FMath::Max(0,S47J::Int(Saved,TEXT("aheadNight")));AheadSeconds=FMath::Clamp(S47J::Num(Saved,TEXT("ahead")),0.,7200.);
  for(const FString& D:S47J::Strs(Saved,TEXT("deeds")))if(!D.IsEmpty()&&D.Len()<200&&Deeds.Num()<6)Deeds.Add(D);
  for(const FString& U:S47J::Strs(Saved,TEXT("uneaseOnce")))if(U==TEXT("name")||U==TEXT("note"))UneaseOnce.AddUnique(U);
  UneaseNight=FMath::Max(0,S47J::Int(Saved,TEXT("uneaseNight")));
  // UNEASE-20261114: when the last piece came, for the gap between two; an older save has none (the gap holds from now on).
  {const double Uc=S47J::Num(Saved,TEXT("uneaseClock"),-1e9);UneaseClock=FMath::IsFinite(Uc)&&Uc>=0&&Uc<1e8?Uc:-1e9;}
  UneaseWarnedNight=FMath::Clamp(S47J::Int(Saved,TEXT("uneaseWarned")),0,100000); // UNEASE-WARN-20261117
  LateNight=FMath::Max(0,S47J::Int(Saved,TEXT("lateNight")));bLate=S47J::Bool(Saved,TEXT("late"));
  MetTotal=FMath::Clamp(S47J::Int(Saved,TEXT("met")),0,10000);GhostNight=FMath::Max(0,S47J::Int(Saved,TEXT("ghostNight")));
  for(const FString& H:S47J::Strs(Saved,TEXT("humorSeen")))if((H==TEXT("car")||H==TEXT("singer")||H==TEXT("crossing")||H==TEXT("pump"))&&!HumorSeen.Contains(H))HumorSeen.Add(H);
  {
   const S47J::FObj U=S47J::Obj(Saved,TEXT("uneaseLast"));
   if(U.IsValid())for(const auto& KV:U->Values){const int32 I=FCString::Atoi(*KV.Key);double N=0;if(I>=0&&I<UneaseCount()&&KV.Value.IsValid()&&KV.Value->TryGetNumber(N)&&N>0&&N<100000)UneaseLast.Add(I,int32(N));}
  }
  for(const double U:S47J::Nums(Saved,TEXT("uneaseDone")))if(U>=0&&U<UneaseCount()&&UneaseDone.Num()<4)UneaseDone.AddUnique(int32(U));
  // CHAIN-1-20261109: tonight's lead as it was drawn, so that a Continue does not move it. An older save has none: drawn again.
  {
   const S47J::FObj L=S47J::Obj(Saved,TEXT("lead"));
   if(L.IsValid())
   {
    FLead T;T.Night=S47J::Int(L,TEXT("night"));T.Kind=S47J::Str(L,TEXT("kind")).Left(32);T.Place=S47J::Str(L,TEXT("place")).Left(64);T.bPointed=S47J::Bool(L,TEXT("pointed"));
    TMap<FString,double> One;One.Add(T.Kind,0.);
    if(T.IsSet()&&T.Night<100000&&LeadKindOf(One)==T.Kind)LeadNow=T;
   }
  }
  WordNight=FMath::Clamp(S47J::Int(Saved,TEXT("wordNight")),0,100000); // CHAIN-5B-20261109: an older save has none (0)
  // M1-FLOOR-20261112: an older save has neither (0): the floor may come tonight, as before it would have been asked.
  FloorNight=FMath::Clamp(S47J::Int(Saved,TEXT("floorNight")),0,100000);NoticedNight=FMath::Clamp(S47J::Int(Saved,TEXT("noticedNight")),0,100000);
  // LOOP-4-20261109: what stood out there and has gone, x, z and night in threes.
  {const TArray<double> P=S47J::Nums(Saved,TEXT("past"));for(int32 I=0;I+2<P.Num()&&Past.Num()<MostPast;I+=3)if(FMath::IsFinite(P[I])&&FMath::IsFinite(P[I+1])&&FMath::Abs(P[I])<1e5&&FMath::Abs(P[I+1])<1e5&&P[I+2]>=1&&P[I+2]<100000)Past.Add({P[I],P[I+1],int32(P[I+2])});}
  for(const auto& V:S47J::Arr(Saved,TEXT("sites")))
  {
   if(!V.IsValid()||V->Type!=EJson::Object)continue;
   const S47J::FObj O=V->AsObject();
   FSite S;S.Kind=S47J::Str(O,TEXT("kind"));S.Variant=S47J::Str(O,TEXT("variant"));S.Place=S47J::Str(O,TEXT("place"));S.Title=S47J::Str(O,TEXT("title"));
   S.Night=S47J::Int(O,TEXT("night"));S.Serial=S47J::Int(O,TEXT("serial"));S.X=S47J::Num(O,TEXT("x"));S.Z=S47J::Num(O,TEXT("z"));S.Yaw=S47J::Num(O,TEXT("yaw"));
   S.Az=S47J::Num(O,TEXT("az"),-1);S.Spread=S47J::Num(O,TEXT("spread"));S.Until=S47J::Num(O,TEXT("until"));
   S.bFound=S47J::Bool(O,TEXT("found"));S.bDone=S47J::Bool(O,TEXT("done"));S.bHeard=S47J::Bool(O,TEXT("heard"));
   // Before a landing's bearing was set as it came down, a bearing on it meant it was known.
   S.bKnown=O->HasField(TEXT("known"))?S47J::Bool(O,TEXT("known")):S.Az>=0;
   // MAP-DONE-CIRCLES-20261124: when its mark was found; an older save's found mark takes the clock it is loaded at
   {const double Mk=S47J::Num(O,TEXT("markAt"),-1);S.MarkAt=FMath::IsFinite(Mk)&&Mk>=0?Mk:-1;}
   if(S.MarkAt<0&&S.Kind==TEXT("burst")&&M&&M->Freeform&&M->Freeform->HasFinding(BurstMarkKey(S.Night)))S.MarkAt=M->Freeform->Clock();
   {const double Ms=S47J::Num(O,TEXT("missedAt"),-1);S.MissedAt=FMath::IsFinite(Ms)&&Ms>=0?Ms:-1;} // EVENTS-WAIT-20261127
   const bool bKind=S.Kind==TEXT("landing")||S.Kind==TEXT("truck")||S.Kind==TEXT("rv")||S.Kind==TEXT("cattle")||S.Kind==TEXT("carcass")||S.Kind==TEXT("houselit")||S.Kind==TEXT("cinema")||S.Kind==TEXT("missing")||S.Kind==TEXT("tracks")||S.Kind==TEXT("burst")||S.Kind==TEXT("bigmark")||S.Kind==TEXT("roadtracks")
    ||S.Kind==TEXT("cairnring")||S.Kind==TEXT("deadbirds") // NIGHT31-PLACES-20261114
    ||(S.Kind==S47Hap::SpineMissKind&&S.MissedAt>=0); // TOM-1127-22: a spine row's miss, pencilled
   S.bRumored=S.bHeard&&S47J::Bool(O,TEXT("rumored"));
   if(bKind&&S.Night>0&&FMath::IsFinite(S.X)&&FMath::IsFinite(S.Z)&&FMath::Abs(S.X)<1e5&&FMath::Abs(S.Z)<1e5&&FMath::IsFinite(S.Until)&&Sites.Num()<16)Sites.Add(S);
  }
  // What was on when it was saved, if it can carry on (S47Hap::Resumable): otherwise it may be drawn again.
  const S47J::FObj Was=S47J::Obj(Saved,TEXT("now"));
  if(Was.IsValid())
  {
   FActive A;A.Id=S47J::Str(Was,TEXT("id"));A.Variant=S47J::Str(Was,TEXT("variant"));A.Place=S47J::Str(Was,TEXT("place")).Left(64);A.Title=S47J::Str(Was,TEXT("title")).Left(120);
   A.Stage=FMath::Clamp(S47J::Int(Was,TEXT("stage")),0,9);A.Serial=S47J::Int(Was,TEXT("serial"));
   A.Age=S47J::Num(Was,TEXT("age"));A.Len=S47J::Num(Was,TEXT("len"));A.X=S47J::Num(Was,TEXT("x"));A.Z=S47J::Num(Was,TEXT("z"));A.Yaw=S47J::Num(Was,TEXT("yaw"));A.Clock=S47J::Num(Was,TEXT("clock"));
   A.At=FVector(S47J::Num(Was,TEXT("ax")),S47J::Num(Was,TEXT("ay")),S47J::Num(Was,TEXT("az")));A.bSeen=S47J::Bool(Was,TEXT("seen"));A.bMet=S47J::Bool(Was,TEXT("met"));A.bDanger=IsDanger(A.Id);
   A.bInside=S47J::Bool(Was,TEXT("inside")); // FIX10-9 (→ M3): an older save has none (false)
   const bool bFinite=FMath::IsFinite(A.Age)&&FMath::IsFinite(A.Len)&&FMath::IsFinite(A.X)&&FMath::IsFinite(A.Z)&&!A.At.ContainsNaN()&&A.Len>0&&A.Len<86400&&FMath::Abs(A.X)<1e5&&FMath::Abs(A.Z)<1e5;
   // A figure on the rise saved with Tom's Nordic or Cosmic, loaded in a build without them (the private TripoNew models are kept
   // out of Git): the shade stands there instead, as a new one would be drawn (FigureFor); without the shade's body either, it is
   // not carried on at all, so that nothing unseen is seen (critic round 7).
   bool bBody=true;
   if(A.Id==TEXT("horizon_figure"))
   {
    if(!A.Variant.IsEmpty()){const TCHAR* P=S47RoadGlimpse::PathOf(A.Variant);if(!P||!S47Hap::Exists(P))A.Variant.Reset();}
    bBody=S47Hap::Exists(S47RoadGlimpse::ShadePath())||!A.Variant.IsEmpty(); // SHADE-NEW-20261203: the shade's body, new or old
   }
   if(Ids().Contains(A.Id)&&S47Hap::Resumable(A.Id,A.Variant)&&bFinite&&bBody){A.Age=FMath::Clamp(A.Age,0.,A.Len);Now=A;}
  }
 }
 if(M&&IsValid(M->Web.Get())&&Scene.Get()!=M->Web.Get()){Props.Reset();Scene=M->Web;}
 if(M)Sight.Init(M);
 // The room's television, carried on: its sound again.
 if(Now.Id==TEXT("room6_tv")&&M&&IsValid(M->Audio)&&!IsEngineExitRequested())M->Audio->TvHiss(Now.At);
 // The counter's own key (S47Keys "counter"), once: through the session, so that a new one finds it too.
 if(M&&!M->Keys.ContainsByPredicate([](const US47Main::FKeyHandler& K){return K.Action==FName(TEXT("counter"));}))
 {
  US47Main* Owner=M;
  M->OnAction(TEXT("counter"),[Owner]{return IsValid(Owner)&&Owner->IsFreeform()&&Owner->Freeform&&Owner->Freeform->Happenings&&Owner->Freeform->Happenings->ToggleCounter();});
 }
}
S47J::FObj FS47Happenings::Save() const
{
 auto O=S47J::New();
 if(!LastDays.IsEmpty()){auto L=S47J::New();for(const auto& KV:LastDays)S47J::Set(L,*KV.Key,KV.Value);S47J::Set(O,TEXT("last"),L);}
 if(Serial>0)S47J::Set(O,TEXT("serial"),Serial);
 if(HumorNight>0)S47J::Set(O,TEXT("humor"),HumorNight);
 if(bEchoArmed){S47J::Set(O,TEXT("echo"),true);S47J::Set(O,TEXT("echoFrom"),EchoFrom);}
 if(AheadSeconds>0){S47J::Set(O,TEXT("aheadNight"),AheadNight);S47J::Set(O,TEXT("ahead"),AheadSeconds);}
 if(!Deeds.IsEmpty())S47J::Set(O,TEXT("deeds"),Deeds);
 if(!UneaseOnce.IsEmpty())S47J::Set(O,TEXT("uneaseOnce"),UneaseOnce);
 if(!UneaseDone.IsEmpty()){TArray<double> Done;for(const int32 U:UneaseDone)Done.Add(U);S47J::Set(O,TEXT("uneaseNight"),UneaseNight);S47J::Set(O,TEXT("uneaseDone"),Done);}
 if(UneaseClock>=0)S47J::Set(O,TEXT("uneaseClock"),UneaseClock); // UNEASE-20261114
 if(UneaseWarnedNight>0)S47J::Set(O,TEXT("uneaseWarned"),UneaseWarnedNight); // UNEASE-WARN-20261117: the night tonight's forewarning came
 if(!UneaseLast.IsEmpty()){auto U=S47J::New();for(const auto& KV:UneaseLast)S47J::Set(U,*FString::FromInt(KV.Key),KV.Value);S47J::Set(O,TEXT("uneaseLast"),U);}
 if(LateNight>0){S47J::Set(O,TEXT("lateNight"),LateNight);if(bLate)S47J::Set(O,TEXT("late"),true);}
 if(MetTotal>0)S47J::Set(O,TEXT("met"),MetTotal);
 if(GhostNight>0)S47J::Set(O,TEXT("ghostNight"),GhostNight);
 if(!HumorSeen.IsEmpty())S47J::Set(O,TEXT("humorSeen"),HumorSeen);
 if(const S47J::FObj Big=SaveBig())S47J::Set(O,TEXT("big"),Big);
 // TOM-1127-22: the spine's own rows
 if(!SpineDone.IsEmpty()){TArray<double> D;for(const int32 N:SpineDone)D.Add(N);S47J::Set(O,TEXT("spineDone"),D);}
 if(!SpineSlipsRead.IsEmpty()){TArray<double> D;for(const int32 N:SpineSlipsRead)D.Add(N);S47J::Set(O,TEXT("spineSlips"),D);}
 if(!SpineOpen.IsEmpty()){TArray<double> D;for(const int32 N:SpineOpen)D.Add(N);S47J::Set(O,TEXT("spineOpen"),D);}
 if(!SpineMissed.IsEmpty()){TArray<double> MissN;TArray<FString> MissT;for(const TPair<int32,FString>& Miss:SpineMissed){MissN.Add(Miss.Key);MissT.Add(Miss.Value);}S47J::Set(O,TEXT("spineMissN"),MissN);S47J::Set(O,TEXT("spineMissT"),MissT);}
 if(const S47J::FObj Beats=S47SpineBeats::Save(SpineBeats))S47J::Set(O,TEXT("spineBeats"),Beats); // TOM-1127-22 (s47.spine.Weeks24b)
 // INTEG-FIX-20261201 (s47.tension.Triggers): tonight's offers waiting at their place, with their night
 if(!PlaceWaits.IsEmpty()&&PlanNight>0){S47J::Set(O,TEXT("placeWaitsNight"),PlanNight);S47J::Set(O,TEXT("placeWaits"),PlaceWaits.Array());}
 else if(!WaitsLoaded.IsEmpty()&&WaitsLoadedNight>0){S47J::Set(O,TEXT("placeWaitsNight"),WaitsLoadedNight);S47J::Set(O,TEXT("placeWaits"),WaitsLoaded);} // (saved again before tonight's plan)
 if(LeadNow.IsSet()){auto L=S47J::New();S47J::Set(L,TEXT("night"),LeadNow.Night);S47J::Set(L,TEXT("kind"),LeadNow.Kind);S47J::Set(L,TEXT("place"),LeadNow.Place);if(LeadNow.bPointed)S47J::Set(L,TEXT("pointed"),true);S47J::Set(O,TEXT("lead"),L);} // CHAIN-1-20261109
 if(WordNight>0)S47J::Set(O,TEXT("wordNight"),WordNight); // CHAIN-5B-20261109
 if(FloorNight>0)S47J::Set(O,TEXT("floorNight"),FloorNight); // M1-FLOOR-20261112
 if(NoticedNight>0)S47J::Set(O,TEXT("noticedNight"),NoticedNight);
 if(!Past.IsEmpty()){TArray<double> P;for(const FStir& X:Past){P.Add(FMath::RoundToDouble(X.X*10)/10);P.Add(FMath::RoundToDouble(X.Z*10)/10);P.Add(X.Night);}S47J::Set(O,TEXT("past"),P);} // LOOP-4-20261109
 if(!Now.Id.IsEmpty()&&!Now.bForced&&S47Hap::Resumable(Now.Id,Now.Variant))
 {
  auto N=S47J::New();
  S47J::Set(N,TEXT("id"),Now.Id);if(!Now.Variant.IsEmpty())S47J::Set(N,TEXT("variant"),Now.Variant);if(!Now.Place.IsEmpty())S47J::Set(N,TEXT("place"),Now.Place);if(!Now.Title.IsEmpty())S47J::Set(N,TEXT("title"),Now.Title);
  S47J::Set(N,TEXT("stage"),Now.Stage);S47J::Set(N,TEXT("serial"),Now.Serial);S47J::Set(N,TEXT("age"),Now.Age);S47J::Set(N,TEXT("len"),Now.Len);
  S47J::Set(N,TEXT("x"),Now.X);S47J::Set(N,TEXT("z"),Now.Z);S47J::Set(N,TEXT("yaw"),Now.Yaw);S47J::Set(N,TEXT("clock"),Now.Clock);
  S47J::Set(N,TEXT("ax"),Now.At.X);S47J::Set(N,TEXT("ay"),Now.At.Y);S47J::Set(N,TEXT("az"),Now.At.Z);
  if(Now.bSeen)S47J::Set(N,TEXT("seen"),true);if(Now.bMet)S47J::Set(N,TEXT("met"),true);
  if(Now.bInside)S47J::Set(N,TEXT("inside"),true); // FIX10-9 (→ M3)
  S47J::Set(O,TEXT("now"),N);
 }
 if(!Sites.IsEmpty())
 {
  TArray<TSharedPtr<FJsonValue>> List;
  for(const FSite& S:Sites)
  {
   auto X=S47J::New();S47J::Set(X,TEXT("kind"),S.Kind);if(!S.Variant.IsEmpty())S47J::Set(X,TEXT("variant"),S.Variant);if(!S.Place.IsEmpty())S47J::Set(X,TEXT("place"),S.Place);S47J::Set(X,TEXT("title"),S.Title);
   S47J::Set(X,TEXT("night"),S.Night);S47J::Set(X,TEXT("serial"),S.Serial);S47J::Set(X,TEXT("x"),S.X);S47J::Set(X,TEXT("z"),S.Z);S47J::Set(X,TEXT("yaw"),S.Yaw);
   S47J::Set(X,TEXT("az"),S.Az);S47J::Set(X,TEXT("spread"),S.Spread);S47J::Set(X,TEXT("until"),S.Until);
   if(S.bFound)S47J::Set(X,TEXT("found"),true);if(S.bDone)S47J::Set(X,TEXT("done"),true);if(S.bHeard)S47J::Set(X,TEXT("heard"),true);
   if(S.bRumored)S47J::Set(X,TEXT("rumored"),true);
   S47J::Set(X,TEXT("known"),S.bKnown);
   if(S.MarkAt>=0)S47J::Set(X,TEXT("markAt"),S.MarkAt); // MAP-DONE-CIRCLES-20261124
   if(S.MissedAt>=0)S47J::Set(X,TEXT("missedAt"),S.MissedAt); // EVENTS-WAIT-20261127
   List.Add(MakeShared<FJsonValueObject>(X));
  }
  O->SetArrayField(TEXT("sites"),List);
 }
 if(const S47J::FObj G=Survey.Save();G.IsValid())S47J::Set(O,TEXT("geiger"),G); // GEIGER-USE-20261114
 if(const S47J::FObj G=QGrade.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("grade"),G); // SCEN-GRADE-20261122
 if(const S47J::FObj G=CGuard.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("cguard"),G); // SCEN-CATTLEGUARD-20261121
 if(const S47J::FObj G=SiegeS.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("siege"),G); // SCEN-SIEGE-20261122
 if(const S47J::FObj G=PumpS.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("pump"),G); // SCEN-PUMP-20261122
 if(const S47J::FObj G=CMan.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("cairnman"),G); // SCEN-CAIRN-20261121
 if(const S47J::FObj G=SYard.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("schoolyard"),G); // SCEN-SCHOOLYARD-20261121
 if(const S47J::FObj G=SMan.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("shadowman"),G); // SCEN-SHADOWMAN-20261121
 if(const S47J::FObj G=Haul.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("haulroad"),G); // SCEN-HAULROAD-20261122
 if(const S47J::FObj G=Ce5L.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("ce5"),G); // SCEN-CE5-20261121
 if(const S47J::FObj G=ExN.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("exposed"),G);
 if(const S47J::FObj G=RHill.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("redhill"),G); // SCEN-REDHILL-20261122
 SaveFirstHour(O); // FIRSTHOUR-20261122 (review)
 return O;
}
void FS47Happenings::Stop()
{
 CallGen=S47Hap::NextCallGen(); // ANYWHERE-20261108: no call still on its way is heard by what follows
 Life.Reset();
 PumpStop(); // SCEN-PUMP-20261122: the lift's hold on the view and the hum do not outlive the run
 // SCEN-SHADOWMAN: a forewarning under way (the projector's loop, the Plaza's forced show) does not outlive the run that began it.
 if(!IsEngineExitRequested()&&!GExitPurge){if(bShadowLoop&&IsValid(M)&&IsValid(M->Audio))M->Audio->Stop(TEXT("shadowProjector"),.3f);if(bShadowProj)S47TownRemodel::SetShowForced(TEXT("cinema"),false);bShadowLoop=bShadowProj=false;}
 SiegeStop(); // SCEN-SIEGE-20261122: its own bodies and lamps (nothing at process exit)
 RedHillStop(); // SCEN-REDHILL-20261122: its mist, the camera's grade, the lamp's sag and the legs do not outlive the run (it asks for the engine's exit itself)
 // The big night's hold on SARO's power, the truck's lamps and the motors is let go first, whatever else is.
 EndBigEffects();
 // At process exit the object array may already be gone: IsValid(M) itself faults there (seen in the Reyes and journey runs
 // after the test passed). Only plain state is reset then.
 if(IsEngineExitRequested()||GExitPurge){S47Gaze::ClosePrefix(TEXT("place:"),true);StopSpineFencePale();N3AwayPrevClock=-1.;DriveOutIdleSrc.Reset();DriveOutIdleGain.Reset();DriveOutIdlePan.Reset();bDriveOutIdle=bDriveOutIdleTried=false;Uneasy=FUneasy();bChairUp=false;bDimmed=false;DimLeft=0;LoopsOn.Reset();bGmRoar=false;Now=FActive();Says.Reset();FirstDay.bMotors=false;FirstDay.Later.Reset();return;}
 if(IsValid(M))GradeRelease(); // SCEN-GRADE-20261122: the held legs, the hum and the lamp's flicker given back
 if(bDimmed&&IsValid(M)&&IsValid(M->World)&&!IsEngineExitRequested()){M->World->Trouble.Dim=1;}
 if(!Now.Id.IsEmpty()&&IsValid(M)&&IsValid(M->Audio)&&!IsEngineExitRequested())M->Audio->Stop(TEXT("hapEngine"),.2f);
 if(Uneasy.I>=0&&IsValid(M)&&!IsEngineExitRequested()&&!IsGarbageCollecting())EndUneasy();
 Uneasy=FUneasy();bChairUp=false;
 bDimmed=false;DimLeft=0;
 if(IsValid(M)&&IsValid(M->Audio)&&!IsEngineExitRequested())for(const FString& K:LoopsOn)M->Audio->Stop(K,.3f);
 LoopsOn.Reset();
 // D45-20261110: the counter's hiss where it pegs is its own loop (StepGeiger), not one of a site's.
 if(bGmRoar&&IsValid(M)&&IsValid(M->Audio)&&!IsEngineExitRequested())M->Audio->Stop(S47Hap::GmRoarKey,.1f);
 bGmRoar=false;
 // PLAY-1126-08: the drive-out's idling pickup does not outlive the session (Continue, the menu); it starts over when next drawn
 StopDriveOutIdle(.2);DriveOutAge=-1;DriveOutNearFor=0;DriveOutSightAsks=0;bDriveOutDev=false;
 if(!Now.Id.IsEmpty()&&IsValid(M)&&!IsEngineExitRequested()&&!IsGarbageCollecting())PutAway(Now.Id);
 EndFirstDay(); // D46-20261110: the first day's motors and what its beats had still to do
 S47Gaze::ClosePrefix(TEXT("place:")); // GAZE-20261203: a place still holding the ground as the session goes (Continue, the menu): its gaze line
 StopSpineFencePale();N3AwayPrevClock=-1.;
 Now=FActive();Says.Reset();
 if(!IsEngineExitRequested()&&!IsGarbageCollecting())HideAll();
}
// ---------------------------------------------------------------- what the rhythm reads
bool FS47Happenings::Live(const FString& Id) const
{
 if(!Now.Id.IsEmpty()&&Now.Id==Id)return true;
 const int32 Tonight=M&&M->Freeform?FS47FreeformSession::NightOf(M->Freeform->Clock()):0;
 if(Id==TEXT("clock_ahead"))return AheadSeconds>0&&AheadNight==Tonight;
 if(const TCHAR* Kind=S47Hap::SiteKindOf(Id);*Kind)return SiteOf(Kind)!=nullptr;
 return false;
}
const FString& FS47Happenings::Ground() const{return Now.Id;}
const FString& FS47Happenings::LiveVariant() const{return Now.Variant;}
bool FS47Happenings::HumorTonight() const{return M&&M->Freeform&&HumorNight==FS47FreeformSession::NightOf(M->Freeform->Clock());}
void FS47Happenings::FillRhythm(FS47RhythmNow& Out) const
{
 for(const auto& KV:LastDays)Out.LastDays.Add(FName(*KV.Key),KV.Value);
 // Something humorous at a lot holds nobody else back: it waits for the player, harmless, and goes.
 if(!Now.Id.IsEmpty()&&Now.Id!=TEXT("humor")&&Out.Busy.IsNone())Out.Busy=FName(*Now.Id);
 Out.bHumorTonight=HumorTonight();
}
double FS47Happenings::DashAhead() const{return M&&M->Freeform&&AheadNight==FS47FreeformSession::NightOf(M->Freeform->Clock())?AheadSeconds:0.;}
FString FS47Happenings::DashClock(const US47Main* Main,const FString& Usual)
{
 if(!Main||!Main->IsFreeform()||!Main->Freeform||!Main->Freeform->Active()||!Main->Freeform->Happenings||Usual.IsEmpty())return Usual;
 const double Ahead=Main->Freeform->Happenings->DashAhead();
 return Ahead>0?S47Text::ClockText(FMath::Fmod(Main->Freeform->Clock()+Ahead,86400.),false):Usual;
}
const FS47Happenings::FSite* FS47Happenings::SiteOf(const FString& Kind) const
{
 for(int32 I=Sites.Num()-1;I>=0;--I)if(Sites[I].Kind==Kind)return &Sites[I];
 return nullptr;
}
FS47Happenings::FSite* FS47Happenings::SiteOf(const FString& Kind)
{
 for(int32 I=Sites.Num()-1;I>=0;--I)if(Sites[I].Kind==Kind)return &Sites[I];
 return nullptr;
}
bool FS47Happenings::HasSite(const FString& Kind) const{return SiteOf(Kind)!=nullptr;}
bool FS47Happenings::SiteHere(const FString& Kind,FVector& Out) const
{
 const FSite* S=SiteOf(Kind);
 return S&&WorldOf(S->X,S->Z,Out);
}
bool FS47Happenings::BurstLead(double At0,FString& OutPlace,FString& OutTitle,double& OutClock,int32& OutNight) const
{
 const FSite* S=SiteOf(TEXT("burst"));if(!S||S->Az<0||S->Place.IsEmpty())return false;
 const double At=S->Until-4*86400.; // the burst sets its Until four days on (ArrayBurst)
 if(At0<At||At0>=BurstNoon(At))return false;
 OutPlace=S->Place;OutClock=At;OutNight=S->Night;
 const FS47Places::FDef* D=FS47Places::Def(S->Place);OutTitle=D?FString(D->Title):S->Title;
 return true;
}
FString FS47Happenings::BurstRow(double At0,bool& bOutDone) const
{
 FString Place,Title;double At=0;int32 Night=0;bOutDone=false;
 if(!BurstLead(At0,Place,Title,At,Night))return FString();
 bOutDone=M&&M->Freeform&&M->Freeform->HasFinding(BurstMarkKey(Night));
 const FSite* S=SiteOf(TEXT("burst"));
 // PHOTO-OWN-20261120: no row while the burst keeps its answer to itself (s47.photo.QuietBurst 1); the bearing is in the finding and on the map
 return S47PhotoOwn::BurstRow(S47Hap::ClockText(At),S?S->Az:0.,Title,S47PhotoOwn::QuietBurst());
}
void FS47Happenings::BurstMarkFound(int32 Night,double Clock)
{
 for(FSite& S:Sites)if(S.Kind==TEXT("burst")&&S.Night==Night&&S.MarkAt<0&&FMath::IsFinite(Clock))S.MarkAt=Clock;
}
FString FS47Happenings::BurstMark(double Az)
{
 return FString::Printf(TEXT("Fresh since the burst: the brush is pressed flat in a ring a few yards across, the dust inside it smooth as if swept, and three small holes at its edge, evenly spaced. Standing in it, SARO's dishes are about %.0f degrees behind you, every one of them facing this way."),S47Hap::Bearing(Az+180.));
}
void FS47Happenings::FillMap(FS47MapView& View) const
{
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 const auto* Session=M?M->Freeform.Get():nullptr;
 const auto* Ask=Session&&Session->Predecessor?Session->Predecessor->ActiveAsk(Session->Clock()):nullptr;
 for(const FSite& S:Sites)
 {
  // EVENTS-WAIT-20261127: told of, waited for until dawn, and nobody came: in pencil where it was, missed.
  if(S.MissedAt>=0)
  {
   FS47MapPin P;P.East=S.X;P.South=S.Z-SaroZ;
   const FString What=S.Kind==TEXT("cattle")?TEXT("cattle"):S.Kind==TEXT("houselit")?TEXT("lit window"):S.Kind==TEXT("cinema")?TEXT("Plaza"):S.Kind==TEXT("cairnring")?TEXT("stones"):S.Kind==TEXT("deadbirds")?TEXT("birds"):S.Kind==TEXT("rv")?TEXT("camper"):S.Kind==TEXT("carcass")?TEXT("cow"):S.Kind==TEXT("bigmark")?TEXT("marks"):S.Kind==S47Hap::SpineMissKind?S.Variant:S.Kind; // (TOM-1127-22: the big night's, the spine's rows)
   P.Label=What+TEXT(", missed");P.bHeard=true;View.Pins.Add(P);
   continue;
  }
  if(S.Kind==TEXT("landing")&&S.Az>=0&&S.bKnown)
  {
   FS47MapSector Sec;Sec.Az=S.Az;Sec.Spread=S.Spread;Sec.Label=FString::Printf(TEXT("L%d"),S.Night);
   if(Session&&S.bRumored&&!S.bFound&&!S.bDone&&(S.Until<=0||Session->Clock()<S.Until))
   {
    const bool bMain=Ask&&Ask->Kind==S.Kind&&Ask->X==S.X&&Ask->Z==S.Z;
    Sec.Label+=(bMain?TEXT(" main lead: "):TEXT(" side lead: "))+Spoken(S.Title);
   }
   View.Sectors.Add(Sec);
   if(S.bFound){FS47MapPin P;P.East=S.X;P.South=S.Z-SaroZ;P.Label=TEXT("ring");View.Pins.Add(P);}
  }
  else if((S.Kind==TEXT("truck")||S.Kind==TEXT("rv")||S.Kind==TEXT("carcass")||S.Kind==TEXT("missing"))&&(S.bHeard||S.bFound)&&!S.bDone)
  {
   FS47MapPin P;P.East=S.X;P.South=S.Z-SaroZ;P.Label=S.Kind==TEXT("truck")?TEXT("CB"):S.Kind==TEXT("rv")?TEXT("camper"):S.Kind==TEXT("carcass")?TEXT("cow"):TEXT("pickup");P.bHeard=!S.bFound;View.Pins.Add(P);
  }
  // The big night's mark: the array's bearing to it once known, and the place in pencil until it is found.
  else if(S.Kind==TEXT("bigmark")&&(S.bKnown||S.bFound))
  {
   if(S.Az>=0){FS47MapSector Sec;Sec.Az=S.Az;Sec.Spread=S.Spread;Sec.Label=FString::Printf(TEXT("N%d"),S.Night);View.Sectors.Add(Sec);}
   FS47MapPin P;P.East=S.X;P.South=S.Z-SaroZ;P.Label=TEXT("mark");P.bHeard=!S.bFound;View.Pins.Add(P);
  }
  else if(S.Kind==TEXT("burst")&&S.Az>=0)
  {
   FS47MapSector Sec;Sec.Az=S.Az;Sec.Spread=S.Spread;Sec.Label=FString::Printf(TEXT("B%d"),S.Night);View.Sectors.Add(Sec);
   // BURST-FOLLOW-20261115 (Tom's map: nothing new after the burst): a pencil cross at its place, «array, 22:58», until the noon after.
   const double At=S.Until-4*86400.;
   if(M&&M->Freeform&&M->Freeform->Clock()<BurstNoon(At)){FS47MapPin P;P.East=S.X;P.South=S.Z-SaroZ;P.Label=TEXT("array, ")+S47Hap::ClockText(At);P.bInSector=true;View.Pins.Add(P);}
   S47FieldMap::FSlipCircle Ring;
   const bool bFhRing=S.Variant==TEXT("firsthour")&&FirstHourOn(); // FIRSTHOUR-20261122: the mission's own Fix circle is the ring (FS47Missions::Circle)
   if(!bFhRing&&M&&M->Freeform&&S47HapBurstCircle(SaroX,SaroZ,S.X,S.Z,S.Night,At,M->Freeform->Clock(),M->Freeform->HasFinding(BurstMarkKey(S.Night)),Ring,S.MarkAt))S47FieldMap::AddSlipCircle(View,Ring); // TOM-BURST-20261117
  }
  // The cattle seen in a ring: where they stood and which way their heads were turned, in the player's pencil. The map can be
  // laid against a landing's bearing; nothing says they agree.
  else if(S.Kind==TEXT("cattle")&&S.bFound)
  {
   FS47MapPin P;P.East=S.X;P.South=S.Z-SaroZ;P.Label=FString::Printf(TEXT("cattle %.0f"),S.Az);View.Pins.Add(P);
  }
  // M1-REACH-20261121: told of on the radio, not yet found: a pencil mark where it was said to be.
  else if(S47M1::Reach()&&(S.Kind==TEXT("cattle")||S.Kind==TEXT("houselit")||S.Kind==TEXT("cinema")||S.Kind==TEXT("cairnring")||S.Kind==TEXT("deadbirds"))&&S.bKnown&&!S.bFound&&!S.bDone)
  {
   FS47MapPin P;P.East=S.X;P.South=S.Z-SaroZ;
   P.Label=S.Kind==TEXT("cattle")?TEXT("cattle?"):S.Kind==TEXT("houselit")?TEXT("lit window"):S.Kind==TEXT("cinema")?TEXT("Plaza"):S.Kind==TEXT("cairnring")?TEXT("stones"):TEXT("birds");
   P.bHeard=true;View.Pins.Add(P);
  }
 }
 FillHaulroadMap(View); // SCEN-HAULROAD-20261122: the trail's bearing, the holes
}
// ---------------------------------------------------------------- the world
bool FS47Happenings::Driving() const{return M&&M->World&&M->World->bDriving;}
bool FS47Happenings::Outdoors() const{return M&&M->Freeform&&!(M->Freeform->Taken&&M->Freeform->Taken->Indoors());}
bool FS47Happenings::RoadOfWorld(const FVector& W,double& X,double& Z) const
{
 return M&&M->Web&&S47OpenLand::RoadOf(M->Web->Area(),W.X,W.Z,X,Z);
}
bool FS47Happenings::PlayerRoad(double& X,double& Z) const
{
 if(!M||!M->Player)return false;
 const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr;
 return RoadOfWorld(D?D->Pos:M->Player->Pos,X,Z);
}
bool FS47Happenings::WorldOf(double RoadX,double RoadZ,FVector& Out) const
{
 if(!M||!M->Web)return false;
 const FString Leg=M->Web->Area();
 if(Leg.IsEmpty()||Leg==TEXT("roswell"))return false;
 Out=S47OpenLand::FromRoad(Leg,RoadX,RoadZ);
 const FVector Road=S47Legs::ORIGINS(TEXT("road"));
 double Y=Road.Y+S47RoadTerrain::SurfaceY(RoadX,RoadZ);
 if((Leg==TEXT("saro")||Leg==TEXT("motel"))&&S47OpenLand::InSaroCore(RoadX,RoadZ))Y=S47Legs::SaroFloorAt(Out.X,Out.Z);
 // What the player will stand on, once near enough for it to be measured (as FS47Places seats its props).
 if(M->Player&&M->Player->Floor&&FVector2D::Distance(FVector2D(Out.X,Out.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z))<350)
 {
  const double Fl=M->Player->Floor(Out.X,Out.Z);
  if(FMath::IsFinite(Fl))Y=Fl;
 }
 Out.Y=Y;return true;
}
bool FS47Happenings::OnHighway(double& RoadX,double& RoadZ,double& TruckSpeed) const
{
 if(!Driving())return false;
 const FS47DriveController* D=M->World->CabDrive();if(!D)return false;
 TruckSpeed=D->Speed;
 return RoadOfWorld(D->Pos,RoadX,RoadZ)&&FMath::Abs(RoadX)<9&&RoadZ>-2400&&RoadZ<4200;
}
bool FS47Happenings::CanHearCb() const{return FS47FieldRadio::CbAtHand(M);}
FVector FS47Happenings::Eye() const{return M&&M->Night?M->Night->GlimpseIn(true).Cam.Pos:FVector::ZeroVector;}
bool FS47Happenings::Seen(const FVector& At,double Range,double Deg) const
{
 if(!M||!M->Night)return false;
 return S47Facing(M->Night->GlimpseIn(true).Cam,At,Range,Deg);
}
bool FS47Happenings::LitBy(const FLightOn& L)
{
 if(L.bOwn)return true;
 // Daylight and dusk: the land is lit.
 if(L.Hour>=6.2&&L.Hour<19.6)return true;
 // The lamp's beam, within its reach and its cone (FS47VisitAttention::BeamReach is 25 m).
 if(L.bLamp&&L.LampM<=28&&L.LampDeg<=20)return true;
 // The truck's lights, ahead of it and within their throw.
 if(L.bHeadlights&&L.CarM<=80&&L.CarDeg<=24)return true;
 // Caliche's street lamps.
 if(L.bTown&&L.TownM<=45)return true;
 // Against the sky: what stands with its top above the eye, dark on the stars.
 return L.bSky;
}
// M1-ROOM6SEEN-20261122: room 6's glow card (FProp's only part with s47.m1.Room6Seen on), for the window variant: turned to the player, set a little
// toward them off the wall, grown with the distance (about 1.2 m of glow per 100 m of it, up to 5 times its size), flickering as a screen does
// (two swells a second at most), gone under 35 m where the lit window is plain to see. No searches, no allocations: one part and one material.
void FS47Happenings::Room6Card(FProp& P,bool bWindow)
{
 UStaticMeshComponent* C=P.Parts[0].C.Get();if(!IsValid(C)||!M||!M->Player)return;
 const bool bOn=bWindow&&P.bRoom6Card&&S47M1::Room6Seen();
 const double Dx=M->Player->Pos.X-Now.At.X,Dz=M->Player->Pos.Z-Now.At.Z,Dist=FMath::Sqrt(Dx*Dx+Dz*Dz);
 const bool bShow=bOn&&Dist>35.&&P.bShown;
 if(C->IsVisible()!=bShow)C->SetVisibility(bShow);
 if(!bShow)return;
 const double K=FMath::Clamp(Dist/120.,1.,5.);
 P.Parts[0].Size=FVector(8.*K,1,4.*K);P.Parts[0].At=FVector(0,1.6+1.2*K,0);
 const double Face=Dist>1.?FMath::Atan2(Dx,Dz):0.;
 const double Toward=FMath::Min(6.,Dist*.1)/FMath::Max(1.,Dist);
 // The card alone is posed (toward the player, turned to them); the prop's foot and its lamp stay at the wall, as PoseProp left them.
 const FVector CardFoot(Now.At.X+Dx*Toward,Now.At.Y,Now.At.Z+Dz*Toward);const FProp::FPart& Pt=P.Parts[0];
 const FQuat Turn=S47Three::Euler(0,Face,0);
 double E[16];S47Three::Compose(CardFoot+Turn.RotateVector(Pt.At),Turn*S47Three::Euler(Pt.Pitch,Pt.Yaw,Pt.Roll,TEXT("YXZ")),Pt.Size,E);
 C->SetWorldTransform(S47Three::MatToUE(E));
 const float Swell=float(1.3+.45*FMath::Sin(Now.Age*2.3)+.25*FMath::Sin(Now.Age*5.1+1.)+.15*FMath::Sin(Now.Age*11.3));
 if(UMaterialInstanceDynamic* D=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))D->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(0x8fa8ff)*FMath::Clamp(Swell,.4f,2.f));
}
bool FS47Happenings::SeenLit(const FVector& At,double Range,double Deg,uint32 How,const TCHAR* Own,const TCHAR* Own2) const
{
 return M&&M->Night&&SeenLit(M->Night->GlimpseIn(true).Cam,At,Range,Deg,How,Own,nullptr,Own2);
}
// SCEN-HAULROAD-20261122 (review): the same with the camera the caller has read once (GlimpseIn copies the area and makes its ground each time).
bool FS47Happenings::SeenLit(const FS47Cam& Cam,const FVector& At,double Range,double Deg,uint32 How,const TCHAR* Own,const FS47Obj* OwnObj,const TCHAR* Own2) const
{
 if(!M||!M->Night||!M->Freeform||!M->World||!S47Facing(Cam,At,Range,Deg))return false;
 FLightOn L;L.Hour=S47Hap::HourOf(M->Freeform->Clock());L.bOwn=(How&LitOwn)!=0;
 const FVector To=At-Cam.Pos;const double Dist=To.Size();
 const auto Off=[](const FVector& Dir,const FVector& V){return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Dir.GetSafeNormal(),V.GetSafeNormal()),-1.,1.)));};
 if(!L.bOwn)
 {
  const FS47Flashlight* Lamp=M->Night->Flashlight.Get();
  L.bLamp=Lamp&&Lamp->bOn&&!Lamp->Dead()&&!Driving();L.LampM=Dist;L.LampDeg=Off(Cam.Forward,To);
  if(const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr)
  {
   const FVector Ahead(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading)),Flat(At.X-D->Pos.X,0,At.Z-D->Pos.Z);
   L.bHeadlights=M->World->Trouble.Dim>.5;L.CarM=Flat.Size();L.CarDeg=Off(Ahead,Flat);
  }
  L.bTown=(SituationNow()&S47Hap::NeedTown)!=0;L.TownM=Dist;
  L.bSky=(How&LitSky)!=0&&At.Y>Cam.Pos.Y+.4&&Dist<320;
 }
 if(!LitBy(L))return false;
 // Nothing solid between: the thing itself is not in its own way. From the cab the line starts past the glass and the pillars.
 Sight.IgnoredComponents.Reset();
 if(Own)if(const FProp* P=FindProp(Own))for(const FProp::FPart& Pt:P->Parts)if(Pt.C.IsValid())Sight.IgnoredComponents.Emplace(Pt.C.Get());
 if(Own2)if(const FProp* P=FindProp(Own2))for(const FProp::FPart& Pt:P->Parts)if(Pt.C.IsValid())Sight.IgnoredComponents.Emplace(Pt.C.Get()); // (PLAY-1126-08: the drive-out's driver in its cab)
 // (SCEN-HAULROAD-20261122, the d173 test: the web object the thing is on, every node under it, hidden ones too: the hood's prints are
 // on the truck, whose old exported body, hidden under the Jeep, still stops a line.)
 if(OwnObj&&M->Web)OwnObj->Traverse([this](FS47Obj O){if(const FS47WebNode* N=M->Web->Node(O.I))if(UPrimitiveComponent* C=Cast<UPrimitiveComponent>(N->Comp.Get()))Sight.IgnoredComponents.Emplace(C);});
 // The line ends a little short of the point, on the near side of the wall a window or a door is set in.
 const FVector From=Driving()?Cam.Pos+Cam.Forward*3.:Cam.Pos,End=At-(At-From).GetSafeNormal()*FMath::Min(1.2,Dist*.05);
 // SCEN-N-FIX2-20261122 (the d173 test, stage 5, after the first fix): nor is a hidden helper the point lies inside. The parked truck
 // has its boarding box round it (World.dinerTruckProxy on the pull-off and the diner's lot, yard.objs.truck at SARO, the station's
 // truckSpot: US47World::ParkAt sets it on the truck 0.95 m up; a hidden box about 2.2 x 1.9 x 5.4 m from the ground, mesh g988),
 // and as every web mesh it blocks Visibility (AS47Web: QueryOnly, Visibility blocked, only hidden in game). It holds the whole
 // bonnet, so from any eye beside the truck the line to the hood's prints stopped on its side 0.8 m short of the paint, and no
 // player could find them. It is no node of the truck's, so OwnObj did not cover it. Only with OwnObj, the one thing on another.
 UPrimitiveComponent* Stop=nullptr;
 if(OwnObj&&M->Web)if(UWorld* Wd=M->Web->GetWorld())
 {
  FCollisionQueryParams Q(SCENE_QUERY_STAT(S47SeenOwn),true);Q.bFindInitialOverlaps=true;
  for(const TWeakObjectPtr<UPrimitiveComponent>& Ig:Sight.IgnoredComponents)if(const UPrimitiveComponent* C=Ig.Get())Q.AddIgnoredComponent(C);
  const FVector AtUE=S47Three::ToUE(At);
  for(int32 K=0;K<12;++K)
  {
   FHitResult H;
   if(!Wd->LineTraceSingleByChannel(H,S47Three::ToUE(From),S47Three::ToUE(End),ECC_Visibility,Q))break;
   UPrimitiveComponent* C=H.GetComponent();if(!C)break;
   Q.AddIgnoredComponent(C);
   // (SCEN-K-FIX3-20261122: a part of an area not shown now ClearSight looks past as well: AS47Web::OutOfArea)
   if(M->Web->OutOfArea(C))continue;
   if((!C->IsVisible()||C->bHiddenInGame)&&C->Bounds.GetBox().ExpandBy(5.).IsInside(AtUE)){Sight.IgnoredComponents.Emplace(C);continue;}
   // (glass and haze ClearSight looks through itself; anything else stops the line, kept for the note below)
   const UMaterialInterface* Mat=C->GetMaterial(FMath::Max<int32>(0,H.ElementIndex));float Op=1;if(Mat)Mat->GetScalarParameterValue(TEXT("Opacity"),Op);
   if(Mat&&(Mat->GetBlendMode()==BLEND_Additive||(Mat->GetBlendMode()==BLEND_Translucent&&Op<.5f)))continue;
   Stop=C;break;
  }
 }
 const bool bClear=Sight.ClearSight(From,End);
 Sight.IgnoredComponents.Reset();
 // The first three times a run: what still stops a line to a thing on another (the hood's prints), by name, so a failed find says why.
 static int32 Told=0;
 if(!bClear&&OwnObj&&Told<3)
 {
  ++Told;const int32 Node=Stop&&M->Web?M->Web->NodeOf(Stop):-1;const FS47WebNode* N=Node>=0?M->Web->Node(Node):nullptr;
  UE_LOG(LogS47Happen,Display,TEXT("S47: seen on %s: the line from %.2f %.2f %.2f to %.2f %.2f %.2f stopped by %s (node %d %s, %s, owner %s)"),
   *OwnObj->Name(),From.X,From.Y,From.Z,At.X,At.Y,At.Z,Stop?*Stop->GetName():TEXT("nothing named (ClearSight's own rule)"),Node,N?*N->Name:TEXT("-"),
   Stop?(Stop->IsVisible()&&!Stop->bHiddenInGame?TEXT("shown"):TEXT("hidden")):TEXT("-"),Stop&&Stop->GetOwner()?*Stop->GetOwner()->GetName():TEXT("-"));
 }
 return bClear;
}
// SCHOOLYARD-APRON-20261122 (the d178 test: the chalk seen, never seen lit, from six sides, and nothing said what was in the way): SeenLit's
// line again (the eye GlimpseIn gives, past the glass from the cab, ending short of the point as there) with ClearSight's rules (the prop Own
// looked past, additive and thin translucent stuff looked through, a part of an area not shown looked past), and the first thing that stops it
// named: component, owner, web node, shown or hidden, where it was hit. Empty: the line is clear (then the light is what is wanting).
FString FS47Happenings::SightStop(const FVector& At,const TCHAR* Own) const
{
 if(!M||!M->Night||!M->Web)return FString();
 UWorld* Wd=M->Web->GetWorld();if(!Wd)return FString();
 const FS47GlimpsesIn G=M->Night->GlimpseIn(true);const FS47Cam& Cam=G.Cam;
 const double Dist=(At-Cam.Pos).Size();
 const FVector From=Driving()?Cam.Pos+Cam.Forward*3.:Cam.Pos,End=At-(At-From).GetSafeNormal()*FMath::Min(1.2,Dist*.05);
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47SightStop),true);Q.bFindInitialOverlaps=true;
 if(Own)if(const FProp* P=FindProp(Own))for(const FProp::FPart& Pt:P->Parts)if(const UPrimitiveComponent* PC=Pt.C.Get())Q.AddIgnoredComponent(PC);
 for(int32 K=0;K<16;++K)
 {
  FHitResult H;
  if(!Wd->LineTraceSingleByChannel(H,S47Three::ToUE(From),S47Three::ToUE(End),ECC_Visibility,Q))return FString();
  UPrimitiveComponent* C=H.GetComponent();
  if(!C)return FString::Printf(TEXT("a hit with no component (the line from %.2f %.2f %.2f to %.2f %.2f %.2f)"),From.X,From.Y,From.Z,End.X,End.Y,End.Z);
  Q.AddIgnoredComponent(C);
  const UMaterialInterface* Mat=C->GetMaterial(FMath::Max<int32>(0,H.ElementIndex));float Op=1;if(Mat)Mat->GetScalarParameterValue(TEXT("Opacity"),Op);
  if(Mat&&(Mat->GetBlendMode()==BLEND_Additive||(Mat->GetBlendMode()==BLEND_Translucent&&Op<.5f)))continue;
  if(M->Web->OutOfArea(C))continue;
  const int32 Node=M->Web->NodeOf(C);const FS47WebNode* N=Node>=0?M->Web->Node(Node):nullptr;
  const FVector Hit=S47Three::ToThree(H.ImpactPoint);
  return FString::Printf(TEXT("%s (owner %s, node %d %s, %s%s, hit at %.2f %.2f %.2f; the line from %.2f %.2f %.2f to %.2f %.2f %.2f)"),*C->GetName(),C->GetOwner()?*C->GetOwner()->GetName():TEXT("-"),
   Node,N?*N->Name:TEXT("-"),C->IsVisible()&&!C->bHiddenInGame?TEXT("shown"):TEXT("hidden"),H.bStartPenetrating?TEXT(", the line starts inside it"):TEXT(""),Hit.X,Hit.Y,Hit.Z,From.X,From.Y,From.Z,End.X,End.Y,End.Z);
 }
 return TEXT("more than sixteen things on the line");
}
FString FS47Happenings::DirectionFrom(const FVector& From,const FVector& To) const
{
 return S47Hap::Compass(FMath::RadiansToDegrees(FMath::Atan2(To.X-From.X,-(To.Z-From.Z))));
}
int32 FS47Happenings::Branches() const
{
 if(!M||!M->Freeform||!M->Freeform->Field)return 0;
 const auto& Wear=M->Freeform->Field->ArrayWear();
 return Wear.bActive?Wear.Restored.Num():0;
}
// The one door to where a night's thing happens (TODO ANYWHERE-20261108): the place catalogue when it is there, otherwise the land's own
// places. Same seed, night, kind and salt: the same answer.
FS47Happenings::FSpot FS47Happenings::Where(const FString& Kind,uint32 All,uint32 Any,uint32 Not,double MinM,double MaxM,float FarShare,uint32 Salt,bool bSameArea,const TArray<FString>* Skip) const
{
 FSpot S;
 auto* F=M?M->Freeform.Get():nullptr;if(!F)return S;
 // CHAIN-1-20261109: tonight's lead starts where it was drawn at dusk, when that still fits where the player is.
 if(const FSpot L=LeadSpot(Kind,MinM,MaxM);L.bSet&&!(Skip&&Skip->Contains(L.Place)))return L; // (s47.spine.HoldPlace: never a held place)
 // HIVE-PLACES-20261201: one the hive's circle promised starts where it was circled.
 if(const FSpot Hs=HiveSpot(Kind,All,Any,Not,MinM,MaxM,bSameArea);Hs.bSet&&!(Skip&&Skip->Contains(Hs.Place)))return Hs;
 if(F->EventPlaces)
 {
  FS47PlaceNeed N;N.Kind=Kind;N.All=ES47PlaceTrait(All);N.Any=ES47PlaceTrait(Any);N.Not=ES47PlaceTrait(Not);N.MinM=MinM;N.MaxM=MaxM;N.FarShare=FarShare;N.bSameArea=bSameArea;
  if(Skip)N.Skip.Append(*Skip);
  const FS47PlacePick P=F->EventPlaces->Pick(N,Salt);
  if(P.IsSet())if(const FS47EventPlace* E=F->EventPlaces->Find(P.Id))
  {
   S.Place=E->Id;S.Title=E->Title;S.X=E->X;S.Z=E->Z;S.bSet=true;
   UE_LOG(LogS47Happen,Verbose,TEXT("S47: happening %s: place %s (%s), %.0f m, roll %.3f%s"),*Kind,*E->Id,*E->Title,P.DistanceM,P.Roll,P.bFar?TEXT(", far"):TEXT(""));
   return S;
  }
 }
 // Until the catalogue answers: open land only, from FS47Places (never the motel), as near the need as it allows.
 const uint32 Land=S47Hap::Bit(ES47PlaceTrait::Open)|S47Hap::Bit(ES47PlaceTrait::Far)|S47Hap::Bit(ES47PlaceTrait::Wash)|S47Hap::Bit(ES47PlaceTrait::Farm);
 if(((All|Any)&Land)==0||!F->Places)return S;
 double Px=0,Pz=0;const bool bPlayer=PlayerRoad(Px,Pz);
 TArray<const FS47Places::FDef*> Fit;
 TArray<FString> Held=F->Director?F->Director->MissionPlaces(FS47FreeformSession::NightOf(F->Clock())):TArray<FString>(); // MISSION-PLACES-20261116
 if(Skip)Held.Append(*Skip);
 Held.Append(S47CaseTokens::HeldTonight(*F)); // CASE-TOKENS-20261202: a recovery team held a day is still to come there
 for(const FS47Places::FDef& D:FS47Places::Defs())
 {
  if(FString(D.Kind)==TEXT("motel")||Held.Contains(FString(D.Id)))continue;
  double X=D.X,Z=D.Z;F->Places->Spot(D.Id,X,Z);
  const double Far=bPlayer?FVector2D::Distance(FVector2D(X,Z),FVector2D(Px,Pz)):1000.;
  if((MinM>0&&Far<MinM)||(MaxM>0&&Far>MaxM))continue;
  Fit.Add(&D);
 }
 if(Fit.IsEmpty())return S;
 const FS47Places::FDef* D=Fit[int32(FS47NightRhythm::Roll(F->Seed(),FS47FreeformSession::NightOf(F->Clock()),S47Hap::SaltOf(Kind)^Salt)*Fit.Num())%Fit.Num()];
 S.Place=FString();S.Title=D->Title;S.X=D->X;S.Z=D->Z;F->Places->Spot(D->Id,S.X,S.Z);S.bSet=true;
 UE_LOG(LogS47Happen,Verbose,TEXT("S47: happening %s: no catalogue answer, the land's own place %s"),*Kind,D->Id);
 return S;
}
// ---------------------------------------------------------------- CHAIN-1-20261109: tonight's lead
FString FS47Happenings::LeadKindOf(const TMap<FString,double>& Drawn)
{
 for(const TCHAR* Id:{TEXT("landing"),TEXT("carcass"),TEXT("missing_person"),TEXT("stranded_rv"),TEXT("cb_stranded")})if(Drawn.Contains(Id))return FString(Id);
 return FString();
}
bool FS47Happenings::LeadFits(double Away,double MinM,double MaxM,bool bPointed)
{
 if(Away<0)return true;
 if(MinM>0&&Away<MinM)return false;
 return bPointed||MaxM<=0||Away<=MaxM;
}
// Drawn once the night's plan is known (from 08:00, so long before the evening's cards): each kind's own need, as its Begin asks it,
// measured from SARO, where the cards are run and the array looks from. No fitting place: no lead, and everything is as before.
void FS47Happenings::DrawLead(int32 Night)
{
 auto* F=M?M->Freeform.Get():nullptr;
 // Loaded with tonight's: kept as it was drawn (a slip may have pointed there already).
 if(LeadNow.IsSet()&&LeadNow.Night==Night&&F&&F->EventPlaces&&F->EventPlaces->Find(LeadNow.Place)&&(LeadNow.bPointed||Plan.Contains(LeadNow.Kind)))return;
 LeadNow=FLead();
 if(Night==6&&SpineLeadOf(Night))
 {
  const FSpot Spot=SpineLandingSpot();
  if(Spot.bSet){LeadNow.Night=Night;LeadNow.Kind=TEXT("landing");LeadNow.Place=Spot.Place;return;}
 }
 // NIGHT-20261110: a kind still in its cooldown (or too early in the month) cannot start tonight, so it is no lead: 8 of 11 leads
 // in the 17-night run pointed at something the rhythm then never let begin.
 TMap<FString,double> Can=Plan;
 if(M&&M->Rhythm&&F&&F->RulesLive())for(auto It=Can.CreateIterator();It;++It)
 {
  // Asked for the hour it is drawn for, with nothing on the ground and no rest: only what holds all night counts here.
  FS47RhythmNow At=M->Rhythm->ReadNow();At.Day=Night;At.Clock=(Night-1)*86400.+It.Value()*3600.;At.Busy=NAME_None;At.RestLeft=0;At.SinceStart=1e9;
  // DARK-OUT-20261117: a lead is out on the land, and where the player will be at its hour is not known now: asked as out there (as MayPointAt).
  At.bAwayOutdoors=true;At.bTheirHoursAway=F->TheirHoursNow(At.Clock,true);
  const FS47Verdict V=M->Rhythm->May(FName(*It.Key()),At);
  if(!V.bMay&&(V.Why==TEXT("cooldown")||V.Why==TEXT("too_early_day")||V.Why==TEXT("off")||V.Why==TEXT("outside_hours")||V.Why==TEXT("tier"))){if(!LeadKindOf(TMap<FString,double>{{It.Key(),0.}}).IsEmpty())UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: %s is no lead tonight (%s %s)"),Night,*It.Key(),*V.Why.ToString(),*V.Detail);It.RemoveCurrent();}
 }
 const FString Kind=LeadKindOf(Can);
 if(Kind.IsEmpty()||!F||!F->EventPlaces||F->InTutorial())return;
 using S47Hap::Bit;
 FS47PlaceNeed N;N.Kind=Kind;
 const uint32 Away=Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro);
 if(Kind==TEXT("landing"))N=S47Hap::LandingNeed(NearK); // (as BeginLanding asks it)
 else if(Kind==TEXT("carcass")){N.Any=ES47PlaceTrait(Bit(ES47PlaceTrait::Farm)|Bit(ES47PlaceTrait::Open));N.Not=ES47PlaceTrait(Away|Bit(ES47PlaceTrait::Indoors));N.MinM=FMath::Max(100.,250.*NearK);N.FarShare=.5f*float(NearK);}
 else if(Kind==TEXT("missing_person")){N.All=ES47PlaceTrait::Far;N.Any=ES47PlaceTrait(Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Road)|Bit(ES47PlaceTrait::Wash));N.Not=ES47PlaceTrait(Away);N.MinM=FMath::Max(250.,500.*NearK);N.FarShare=1.f;}
 else if(Kind==TEXT("stranded_rv")){N.All=ES47PlaceTrait::Far;N.Any=ES47PlaceTrait(Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Wash));N.Not=ES47PlaceTrait(Away|Bit(ES47PlaceTrait::People)|Bit(ES47PlaceTrait::Indoors));N.MinM=FMath::Max(250.,600.*NearK);N.FarShare=1.f;}
 else{N.All=ES47PlaceTrait::Far;N.Any=ES47PlaceTrait(Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Road)|Bit(ES47PlaceTrait::Wash));N.Not=ES47PlaceTrait(Away|Bit(ES47PlaceTrait::Indoors));N.MinM=450;N.FarShare=1.f;}
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 const FS47PlacePick P=F->EventPlaces->PickFor(N,F->Seed(),Night,FVector2D(SaroX,SaroZ),FVector2D::ZeroVector,0x4c454144u);
 if(!P.IsSet()){UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d lead %s: no place fits from SARO, drawn when it starts as before"),Night,*Kind);return;}
 LeadNow.Night=Night;LeadNow.Kind=Kind;LeadNow.Place=P.Id;
 const double* At=Plan.Find(Kind);
 UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d lead: %s at %s, %.0f m from SARO, from %s"),Night,*Kind,*P.Id,P.DistanceM,At?*S47Hap::ClockText(FMath::Fmod(*At,24.)*3600.):TEXT("no hour"));
 // FELT-0212 slice C (S47Ordinary.h, s47.field.Ordinary): about one lead night in four from night 3 the lead is something ordinary at its
 // place (its own field source); the lead is let go, and its happening draws its own place when it starts, as one with no place does.
 // Never the big night's or a spine beat's. A Continue draws the same again (both draws are the seed's).
 if(S47Ordinary::OnLead(M,Night,LeadNow.Kind,LeadNow.Place,BigOwns(Night)||SpineLeadOf(Night)!=nullptr))
 {
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: the lead at %s is an ordinary thing tonight; %s is let go"),Night,*LeadNow.Place,*LeadNow.Kind);
  LeadNow=FLead();
 }
}
// FIELD-SOURCES-20261114 trinn 1: the lead, as drawn (or kept from the save), is the night's first field source, written now. A
// Continue finds it in the register (FS47FieldSources::Ensure); nothing about the lead or the night is changed by it.
void FS47Happenings::LeadSource(int32 Night)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->SourcesLive()||!LeadNow.IsSet()||LeadNow.Night!=Night||!F->EventPlaces)return;
 const FS47EventPlace* E=F->EventPlaces->Find(LeadNow.Place);if(!E)return;
 const double* At=Plan.Find(LeadNow.Kind);
 const TCHAR* Lead=SpineLeadOf(Night);
 const bool bScheduled=Lead&&LeadNow.Kind==Lead;
 const double From=At?(Night-1)*86400.+*At*3600.:-1.;
 const double Until=At?(Night-1)*86400.+(bScheduled?SpineLeadUntil(Night):*At+DrawWindow())*3600.:-1.;
 bool bNew=false;
 const FString Id=F->FieldSources.Ensure(Night,LeadNow.Kind,LeadNow.Place,E->X,E->Z,From,Until,&bNew);
 if(bNew)UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d lead %s at %s is field source %s"),Night,*LeadNow.Kind,*LeadNow.Place,*Id);
}
FS47Happenings::FSpot FS47Happenings::LeadSpot(const FString& Kind,double MinM,double MaxM) const
{
 FSpot S;
 auto* F=M?M->Freeform.Get():nullptr;
 // F10 asks with no least distance (a forced one, wanted where the player is): left as it was.
 if(!F||!F->EventPlaces||MinM<=0||!LeadNow.IsSet()||LeadNow.Kind!=Kind||LeadNow.Night!=FS47FreeformSession::NightOf(F->Clock()))return S;
 const FS47EventPlace* E=F->EventPlaces->Find(LeadNow.Place);if(!E)return S;
 // MISSION-PLACES-20261116: a lead drawn where the planned mission is tonight is drawn again (Where), away from it.
 if(F->Director&&F->Director->MissionHolds(E->Id,LeadNow.Night))return S;
 double Px=0,Pz=0;
 const double Away=PlayerRoad(Px,Pz)?FVector2D::Distance(FVector2D(E->X,E->Z),FVector2D(Px,Pz)):-1.;
 if(!LeadNow.bPointed&&!LeadFits(Away,MinM,MaxM,false)){UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s: tonight's lead place %s does not fit from here (%.0f m), drawn as before"),*Kind,*E->Id,Away);return S;}
 S.Place=E->Id;S.Title=E->Title;S.X=E->X;S.Z=E->Z;S.bSet=true;
 // LEAD-FELT-20261110: pointed at, and the player stands too near it: out past them by that place (S47Hap::LeadOut), not elsewhere.
 if(LeadNow.bPointed&&Away>=0&&Away<MinM){double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);FVector2D Out=S47Hap::LeadOut(FVector2D(Px,Pz),FVector2D(E->X,E->Z),FVector2D(SaroX,SaroZ),MinM);
  // LEAD-FIX-20261110: past the place it would leave the land: on the same bearing back toward SARO instead, never past SARO.
  if(!S47OpenLand::InRim(Out.X,Out.Y,50)){const FVector2D Back=S47Hap::LeadOut(FVector2D(Px,Pz),FVector2D(E->X,E->Z),FVector2D(SaroX,SaroZ),MinM,-1.);if(S47OpenLand::InRim(Back.X,Back.Y,50)&&FVector2D::DotProduct(Back-FVector2D(SaroX,SaroZ),FVector2D(E->X-SaroX,E->Z-SaroZ))>0)Out=Back;else Out=FVector2D(E->X,E->Z);}
  S.X=Out.X;S.Z=Out.Y;}
 // Asked on every try while the rhythm holds it back: said once for each night's place.
 static FString SaidLead;const FString Key=FString::Printf(TEXT("%d/%s/%d"),LeadNow.Night,*E->Id,LeadNow.bPointed?1:0);
 if(SaidLead!=Key){SaidLead=Key;UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s: at tonight's lead place %s (%s), %.0f m%s"),*Kind,*E->Id,*E->Title,Away,LeadNow.bPointed?TEXT(", a slip pointed there"):TEXT(""));}
 return S;
}
const TCHAR* FS47Happenings::FixedPlaceOf(const FString& Id)
{
 if(const FPlaceDef* D=PlaceDef(Id);D&&D->Place&&*D->Place)return D->Place; // (road_flare has none: it is set ahead of the truck)
 if(Id==TEXT("cinema_film"))return TEXT("cinema");
 if(Id==TEXT("room6_tv"))return TEXT("motel");
 return nullptr;
}
bool FS47Happenings::HivePlace(const FString& Id,int32 Night,FString& OutPlace,double& OutX,double& OutZ) const
{
 OutPlace.Empty();OutX=OutZ=0;
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->EventPlaces||Id.IsEmpty())return false;
 const TCHAR* Fixed=FixedPlaceOf(Id);
 FString Want=Fixed?FString(Fixed):FString();
 if(Want.IsEmpty()&&LeadNow.IsSet()&&LeadNow.Night==Night&&LeadNow.Kind==Id)Want=LeadNow.Place;
 if(Want.IsEmpty())return false;
 const FS47EventPlace* P=F->EventPlaces->Find(Want);if(!P)return false;
 OutPlace=P->Id;OutX=P->X;OutZ=P->Z;
 return true;
}
bool FS47Happenings::HiveNeed(const FString& Kind,uint32& OutAll,uint32& OutAny,uint32& OutNot) const
{
 using S47Hap::Bit;
 OutAll=OutAny=OutNot=0;
 const uint32 Away=Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro);
 if(Kind==TEXT("landing")){const FS47PlaceNeed N=S47Hap::LandingNeed(NearK);OutAll=uint32(N.All);OutAny=uint32(N.Any);OutNot=uint32(N.Not);return true;}
 if(Kind==TEXT("cattle_ring")||Kind==TEXT("unease_stare")){OutAny=Bit(ES47PlaceTrait::Farm)|Bit(ES47PlaceTrait::Open);OutNot=Away|Bit(ES47PlaceTrait::Indoors)|Bit(ES47PlaceTrait::Array);return true;}
 if(Kind==TEXT("carcass")){OutAny=Bit(ES47PlaceTrait::Farm)|Bit(ES47PlaceTrait::Open);OutNot=Away|Bit(ES47PlaceTrait::Indoors);return true;}
 if(Kind==TEXT("cb_stranded")){OutAll=Bit(ES47PlaceTrait::Far);OutAny=Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Road)|Bit(ES47PlaceTrait::Wash);OutNot=Away|Bit(ES47PlaceTrait::Indoors);return true;}
 if(Kind==TEXT("stranded_rv")){OutAll=Bit(ES47PlaceTrait::Far);OutAny=Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Wash);OutNot=Away|Bit(ES47PlaceTrait::People)|Bit(ES47PlaceTrait::Indoors);return true;}
 if(Kind==TEXT("missing_person")){OutAll=Bit(ES47PlaceTrait::Far);OutAny=Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Road)|Bit(ES47PlaceTrait::Wash);OutNot=Away;return true;}
 if(Kind==TEXT("array_burst")){OutAll=Bit(ES47PlaceTrait::Far);return true;}
 return false;
}
bool FS47Happenings::HiveSpotFits(uint32 Traits,uint32 All,uint32 Any,uint32 Not,double Away,double MaxM,double Now,double Until)
{
 if((Traits&All)!=All||(Any!=0&&(Traits&Any)==0)||(Traits&Not)!=0)return false;
 if(MaxM>0&&Away>MaxM)return false;
 return FMath::IsFinite(Now)&&FMath::IsFinite(Until)&&Now<=Until;
}
FS47Happenings::FSpot FS47Happenings::HiveSpot(const FString& Kind,uint32 All,uint32 Any,uint32 Not,double MinM,double MaxM,bool bSameArea) const
{
 FSpot S;
 auto* F=M?M->Freeform.Get():nullptr;
 // F10 asks with no least distance (a forced one, wanted where the player is): left as it was.
 if(!F||!F->EventPlaces||MinM<=0||Kind.IsEmpty()||!S47Crosstalk::RealPlacesOn())return S;
 const double ClockNow=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(ClockNow);
 FString PlaceId;double Until=-1;
 for(const FS47HiveEmission& Em:S47Hive::TonightEmissions())
  if(Em.Night==Night&&!Em.ActId.IsNone()&&Em.bBearing&&(Em.Heard==ES47HiveHeard::Caught||Em.Heard==ES47HiveHeard::Followed)&&Em.PlaceId.StartsWith(TEXT("place:"))&&Em.ActId.ToString()==Kind)
  {PlaceId=Em.PlaceId.Mid(6);Until=S47Tension::PromiseUntil(Em.ActClock,S47Crosstalk::FollowAfterS,S47EventsWait::DawnOf(Em.StartClock));break;}
 const FS47EventPlace* E=PlaceId.IsEmpty()?nullptr:F->EventPlaces->Find(PlaceId);
 if(!E||(F->Director&&F->Director->MissionHolds(E->Id,Night)))return S;
 if(SpineHeldPlaces(Night).Contains(E->Id))return S; // (s47.spine.HoldPlace: a spine beat holds it tonight)
 if(S47CaseTokens::HeldTonight(*F).Contains(E->Id))return S; // (CASE-TOKENS-20261202: a recovery team held a day is due there)
 // only where this draw could have gone (its needs, its reach, its area) and while the circle's promise is open; else as before
 if(bSameArea&&(!M->Web||FS47EventPlaces::AreaOf(*E)!=M->Web->Area()))return S;
 double Px=0,Pz=0;
 const double Away=PlayerRoad(Px,Pz)?FVector2D::Distance(FVector2D(E->X,E->Z),FVector2D(Px,Pz)):-1.;
 if(!HiveSpotFits(uint32(E->Traits),All,Any,Not,Away,MaxM,ClockNow,Until))return S;
 S.Place=E->Id;S.Title=E->Title;S.X=E->X;S.Z=E->Z;S.bSet=true;
 // the player too near it: out past them by that place, as a pointed lead (LeadSpot), never past SARO
 if(Away>=0&&Away<MinM)
 {
  double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
  FVector2D Out=S47Hap::LeadOut(FVector2D(Px,Pz),FVector2D(E->X,E->Z),FVector2D(SaroX,SaroZ),MinM);
  if(!S47OpenLand::InRim(Out.X,Out.Y,50)){const FVector2D Back=S47Hap::LeadOut(FVector2D(Px,Pz),FVector2D(E->X,E->Z),FVector2D(SaroX,SaroZ),MinM,-1.);Out=S47OpenLand::InRim(Back.X,Back.Y,50)&&FVector2D::DotProduct(Back-FVector2D(SaroX,SaroZ),FVector2D(E->X-SaroX,E->Z-SaroZ))>0?Back:FVector2D(E->X,E->Z);}
  S.X=Out.X;S.Z=Out.Y;
 }
 static FString SaidHive;const FString Key=FString::Printf(TEXT("%d/%s/%s"),Night,*Kind,*E->Id);
 if(SaidHive!=Key){SaidHive=Key;UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s: at the place its CROSSTALK circle gave, %s (%s), %.0f m"),*Kind,*E->Id,*E->Title,Away);}
 return S;
}
bool FS47Happenings::OutTonight(int32 Night,FString& Event,FString& Title,double& X,double& Z,bool& bAhead) const
{
 bAhead=false;
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||Night<=0)return false;
 // What has come already tonight and nobody has been out to: where it really stands (a landing seen or logged has its own bearing).
 static const TCHAR* const Left[][2]={{TEXT("landing"),TEXT("landing")},{TEXT("carcass"),TEXT("carcass")},{TEXT("missing"),TEXT("missing_person")},{TEXT("rv"),TEXT("stranded_rv")},{TEXT("truck"),TEXT("cb_stranded")},{TEXT("cattle"),TEXT("cattle_ring")}};
 for(const auto& K:Left)
 {
  const FSite* S=SiteOf(FString(K[0]));
  if(!S||S->Night!=Night||S->bFound||S->bDone||S->bKnown)continue;
  Event=K[1];Title=S->Title;X=S->X;Z=S->Z;return true;
 }
 // The one still to come, while it still can: its hour and a half, or the rest of the night once a slip has pointed there (Due).
 if(!LeadNow.IsSet()||LeadNow.Night!=Night||PlanNight!=Night)return false;
 const double* From=Plan.Find(LeadNow.Kind);if(!From)return false;
 if(const int32* Last=LastDays.Find(LeadNow.Kind);Last&&*Last==F->Day())return false;
 // It has come (and was found, or it would have been pointed at above): nothing more to say about it.
 for(const auto& K:Left)if(LeadNow.Kind==K[1]){const FSite* S=SiteOf(FString(K[0]));if(S&&S->Night==Night)return false;}
 const TCHAR* Lead=SpineLeadOf(Night);
 const double Until=Lead&&LeadNow.Kind==Lead?SpineLeadUntil(Night):FMath::Min(30.,LeadNow.bPointed?DangerUntil:*From+DrawWindow());
 if(HourOfNight(F->Clock())>=Until)return false;
 const FS47EventPlace* E=F->EventPlaces?F->EventPlaces->Find(LeadNow.Place):nullptr;if(!E)return false;
 Event=LeadNow.Kind;Title=E->Title;X=E->X;Z=E->Z;bAhead=true;
 return true;
}
void FS47Happenings::PointedTonight(int32 Night)
{
 if(!LeadNow.IsSet()||LeadNow.Night!=Night||LeadNow.bPointed)return;
 LeadNow.bPointed=true;
 UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d lead %s at %s: a slip points there, held to its place until morning"),Night,*LeadNow.Kind,*LeadNow.Place);
}
// CHAIN-5B-20261109: the word of tonight (S47Happenings.h). What a voice can explain away: a thing seen, and roughly which way from SARO.
FString FS47Happenings::WordLine(const FString& Who,const FString& Kind,const FString& Way,bool bAhead)
{
 const TCHAR* Thing=Kind==TEXT("landing")?TEXT("lights coming down slow"):Kind==TEXT("carcass")?TEXT("a cow down and the rest standing off from her")
  :Kind==TEXT("cattle_ring")?TEXT("cattle bunched up in a ring and not grazing"):Kind==TEXT("missing_person")?TEXT("a blue pickup sitting with its door open")
  :Kind==TEXT("stranded_rv")?TEXT("a camper with every light burning"):Kind==TEXT("cb_stranded")?TEXT("a rig on the shoulder with its flashers going"):nullptr;
 if(!Thing)return FString();
 const bool bWay=!Way.IsEmpty();
 if(Who==TEXT("earl"))return bAhead
  ?FString::Printf(TEXT("Then, still chewing: \"Third rancher tonight to call and say his dogs won't come out from under the porch%s. I tell them it's the weather. There isn't any weather.\""),bWay?*FString::Printf(TEXT(", every one of them out to the %s of you people"),*Way):TEXT(""))
  :FString::Printf(TEXT("Then, still chewing: \"Had a woman call in just now about %s, %s. I told her it's the county. She said the county's in bed. She's not wrong.\""),Thing,bWay?*FString::Printf(TEXT("out to the %s of you people"),*Way):TEXT("out past your dishes somewhere"));
 if(Who==TEXT("cb"))return bAhead
  ?FString::Printf(TEXT("Breaker one-nine. Anybody else getting hash on this channel tonight%s? Like somebody keying up and not saying anything."),bWay?*FString::Printf(TEXT(", worst with my nose pointed %s"),*Way):TEXT(""))
  :FString::Printf(TEXT("Breaker one-nine. Anybody else seeing %s, %s? Never mind. Probably the county."),Thing,bWay?*FString::Printf(TEXT("out %s of the dishes"),*Way):TEXT("out past the dishes"));
 if(Who==TEXT("printer"))
 {
  const FString Aim=bWay?TEXT(", BEARING ROUGHLY ")+Way.ToUpper():FString();
  return bAhead?FString::Printf(TEXT("PRINTER / A line by itself under the chart, from the array log: SIDELOBE HASH, LOW ON THE HORIZON%s. PROBABLY TRAFFIC."),*Aim)
   :FString::Printf(TEXT("PRINTER / A line by itself under the chart, from the array log: LOW HORIZON NOISE, INTERMITTENT%s. LOGGED, NOT CLEARED."),*Aim);
 }
 return FString();
}
FString FS47Happenings::WordOfTonight(const FString& Who)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->RulesLive()||F->InTutorial())return FString();
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 const double H=HourOfNight(F->Clock());
 if(Night<=0||WordNight==Night||H<(Who==TEXT("printer")?19.:20.)||H>=29.5)return FString(); // (NIGHT-20261110: the chart comes off before 20, and its line with it)
 FString Event,Title;double X=0,Z=0;bool bAhead=false;
 if(!OutTonight(Night,Event,Title,X,Z,bAhead))return FString();
 // Which way only for what has come, or for what a slip has pointed at already: no word points anywhere the night has not.
 FString Way;
 if(!bAhead||(LeadNow.bPointed&&LeadNow.Night==Night)){double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);Way=S47Hap::Compass(FS47Places::AzimuthOf(SaroX,SaroZ,X,Z));}
 const FString Said=WordLine(Who,Event,Way,bAhead);
 if(Said.IsEmpty())return Said;
 WordNight=Night;
 UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: the word of tonight (%s) from the %s, %s%s"),Night,*Event,*Who,bAhead?TEXT("still to come"):TEXT("come already"),Way.IsEmpty()?TEXT(", no way said"):*FString::Printf(TEXT(", to the %s"),*Way));
 return Said;
}
void FS47Happenings::UsedPlace(const FString& Place,const FString& Kind) const
{
 if(!Place.IsEmpty()&&M&&M->Freeform&&M->Freeform->EventPlaces)M->Freeform->EventPlaces->Used(Place,Kind);
}
// ---------------------------------------------------------------- what is drawn
FS47Happenings::FProp* FS47Happenings::FindProp(const FString& Kind) const
{
 const FString Here=M&&M->Web?M->Web->Area():FString();
 for(const auto& P:Props)if(P->Kind==Kind&&P->Area==Here)return P.Get();
 return nullptr;
}
void FS47Happenings::PropParts(const FProp* PartsOf,TArray<UPrimitiveComponent*,TInlineAllocator<16>>& OutParts) const
{
 if(PartsOf)for(const FProp::FPart& PpPart:PartsOf->Parts)if(UStaticMeshComponent* PpC=PpPart.C.Get())if(OutParts.Num()<16)OutParts.Add(PpC);
}
// M1-SOFTGLOW-20261122: the town's glow as light in the air. A 128 px elliptical gradient (the way the dish haze and the projector shaft are
// made: S47Image::FromPixels, the web's unlit additive two-sided material, colour in Color), full at the middle, (1-t)^2.4 smoothed, exactly
// nothing at the rim, so the card has no edge. Sodium orange, low: a glow over the roofs, not a lamp. Null when the material is not here.
static UMaterialInstanceDynamic* MakeTownDome(UObject* Outer,uint32 Tint=0xffb878,float Gain=.22f)
{
 UMaterialInterface* Add=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Unlit_Add_2S.M_Web_Unlit_Add_2S"),nullptr,LOAD_NoWarn|LOAD_Quiet);
 if(!Add||!Outer)return nullptr;
 constexpr int32 N=128;
 TArray<FColor> Px;Px.SetNumUninitialized(N*N);
 for(int32 Y=0;Y<N;++Y)for(int32 X=0;X<N;++X)
 {
  const double Dx=(X+.5)/N*2-1,Dy=(Y+.5)/N*2-1,T=FMath::Min(1.,FMath::Sqrt(Dx*Dx+Dy*Dy));
  const double K=1-T,V=K*K*FMath::Pow(K,.4)*(3-2*K);
  const uint8 G=uint8(FMath::RoundToInt(255*FMath::Pow(V,1/2.2)));   // sRGB: decodes to V
  Px[Y*N+X]=FColor(G,G,G,uint8(FMath::RoundToInt(255*V)));
 }
 UTexture2D* Tex=S47Image::FromPixels(Px,N,N);if(!Tex)return nullptr;
 UMaterialInstanceDynamic* D=UMaterialInstanceDynamic::Create(Add,Outer);
 D->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Tint)*Gain);
 D->SetVectorParameterValue(TEXT("MapU"),FLinearColor(1,0,0,0));D->SetVectorParameterValue(TEXT("MapV"),FLinearColor(0,1,0,0));
 D->SetScalarParameterValue(TEXT("UseMap"),1.f);D->SetTextureParameterValue(TEXT("Map"),Tex);D->SetScalarParameterValue(TEXT("UseInstanceColor"),0.f);
 return D;
}
// TOMTEST-20261125 & CODEXART-20261122: burned in (TapSeconds=10.f, ChalkDecals=1, ChalkDecalsTurn=0)
FS47Happenings::FProp* FS47Happenings::Prop(const FString& Kind)
{
 if(FProp* Have=FindProp(Kind))return Have;
 if(!M||!IsValid(M->Web.Get())||!M->Web->IsLoaded()||!IsValid(M->Inter)||IsEngineExitRequested()||IsGarbageCollecting())return nullptr;
 AS47Web* W=M->Web.Get();const FString Here=W->Area();
 using S47Hap::FPiece;using S47Hap::FLampDef;using S47Hap::Exists;using S47Hap::Either;using S47Hap::Cube;using S47Hap::Cyl;using S47Hap::BaseMaterial;
 using S47Hap::RvModel;using S47Hap::RigModel;using S47Hap::RigStandIn;using S47Hap::DriverModel;using S47Hap::HitcherModel;using S47Hap::ConvertibleModel;using S47Hap::ConvertibleStandIn;
 using S47Hap::SingerModel;using S47Hap::SingerStandIn;using S47Hap::HairyModel;using S47Hap::HairyStandIn;using S47Hap::ZetModel;
 using S47Hap::CattleParts;using S47Hap::RingParts;using S47Hap::RvParts;using S47Hap::HandsetParts;using S47Hap::GlowParts;using S47Hap::ZetParts;
 TArray<FPiece> Spec;TArray<FLampDef> Lamps;FString UseId;UMaterialInstanceDynamic* SoftDome=nullptr;TArray<UMaterialInstanceDynamic*> ChalkMats;
 if(Kind==TEXT("cattle")){Spec=CattleParts();UseId=TEXT("ff:hap:cattle");}
 else if(Kind==TEXT("ring")){Spec=RingParts();UseId=TEXT("ff:hap:ring");}
 // D45-20261110: the ring's coals, apart from the ring (they go out long before it weathers away), a dim warm light low over each nest.
 else if(Kind==TEXT("embers")){Spec=S47Hap::EmberParts();for(int32 I=0;I<S47Hap::EmberNests;++I)Lamps.Add({S47Hap::EmberNest(I)+FVector(0,.3,0),0xff6a22,40.f,240.f});}
 else if(Kind==TEXT("rv"))
 {
  if(Exists(RvModel))Spec.Add({RvModel,FVector::ZeroVector,FVector(1),0,0,0,0,0,true});else Spec=RvParts();
  Lamps.Add({FVector(0,2.1,.3),0xffcf8a,9000.f,1400.f});UseId=TEXT("ff:hap:rv");
 }
 else if(Kind==TEXT("rig"))
 {
  if(const TCHAR* Rig=Either(RigModel,RigStandIn))Spec.Add({Rig,FVector::ZeroVector,FVector(1),0,0,0,0,0,true});
  else Spec.Add({Cube,FVector(0,1.6,0),FVector(2.5,3.2,8.5),0,0,0,0x7a2c22,0,true});
  Lamps.Add({FVector(1.3,1.1,-3.2),0xffa23a,2500.f,700.f});Lamps.Add({FVector(-1.3,1.1,-3.2),0xffa23a,2500.f,700.f});
  UseId=TEXT("ff:hap:truck");
 }
 else if(Kind==TEXT("driver")){if(!Exists(DriverModel))return nullptr;Spec.Add({DriverModel,FVector::ZeroVector,FVector(1),0,0,0,0,0,true});UseId=TEXT("ff:hap:truck");}
 else if(Kind==TEXT("handset")){Spec=HandsetParts();UseId=TEXT("ff:hap:truck");}
 else if(Kind==TEXT("hitcher")){if(!Exists(HitcherModel))return nullptr;Spec.Add({HitcherModel,FVector::ZeroVector,FVector(1),0,0,0,0x6a6672u,0,true});UseId=TEXT("ff:hap:hitcher");}
 else if(Kind==TEXT("passer")){Spec=GlowParts(3.2*FS47SkyGlint::DefaultSize,1,0,0xe8f4ea,40.f);Spec.Add({Cyl,FVector(0,-.4,0),FVector(9,.35,9),0,0,0,0x2a2d2e,0,false});Lamps.Add({FVector(0,-3,0),0xd9f2e4,1500000.f,16000.f});}
 else if(Kind==TEXT("lander")){Spec=GlowParts(7*FS47SkyGlint::DefaultSize,3,7,0xfff1d6,60.f);Lamps.Add({FVector(0,-2,0),0xffe6c2,3000000.f,30000.f});}
 else if(Kind==TEXT("car"))
 {
  const TCHAR* Car=Either(ConvertibleModel,ConvertibleStandIn);if(!Car)return nullptr;
  Spec.Add({Car,FVector::ZeroVector,FVector(1),0,0,0,Car==ConvertibleModel?0u:0xe58fb4u,0,true});UseId=TEXT("ff:hap:humor");
 }
 else if(Kind==TEXT("singer"))
 {
  const TCHAR* Man=Either(SingerModel,SingerStandIn);if(!Man)return nullptr;
  Spec.Add({Man,FVector::ZeroVector,FVector(1),0,0,0,Man==SingerModel?0u:0xb9b2a4u,0,true});UseId=TEXT("ff:hap:humor");
 }
 else if(Kind==TEXT("hairy"))
 {
  const TCHAR* Big=Either(HairyModel,HairyStandIn);if(!Big)return nullptr;
  Spec.Add({Big,FVector::ZeroVector,Big==HairyModel?FVector(1):FVector(1.3),0,0,0,Big==HairyModel?0u:0x3d2b1cu,0,false});
 }
 else if(Kind==TEXT("phone")){Spec=S47Hap::PhoneParts();UseId=TEXT("ff:hap:phone");}
 else if(Kind==TEXT("deadcow")){Spec=S47Hap::DeadCowParts();UseId=TEXT("ff:hap:carcass");}
 // TRIPO-1115: Tom's Angus or Charolais (Tools/tripo20261115), pivot on the ground under her middle, head to -z as the drawn one's,
 // in the same ring of flattened grass. Only when the model is here and whole; the caller falls back to the drawn cow.
 else if(Kind==TEXT("deadcow_angus")||Kind==TEXT("deadcow_charolais"))
 {
  const TCHAR* Cow=S47Tripo1115::CowPath(Kind==TEXT("deadcow_angus")?S47Tripo1115::ECow::Angus:S47Tripo1115::ECow::Charolais);
  if(!S47Tripo1115::Load(Cow))return nullptr;
  Spec.Add(S47Hap::DeadCowParts()[0]);Spec.Add({Cow,FVector::ZeroVector,FVector(1),0,0,0,0,0,true});UseId=TEXT("ff:hap:carcass");
 }
 else if(Kind==TEXT("litwin")){Spec=S47Hap::WindowParts();Lamps.Add({FVector(0,0,.6),0xffc27a,2500.f,900.f});}
 else if(Kind==TEXT("cinemalight"))Lamps.Add({FVector(0,1.5,0),0xc8d4ff,6000.f,1600.f});
 else if(Kind==TEXT("tvlight"))
 {
  Lamps.Add({FVector(0,0,0),0x9fb4ff,1500.f,700.f});
  // M1-ROOM6SEEN-20261122: (cvar s47.m1.Room6Seen) the window as light in the air too: one upright card of blue additive light (the town glow's
  // gradient), 8 m by 4 m at the window and made larger with the distance by StepEvent, so that a lit window is a small bright patch from the road.
  SoftDome=S47M1::Room6Seen()?MakeTownDome(M->Web.Get(),0x8fa8ff,1.f):nullptr;
  if(SoftDome)Spec.Add({S47Hap::Plane,FVector(0,2,0),FVector(8,1,4),0,HALF_PI,0,0,0,false});
 }
 // M1-REACH-20261121: the town's glow seen from SARO (BeginGlowOut): a low flat dome of warm light on the horizon, no lamp, no fog, never the sky.
 else if(Kind==TEXT("townglow"))
 {
  // M1-SOFTGLOW-20261122: (cvar s47.m1.SoftGlow) not a ball but one upright card of additive light, 900 m wide and 360 m high, centred on the
  // horizon (its lower half is under the ground), with a gradient that is brightest at the middle and gone at the rim: light in the air.
  // Plane's spread is x by z in the prop's y-up frame; pitched a quarter turn it stands up, z becoming the height.
  SoftDome=S47M1::SoftGlow()?MakeTownDome(M->Web.Get()):nullptr;
  if(SoftDome)Spec.Add({S47Hap::Plane,FVector::ZeroVector,FVector(900,1,360),0,HALF_PI,0,0,0,false});
  else Spec.Add({S47Hap::Ball,FVector::ZeroVector,FVector(320,48,320),0,0,0,0xffb878u,1.8f,false});
 }
 // M1-SHADESEEN-20261122: (cvar s47.m1.ShadeSeen) the far tall shade's back light: one soft additive card of cold light 9 m wide and 8 m high,
 // behind the figure (local -z; +z is the player's side), so that the dark shape stands against something paler at 140 m. Same card as the town's glow.
 else if(Kind==TEXT("shadeglow"))
 {
  SoftDome=MakeTownDome(M->Web.Get(),0xa8bcff,.7f);
  if(!SoftDome)return nullptr;
  Spec.Add({S47Hap::Plane,FVector(0,2.2,-.8),FVector(9,1,8),0,HALF_PI,0,0,0,false});
 }
 else if(Kind==TEXT("dome"))Lamps.Add({FVector(0,0,0),0xffd9a0,900.f,260.f});
 else if(Kind==TEXT("strip")){Spec.Add({Cube,FVector(0,.008,0),FVector(.88,.016,.03),0,0,0,0xffe2b0,30.f,false});Lamps.Add({FVector(0,.05,.12),0xffd9a8,140.f,130.f});}
 // SHADE-NEW-20261203 (s47.cryptid.NewShade): Tom's V2 Shadow Man in its own matte charcoal when the build has it; else the old figure
 // painted near black, as before. The hairy one's stand-in above keeps the old figure.
 else if(Kind==TEXT("shade"))
 {
  const TCHAR* Shade=S47RoadGlimpse::ShadePath();
  if(!Exists(Shade))return nullptr;
  Spec.Add(S47Hap::ShadePiece(Shade));
 }
 // N1110 (N1110-3): the eyes at the window (eyes_window): two big dark glossy eyes with a faint wet glint each, in the suggestion of a
 // pale grey face, mostly dark. Local +z is the side turned to the player (PoseProp's yaw, as the figures'). The glints are faint
 // emissive specks and no lamp, as S47EyeGlint's dots: no light on anything round them (Tom, 6 November).
 else if(Kind==TEXT("eyes"))
 {
  Spec.Add({S47Hap::Ball,FVector(0,0,0),FVector(.36,.46,.17),0,0,0,0x1c1d20u,0,false});
  for(const double Sx:{-1.,1.})
  {
   Spec.Add({S47Hap::Ball,FVector(Sx*.095,.03,.08),FVector(.15,.095,.075),0,0,0,0x030304u,0,false});
   Spec.Add({S47Hap::Ball,FVector(Sx*.075,.055,.115),FVector(.014),0,0,0,0xffffffu,2.5f,false});
  }
 }
 // SCEN-GRADE-20261122 (S47GradePlay.cpp): scenario J's dark round thing on the old grade, its soft orange-red light low round it, on four
 // short legs at the corners of its holes (FS47Grade::HoleSide); the four holes and the gravel fused between them; the glint on the visor.
 else if(Kind==TEXT("gr_craft"))
 {
  for(int32 Gi=0;Gi<4;++Gi)Spec.Add({Cyl,FVector((Gi&1)?1.2:-1.2,.45,(Gi&2)?1.2:-1.2),FVector(.14,.9,.14),0,0,0,0x1b1b1du,0,false});
  Spec.Add({S47Hap::Ball,FVector(0,1.85,0),FVector(4.,2.4,4.),0,0,0,0x131417u,0,false});
  Spec.Add({S47Hap::Ball,FVector(0,1.15,0),FVector(4.3,.26,4.3),0,0,0,0xff5a2eu,6.f,false});
  Spec.Add({S47Hap::Ball,FVector(0,.62,0),FVector(2.4,.1,2.4),0,0,0,0xff7a40u,3.f,false});
  Lamps.Add({FVector(0,.6,0),0xff6a36,20000.f,2600.f}); // (at .65 of it while it stands: S47GradePlay.cpp, PropLamps)
 }
 else if(Kind==TEXT("gr_holes"))
 {
  Spec.Add({Cyl,FVector(0,.008,0),FVector(3.6,.016,3.6),0,0,0,0x1c1712u,0,false});
  Spec.Add({Cyl,FVector(0,.014,0),FVector(2.3,.012,2.3),0,0,0,0x2e2b26u,.18f,false});
  for(int32 Gi=0;Gi<4;++Gi)Spec.Add({Cyl,FVector((Gi&1)?1.2:-1.2,.02,(Gi&2)?1.2:-1.2),FVector(.24,.03,.24),0,0,0,0x040303u,0,false});
  for(int32 Gi=0;Gi<9;++Gi){const double Ga=Gi*2.39996,Gr=.25+.8*FMath::Frac(Gi*.618);Spec.Add({S47Hap::Ball,FVector(FMath::Cos(Ga)*Gr,.022,FMath::Sin(Ga)*Gr),FVector(.035),0,0,0,0xcfe2dcu,.9f,false});}
 }
 else if(Kind==TEXT("gr_visor"))Spec.Add({S47Hap::Ball,FVector::ZeroVector,FVector(.08,.05,.03),0,0,0,0xf4f8ffu,40.f,false});
 else if(Kind==TEXT("rabbits"))Spec=S47Hap::RabbitParts();
 else if(Kind==TEXT("devil"))Spec=S47Hap::DevilParts();
 else if(Kind==TEXT("tracks"))Spec=S47Hap::TrackParts();
 // PHOTO-LOOP-20261122 (S47DriveOut.cpp): the rig with its headlamps and the two red lamps (they light the ground under them), the white
 // reverse lamps apart (lit only while it backs), the gate apart (it stays where it is while the rig moves)
 else if(Kind==S47PhotoLoop::RigKind){Spec=S47Hap::DriveOutRigParts();Lamps.Add({FVector(0,.9,4.6),0xfff0d2,5200.f,2600.f});for(const double Lx:{-.85,.85})Lamps.Add({FVector(Lx,.95,-7.7),0xff2412,1100.f,650.f});}
 else if(Kind==S47PhotoLoop::ReverseKind){for(const double Lx:{-.55,.55})Spec.Add({S47Hap::Ball,FVector(Lx,.95,-7.34),FVector(.09),0,0,0,0xfff6e8u,30.f,false});Lamps.Add({FVector(0,.9,-8.),0xfff2e0,900.f,700.f});}
 else if(Kind==S47PhotoLoop::GateKind)Spec=S47Hap::DriveOutGateParts();
 // PLAY-1126-08 (s47.events.CattleRig2): the rig of real models with the same lamps (the tail lamps light the ground behind the trailer),
 // its white reverse lamps apart and brighter (they throw the light the driver is seen in), and the driver apart in his cab lamp (a low
 // warm light in front of his face: the dash; brighter while it backs, PropLamps). Nothing is built without the models: the caller keeps
 // the old rig then.
 else if(Kind==S47PhotoLoop::Rig2Kind)
 {
  Spec=S47Hap::DriveOutRig2Parts();if(Spec.IsEmpty())return nullptr;
  Lamps.Add({FVector(0,.9,S47Hap::Rig2PickupZ+3.1),0xfff0d2,5200.f,2600.f});for(const double Lx:{-.82,.82})Lamps.Add({FVector(Lx,.8,-7.7),0xff2412,1100.f,650.f});
 }
 else if(Kind==S47PhotoLoop::Reverse2Kind){for(const double Lx:{-.5,.5})Spec.Add({S47Hap::Ball,FVector(Lx,.78,-7.34),FVector(.11),0,0,0,0xfff6e8u,40.f,false});Lamps.Add({FVector(0,1.,-8.2),0xfff2e0,2600.f,1400.f});}
 else if(Kind==S47PhotoLoop::DriverKind)
 {
  if(!Exists(S47Hap::DriverModel))return nullptr;
  Spec.Add({S47Hap::DriverModel,FVector::ZeroVector,FVector(1),0,0,0,0,0,false});
  Lamps.Add({FVector(-.05,1.05,.55),0xffd9a8,120.f,220.f});
 }
 else if(Kind==TEXT("pickup")){if(!Exists(S47Hap::PickupModel))return nullptr;Spec.Add({S47Hap::PickupModel,FVector::ZeroVector,FVector(1),0,0,0,0x2c4a7au,0,true});UseId=TEXT("ff:hap:missing");}
 else if(Kind==TEXT("chair"))Spec=S47Hap::ChairParts();
 // M7, the big night (S47BigNight.cpp): what stands out there for a few seconds, and what it leaves.
 else if(Kind==TEXT("bigglow_column")){Spec=S47Hap::BigColumnParts();Lamps.Add({FVector(0,40,0),0xdfe8ff,80000000.f,250000.f});}
 else if(Kind==TEXT("bigglow_fall")){Spec=S47Hap::GlowParts(24*FS47SkyGlint::DefaultSize,1,0,0xf4fff2,90.f);Lamps.Add({FVector(0,0,0),0xe8f6ff,40000000.f,200000.f});}
 else if(Kind==TEXT("bigglow_rise")){Spec=S47Hap::BigRiseParts();Lamps.Add({FVector(0,0,0),0xfff0d2,20000000.f,150000.f});}
 else if(Kind==TEXT("bigflash"))Lamps.Add({FVector(0,0,0),0xeaf4ff,120000000.f,300000.f});
 else if(Kind==TEXT("bigmark_column")){Spec=S47Hap::BigMarkColumn();UseId=TEXT("ff:hap:bigmark");}
 else if(Kind==TEXT("bigmark_fall")){Spec=S47Hap::BigMarkFall();UseId=TEXT("ff:hap:bigmark");}
 else if(Kind==TEXT("bigmark_rise")){Spec=S47Hap::BigMarkRise();UseId=TEXT("ff:hap:bigmark");}
 else if(Kind==TEXT("stare"))Spec=S47Hap::StareParts();
 else if(Kind==TEXT("carcass")||Kind==TEXT("cg_carcass"))Spec=S47Hap::CarcassParts(); // (SCEN-CATTLEGUARD-20261121: the cattle guard's own, apart)
 else if(Kind==TEXT("cg_cows"))Spec=S47Hap::StareParts(); // SCEN-CATTLEGUARD-20261121: along the fence, every head to the road
 else if(Kind==TEXT("cg_coyotes"))Spec=S47Hap::CoyoteParts();
 else if(Kind==TEXT("cg_strand"))Spec=S47Hap::StrandParts();
 // SCEN-PUMP-20261122 (S47Pump.h): the bucket, the hand on the rim, the rings on the water, the mud where it stood, the can at the bay.
 else if(Kind.StartsWith(TEXT("pump_"))){for(const FS47Pump::FPart& Pt:FS47Pump::PartsOf(Kind))Spec.Add({Pt.Shape==1?Cyl:Pt.Shape==2?S47Hap::Ball:Cube,Pt.At,Pt.Size,Pt.Yaw,Pt.Pitch,Pt.Roll,Pt.Colour,Pt.Glow,false});if(Spec.IsEmpty())return nullptr;}
 // SCEN-SCHOOLYARD-20261121 (S47SchoolYard.h): the chalk drawings, the prints in the sand, the swing, the bell and its post, the yard lamp.
 else if(Kind==TEXT("sy_chalk"))
 {
  Spec=S47Hap::YardChalkParts();
  // The pictures, four cards in a row where the drawn figures were, each 2 m across, a hair over the asphalt (the sight point and the find logic are the prop's, unchanged).
  if(Exists(S47Hap::Plane))
  {
   UMaterialInterface* Trans=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Trans.M_Web_Lit_Trans"),nullptr,LOAD_NoWarn|LOAD_Quiet);
   TArray<UMaterialInstanceDynamic*> Made;
   for(int32 I=0;Trans&&I<4;++I)
   {
    const FString Pkg=FString::Printf(TEXT("/Game/CodexArt/Chalk/T_Chalk_%d"),I+1);
    if(!FPackageName::DoesPackageExist(Pkg))break;
    UTexture2D* Tex=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("%s.T_Chalk_%d"),*Pkg,I+1),nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Tex)break;
    UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(Trans,W);
    Mid->SetScalarParameterValue(TEXT("NativeLighting"),1);Mid->SetScalarParameterValue(TEXT("Roughness"),.95f);Mid->SetScalarParameterValue(TEXT("Specular"),.1f);
    Mid->SetScalarParameterValue(TEXT("UseMap"),1);Mid->SetTextureParameterValue(TEXT("Map"),Tex);Mid->SetScalarParameterValue(TEXT("MapIsLinear"),0);
    Mid->SetVectorParameterValue(TEXT("MapU"),FLinearColor(1,0,0,0));Mid->SetVectorParameterValue(TEXT("MapV"),FLinearColor(0,1,0,0));
    Mid->SetVectorParameterValue(TEXT("Color"),FLinearColor::White);Mid->SetScalarParameterValue(TEXT("Opacity"),1.f);
    Made.Add(Mid);
   }
   if(Made.Num()==4)
   {
    Spec.Reset();ChalkMats=Made;
    for(int32 I=0;I<4;++I)Spec.Add({S47Hap::Plane,FVector(-3.6+2.4*I,.012,0),FVector(2,1,2),0.,0,0,0,0,false});
   }
  }
 }
 else if(Kind==TEXT("sy_prints"))Spec=S47Hap::YardPrintParts();
 else if(Kind==TEXT("sy_swing"))Spec=S47Hap::YardSwingParts();
 else if(Kind==TEXT("sy_bell"))Spec=S47Hap::YardBellParts();
 else if(Kind==TEXT("sy_bellpost"))Spec=S47Hap::YardBellPostParts();
 else if(Kind==TEXT("sy_lamp")){Spec=S47Hap::YardLampParts();Lamps.Add({FVector(.9,4.3,0),0xffc27a,4500.f,1700.f});}
 else if(Kind==TEXT("window")){Spec=S47Hap::WindowParts();Lamps.Add({FVector(0,0,.6),0xffc27a,1800.f,700.f});}
 else if(Kind==TEXT("darkcar")){if(!Exists(S47Hap::DarkCarModel))return nullptr;Spec.Add({S47Hap::DarkCarModel,FVector::ZeroVector,FVector(1),0,0,0,0x17171au,0,false});}
 // GLIMPSE-ROAD-20261109: the bodies a glimpse or a figure may have (S47RoadGlimpse::PathOf), each its own prop; the shade's stand-in
 // in its near-black, the rest as they come. Tom's Nordic and Cosmic have no eye's dot (S47EyeGlint::ForStatic); the Cosmic one shines
 // all over, with stars in it (S47TripoNew::AddCosmicGlow, below where the parts are made).
 else if(Kind.StartsWith(TEXT("glimpse_")))
 {
  const TCHAR* Body=S47RoadGlimpse::PathOf(Kind.Mid(8));if(!Body||!Exists(Body))return nullptr;
  if(Kind==TEXT("glimpse_shadow"))Spec.Add(S47Hap::ShadePiece(Body)); // (SHADE-NEW-20261203: the old one painted, the new one its own)
  else Spec.Add({Body,FVector::ZeroVector,FVector(1),0,0,0,0u,0,false});
 }
 else if(Kind==TEXT("roadtracks_low")||Kind==TEXT("roadtracks_tall"))Spec=S47Hap::RoadTrackParts(Kind==TEXT("roadtracks_low"));
 // NIGHT31-PLACES-20261114 (S47NightPlaces.cpp): a lamp carried low among the graves, a lamp in the line shack's window (as the lit
 // window's, its own so that the houses' does not hide it), a road flare on the shoulder, the cairn's ring of stones, the dead birds.
 else if(Kind==TEXT("lantern")){Spec.Add({S47Hap::Ball,FVector(0,0,0),FVector(.11,.15,.11),0,0,0,0xffc77au,18.f,false});Lamps.Add({FVector(0,.05,0),0xffb466,320.f,45.f});}
 else if(Kind==TEXT("shacklamp")){Spec=S47Hap::WindowParts();Lamps.Add({FVector(0,0,.6),0xffc27a,1600.f,600.f});}
 else if(Kind==TEXT("flare")){Spec.Add({Cyl,FVector(0,.04,0),FVector(.035,.3,.035),0,0,1.45,0xff3a22u,30.f,false});Spec.Add({S47Hap::Ball,FVector(.14,.05,0),FVector(.07),0,0,0,0xff6a3au,45.f,false});Lamps.Add({FVector(.14,.3,0),0xff4a26,1600.f,110.f});}
 else if(Kind==TEXT("cairnring"))Spec=S47Hap::CairnRingParts();
 // SCEN-CE5-20261121 (S47ExposedPlay.cpp): the one who shines' three small lights (they count), a bulb lit in a dark room or a cab, cattle
 // in a ring every head to its middle, fresh prints round where the player stands (laid one by one, PropPartsUpTo), a ring pressed in
 // the dust, and a cold light behind a figure on a roof (its outline on the roof's edge, never the sky's).
 else if(Kind==TEXT("ex_glow")){Spec=S47Hap::GlowParts(.17,3,.5,0xa8fff0,45.f);Lamps.Add({FVector(0,-1.2,0),0x9ff5e6,9000.f,1600.f});}
 else if(Kind==TEXT("ex_lamp")){Spec.Add({S47Hap::Ball,FVector::ZeroVector,FVector(.13),0,0,0,0xfff0c8u,35.f,false});Lamps.Add({FVector(0,-.1,0),0xffe2b0,2600.f,700.f});}
 else if(Kind==TEXT("ex_cattle"))Spec=S47Hap::ExCattleParts();
 else if(Kind==TEXT("ex_prints"))Spec=S47Hap::ExPrintParts();
 else if(Kind==TEXT("ex_ring"))Spec=S47Hap::ExRingParts();
 else if(Kind==TEXT("ex_back"))Lamps.Add({FVector::ZeroVector,0xa6bcff,1400.f,600.f});
 else if(Kind==TEXT("deadbirds"))Spec=S47Hap::DeadBirdParts();
 // SCEN-REDHILL-20261122 (S47RedHill.h): the red glow at its face with its pulsing lamp, the red point on the ridge seen from far off, and the
 // stripe of dead grass and dead insects up the slope in segments (each laid on its own slope).
 else if(Kind==TEXT("rh_glow")){Spec=S47Hap::GlowParts(FS47RedHill::GlowBallM,1,0,FS47RedHill::RedHex,FS47RedHill::GlowPower);Lamps.Add({FVector::ZeroVector,FS47RedHill::RedHex,FS47RedHill::LampLumens,FS47RedHill::LampRadiusCm});}
 else if(Kind==TEXT("rh_far"))Spec=S47Hap::GlowParts(FS47RedHill::FarBallM,1,0,FS47RedHill::RedHex,FS47RedHill::FarPower);
 else if(Kind.StartsWith(TEXT("rh_stripe"))){for(const FS47RedHill::FPatch& Pa:FS47RedHill::StripeParts(FCString::Atoi(*Kind.Mid(9))))Spec.Add({Pa.bBall?S47Hap::Ball:Cube,Pa.At,Pa.Size,Pa.Yaw,0,0,Pa.Colour,0,false});}
 else if(Kind==TEXT("geiger"))
 {
  // Local to the instrument: x right, y up, z toward the eye. The needle is last (PoseGeiger turns it about its At, its pivot).
  const uint32 Olive=0x3c4636,Face=0xe6dfc4,Red=0xa8322a,Black=0x101010,Probe=0x2a2a2a;
  // PT-WALKIE-20261109 (Tom): his prototype ("pakke tripo3d-1", S47TripoNew::Geiger) is the case when this build has it, standing up
  // with its face to the eye and the dial on that face; else the drawn case with its probe, as before. -S47TripoNewOff: the drawn one.
  const S47TripoNew::FModel* Own=S47TripoNew::Geiger();
  UStaticMesh* Case=Own&&Exists(Own->Path)&&!FParse::Param(FCommandLine::Get(),TEXT("S47TripoNewOff"))?LoadObject<UStaticMesh>(nullptr,Own->Path,nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
  // The middle of the case's face, where the dial goes, and the dial's size against the drawn case's.
  FVector Front(0,0,.035);double Dial=1;
  if(Case)
  {
   // Its bounds in its own centimetres (x out of its back, y across, z up, the face toward -x), at a hand-held height and turned a
   // quarter about up so that the face looks at the eye: the face's upper middle, where the dial goes, at the instrument's middle.
   const FBox B=Case->GetBoundingBox();const FVector C=B.GetCenter(),E=B.GetExtent();
   const double S=S47TripoNew::GeigerHeightM*100./FMath::Max(1.,E.Z*2.),K=S/100.,Up=E.Z*.22;
   Spec.Add({Own->Path,FVector(-K*C.Y,-K*(C.Z+Up),K*C.X),FVector(S),UE_DOUBLE_PI/2,0,0,Olive,0,false});
   Front=FVector(0,0,K*E.X);Dial=FMath::Clamp(K*E.Y*2.*.6/.112,.35,1.);
  }
  else
  {
   Spec.Add({Cube,FVector(0,0,0),FVector(.15,.09,.07),0,0,0,Olive,0,false});
   Spec.Add({Cyl,FVector(-.1,-.02,0),FVector(.026,.13,.026),0,0,UE_DOUBLE_PI/2,Probe,0,false});
  }
  // The dial as the drawn case has it, Dial of its size: the cream face, its red end, five ticks, the pivot, and the needle last.
  const auto On=[&Front,Dial](double X,double Y,double Z){return Front+FVector(X*Dial,Y*Dial,Z);};
  Spec.Add({Cube,On(0,.008,.0012),FVector(.112*Dial,.058*Dial,.003),0,0,0,Face,.6f,false});
  Spec.Add({Cube,On(.036,.03,.0028),FVector(.026*Dial,.007*Dial,.002),0,0,-.7,Red,.4f,false});
  for(int32 I=0;I<5;++I){const double A=FMath::Lerp(1.05,-1.05,I/4.);Spec.Add({Cube,On(-FMath::Sin(A)*.043,-.018+FMath::Cos(A)*.043,.0028),FVector(.002,.007*Dial,.002),0,0,A,Black,0,false});}
  Spec.Add({Cyl,On(0,-.018,.004),FVector(.008*Dial,.004,.008*Dial),0,UE_DOUBLE_PI/2,0,Black,0,false});
  Spec.Add({Cube,On(0,-.018,.0042),FVector(.0025,.042*Dial,.002),0,0,0,Black,0,false});
 }
 else if(Kind==TEXT("zet"))
 {
  if(Exists(ZetModel))Spec.Add({ZetModel,FVector::ZeroVector,FVector(1),0,0,0,0,0,true});else Spec=ZetParts();
  UseId=TEXT("ff:hap:humor");
 }
 else return nullptr;
 // (M1-SOFTGLOW-20261122: SoftDome is set by the townglow branch above.)
 auto* Base=LoadObject<UMaterialInterface>(nullptr,BaseMaterial);
 const int32 Parent=Here==TEXT("saro")||Here==TEXT("motel")?W->Handle(TEXT("ext.group")):Here==TEXT("road")||Here==TEXT("diner")?W->Handle(TEXT("world.legs.road.area.group")):-1;
 auto Made=MakeUnique<FProp>();FProp& P=*Made;P.Kind=Kind;P.Area=Here;P.UseId=UseId;
 TMap<uint64,UMaterialInstanceDynamic*> Paint;
 // RIG-NORDIC-COSMIC-20261122 (S47FigureRig): the Nordic and the Cosmic one on their own rig when this build has it; the Cosmic one's
 // light then goes on the rig, and on the static body only if the rig cannot be made (or when s47.alien.RigNordicCosmic shows it).
 // Made now only when s47.alien.RigNordicCosmic asks for it: at 0 its skin, clips and stars are not loaded for a look that hides them
 // (the static body keeps its own light), and ShowProp makes the rig if a later showing asks for it (FProp::bRigLater).
 const bool bRigWanted=S47FigureRig::Wants(Kind,[](const TCHAR* Path){return S47Hap::Exists(Path);});
 const bool bRigNow=bRigWanted&&S47FigureRig::On();
 P.bRigLater=bRigWanted&&!bRigNow;
 for(const FPiece& Pc:Spec)
 {
  if(!Exists(Pc.Mesh))continue;
  auto* Mesh=LoadObject<UStaticMesh>(nullptr,Pc.Mesh,nullptr,LOAD_NoWarn|LOAD_Quiet);if(!Mesh)continue;
  const FName Name=MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(*FString::Printf(TEXT("S47Hap_%s_%s_%d"),*Kind,*Here,P.Parts.Num())));
  auto* C=NewObject<UStaticMeshComponent>(W,Name);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(W->GetRootComponent());C->SetStaticMesh(Mesh);
  C->SetCastShadow(Pc.Glow<=0&&Kind!=TEXT("geiger"));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);
  if(SoftDome&&Pc.Mesh==S47Hap::Plane){C->SetCastShadow(false);for(int32 I=0;I<FMath::Max(1,C->GetNumMaterials());++I)C->SetMaterial(I,SoftDome);}
  else if(ChalkMats.IsValidIndex(P.Parts.Num())&&Pc.Mesh==S47Hap::Plane){C->SetCastShadow(false);for(int32 I=0;I<FMath::Max(1,C->GetNumMaterials());++I)C->SetMaterial(I,ChalkMats[P.Parts.Num()]);}
  else if((Pc.Colour!=0||Pc.Glow>0)&&Base)
  {
   const uint64 Key=(uint64(Pc.Colour)<<32)|uint64(FMath::RoundToInt(Pc.Glow*100.f));
   UMaterialInstanceDynamic* Mat=Paint.FindRef(Key);
   if(!Mat)
   {
    Mat=UMaterialInstanceDynamic::Create(Base,W);
    Mat->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Pc.Colour));Mat->SetScalarParameterValue(TEXT("Roughness"),Kind==TEXT("car")?.35f:.88f);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);
    Mat->SetVectorParameterValue(TEXT("Emissive"),S47Three::Hex(Pc.Colour));Mat->SetScalarParameterValue(TEXT("EmissivePower"),Pc.Glow);
    Paint.Add(Key,Mat);
   }
   for(int32 I=0;I<FMath::Max(1,C->GetNumMaterials());++I)C->SetMaterial(I,Mat);
  }
  // SCEN-READABLE-20261121: a figure is seen far off on purpose (the cairn man at 75 m was culled by distance and never drawn).
  if(S47Hap::IsFigureBody(Kind)){C->bNeverDistanceCull=true;C->LDMaxDrawDistance=0.f;C->SetCachedMaxDrawDistance(0.f);}
  if(Kind==TEXT("rh_far")||Kind==TEXT("rh_glow")){C->bNeverDistanceCull=true;C->LDMaxDrawDistance=0.f;C->SetCachedMaxDrawDistance(0.f);} // SCEN-REDHILL-20261122: seen from far off on purpose
  C->SetVisibility(false);C->RegisterComponent();
  // Zet's dots (Tom, 9 November): any part whose mesh has its eyes measured gets them, hidden until the part is shown.
  S47EyeGlint::AddStaticIfKnown(W,C,P.Glints);
  // SCEN-READABLE-20261121 (Tom: «eyes/sheen catch the light»): the crawler's eyeshine, two small pale-green dots at the front of its
  // head, children of its body (hidden and shown with it). Its eyes are not measured: from the mesh's bounds (its face is +Y, as Zet's).
  if(Kind==TEXT("glimpse_crawler")&&Base)
   if(auto* Dot=LoadObject<UStaticMesh>(nullptr,S47Hap::Ball,nullptr,LOAD_NoWarn|LOAD_Quiet))
   {
    const FBox B=Mesh->GetBoundingBox();const FVector Sz=B.GetSize();
    UMaterialInstanceDynamic* Shine=UMaterialInstanceDynamic::Create(Base,W);
    Shine->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(0xe4ffd2));Shine->SetScalarParameterValue(TEXT("NativeLighting"),1);
    Shine->SetVectorParameterValue(TEXT("Emissive"),S47Three::Hex(0xe4ffd2));Shine->SetScalarParameterValue(TEXT("EmissivePower"),120.f);
    for(const double Side:{-1.,1.})
    {
     auto* E=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(*FString::Printf(TEXT("S47Hap_%s_%s_shine"),*Kind,*Here))));
     E->SetMobility(EComponentMobility::Movable);E->SetupAttachment(C);E->SetStaticMesh(Dot);E->SetMaterial(0,Shine);E->SetCastShadow(false);
     E->SetCollisionEnabled(ECollisionEnabled::NoCollision);E->SetGenerateOverlapEvents(false);E->SetCanEverAffectNavigation(false);
     E->SetRelativeLocation(FVector(B.GetCenter().X+Side*Sz.X*.07,B.Max.Y-Sz.Y*.05,B.Min.Z+Sz.Z*.62));E->SetAbsolute(false,false,true);E->SetRelativeScale3D(FVector(.055));
     E->SetVisibility(false);E->RegisterComponent();
    }
    UE_LOG(LogS47Happen,Display,TEXT("S47: crawler eyeshine from its bounds %s .. %s"),*B.Min.ToString(),*B.Max.ToString());
   }
  // The Cosmic one's light and stars (PT-NORDIC-COSMIC-20261109), children of its body: hidden with it until it is shown.
  if(S47TripoNew::IsCosmic(Mesh->GetName())&&!bRigNow){S47TripoNew::FCosmicGlow Glow;if(S47TripoNew::AddCosmicGlow(W,C,Glow))P.Cosmic.Add(Glow);}
  FProp::FPart Part;Part.C=C;Part.At=Pc.At;Part.Size=Pc.Size;Part.Yaw=Pc.Yaw;Part.Pitch=Pc.Pitch;Part.Roll=Pc.Roll;Part.bHit=Pc.bHit&&!UseId.IsEmpty();Part.Glow=Pc.Glow>0&&Pc.Size.X==Pc.Size.Y&&Pc.Size.Y==Pc.Size.Z;
  if(Part.bHit&&Parent>=0)
  {
   C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
   const FS47Obj Hit=W->ObjAt(W->AdoptNode(C,Parent,Name.ToString()));
   if(Hit){W->MarkUsable(Hit.I,UseId);W->SetVisible(Hit.I,false);P.Hits.Add(Hit);}
  }
  P.Parts.Add(Part);
 }
 P.bRoom6Card=Kind==TEXT("tvlight")&&SoftDome&&P.Parts.Num()==1;
 for(const FLampDef& L:Lamps)
 {
  auto* Lc=NewObject<UPointLightComponent>(W,MakeUniqueObjectName(W,UPointLightComponent::StaticClass(),FName(*FString::Printf(TEXT("S47HapLamp_%s_%s"),*Kind,*Here)))) ;
  Lc->SetupAttachment(W->GetRootComponent());Lc->SetMobility(EComponentMobility::Movable);Lc->SetIntensityUnits(ELightUnits::Lumens);Lc->SetIntensity(0);
  Lc->SetAttenuationRadius(L.Radius);Lc->SetCastShadows(false);Lc->SetLightColor(S47Three::Hex(L.Colour));Lc->SetVisibility(false);Lc->RegisterComponent();
  FProp::FLamp La;La.L=Lc;La.At=L.At;La.Lumens=L.Lumens;La.Base=S47Three::Hex(L.Colour);P.Lamps.Add(La);
 }
 // Critic round 7: the truck's spots end at 45 m (S47Truck, attenuation 4500), a road glimpse crosses at 60 to 120 m. A body that can
 // be lit (not the shade's near-black) is also on lighting channel 1, and its own spot there, from the truck's lamps, gives it what
 // their beam would give at that distance (FarBeam): the figure shows pale in the far throw, the road and land around it stay dark.
 if(Kind.StartsWith(TEXT("glimpse_"))&&Kind!=TEXT("glimpse_shadow")&&!P.Parts.IsEmpty())
 {
  for(FProp::FPart& Pt:P.Parts)if(UStaticMeshComponent* C=Pt.C.Get())C->SetLightingChannels(true,true,false);
  auto* Sp=NewObject<USpotLightComponent>(W,MakeUniqueObjectName(W,USpotLightComponent::StaticClass(),FName(*FString::Printf(TEXT("S47HapFarBeam_%s_%s"),*Kind,*Here))));
  Sp->SetupAttachment(W->GetRootComponent());Sp->SetMobility(EComponentMobility::Movable);Sp->SetIntensityUnits(ELightUnits::Candelas);Sp->SetIntensity(0);
  Sp->SetLightingChannels(false,true,false);Sp->SetCastShadows(false);Sp->SetIndirectLightingIntensity(0);Sp->SetVolumetricScatteringIntensity(0);
  Sp->SetAffectTranslucentLighting(false);Sp->SetLightColor(FLinearColor(1.f,.9f,.72f));Sp->SetVisibility(false);Sp->RegisterComponent();
  P.FarBeam=Sp;
 }
 // RIG-NORDIC-COSMIC-20261122: the rig over the static body, made now that the body has its light channels (the far beam lights both).
 if(bRigNow&&!P.Parts.IsEmpty())if(UStaticMeshComponent* Fig=P.Parts[0].C.Get())
 {
  P.Rig=FS47FigureRig::Make(W,Fig,Kind);
  if(!P.Rig&&S47TripoNew::IsCosmic(Fig->GetStaticMesh()->GetName())){S47TripoNew::FCosmicGlow Glow;if(S47TripoNew::AddCosmicGlow(W,Fig,Glow))P.Cosmic.Add(Glow);}
 }
 // D37-LAST-20261109: the dust devil is air, not discs. Dust coloured, dense in the middle and soft at the rim, no height fog (so the
 // puffs keep their own shape), a faint glow of their own like the farm's ground fog so that it reads against the land without a lamp.
 if(Kind==TEXT("devil"))for(int32 I=0;I<S47Hap::DevilPuffs;++I)
 {
  auto* F=NewObject<ULocalFogVolumeComponent>(W,MakeUniqueObjectName(W,ULocalFogVolumeComponent::StaticClass(),FName(*FString::Printf(TEXT("S47HapAir_%s_%s"),*Kind,*Here))));
  F->SetupAttachment(W->GetRootComponent());F->SetMobility(EComponentMobility::Movable);
  F->SetRadialFogExtinction((1.1f-.15f*I)*S47Atmos::PocketMaskGain());F->SetFogPhaseG(.35f);
 // FOG-MORE5 (s47.fog.PocketMask): a height mode of 0 made the engine's product of coverages 0 and the volume drew nothing; the height mode is now an even mask.
 {float He,Fo;S47Atmos::PocketHeightMask(0.f,1000.f,He,Fo,TEXT("dust devil"));F->SetHeightFogExtinction(He);F->SetHeightFogFalloff(Fo);}
  F->SetFogAlbedo(FLinearColor(.56f,.47f,.35f));F->SetFogEmissive(FLinearColor(.006f,.005f,.0035f));
  F->SetVisibility(false);F->RegisterComponent();P.Air.Add(F);
 }
 // D45-20261110: the coals' materials, each to glow and fade on its own (StepEmbers); and the smoke over the nests. Tom's Cosmos chimney
 // smoke, small, when it is in this build (Tools/cosmossmoke); otherwise thin wisps of the engine's volumetric air, puff by puff.
 if(Kind==TEXT("embers"))
 {
  for(const TPair<uint64,UMaterialInstanceDynamic*>& Pair:Paint)
  {
   FProp::FCoal Coal;Coal.Mat=Pair.Value;Coal.Col=S47Three::Hex(uint32(Pair.Key>>32));Coal.Glow=float(Pair.Key&0xffffffffu)/100.f;Coal.Phase=P.Coals.Num()*2.3;
   P.Coals.Add(Coal);
  }
  const bool bCosmos=S47Hap::Exists(S47Hap::CosmosSmoke)&&!FParse::Param(FCommandLine::Get(),TEXT("S47CosmosSmokeOff"));
  if(bCosmos)for(int32 I=0;I<S47Hap::EmberNests;++I)
  {
   if(UNiagaraComponent* Fx=S47Fx::Make(W,W->GetRootComponent(),S47Hap::CosmosSmoke,*MakeUniqueObjectName(W,UNiagaraComponent::StaticClass(),FName(*FString::Printf(TEXT("S47HapSmoke_%s_%d"),*Here,I))).ToString()))
   {Fx->SetWorldRotation(FRotator::ZeroRotator);Fx->SetWorldScale3D(FVector(S47Hap::CosmosSmokeScale));Fx->SetVisibility(false);P.Smoke.Add(Fx);}
  }
  if(P.Smoke.IsEmpty())for(int32 I=0;I<S47Hap::EmberNests*S47Hap::WispPuffs;++I)
  {
   auto* Fog=NewObject<ULocalFogVolumeComponent>(W,MakeUniqueObjectName(W,ULocalFogVolumeComponent::StaticClass(),FName(*FString::Printf(TEXT("S47HapWisp_%s"),*Here))));
   Fog->SetupAttachment(W->GetRootComponent());Fog->SetMobility(EComponentMobility::Movable);
   Fog->SetRadialFogExtinction(0.f);Fog->SetFogPhaseG(.45f);
   // FOG-MORE5 (s47.fog.PocketMask): a height mode of 0 made the engine's product of coverages 0 and the volume drew nothing; the height mode is now an even mask.
   {float He,Fo;S47Atmos::PocketHeightMask(0.f,1000.f,He,Fo,TEXT("ember smoke wisps"));Fog->SetHeightFogExtinction(He);Fog->SetHeightFogFalloff(Fo);}
   Fog->SetFogAlbedo(FLinearColor(.5f,.49f,.47f));Fog->SetFogEmissive(FLinearColor::Black);
   Fog->SetVisibility(false);Fog->RegisterComponent();P.Air.Add(Fog);
  }
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening embers in %s: %d coal materials, smoke %s"),*Here,P.Coals.Num(),P.Smoke.IsEmpty()?TEXT("as volumetric wisps"):TEXT("from the Cosmos pack"));
 }
 if(Kind==TEXT("devil"))P.Devil=S47FxPass::Make(W,W->GetRootComponent(),S47FxPass::DustDevil,*MakeUniqueObjectName(W,UNiagaraComponent::StaticClass(),FName(*FString::Printf(TEXT("S47HapDevilFx_%s"),*Here))).ToString());
 if(S47Hap::IsFigureBody(Kind)&&!P.Parts.IsEmpty())P.Rift=S47FxPass::Make(W,W->GetRootComponent(),S47FxPass::Rift,*MakeUniqueObjectName(W,UNiagaraComponent::StaticClass(),FName(*FString::Printf(TEXT("S47HapRiftFx_%s_%s"),*Kind,*Here))).ToString());
 if(P.Parts.IsEmpty()&&P.Lamps.IsEmpty()&&P.Air.IsEmpty()){UE_LOG(LogS47Happen,Warning,TEXT("S47: happening prop %s: nothing could be loaded"),*Kind);return nullptr;}
 if(!UseId.IsEmpty()&&!P.Hits.IsEmpty())
 {
  const TWeakPtr<uint8> Guard=Alive;
  FS47Interactable I;I.Id=UseId;I.Object=P.Hits[0];I.Range=UseId==TEXT("ff:hap:truck")||UseId==TEXT("ff:hap:rv")||UseId==TEXT("ff:hap:missing")?4.5:UseId==TEXT("ff:hap:carcass")?4.:UseId==TEXT("ff:hap:bigmark")?6.:3.2;
  I.Label=[this,Guard,UseId]()->FString
  {
   if(!Guard.IsValid()||!M||!M->Freeform)return FString();
   if(UseId==TEXT("ff:hap:ring"))return SiteOf(TEXT("landing"))?TEXT("Scorched ground / look closer"):FString();
   if(UseId==TEXT("ff:hap:rv"))return SiteOf(TEXT("rv"))?TEXT("Camper / knock"):FString();
   if(UseId==TEXT("ff:hap:cattle"))return SiteOf(TEXT("cattle"))?TEXT("The cattle / look closer"):FString();
   if(UseId==TEXT("ff:hap:hitcher"))return Now.Id==TEXT("hitchhiker")&&Now.Stage<=1?TEXT("The woman / ask where she's going"):FString();
   if(UseId==TEXT("ff:hap:humor"))return Now.Id!=TEXT("humor")?FString():Now.Variant==TEXT("car")?TEXT("Pink convertible / look"):Now.Variant==TEXT("singer")?TEXT("The singer / listen"):Now.Variant==TEXT("pump")?TEXT("The small man / talk"):FString();
   if(UseId==TEXT("ff:hap:phone"))return Now.Id==TEXT("phone_empty")&&Now.Stage==0?TEXT("The phone / answer it"):FString();
   if(UseId==TEXT("ff:hap:carcass"))return SiteOf(TEXT("carcass"))?TEXT("Dead cow / look closer"):FString();
   if(UseId==TEXT("ff:hap:bigmark"))return SiteOf(TEXT("bigmark"))?TEXT("Marked ground / look closer"):FString();
   if(UseId==TEXT("ff:hap:missing")){const FSite* S=SiteOf(TEXT("missing"));return S&&!S->bDone?TEXT("Blue pickup / look inside"):FString();}
   if(UseId==TEXT("ff:hap:truck"))
   {
    const FSite* S=SiteOf(TEXT("truck"));if(!S||S->bDone)return FString();
    return S->Variant==TEXT("wrong")?TEXT("Handset on a fence post / look"):S->Variant==TEXT("empty")?TEXT("Stuck rig / look in the cab"):TEXT("Stuck rig / help dig him out (half an hour)");
   }
   return FString();
  };
  I.Use=[this,Guard,UseId]
  {
   if(!Guard.IsValid())return;
   if(UseId==TEXT("ff:hap:ring"))UseSite(TEXT("landing"));
   else if(UseId==TEXT("ff:hap:rv"))UseSite(TEXT("rv"));
   else if(UseId==TEXT("ff:hap:truck"))UseSite(TEXT("truck"));
   else if(UseId==TEXT("ff:hap:cattle"))UseCattle();
   else if(UseId==TEXT("ff:hap:hitcher"))UseHitcher();
   else if(UseId==TEXT("ff:hap:humor"))UseHumor();
   else if(UseId==TEXT("ff:hap:phone"))UsePhone();
   else if(UseId==TEXT("ff:hap:carcass"))UseSite(TEXT("carcass"));
   else if(UseId==TEXT("ff:hap:missing"))UseSite(TEXT("missing"));
   else if(UseId==TEXT("ff:hap:bigmark"))UseBig();
  };
  I.Examine=I.Label;
  M->Inter->Add(I);
 }
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening prop %s built in %s: %d parts, %d lamps%s"),*Kind,*Here,P.Parts.Num(),P.Lamps.Num(),Parent<0&&!UseId.IsEmpty()?TEXT(", nothing to use in this area"):TEXT(""));
 Props.Add(MoveTemp(Made));
 return Props.Last().Get();
}
// PLAY-1126-08 (S47DriveOut.cpp): the new rig's models are in this build (asked of the packages: a prop that could not be made while the
// area loads says nothing about the build).
bool FS47Happenings::DriveOutModelsHere(bool bDriver){return bDriver?S47Hap::Exists(S47Hap::DriverModel):S47Hap::Exists(S47Hap::PickupModel)&&S47Hap::Exists(S47Hap::StockTrailerModel);}
// PLAY-1126-08 (-S47CattleRigShots, S47DriveOut.cpp): what the drive-out's rig is doing (FProp is whole only here).
bool FS47Happenings::DevDriveOutRig(FVector& RigAt,double& Yaw,double& Age,bool& bNew) const
{
 const FProp* P=FindProp(FString(bDriveOutNew?S47PhotoLoop::Rig2Kind:S47PhotoLoop::RigKind));
 if(!bDriveOutShown||!P||!P->bShown)return false;
 RigAt=P->Foot;Yaw=P->Yaw;Age=DriveOutAge;bNew=bDriveOutNew;
 return true;
}
void FS47Happenings::PoseProp(FProp& P,const FVector& Foot,double Yaw,const FQuat& Tilt)
{
 if(P.bPosed&&!P.bLife&&P.Foot.Equals(Foot,.01)&&FMath::IsNearlyEqual(P.Yaw,Yaw,.001)&&Tilt.Equals(FQuat::Identity,1e-4))return;
 P.Foot=Foot;P.Yaw=Yaw;P.Tilt=Tilt;P.bPosed=true; // (D45-20261110: the tilt kept for the coals' wisps, StepEmbers)
 P.bLife=false; // (FIGURE-LIFE-20261122: a body PoseLife breathed in is posed whole again here, as it was)
 const FQuat Turn=Tilt*S47Three::Euler(0,Yaw,0);
 for(FProp::FPart& Pt:P.Parts)
 {
  UStaticMeshComponent* C=Pt.C.Get();if(!IsValid(C))continue;
  const FQuat Q=Turn*S47Three::Euler(Pt.Pitch,Pt.Yaw,Pt.Roll,TEXT("YXZ"));
  double E[16];S47Three::Compose(Foot+Turn.RotateVector(Pt.At),Q,Pt.Glow?Pt.Size*P.GlowK:Pt.Size,E); // (UFO-TWINKLE-20261110: the glow balls at the twinkle's size)
  C->SetWorldTransform(S47Three::MatToUE(E));
 }
 for(FProp::FLamp& L:P.Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetWorldLocation(S47Three::ToUE(Foot+Turn.RotateVector(L.At)));
 // The dust devil's air: each puff on its own slow orbit as the column turns (Yaw), a sphere of 5 m at scale 1 (the engine's unit).
 // (D45-20261110: only the devil's; the coals' wisps rise on their own clock, StepEmbers. Their Cosmos smoke stands on the nests.)
 for(int32 I=0;I<P.Smoke.Num();++I)if(UNiagaraComponent* Fx=P.Smoke[I].Get())Fx->SetWorldLocation(S47Three::ToUE(Foot+Turn.RotateVector(S47Hap::EmberNest(I))));
 if(UNiagaraComponent* Fx=P.Devil.Get())Fx->SetWorldLocation(S47Three::ToUE(Foot));
 if(UNiagaraComponent* Fx=P.Rift.Get())Fx->SetWorldLocation(S47Three::ToUE(Foot));
 if(P.Kind==TEXT("devil"))for(int32 I=0;I<P.Air.Num();++I)if(ULocalFogVolumeComponent* F=P.Air[I].Get())
 {
  const S47Hap::FDevilPuff D=S47Hap::DevilPuff(I,Yaw);
  F->SetWorldLocation(S47Three::ToUE(Foot+Tilt.RotateVector(D.At)));F->SetWorldScale3D(FVector(D.R/5.,D.R/5.,D.H/5.));
 }
 if(P.Kind==TEXT("lander")){P.CraftSeed=uint32(Now.Serial);S47HapCraft::Pose(P,M?M->Web.Get():nullptr,M?M->T:0.);} // UFO-BODIES-20261203: by the act's serial
}
// FIGURE-LIFE-20261122 (S47FigureLife): a figure body posed with its life: Tilt about its feet (the sway, the lean, the scenario's own),
// Scale its breath in the figure's own frame (y up: the parts' places and sizes about the feet). Always posed: the caller asks only when the
// life's pose changed (at most S47FigureLife::Hz while it stands). No string is made (three's YXZ turn of a part is built from three axes).
// The next PoseProp poses it whole again (bLife): a body another event takes over, or one drawn still again (s47.scen.Life 0, far off),
// has no breath left in it.
void FS47Happenings::PoseLife(FProp& P,const FVector& Foot,double Yaw,const FQuat& Tilt,const FVector& Scale)
{
 P.Foot=Foot;P.Yaw=Yaw;P.Tilt=Tilt;P.bPosed=true;P.bLife=true;
 const FQuat Turn=Tilt*S47FigureLife::Ry(Yaw);
 for(FProp::FPart& Pt:P.Parts)
 {
  UStaticMeshComponent* C=Pt.C.Get();if(!IsValid(C))continue;
  const bool bTurned=Pt.Pitch!=0||Pt.Yaw!=0||Pt.Roll!=0;
  const FQuat Q=bTurned?Turn*(S47FigureLife::Ry(Pt.Yaw)*FQuat(FVector(1,0,0),Pt.Pitch)*FQuat(FVector(0,0,1),Pt.Roll)):Turn;
  double E[16];S47Three::Compose(Foot+Turn.RotateVector(Pt.At*Scale),Q,(Pt.Glow?Pt.Size*P.GlowK:Pt.Size)*Scale,E);
  C->SetWorldTransform(S47Three::MatToUE(E));
 }
 for(FProp::FLamp& L:P.Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetWorldLocation(S47Three::ToUE(Foot+Turn.RotateVector(L.At*Scale)));
 if(UNiagaraComponent* Fx=P.Rift.Get())Fx->SetWorldLocation(S47Three::ToUE(Foot));
}
void FS47Happenings::CastGround(TArray<S47Cast::FGround>& Out) const
{
 // PLASTER-CAST-20261114: each site's ground where a print or a mark is laid (RoadTrackParts' prints, RingParts' feet; by the cows
 // of CattleParts), turned with the site as PoseProp turns it
 if(!M||!M->Freeform||!M->Web)return;
 const double Clock=M->Freeform->Clock();
 for(const FSite& S:Sites)
 {
  if(!S47HoofPrints::Live(S.bDone,S.Until,Clock))continue; // HOOF-PRINTS-20261115: the same test as the prints drawn (PlaceSites)
  FVector At;if(!WorldOf(S.X,S.Z,At))continue;
  const FQuat Turn=S47Three::Euler(0,S.Yaw,0);
  S47Cast::FGround G;G.Night=S.Night;G.Until=S.Until>0?S.Until:-1;G.Place=S.Title;
  if(S.Kind==TEXT("roadtracks"))
  {
   const bool bLow=S.Variant==TEXT("low");
   G.Ref=FString::Printf(TEXT("road_tracks_d%d"),S.Night);G.Kind=TEXT("road_glimpse");G.TagKey=G.Ref;
   G.Who=bLow?S47Dossier::EKind::Low:S47Dossier::EKind::Tall;G.Shape=bLow?S47Cast::EShape::Low:S47Cast::EShape::Tall;
   G.At=At+Turn.RotateVector(bLow?FVector(-.1,0,1.7):FVector(.13,0,1.45));
  }
  else if(S.Kind==TEXT("landing"))
  {
   if(S47HapRakedSite(M,S.Place,S.Night))continue;
   // the nearest of the ring's four pressed feet (RingParts' Feet)
   const FVector Feet[4]={FVector(-2.1,0,-1.8),FVector(2.1,0,-1.9),FVector(2.2,0,2.0),FVector(-2.0,0,2.1)};
   const FVector Me=M->Player?M->Player->Pos:At;
   FVector Best=At+Turn.RotateVector(Feet[0]);
   for(const FVector& F:Feet){const FVector W=At+Turn.RotateVector(F);if(FVector2D::Distance(FVector2D(W.X,W.Z),FVector2D(Me.X,Me.Z))<FVector2D::Distance(FVector2D(Best.X,Best.Z),FVector2D(Me.X,Me.Z)))Best=W;}
   G.Ref=FString::Printf(TEXT("landing_d%d"),S.Night);G.Kind=TEXT("landing");G.Shape=S47Cast::EShape::Pad;G.At=Best;
  }
  else if(S.Kind==TEXT("cattle"))
  {
   // their hoof prints in the trampled ground just outside the ring of cows (CattleParts stand at about 4.6 m; the prints have no prop)
   G.Ref=FString::Printf(TEXT("cattle_ring_d%d"),S.Night);G.Kind=TEXT("cattle_ring");G.Shape=S47Cast::EShape::Hoof;
   // HOOF-PRINTS-20261115: drawn there now (CattleHoofAt, PlaceSites); on hard ground there is no print to pour into
   CattleHoofAt(S,At,G.At,G.bHard);
  }
  else continue;
  Out.Add(G);
 }
 PumpCastGround(Out); // COW-TRACKS-20261122
}
void FS47Happenings::PhotoSubjects(TArray<FPhotoSubject>& Out) const
{
 // D48-20261110: the props that are drawn in the area the player is in, with the box round their drawn parts.
 if(!M||!IsValid(M->Web.Get()))return;
 for(const auto& P:Props)
 {
  if(!P||!P->bShown||P->Area!=M->Web->Area())continue;
  if(P->Kind==TEXT("shadeglow"))continue; // only a backlight card for the far shade, never a subject of its own (trail camera)
  FPhotoSubject S;S.Kind=P->Kind;
  for(const FProp::FPart& Pt:P->Parts)
  {
   const UStaticMeshComponent* C=Pt.C.Get();
   if(!IsValid(C)||!C->IsRegistered()||!C->IsVisible()||C->bHiddenInGame)continue;
   S.Box+=C->Bounds.GetBox();S.Parts.Add(C);
  }
  // TOM-PHOTOCLAIM-20261117: a lamp-only prop (the TV's light, the cinema's) is in the photograph by its light
  for(const FProp::FLamp& L:P->Lamps)if(const UPointLightComponent* Lit=L.L.Get())if(Lit->IsRegistered()&&Lit->IsVisible()&&Lit->Intensity>0)S.Lights.Add(Lit->GetComponentLocation());
  if((S.Box.IsValid&&S.Parts.Num())||S.Lights.Num())Out.Add(MoveTemp(S));
 }
 HaulroadPhotoSubjects(Out); // SCEN-HAULROAD-20261122: the figures on the road south of Caliche (glimpse_petare)
}
// FIRSTHOUR-20261122 (S47FirstDay.cpp, FS47Missions::FirstHourFigure): the small figure in the Alderete barn's hay door, the first night's
// one strange thing on film, too small for the print from the pasture fence (the enlarger's: FS47FreeformDirector::TagPhoto). A faint
// pale of its own so that it reads on the negative; no light that lifts the barn or the ground.
bool FS47Happenings::FirstHourFigure(bool bShow,const FVector& Foot,double Yaw)
{
 static const FString Kind(TEXT("glimpse_quarouble"));
 if(!bShow)
 {
  if(bFhFigure)if(FProp* P=FindProp(Kind)){PropSheen(*P,0,0.f);ShowProp(*P,false);}
  bFhFigure=false;return false;
 }
 FProp* P=FindProp(Kind);
 if(!P)P=Prop(Kind);
 if(!P){UE_LOG(LogS47Happen,Display,TEXT("S47: first hour: no figure model in this build for the hay door"));return false;}
 PoseProp(*P,Foot,Yaw);ShowProp(*P,true);PropSheen(*P,0xc4ccd8,.16f);
 bFhFigure=P->bShown;
 return bFhFigure;
}
bool FS47Happenings::FirstHourFigureSubject(FBox& OutBox,TArray<const UPrimitiveComponent*>& OutParts) const
{
 OutBox=FBox(ForceInit);OutParts.Reset();
 if(!bFhFigure)return false;
 static const FString Kind(TEXT("glimpse_quarouble"));
 const FProp* P=FindProp(Kind);if(!P||!P->bShown)return false;
 for(const FProp::FPart& Pt:P->Parts)
 {
  const UStaticMeshComponent* C=Pt.C.Get();
  if(!IsValid(C)||!C->IsRegistered()||!C->IsVisible()||C->bHiddenInGame)continue;
  OutBox+=C->Bounds.GetBox();OutParts.Add(C);
 }
 return OutBox.IsValid&&OutParts.Num()>0;
}
void FS47Happenings::ShowProp(FProp& P,bool bOn)
{
 if(!M||!IsValid(M->Web.Get()))return;
 const bool bHere=bOn&&M->Web->Area()==P.Area;
 if(P.bShown==bHere)return;
 P.bShown=bHere;
 // NIAGARA-PASS-20261116: the devil's dust turns while it is shown; a figure comes in out of a cold shimmer and goes back into one,
 // only where the player is (a body hidden because the area changed has nobody to see it go)
 if(UNiagaraComponent* Fx=P.Devil.Get()){if(bHere){if(!Fx->IsActive())Fx->Activate(true);}else if(Fx->IsActive())Fx->Deactivate();}
 if(UNiagaraComponent* Fx=P.Rift.Get();Fx&&P.bPosed&&M->Web->Area()==P.Area)
 {
  Fx->SetWorldLocation(S47Three::ToUE(P.Foot));
  S47FxPass::Apply(Fx,S47FxPass::RiftFire(bHere,P.Kind.Contains(TEXT("tall"))?300.:240.,S47FxPass::Tier(M),M->Flow&&M->Flow->bCalmFlash));
  Fx->Activate(true);
 }
 for(const FS47Obj& H:P.Hits)if(H.W==M->Web.Get()&&H)M->Web->SetVisible(H.I,bHere);
 // RIG-NORDIC-COSMIC-20261122: a figure built with s47.alien.RigNordicCosmic 0 gets its rig the first time it comes into view with it 1
 // (once: if it cannot be made, the static body stays drawn with the light it was built with). Before its parts are shown, so that the
 // rig's skin is shown with them as when it is made with the prop.
 if(bHere&&P.bRigLater&&S47FigureRig::On())
 {
  P.bRigLater=false;
  if(!P.Parts.IsEmpty())if(UStaticMeshComponent* Fig=P.Parts[0].C.Get())P.Rig=FS47FigureRig::Make(M->Web.Get(),Fig,P.Kind);
 }
 for(FProp::FPart& Pt:P.Parts)if(UStaticMeshComponent* C=Pt.C.Get())
 {
  // With its children: the eye's dots on it (P.Glints) show and hide with the body, and S47EyeGlint::Step reads that.
  C->SetVisibility(bHere,true);
  C->SetCollisionEnabled(bHere&&Pt.bHit?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
 }
 for(FProp::FLamp& L:P.Lamps)if(UPointLightComponent* Lc=L.L.Get()){Lc->SetVisibility(bHere);Lc->SetIntensity(bHere?L.Lumens:0.f);}
 for(TWeakObjectPtr<ULocalFogVolumeComponent>& F:P.Air)if(ULocalFogVolumeComponent* C=F.Get())C->SetVisibility(bHere);
 // D45-20261110: the coals' smoke is started by StepEmbers while it has smoke to give; hidden, it stops at once.
 if(!bHere)for(TWeakObjectPtr<UNiagaraComponent>& Fx:P.Smoke)if(UNiagaraComponent* C=Fx.Get()){C->DeactivateImmediate();C->SetVisibility(false);}
 // A hidden figure can be reused by another event. Remove the previous event's light and sheen.
 if(!bHere)
 {
  PropBeam(P,FVector::ZeroVector,FVector::ZeroVector,0.,0.);
  PropSheen(P,0,0.f);
 }
 // RIG-NORDIC-COSMIC-20261122 (S47FigureRig): a figure on its own rig comes in the look s47.alien.RigNordicCosmic asks for now, posed
 // before it is drawn (never a frame in its rest pose); put away, it comes fresh the next time. The static body's own light is made
 // when the static body is the one drawn, and its stars are hidden under the rig.
 if(P.Rig)
 {
  if(bHere)
  {
   const bool bRig=S47FigureRig::On();
   P.Rig->Use(bRig);
   if(!bRig&&P.Cosmic.IsEmpty()&&!P.Parts.IsEmpty())if(UStaticMeshComponent* Fig=P.Parts[0].C.Get()){S47TripoNew::FCosmicGlow Glow;if(S47TripoNew::AddCosmicGlow(M->Web.Get(),Fig,Glow))P.Cosmic.Add(Glow);}
   for(const S47TripoNew::FCosmicGlow& G:P.Cosmic)for(const TWeakObjectPtr<UMaterialBillboardComponent>& Star:G.Stars)if(UMaterialBillboardComponent* B=Star.Get())B->SetHiddenInGame(bRig);
   if(bRig)P.Rig->Step(0.,P.Yaw,P.Foot,FS47Cam::Of(M->Player).Pos,true);
  }
  else P.Rig->Hide();
 }
 if(P.Kind==TEXT("lander"))S47HapCraft::Pose(P,M->Web.Get(),M->T); // UFO-BODIES-20261203: shown and hidden with the prop
}
void FS47Happenings::PropBeam(FProp& P,const FVector& From,const FVector& Aim,double Cd,double Radius)
{
 USpotLightComponent* Sp=P.FarBeam.Get();if(!Sp)return;
 const bool bLit=P.bShown&&Cd>1.&&FMath::IsFinite(Cd);
 if(bLit)
 {
  const double Dist=FMath::Max(1.,(Aim-From).Size());
  const float Cone=float(FMath::RadiansToDegrees(FMath::Atan(FMath::Max(.3,Radius)/Dist)))+1.f;
  Sp->SetWorldLocationAndRotation(S47Three::ToUE(From),(S47Three::ToUE(Aim)-S47Three::ToUE(From)).Rotation());
  Sp->SetOuterConeAngle(Cone);Sp->SetInnerConeAngle(Cone*.75f);Sp->SetAttenuationRadius(float(Dist*200.));Sp->SetIntensity(float(Cd));
 }
 else Sp->SetIntensity(0);
 if(Sp->IsVisible()!=bLit)Sp->SetVisibility(bLit);
}
void FS47Happenings::PropSheen(FProp& P,uint32 Colour,float Brightness)
{
 const float B=FMath::IsFinite(Brightness)?FMath::Clamp(Brightness,0.f,4.f):0.f;
 // RIG-NORDIC-COSMIC-20261122: on a figure's own rig the pale goes onto its skin's emissive (the overlay is not made for a skin).
 if(P.Rig)P.Rig->SetSheen(Colour,B);
 if(B<=.001f&&P.SheenNow<=.001f)return;
 UMaterialInstanceDynamic* D=P.Sheen.Get();
 if(!D&&B>.001f)
 {
  UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Unlit_Add.M_Web_Unlit_Add"),nullptr,LOAD_NoWarn|LOAD_Quiet);
  if(!Base||!M||!M->Web)return;
  D=UMaterialInstanceDynamic::Create(Base,M->Web.Get());
  D->SetScalarParameterValue(TEXT("UseMap"),0.f);D->SetScalarParameterValue(TEXT("Opacity"),1.f);
  P.Sheen=D;
 }
 if(D){D->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Colour));D->SetScalarParameterValue(TEXT("Brightness"),B);}
 const bool bOn=B>.001f,bWas=P.SheenNow>.001f;P.SheenNow=B;
 if(bOn!=bWas)for(FProp::FPart& Pt:P.Parts)if(UStaticMeshComponent* C=Pt.C.Get())C->SetOverlayMaterial(bOn?D:nullptr);
}
FString FS47Happenings::PropWhere(const FString& Kind) const
{
 const FProp* P=FindProp(Kind);if(!P)return TEXT("no prop ")+Kind;
 FString Out=FString::Printf(TEXT("%s in %s shown %d foot %s:"),*Kind,*P->Area,P->bShown?1:0,*P->Foot.ToString());
 for(const FProp::FPart& Pt:P->Parts)if(const UStaticMeshComponent* C=Pt.C.Get())
  {
   // What stands between the player's eye and the body's head (the world's own trace, the visibility channel).
   if(M&&M->Player)if(UWorld* Wd=C->GetWorld())
   {
    const FVector Eye=M->Player->EyeUE(),Head=C->Bounds.Origin+FVector(0,0,C->Bounds.BoxExtent.Z*.8);
    FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PropWhere),true);Q.AddIgnoredActor(M->Player);
    const bool bHit=Wd->LineTraceSingleByChannel(Hit,Eye,Head,ECC_Visibility,Q);
    Out+=FString::Printf(TEXT(" [eye %s to head %.1f m: %s]"),*Eye.ToString(),FVector::Dist(Eye,Head)/100.,bHit?*FString::Printf(TEXT("blocked by %s at %.1f m"),Hit.GetComponent()?*Hit.GetComponent()->GetName():TEXT("?"),Hit.Distance/100.):TEXT("clear"));
   }
   Out+=FString::Printf(TEXT(" [vis %d hidden %d at %s box %s scale %s ch1 %d]"),C->IsVisible()?1:0,C->bHiddenInGame?1:0,*C->GetComponentLocation().ToString(),*C->Bounds.BoxExtent.ToString(),*C->GetComponentScale().ToString(),C->LightingChannels.bChannel1?1:0);
   for(const USceneComponent* K:C->GetAttachChildren())if(K)Out+=FString::Printf(TEXT(" {child %s vis %d at %s}"),*K->GetName(),K->IsVisible()?1:0,*K->GetComponentLocation().ToString());
  }
 if(const USpotLightComponent* Sp=P->FarBeam.Get())Out+=FString::Printf(TEXT(" beam vis %d %.0f cd at %s"),Sp->IsVisible()?1:0,Sp->Intensity,*Sp->GetComponentLocation().ToString());
 if(P->Rig)Out+=TEXT(" ")+P->Rig->Describe(); // RIG-NORDIC-COSMIC-20261122
 return Out;
}
// NIGHT31-PLACES-20261114: a prop's lamps at K of their strength (a lamp that sways, a flare that sputters), while it is shown.
void FS47Happenings::PropLamps(FProp& P,float K)
{
 if(!P.bShown)return;
 for(FProp::FLamp& L:P.Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetIntensity(L.Lumens*FMath::Clamp(K,0.f,1.5f));
}
// SCEN-CE5-20261121: the first N parts of a shown prop shown, the rest hidden (the prints coming one by one).
void FS47Happenings::PropPartsUpTo(FProp& P,int32 N)
{
 if(!P.bShown)return;
 for(int32 I=0;I<P.Parts.Num();++I)if(UStaticMeshComponent* C=P.Parts[I].C.Get())C->SetVisibility(I<N,true);
}
// SCEN-CE5-20261121: a figure's far beam (its own light channel, FProp::FarBeam) from From (three's world) onto its body, Cd candelas
// (0 off): what the lamp or the truck's lights give it at its distance, so that what is close and lit reads, and nothing else is lit.
void FS47Happenings::PropBeamFrom(FProp& P,const FVector& From,double Cd,double Head)
{
 USpotLightComponent* Sp=P.FarBeam.Get();if(!Sp)return;
 const bool bLit=Cd>1.&&P.bShown;
 if(bLit)
 {
  const FVector Aim=P.Foot+FVector(0,Head*.6,0);const double Dist=FMath::Max(1.,(Aim-From).Size());
  const float Cone=float(FMath::RadiansToDegrees(FMath::Atan(2.4/Dist)))+1.f;
  Sp->SetWorldLocationAndRotation(S47Three::ToUE(From),(S47Three::ToUE(Aim)-S47Three::ToUE(From)).Rotation());
  Sp->SetOuterConeAngle(Cone);Sp->SetInnerConeAngle(Cone*.75f);Sp->SetAttenuationRadius(float(Dist*200.));Sp->SetIntensity(float(Cd));
 }
 else Sp->SetIntensity(0);
 if(Sp->IsVisible()!=bLit)Sp->SetVisibility(bLit);
}
// The big night's drawn things: posed with each part's place and size times Scale (a column that grows up off the ground), the
// lamps at LampK of their strength. Not PoseProp's pose: its next call poses it again from scratch.
bool FS47Happenings::ShowBig(const FString& Kind,const FVector& Foot,double Yaw,const FVector& Scale,float LampK,bool bOn)
{
 FProp* P=bOn?Prop(Kind):FindProp(Kind);
 if(!P)return false;
 if(!bOn){ShowProp(*P,false);return true;}
 const FQuat Turn=S47Three::Euler(0,Yaw,0);
 for(FProp::FPart& Pt:P->Parts)
 {
  UStaticMeshComponent* C=Pt.C.Get();if(!IsValid(C))continue;
  const FQuat Q=Turn*S47Three::Euler(Pt.Pitch,Pt.Yaw,Pt.Roll,TEXT("YXZ"));
  double E[16];S47Three::Compose(Foot+Turn.RotateVector(Pt.At*Scale),Q,Pt.Size*Scale,E);
  C->SetWorldTransform(S47Three::MatToUE(E));
 }
 for(FProp::FLamp& L:P->Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetWorldLocation(S47Three::ToUE(Foot+Turn.RotateVector(L.At*Scale)));
 P->bPosed=false;
 ShowProp(*P,true);
 for(FProp::FLamp& L:P->Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetIntensity(L.Lumens*FMath::Clamp(LampK,0.f,1.f));
 return true;
}
void FS47Happenings::HideAll()
{
 if(!M||!IsValid(M->Web.Get()))return;
 for(const auto& P:Props)if(P){P->bShown=true;ShowProp(*P,false);}
 Hooves.Hide(); // HOOF-PRINTS-20261115
 Impact.Hide(); // IMPACT-SITE-20261117
}
// HOOF-PRINTS-20261115: where the cattle ring's hoof prints are (just outside the ring of cows, CattleParts stand at about 4.6 m),
// on the ground there once it can be measured, and whether that is hard ground (the highway, SARO's own, the town's streets)
bool FS47Happenings::CattleHoofAt(const FSite& S,const FVector& At,FVector& Out,bool& bHard) const
{
 Out=At+S47Three::Euler(0,S.Yaw,0).RotateVector(FVector(6.2,0,1.3));
 if(M&&M->Player&&M->Player->Floor&&FVector2D::Distance(FVector2D(Out.X,Out.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z))<350)
 {
  const double Fl=M->Player->Floor(Out.X,Out.Z);
  if(FMath::IsFinite(Fl))Out.Y=Fl;
 }
 bHard=S47HoofPrints::OnHard(S.X,S.Z)||(M&&M->Web&&M->Web->Area()==TEXT("diner")&&M->TownLayer&&M->TownLayer->Town&&M->TownLayer->Town->InTown(Out.X,Out.Z));
 return true;
}
// ---------------------------------------------------------------- the night
// From eight in the morning, when the night is drawn (NightOf turns there), to eight the next: before the evening the hour is
// under nineteen, after midnight over twenty-four. Until 8 November this counted from noon, and every draw redrawn in the morning
// was given an hour of 32 to 36 that never came (critics: all 22 morning swaps in m1cfield, none of them started).
double FS47Happenings::NightHour(double Clock){const double H=S47Hap::HourOf(Clock);return H<8?H+24:H;}
double FS47Happenings::HourOfNight(double Clock) const{return NightHour(Clock);}
double FS47Happenings::NightPace() const{return M&&M->Freeform&&M->Freeform->Director?FMath::Max(1.,M->Freeform->Director->TestPaceNow()):1.;}
void FS47Happenings::LogLapsed()
{
 if(!S47Tension::SubstituteOn()||PlanNight<=0)return;
 for(const auto& KV:Plan)
 {
  if(LastDays.FindRef(KV.Key)==PlanNight||(Now.Id==KV.Key))continue;
  const FString* No=LastNo.Find(KV.Key);
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s lapsed night %d: drawn for %s, never started (%s)"),*KV.Key,PlanNight,*S47Hap::ClockText(KV.Value*3600.),
   No?**No:TEXT("never due while the player was there and awake: slept through, away, or the clock passed it"));
 }
}
FString FS47Happenings::PickStandIn(const TArray<FString>& Order,uint32 Sit,const TFunctionRef<bool(const FString&)> Skip,const TFunctionRef<FString(const FString&)> Why)
{
 for(const FString& Alt:Order)
 {
  if(!(NeedMask(Alt)&Sit)||Skip(Alt))continue;
  if(S47Tension::SubstituteFits(Why(Alt)))return Alt;
 }
 return FString();
}
// HORROR-MORE-20261130 (Tom 30 Nov 23:00: "too boring, more aliens"; Docs/Research/Gameplay/SKREKK_FREKVENS_FOTO_SNIK_2026-11-30.md, ports 1).
double FS47Happenings::DrawWindow(){return DrawWindowWith(true);}
bool FS47Happenings::StandInPlace(){return true;}
FS47Happenings::FPlaceNow FS47Happenings::PlaceNow() const
{
 FPlaceNow P;
 if(!M||!M->Web||!M->Player)return P;
 P.bDrive=Driving();P.bOutdoors=Outdoors();
 const FString Area=M->Web->Area();
 P.bSaroArea=Area==TEXT("saro");
 P.bSaroBuilding=FS47FieldRadio::InSaroBuilding(M);
 if(P.bDrive&&M->World)if(const FS47DriveController* D=M->World->CabDrive())P.bSpeed=FMath::Abs(D->Speed)>=6&&D->bEngine;
 P.bLand=Area==TEXT("road")||Area==TEXT("diner")||(P.bSaroArea&&FS47FarmSite::OutOnFoot(Area,FVector2D(M->Player->Pos.X,M->Player->Pos.Z).Size(),P.bDrive,!P.bOutdoors));
 P.bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
 P.bCb=CanHearCb();
 P.bCall=S47Hap::ECallBy(CallNow())!=S47Hap::ECallBy::None;
 P.bCounty=P.bCb||(M->FieldRadio.IsValid()&&M->FieldRadio->Owned());
 P.bRadio1420=M->CarRadio&&M->CarRadio->Live()&&M->CarRadio->Station==TEXT("caliche");
 const bool bFirstHour=FirstHourOn()&&M->Freeform&&FS47FreeformSession::NightOf(M->Freeform->Clock())==1;
 P.bBurstVia=FirstHourBurstVia(false,P.bSaroBuilding,P.bDrive,bFirstHour)!=0;
 return P;
}
FString FS47Happenings::PlaceGate(const FString& Id,const FPlaceNow& P)
{
 // As each Begin asks it first (BeginCar, BeginCattle, BeginStranded, BeginEcho, BeginLanding, BeginHitcher, BeginFigure, BeginMore,
 // BeginPlace's heard ones), and in its words, so the log reads the same as a real refusal.
 const bool bOut=P.bOutdoors&&!P.bDrive,bIn=!P.bOutdoors&&!P.bDrive,bPane=bIn&&P.bSaroBuilding;
 if(Id==TEXT("car_dies"))return !P.bDrive?TEXT("not driving"):!P.bSpeed?TEXT("not at speed"):TEXT("");
 if(Id==TEXT("hitchhiker"))return !P.bDrive?TEXT("not on the highway"):!P.bSpeed?TEXT("not at speed"):TEXT("");
 if(Id==TEXT("car_light"))return !P.bDrive?TEXT("not in the truck"):TEXT("");
 if(Id==TEXT("am_caller"))return !P.bDrive?TEXT("not in the truck"):!P.bRadio1420?TEXT("the radio is not on 1420"):TEXT("");
 if(Id==TEXT("cattle_ring"))return !P.bLand?TEXT("not out on the land"):!P.bOutdoors?TEXT("indoors"):TEXT("");
 if(Id==TEXT("dogs_hush"))return !bOut?TEXT("not outside"):TEXT("");
 if(Id==TEXT("animals_flee")||Id==TEXT("dust_devil")||Id==TEXT("figure_near")||Id==TEXT("windmill_knock")||Id==TEXT("mine_knock")||Id==TEXT("school_swing")||Id==TEXT("bay_door"))
  return !bOut?TEXT("not out on foot"):TEXT("");
 if(Id==TEXT("beam_figure"))return !(bOut&&P.bLamp)?TEXT("not out on foot with the flashlight on"):TEXT("");
 if(Id==TEXT("horizon_figure"))return !bOut&&!bPane?TEXT("not out on foot or at a SARO window"):TEXT("");
 if(Id==TEXT("house_lit"))return !bOut&&!P.bDrive&&!bPane?TEXT("indoors, not at a SARO window"):TEXT("");
 if(Id==TEXT("eyes_window"))return !bPane?TEXT("not looking out of a SARO window"):TEXT("");
 if(Id==TEXT("dish_lights"))return !(P.bSaroArea&&(bOut||bPane))?TEXT("not at SARO with a view of the dishes"):TEXT("");
 if(Id==TEXT("phone_empty"))return P.bDrive?TEXT("in the truck"):TEXT("");
 if(Id==TEXT("array_burst"))return !P.bBurstVia?TEXT("not in the SARO building"):TEXT("");
 if(Id==TEXT("missing_person"))return !P.bCounty?TEXT("nothing to hear the county on"):TEXT("");
 if(Id==TEXT("cb_stranded"))return !P.bCall?TEXT("nothing to hear it on: the CB in the truck or the walkie"):TEXT("");
 if(Id==TEXT("cb_echo"))return !P.bCb?TEXT("no CB to hear it on: only sitting in the truck"):TEXT("");
 if(Id==TEXT("landing"))return !P.bOutdoors&&!P.bSaroArea&&!P.bCall?TEXT("indoors, away from the array, and nothing to hear it called in on"):TEXT("");
 return FString();
}
void FS47Happenings::PlanTonight(int32 Night)
{
 if(PlanNight==Night-1)LeaveMissedSpineTrace(PlanNight);
 LogLapsed(); // SUBSTITUTE-20261127: what last night drew and never started, and why
 LastNo.Reset();SwapSaid.Reset();PlaceWaits.Reset(); // (TRIGGERS-20261201)
 // INTEG-FIX-20261201: a Continue on the night they were saved keeps tonight's waiting offers (once: a later night draws afresh)
 if(WaitsLoadedNight==Night)for(const FString& W:WaitsLoaded)PlaceWaits.Add(W);
 WaitsLoaded.Reset();WaitsLoadedNight=0;
 SpineBigKeyNight=-1; // TOM-1127-22 review: the big night's planned night asked again
 CloseTally(Night);
 Plan.Reset();Leads.Reset();PlanNight=Night;bLate=false;HumorKind.Empty();DangerAt=-1;LeadAt=-1;DangerOutAt=-1;LeadOutAt=-1;bLeadsMove=false;RefusedSaid.Reset();LateDrawSaid.Reset();
 FloorWarned.Empty();FloorTryClock=0; // M1-FLOOR-20261112
 SitHeld.Reset();SitHeldClock=-1; // LEAD-FIX-20261110
 auto* F=M?M->Freeform.Get():nullptr;if(!F)return;
 const int32 Seed=F->Seed();
 // This week's row of the curve: how much each level is worth, how near things come, how likely the night's danger is.
 const FS47RhythmWeek Week=M->Rhythm?M->Rhythm->Data().Week(Night):FS47RhythmWeek();
 NearK=FMath::Clamp(Week.Near,.2,1.5);
 // Tonight's hour for the reserve between 23 and 01 (StepLate), and whether it is a hush instead.
 LateAt=23.5+1.33*FS47NightRhythm::Roll(Seed,Night,0x4c415445u);bLateHush=FS47NightRhythm::Roll(Seed,Night,0x48555348u)<.25f;
 // What unease left in the room or on the film is not carried into another night.
 if(bChairUp){if(FProp* P=FindProp(TEXT("chair")))ShowProp(*P,false);bChairUp=false;}
 if(GhostNight>0&&GhostNight<Night){if(M->Night&&M->Night->Album)M->Night->Album->bForceGhost=false;GhostNight=0;}
 // A first landing is all but sure by the fourth night, so that the counter has something to find.
 // Until one has been noticed: a landing nobody saw does not count.
 const bool bNoLanding=!Sites.ContainsByPredicate([](const FSite& S){return S.Kind==TEXT("landing")&&(S.bKnown||S.bFound);});
 // A calm night has no lights, no bodies and no calls that lead anywhere (FS47NightRhythm::Quiet).
 const bool bCalm=F->QuietNight(Night);
 DrawPlain(M->Rhythm.Get(),Seed,Night,bCalm,bNoLanding,Plan); // CLOSE-ENCOUNTERS-20261118: the draws by themselves (DrawPlain), as before
 if(const TCHAR* Lead=SpineLeadOf(Night))
  Plan.Add(Lead,SpineLeadFrom(Night));
 // The night's one danger of these (Tom's critics, 8 November: none of M1's was ever met, and none on foot): a slot at an hour in
 // their hours, kept until five, and taken by the first of them that fits where the player is then. How likely the slot is grows
 // week by week (curve "danger"); which shapes it may take tonight is each one's own per_night. M7: the same slot is the indoor
 // systems' too (FS47Rhythm::DangerSlotOpen): a player who keeps inside meets it at a door, at the window, or in the yard.
 // LOOP-R10A (5): week one owes one by night seven (FS47Rhythm::SlotOwed), through the slot's own roll.
 DangerAt=FS47Rhythm::DangerSlotHour(Seed,Night,Week.Danger,F->BodyStartHour(Night),bCalm,M->Rhythm?M->Rhythm->SlotAtLeast(Seed,Night):0.f);
 // DARK-OUT-20261117 (Tom, 17 November): the four shapes are met out in the county (on foot outdoors, in the truck, on its CB), where their
 // hours start as much earlier as the full tier does there (S47NightTiers::AwayStartHour): the same slot, by the same dice, from that
 // start. It waits until five as before; at SARO the rhythm still holds it to SARO's tiers. The indoor systems keep the slot's SARO
 // hour (DangerAt); the leads and the cues lead to the sooner of the two when an outdoor shape is planned (LeadHour).
 // LOOP-R13A (11): one owed is never before the full hour where it is met: out there the county's.
 const double DangerOut=FS47Rhythm::DangerSlotHour(Seed,Night,Week.Danger,S47NightTiers::AwayStartHour(F->BodyStartHour(Night),Night)-24.,bCalm,M->Rhythm?M->Rhythm->SlotAtLeast(Seed,Night):0.f,
  S47NightTiers::CountyOpen(Night)?FMath::Min(26.,S47NightTiers::AwayFullHour(Night)):26.);
 if(DangerAt>0)
 {
  const bool bEcho=bEchoArmed&&Night>EchoFrom&&Night<=EchoFrom+3;
  // LOOP-R13A (6): on the big night its own chain owns the dogs and the animals (BigLead, below): the four shapes wait for another
  // night rather than come with no lead of their own.
  const bool bBigTonight=BigNight==0&&BigWakes(Night);
  double ShapeAt=DangerOut;
  const bool bOutShape=!bBigTonight&&DrawShapes(M->Rhythm.Get(),Seed,Night,DangerAt,DangerOut,bEcho,Plan,&ShapeAt); // CLOSE-ENCOUNTERS-20261118
  // The night leads up to it, closer each time: the dogs go quiet, then the animals run past (a chain on one night, as the critics
  // asked). Where the player cannot hear them they give their place to what fits (StepSwap).
  // CLOSE-ENCOUNTERS-20261118: to the hour the shapes were really planned at (a CE-3/CE-4 shape is held to 22:00), not the county's raw one.
  LeadAt=LeadHour(DangerAt,ShapeAt,bOutShape);
  // LOOP-R13A (3): drawn at the slot's SARO hour; StepLeadsWhere moves them to the county's sooner one while the player is out there.
  DangerOutAt=DangerOut;LeadOutAt=bOutShape?ShapeAt:-1;bLeadAway=false;
  DangerLead(Plan,Leads,DangerAt,Night);
  bLeadsMove=Leads.Num()>0&&!bBigTonight;
 }
 // LOOP-R4C (the horror critic: the big night came cold): on its night the same chain leads up to it, at its own hour and before
 // anything else drawn for them (the dogs, then Dale's silence on the walkie, DaleHushedForBig, then the animals).
 if(BigNight==0&&BigWakes(Night))
 {
  BigLead(Plan,BigPlan().Hour);
  Leads.Add(TEXT("dogs_hush"));Leads.Add(TEXT("animals_flee"));
 }
 // FIRSTHOUR-20261122 (10a; the d165 critic's night 1: 0 started, 5 refusals: windmill_knock "the planned mission holds its place
 // tonight", car_dies, cairn_stones and trough_birds where the player was not): the first night's one slot is the burst's.
 if(Night==1&&FirstHourOn())
 {
  TArray<FString> Dropped;
  for(auto It=Plan.CreateIterator();It;++It)if(It.Key()!=TEXT("array_burst")){Dropped.Add(It.Key());Leads.Remove(It.Key());It.RemoveCurrent();}
  bLeadsMove=bLeadsMove&&Leads.Num()>0;
  UE_LOG(LogS47Happen,Display,TEXT("S47: first hour: night 1 keeps only array_burst%s%s"),Dropped.IsEmpty()?TEXT(""):TEXT("; dropped "),*FString::Join(Dropped,TEXT(", ")));
  FirstHourLog.Reset();
 }
 TArray<FString> Parts;for(const auto& KV:Plan)Parts.Add(FString::Printf(TEXT("%s %s"),*KV.Key,*S47Hap::ClockText(FMath::Fmod(KV.Value,24.)*3600.)));
 UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d drawn: %s; reserve %s%s; week from day %d: danger %.2f, near %.2f%s"),Night,Parts.IsEmpty()?TEXT("none"):*FString::Join(Parts,TEXT(", ")),*S47Hap::ClockText(FMath::Fmod(LateAt,24.)*3600.),bLateHush?TEXT(" (a hush)"):TEXT(""),Week.FromDay,Week.Danger,NearK,DangerAt>0?*FString::Printf(TEXT(", the danger's slot %s"),*S47Hap::ClockText(FMath::Fmod(DangerAt,24.)*3600.)):TEXT(""));
 DrawLead(Night); // CHAIN-1-20261109
 LeadSource(Night); // FIELD-SOURCES-20261114 trinn 1
 PlanUnease(Night);
 PlanCues(Night);
}
bool S47HumorLate::On(){return true;}
bool S47HumorLate::AllowedWith(bool bOn,int32 Night){return !bOn||Night<=WeekOneLast||Night>MonthLast;}
bool S47HumorLate::Allowed(int32 Night){return AllowedWith(On(),Night);}
void FS47Happenings::DrawPlain(const FS47Rhythm* R,int32 Seed,int32 Night,bool bCalm,bool bNoLanding,TMap<FString,double>& Out)
{
 // The night's chance from director.json (per_night, times this week's worth of its level) and its hours (draw.at), so that they can
 // be set without a build; these numbers when it has none. The hours climb through the night: small things in the evening,
 // what can be seen from eleven, what comes near after midnight, toward their hours.
 const auto Draw=[&](const TCHAR* Id,uint32 Salt,int32 FirstNight,float Usual,double From,double Span,float AtLeast=0.f)
 {
  double At=0;if(DrawOne(R,Seed,Night,Id,Salt,FirstNight,Usual,From,Span,AtLeast,At))Out.Add(Id,At);
 };
 // Numbers for feel, from TODO NIGHT31-20261108 (Tom, 8 November): something most nights, the dangerous ones rare.
 Draw(TEXT("car_dies"),0x43415244u,1,.45f,21.,5.5);
 Draw(TEXT("cattle_ring"),0x4341544cu,2,.32f,22.,5.);
 // Humour at the end of the night, from five, when nothing more is coming anyway: a relief, never a sign (krit, 8 November).
 Draw(TEXT("humor"),0x48554d52u,7,.5f,29.,.8);
 // M1-REACH-20261121 (audit gap 6): most weeks' humour comes in the evening instead, 22:30 to 01:30, for the singer or the car where the
 // player stands by one (BeginHumor holds the others to five); the rest still at the end of the night.
 if(S47M1::Reach())if(double* HumorAt=Out.Find(TEXT("humor")))if(FS47NightRhythm::Roll(Seed,Night,0x4d314855u)<.65f)*HumorAt=22.5+3.*FS47NightRhythm::Roll(Seed,Night,0x4d314856u);
 // HUMOR-LATE-20261203 (s47.happen.HumorLate): none on nights 8 to 30 (the dice above are rolled as before, so the rest are not moved)
 if(!S47HumorLate::Allowed(Night))Out.Remove(TEXT("humor"));
 Draw(TEXT("dogs_hush"),0x444f4753u,1,.3f,20.5,5.);
 Draw(TEXT("phone_empty"),0x50484f4eu,2,.2f,21.,4.);
 Draw(TEXT("animals_flee"),0x414e494du,1,.25f,21.,5.);
 Draw(TEXT("am_caller"),0x414d4341u,2,.25f,20.,6.);
 Draw(TEXT("town_blackout"),0x424c4b4fu,2,.12f,22.,2.5);
 Draw(TEXT("dust_devil"),0x44555354u,2,.15f,20.,3.5);
 Draw(TEXT("hood_warm"),0x484f4f44u,2,.3f,22.,6.);
 if(!bCalm)
 {
  Draw(TEXT("carcass"),0x43415243u,3,.12f,20.,6.);
  Draw(TEXT("house_lit"),0x484f5553u,2,.25f,21.5,5.5);
  Draw(TEXT("horizon_figure"),SaltHorizon,2,.2f,24.5,4.);
  // N1110 (N1110-3): the camera moments, each seldom and at most once a night (director.json: eyes_window from two, the others from midnight and one).
  // M7-SPREAD-20261113: director.json holds them, and room6_tv, town_blackout and carcass, to later weeks (PerNight is 0 before from_day).
  Draw(TEXT("eyes_window"),0x45594553u,2,.22f,26.,2.5);
  Draw(TEXT("beam_figure"),0x4245414du,2,.25f,24.,4.);
  Draw(TEXT("dish_lights"),SaltDishes,2,.2f,25.,3.5);
  // GLIMPSE-ROAD-20261109: something across the road far ahead, in the glimpse tier's hours (out there from dark, round 12d), from the
  // second night and at most once a night (director.json; TUNE-20261117: was every third night from the third).
  Draw(TEXT("road_glimpse"),0x52474c4du,2,.3f,24.,1.75);
  Draw(TEXT("cinema_film"),0x43494e45u,2,.15f,22.,3.);
  Draw(TEXT("room6_tv"),0x524f4f4du,3,.1f,23.,4.);
  // D45-20261110 (D45-26): from the first night (director.json and S47RhythmDefaults.inl from_day 1), and on it for sure, between
  // 22:00 and 23:15 (FirstBurstHour): the one thing an operator who stays in the building is sure to meet before midnight.
  Draw(TEXT("array_burst"),0x42555253u,1,.25f,21.5,6.5,Night==1?1.f:0.f);
  if(Night==1)if(double* First=Out.Find(TEXT("array_burst")))*First=FirstBurstHour(Seed);
  Draw(TEXT("truck_tracks"),0x5452434bu,3,.15f,23.,5.);
  Draw(TEXT("missing_person"),0x4d495353u,4,.1f,20.,4.);
  Draw(TEXT("cb_stranded"),0x43425354u,2,.28f,20.,4.5);
  Draw(TEXT("landing"),0x4c414e44u,2,.24f,22.5,5.,bNoLanding&&Night>=5?.6f:0.f);
  Draw(TEXT("stranded_rv"),0x52564e54u,3,.14f,19.5,3.);
  // ARCADE-WAKES-20261122 (S47ArcadeWakes.h): the cabinet outside the Mesa Diner wakes, on the seed's one night of the week from night 3,
  // between 01:00 and 03:15 (its rhythm row in code until director.json has one). A light, so never on a calm night.
  if(S47ArcadeWakes::On()&&S47ArcadeWakes::WeekNight(Seed,Night)==Night)Draw(S47ArcadeWakes::Id,S47ArcadeWakes::Salt,S47ArcadeWakes::FromNight,S47ArcadeWakes::Usual,S47ArcadeWakes::DrawFrom,S47ArcadeWakes::DrawSpan);
 }
 // NIGHT31-PLACES-20261114 (S47NightPlaces.cpp): the nine at their places, each by its own chance and hours (director.json); a calm
 // night keeps to the ones that are only heard (no lights, no marks left out there).
 for(const FPlaceDef& Def:PlaceDefs())if(!bCalm||Def.bCalm)Draw(Def.Id,PlaceSalt(Def.Id),Def.FromDay,Def.Usual,Def.From,Def.Span);
}
bool FS47Happenings::DrawShapes(const FS47Rhythm* R,int32 Seed,int32 Night,double At,double Out,bool bEcho,TMap<FString,double>& Into,double* FirstAt)
{
 if(At<=0)return false;
 bool bOutShape=false;
 for(const TCHAR* Id:{TEXT("figure_near"),TEXT("hitchhiker"),TEXT("car_light"),TEXT("cb_echo")})
 {
  if(FString(Id)==TEXT("cb_echo")&&!bEcho)continue;
  // M7-SPREAD-20261113: a shape the file holds back to a later week (director.json from_day) is not drawn before it.
  if(R)if(const FS47RhythmEvent* Shp=R->Data().Find(FName(Id)))if(Night<Shp->FromDay)continue;
  // The shape's own number, not the curve's: the slot's chance has the week's danger in it already.
  const float Shape=R?R->PerNight(FName(Id),.6f,-1):.6f;
  if(FS47NightRhythm::Roll(Seed,Night,S47Hap::SaltOf(Id)^0x53484150u)<Shape)
  {
   double H=Out>0?Out:At;
   // CLOSE-ENCOUNTERS-20261118: what can show one of them (CE-3) or take the player (CE-4) is never planned before 22:00 nor before
   // night 5 (S47CloseEncounter::KindMay); the slot itself has no danger before night 5 (director.json's curve).
   const S47CloseEncounter::EKind K=S47CloseEncounter::OfEvent(Id);
   if(K>=S47CloseEncounter::EKind::CE3||S47CloseEncounter::CanTake(Id))
   {
    if(Night<S47CloseEncounter::LateNight)continue;
    H=FMath::Max(H,S47CloseEncounter::LateHour);
   }
   if(FirstAt&&(!bOutShape||H<*FirstAt))*FirstAt=H;
   Into.Add(Id,H);bOutShape=true;
  }
 }
 return bOutShape;
}
bool FS47Happenings::DrawOne(const FS47Rhythm* R,int32 Seed,int32 Night,const TCHAR* Id,uint32 Salt,int32 FirstNight,float Usual,double From,double Span,float AtLeast,double& OutHour)
{
 if(Night<FirstNight)return false;
 const float Chance=FMath::Max(AtLeast,R?R->PerNight(FName(Id),Usual,Night):Usual);
 double A=From,B=From+Span;if(R)R->DrawHours(FName(Id),A,B);
 if(!(Chance>0&&FS47NightRhythm::Roll(Seed,Night,Salt)<Chance))return false;
 OutHour=A+(B-A)*FS47NightRhythm::Roll(Seed,Night,Salt+1);
 return true;
}
