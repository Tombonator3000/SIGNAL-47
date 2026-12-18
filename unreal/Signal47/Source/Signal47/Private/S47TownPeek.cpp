#include "S47TownPeek.h"
#include "S47NightTiers.h"
#include "S47NightRhythm.h"
#include "HAL/IConsoleManager.h"

namespace
{
 TAutoConsoleVariable<int32> CvTownPeek(TEXT("s47.roswell.TownPeek"),1,
  TEXT("ROSWELL-TOWNPEEK-20261124 (PLAY-31-37): 1 the small curious one may peek at the Feed & Seed, the church, the gas station and the motel: over a window's sill for a player inside, round a corner for one out of doors near it, at night in the glimpse tier, on about one night in five, once a night; it ducks or pulls back once looked at, and goes in the notebook when seen. 0 the old behaviour: none of this (the indoor peek's own search and draw are unchanged either way)."));
 TAutoConsoleVariable<int32> CvTownPeekFit(TEXT("s47.roswell.TownPeekFit"),1,
  TEXT("PEEK-SPOTS-20261124: 1 each town peek spot is fitted to the world round its table point before it is refused (a window's point slid along its wall, or stepped into from beside it behind the wall; a corner's point a little further out, its cover nearer or farther, its head and shoulders in sight rather than its knees), and the open front doors of the church and the gas station's shop are spots for a player inside; every one is measured by the same sight lines. 0 the old behaviour: the table's points exactly, the old rules, no door spots."));

 using S47TownPeek::EPlace;
 using S47TownPeek::FSpot;
 // Caliche (the town's area, three-space: x = road-local + 8000). The Feed & Seed: its contract's frame (Config/TownRemodel/feed.json, root
 // 7985, 2202, world = root + (bx, -, -by), footprint bx -20..0, by -12..4); its three windows with a peek are the contract's own peek_stand
 // (W_shop_s, W_shop_n, W_office_e, 0.9 m out of the street front). The church: CalicheAccess's room "Church" (root 8021, 2095.5) and the
 // mission church's plan (Config/Props/church_convent.json: the nave x -0.2..12.2, z -4.7..4.7 of its root, the tall windows south1, north1,
 // north3). The gas station: Config/Props/town.json gasStation (pivot 7983.344, 2064.9075; the station's blocks x -10.39..-0.29, z
 // 1.04..23.14; the shop's storefront the east wall). The motel (SARO's area): Content/MotelV2/assembly.json (the rooms' block x -49.9..-43.6
 // behind the covered walk to -40.76, z 671.5..720.6; the reception x -48.1..-43.7, z 672.3..677.5, its door at z 673.4..674.8).
 // A corner spot stands 0.35 m out of the corner on both axes (the body is 0.22 m round); its signs say which way is out. The motel's corners
 // are the rooms' own walls (x -49.9 and -43.6), not the covered walk's open edge, which hides nothing.
 const FSpot SpotTable[]={
  {EPlace::Feed,TEXT("feed-shop-south"),7985.9,2211.9,true,0,0,TEXT("over the sill of the shop's south street window")},
  {EPlace::Feed,TEXT("feed-shop-north"),7985.9,2206.3,true,0,0,TEXT("over the sill of the shop's north street window")},
  {EPlace::Feed,TEXT("feed-office"),7985.9,2201.0,true,0,0,TEXT("over the sill of the office window on the street")},
  {EPlace::Feed,TEXT("feed-front-north"),7985.35,2197.65,false,1,-1,TEXT("round the store's north front corner, by the street")},
  {EPlace::Feed,TEXT("feed-front-south"),7985.35,2214.35,false,1,1,TEXT("round the store's south front corner, by the street")},
  {EPlace::Feed,TEXT("feed-back-north"),7964.65,2197.65,false,-1,-1,TEXT("round the north back corner, by the yard")},
  {EPlace::Feed,TEXT("feed-back-south"),7964.65,2214.35,false,-1,1,TEXT("round the south back corner, by the yard")},
  {EPlace::Church,TEXT("church-south"),8027.0,2100.8,true,0,0,TEXT("over the sill of the nave's south window")},
  {EPlace::Church,TEXT("church-north-west"),8023.9,2090.2,true,0,0,TEXT("over the sill of the nave's first north window")},
  {EPlace::Church,TEXT("church-north-east"),8030.1,2090.2,true,0,0,TEXT("over the sill of the nave's second north window")},
  {EPlace::Church,TEXT("church-front-north"),8020.45,2090.45,false,-1,-1,TEXT("round the north front corner, in the gap by the forecourt wall")},
  {EPlace::Church,TEXT("church-front-south"),8020.45,2100.55,false,-1,1,TEXT("round the south front corner, in the gap by the forecourt wall")},
  {EPlace::Church,TEXT("church-back-north"),8033.55,2090.45,false,1,-1,TEXT("round the north back corner, toward the cemetery")},
  {EPlace::Church,TEXT("church-back-south"),8033.55,2100.55,false,1,1,TEXT("round the south back corner, toward the cemetery")},
  {EPlace::Gas,TEXT("gas-front-north"),7983.8,2069.9,true,0,0,TEXT("over the sill of the storefront, by the door")},
  {EPlace::Gas,TEXT("gas-front-south"),7983.8,2074.4,true,0,0,TEXT("over the sill of the storefront, by the counter")},
  {EPlace::Gas,TEXT("gas-back"),7972.25,2071.9,true,0,0,TEXT("over the sill of the shop's back window")},
  {EPlace::Gas,TEXT("gas-north"),7977.85,2065.2,true,0,0,TEXT("over the sill of the shop's north window")},
  {EPlace::Gas,TEXT("gas-corner-north"),7983.4,2065.6,false,1,-1,TEXT("round the shop's north front corner, by the pumps")},
  {EPlace::Gas,TEXT("gas-corner-bay"),7983.0,2088.4,false,1,1,TEXT("round the service bay's south front corner")},
  {EPlace::Gas,TEXT("gas-back-north"),7972.6,2065.6,false,-1,-1,TEXT("round the shop's north back corner")},
  {EPlace::Gas,TEXT("gas-back-south"),7972.6,2088.4,false,-1,1,TEXT("round the bay's south back corner")},
  {EPlace::Motel,TEXT("motel-office-front"),-42.9,676.6,true,0,0,TEXT("over the sill of the reception's front window, on the walk")},
  {EPlace::Motel,TEXT("motel-office-back"),-50.5,675.0,true,0,0,TEXT("over the sill of the reception's back window, on the rear path")},
  {EPlace::Motel,TEXT("motel-front-north"),-43.25,720.95,false,1,1,TEXT("round the rooms' north front corner, at the end of the covered walk")},
  {EPlace::Motel,TEXT("motel-front-south"),-43.25,671.15,false,1,-1,TEXT("round the south front corner, by the reception")},
  {EPlace::Motel,TEXT("motel-back-north"),-50.25,720.95,false,-1,1,TEXT("round the north back corner, on the rear path")},
  {EPlace::Motel,TEXT("motel-back-south"),-50.25,671.15,false,-1,-1,TEXT("round the south back corner, on the rear path")},
  // PEEK-SPOTS-20261124 (Fit only): the church's tall windows are high and their glass stops a sight line, so from inside it is the open
  // front arch (church_convent.json's front door, x -0.2..0.2, z -0.9..0.9 of its root): 0.55 m out of the front wall, either side of the
  // middle, stepped into from behind the wall beside the arch. The gas station's storefront sill is far over the forecourt; its shop's
  // door (town.json gasStation: the door z 1.743..2.843 of the pivot, its landing and steps to x 1.356) is seen into from the shop: on
  // the forecourt 1.8 m out and level with the door's middle, past the steps' handrail, stepped into from beside it.
  {EPlace::Church,TEXT("church-door-south"),8020.25,2095.95,true,0,0,TEXT("in the open front door, stepping in from beside it"),true},
  {EPlace::Church,TEXT("church-door-north"),8020.25,2095.05,true,0,0,TEXT("in the open front door, stepping in from beside it"),true},
  {EPlace::Gas,TEXT("gas-door"),7985.14,2066.91,true,0,0,TEXT("in the shop's open door, from beside it on the forecourt"),true},
 };
 // Each building's inside (the area's metres): min x, max x, min z, max z. A place may have two (the church's nave and its sacristy).
 struct FBox2 { double X0,X1,Z0,Z1; };
 struct FInside { EPlace Place; FBox2 B; };
 const FInside InsideBoxes[]={
  {EPlace::Feed,{7965.,7985.,2198.,2214.}},          // the Feed & Seed's ground storey
  // the mission church's plan (church_convent.json, root 8021, 2095.5): the nave's walls x -0.2..12.2, z -4.7..4.7, and the sacristy
  // behind its back wall, x 12.2..15.2, z -2.45..2.45; the strip beside the sacristy toward the cemetery is outside
  {EPlace::Church,{8020.8,8033.2,2090.8,2100.2}},
  {EPlace::Church,{8033.2,8036.2,2093.05,2097.95}},
  {EPlace::Gas,{7972.95,7983.05,2065.95,2088.05}},   // the gas station's shop and bay
  {EPlace::Motel,{-48.12,-43.68,672.2,677.6}},       // the motel's reception (the rooms are not the player's in Freeform)
 };
 // The box a window looks out of, for the self-test (the first of the place's).
 const FBox2& FirstInside(EPlace P){for(const FInside& I:InsideBoxes)if(I.Place==P)return I.B;return InsideBoxes[0].B;}
 // Each building's walls as a whole (the corners' covers stand along them): the motel's block of rooms; the others as above.
 const FBox2 BuildingBox[]={
  {7965.,7985.,2198.,2214.},
  {8020.8,8033.2,2090.8,2100.2},
  {7972.95,7983.05,2065.95,2088.05},
  {-49.9,-43.6,671.5,720.6},
 };
 uint32 Mix(uint32 X){X^=X>>16;X*=0x7feb352du;X^=X>>15;X*=0x846ca68bu;X^=X>>16;return X;}
 double Flat(const FVector& V,double& OutLen){const FVector F(V.X,0,V.Z);OutLen=F.Size();return OutLen;}
}

namespace S47TownPeek
{
bool On(){return CvTownPeek.GetValueOnAnyThread()!=0;}

const TCHAR* PlaceId(EPlace P)
{
 switch(P){case EPlace::Feed:return TEXT("feed");case EPlace::Church:return TEXT("church");case EPlace::Gas:return TEXT("gas");case EPlace::Motel:return TEXT("motel");default:return TEXT("");}
}
const TCHAR* PlaceTitle(EPlace P)
{
 switch(P){case EPlace::Feed:return TEXT("the feed store");case EPlace::Church:return TEXT("the church");case EPlace::Gas:return TEXT("the gas station");case EPlace::Motel:return TEXT("the motel");default:return TEXT("");}
}
bool PlaceFromId(const FString& Id,EPlace& Out)
{
 for(int32 I=0;I<int32(EPlace::Num);++I)if(Id==PlaceId(EPlace(I))){Out=EPlace(I);return true;}
 return false;
}
bool InArea(EPlace P,const FString& Area)
{
 if(P==EPlace::Motel)return Area==TEXT("saro");
 return P!=EPlace::Num&&(Area==TEXT("diner")||Area==TEXT("road"));
}
TConstArrayView<FSpot> Spots(){return TConstArrayView<FSpot>(SpotTable,UE_ARRAY_COUNT(SpotTable));}

TArray<FVector,TInlineAllocator<2>> CoversOf(const FSpot& S)
{
 TArray<FVector,TInlineAllocator<2>> Out;
 if(S.bWindow||S.SX==0||S.SZ==0)return Out;
 // Back along each wall from the corner: behind the wall that runs along z (it hides from the side the x sign points to), and behind
 // the wall that runs along x.
 Out.Add(FVector(-S.SX*CoverM,0,0));
 Out.Add(FVector(0,0,-S.SZ*CoverM));
 return Out;
}

bool FitOn(){return CvTownPeekFit.GetValueOnAnyThread()!=0;}

FVector WallAlong(const FSpot& S)
{
 // The nearest of its place's inside boxes; outside it further in x than in z: the wall runs along z, else along x.
 double Best=1e18;bool bAlongZ=true;
 for(const FInside& I:InsideBoxes)if(I.Place==S.Place)
 {
  const double DX=FMath::Max3(I.B.X0-S.X,0.,S.X-I.B.X1),DZ=FMath::Max3(I.B.Z0-S.Z,0.,S.Z-I.B.Z1);
  const double D=DX*DX+DZ*DZ;
  if(D<Best){Best=D;bAlongZ=DX>=DZ;}
 }
 return bAlongZ?FVector(0,0,1):FVector(1,0,0);
}

TArray<FVector,TInlineAllocator<2>> SidesOf(const FSpot& S)
{
 TArray<FVector,TInlineAllocator<2>> Out;
 if(!S.bWindow)return Out;
 if(S.SX!=0||S.SZ!=0){Out.Add(FVector(double(S.SX),0,double(S.SZ)).GetSafeNormal());return Out;}
 const FVector A=WallAlong(S);
 Out.Add(A);Out.Add(-A);
 return Out;
}

bool Inside(EPlace P,double X,double Z)
{
 if(P==EPlace::Num)return false;
 for(const FInside& I:InsideBoxes)if(I.Place==P&&X>=I.B.X0&&X<=I.B.X1&&Z>=I.B.Z0&&Z<=I.B.Z1)return true;
 return false;
}

bool NearAny(const FString& Area,double X,double Z)
{
 for(int32 I=0;I<int32(EPlace::Num);++I)
 {
  const EPlace P=EPlace(I);
  if(!InArea(P,Area))continue;
  if(Inside(P,X,Z))return true;
  for(const FSpot& S:Spots())if(S.Place==P&&!S.bWindow&&FVector2D::DistSquared(FVector2D(X,Z),FVector2D(S.X,S.Z))<ReachM*ReachM)return true;
 }
 return false;
}

TOptional<EPlace> PlaceAt(const FString& Area,double X,double Z,bool bUnderRoof)
{
 TOptional<EPlace> Best;double BestD=ReachM;
 for(int32 I=0;I<int32(EPlace::Num);++I)
 {
  const EPlace P=EPlace(I);
  if(!InArea(P,Area))continue;
  // In its rooms (a roof over the eyes): its windows. In its walls with the sky over the eyes (a fault of the boxes): neither.
  if(Inside(P,X,Z)){if(bUnderRoof)return P;continue;}
  // Out of its walls under the sky: its corners, the nearest place's. Under a roof out of its walls (another building's room, the
  // motel's covered walk, a porch) none: only the gas station's canopy, open on every side, is a roof its corners are seen from.
  if(bUnderRoof&&P!=EPlace::Gas)continue;
  for(const FSpot& S:Spots())if(S.Place==P&&!S.bWindow)
  {
   const double D=FVector2D::Distance(FVector2D(X,Z),FVector2D(S.X,S.Z));
   if(D<BestD){BestD=D;Best=P;}
  }
 }
 return Best;
}

double ScoreOf(const FSpot& S,const FEye& Eye,int32 Salt,bool* bOutUsable)
{
 if(bOutUsable)*bOutUsable=false;
 if(S.bWindow!=Eye.bIndoors)return -1e9;
 double Len=0;const FVector To(S.X-Eye.Pos.X,0,S.Z-Eye.Pos.Z);Flat(To,Len);
 const double Near=S.bWindow?WindowNearM:CornerNearM,Far=S.bWindow?WindowFarM:CornerFarM;
 if(!FMath::IsFinite(Len)||Len<Near||Len>Far)return -1e9;
 double FLen=0;const FVector Fw(Eye.Forward.X,0,Eye.Forward.Z);Flat(Fw,FLen);
 if(FLen<1e-6)return -1e9;
 const double Dot=FVector::DotProduct(Fw/FLen,To/Len);
 // In front of the eyes, within the view's width: it is there to be seen. Behind them it would only spend the night's one.
 if(Dot<.34)return -1e9;
 if(bOutUsable)*bOutUsable=true;
 const uint32 H=Mix(uint32(Salt)*0x9e3779b9u^uint32(FCString::Strlen(S.Id))*0x85ebca6bu^Mix(uint32(int32(S.X*10.))^(uint32(int32(S.Z*10.))<<7)));
 const double Jitter=double(H%1000u)/1000.*.2;
 // At the edge of what they look at (about 35 degrees off), best; dead ahead a little too much of a gift; a little nearer better.
 return 1.-FMath::Abs(Dot-.82)*2.+(Dot>.985?-.5:0.)-Len*.01+Jitter;
}

TArray<int32> Order(EPlace P,const FEye& Eye,int32 Salt,int32 Fit)
{
 struct FScored{int32 I;double S;};
 TArray<FScored> All;
 const TConstArrayView<FSpot> L=Spots();
 const bool bFit=Fit<0?FitOn():Fit!=0;
 for(int32 I=0;I<L.Num();++I)if(L[I].Place==P&&(bFit||!L[I].bFitOnly))
 {
  bool bUse=false;const double S=ScoreOf(L[I],Eye,Salt,&bUse);
  if(bUse)All.Add({I,S});
 }
 All.Sort([](const FScored& A,const FScored& B){return A.S>B.S||(A.S==B.S&&A.I<B.I);});
 TArray<int32> Out;for(const FScored& S:All)Out.Add(S.I);
 return Out;
}

bool GlimpseHour(double Hour,int32 Night,bool bAwayOutdoors)
{
 return S47NightTiers::Dark(Hour)&&S47NightTiers::AllowsAt(ES47Allowed::Glimpse,Hour,Night,bAwayOutdoors);
}

bool Tonight(int32 Seed,int32 Night,float Share)
{
 return Night>=FromNight&&Share>0.f&&FS47NightRhythm::Roll(Seed,Night,0x54504b31u)<FMath::Clamp(Share,0.f,.6f);
}

const TCHAR* WhyName(EWhy W)
{
 switch(W)
 {
  case EWhy::Go:return TEXT("go");case EWhy::Off:return TEXT("off (s47.roswell.TownPeek 0)");case EWhy::NotLive:return TEXT("not a live Freeform night");
  case EWhy::NotQuiet:return TEXT("something else is on, a menu, the truck or daylight");case EWhy::Busy:return TEXT("the ground is held");
  case EWhy::NotHere:return TEXT("not at the feed store, the church, the gas station or the motel");case EWhy::FirstNights:return TEXT("the first night");
  case EWhy::Tier:return TEXT("not the glimpse tier here yet");case EWhy::Calm:return TEXT("a calm night");case EWhy::NotTonight:return TEXT("not one of its nights");
  case EWhy::Shown:return TEXT("already tonight");case EWhy::Rest:return TEXT("the rest after a meeting");case EWhy::Spacing:return TEXT("too soon after the last start");
  case EWhy::Settle:return TEXT("not long enough at the place");default:return TEXT("?");
 }
}

EWhy Gate(const FGate& In,bool bPureOnly)
{
 // The pure ones first (the clock, the seed, where): the caller asks these alone before it reads the world's (the quiet, the rhythm).
 if(!In.bOn)return EWhy::Off;
 if(!In.bLive)return EWhy::NotLive;
 if(!In.bAtPlace)return EWhy::NotHere;
 if(!In.bForced)
 {
  if(In.Night<FromNight)return EWhy::FirstNights;
  // A corner out of doors is a glimpse where the player is (the county's from dark, SARO's at the motel), and only in the dark: the tiers
  // say the most a moment may hold, and by day they would say full. A head at the window of the room the player is in, a few metres off,
  // is nearer than a glimpse: their hours, as the SARO indoor peek's (FS47FreeformSession::TheirHoursNow), as well.
  if(!GlimpseHour(In.Hour,In.Night,In.bAwayOutdoors))return EWhy::Tier;
  if(In.bWindow&&!In.bTheirHours)return EWhy::Tier;
  if(!Tonight(In.Seed,In.Night,In.Share))return EWhy::NotTonight;
  if(In.ShownNight==In.Night)return EWhy::Shown;
  if(In.NearFor<SettleSeconds)return EWhy::Settle;
 }
 if(bPureOnly)return EWhy::Go;
 if(!In.bQuiet)return EWhy::NotQuiet;
 if(!In.Busy.IsNone())return EWhy::Busy;
 if(In.bForced)return EWhy::Go;
 if(In.bCalm)return EWhy::Calm;
 if(In.RestLeft>0)return EWhy::Rest;
 if(In.SinceStart<In.StartGap)return EWhy::Spacing;
 return EWhy::Go;
}

FString Record(EPlace P,bool bWindow)
{
 return bWindow
  ?FString::Printf(TEXT("Inside %s, something small looked in at the window. When I looked back it ducked out of sight."),PlaceTitle(P))
  :FString::Printf(TEXT("Outside %s, something small leaned out from the corner of the building and watched me. It pulled back when I looked."),PlaceTitle(P));
}

bool SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s town peek: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // The table: each of the four has windows and corners, ids are unique, nothing for the cinema.
 {
  bool bEach=true;TSet<FString> Ids;bool bUnique=true;
  for(int32 I=0;I<int32(EPlace::Num);++I)
  {
   int32 W=0,C=0;
   for(const FSpot& S:Spots())if(S.Place==EPlace(I)){(S.bWindow?W:C)++;}
   bEach&=W>=2&&C>=4;
  }
  for(const FSpot& S:Spots()){bool bDup=false;Ids.Add(S.Id,&bDup);bUnique&=!bDup;}
  EPlace X;
  Check(bEach&&bUnique&&!PlaceFromId(TEXT("cinema"),X)&&PlaceFromId(TEXT("gas"),X)&&X==EPlace::Gas,TEXT("feed, church, gas and motel each have two or more windows and four corners, ids unique; the cinema has none"));
 }
 // The spots stand outside their building, a window within reach of its inside, a corner's covers along its walls (behind the building's side).
 {
  bool bOut=true,bNear=true,bCovers=true;
  for(const FSpot& S:Spots())
  {
   bOut&=!Inside(S.Place,S.X,S.Z);
   const FBox2& B=S.bWindow?FirstInside(S.Place):BuildingBox[int32(S.Place)];
   bOut&=S.bWindow||(S.X<B.X0||S.X>B.X1||S.Z<B.Z0||S.Z>B.Z1);
   const double DX=FMath::Max3(B.X0-S.X,0.,S.X-B.X1),DZ=FMath::Max3(B.Z0-S.Z,0.,S.Z-B.Z1);
   if(S.bWindow)bNear&=FMath::Sqrt(DX*DX+DZ*DZ)<3.;
   else
   {
    const auto Covers=CoversOf(S);
    bCovers&=Covers.Num()==2;
    for(const FVector& C:Covers)
    {
     const double CX=S.X+C.X,CZ=S.Z+C.Z;
     // the hiding place is beside the building's wall, not out in the open past the corner: inside its span on one axis
     bCovers&=(CX>=B.X0&&CX<=B.X1)||(CZ>=B.Z0&&CZ<=B.Z1);
    }
   }
  }
  Check(bOut&&bNear&&bCovers,TEXT("every spot is outside its building (a window outside the room it looks into, within 3 m of it; a corner outside the walls); a corner's two covers behind its walls"));
 }
 // Which place: inside a building for its windows, out of doors near its corners, the area's own.
 {
  const bool bA=PlaceAt(TEXT("diner"),7975,2206,true)==TOptional<EPlace>(EPlace::Feed)&&PlaceAt(TEXT("diner"),8027,2095,true)==TOptional<EPlace>(EPlace::Church)
   &&PlaceAt(TEXT("road"),7978,2070,true)==TOptional<EPlace>(EPlace::Gas)&&PlaceAt(TEXT("saro"),-46,675,true)==TOptional<EPlace>(EPlace::Motel);
  // the church's strip by the sacristy, toward the cemetery, is outside (its back corners); under the motel's walk or in another room, none
  const bool bC=PlaceAt(TEXT("diner"),8034.6,2091.6,false)==TOptional<EPlace>(EPlace::Church)&&!Inside(EPlace::Church,8034.6,2091.6)&&Inside(EPlace::Church,8034.6,2095.5)
   &&!PlaceAt(TEXT("saro"),-42.,690.,true).IsSet()&&!PlaceAt(TEXT("diner"),7995,2206,true).IsSet()
   &&NearAny(TEXT("diner"),7995,2206)&&!NearAny(TEXT("diner"),8000,2160)&&!NearAny(TEXT("saro"),7995,2206);
  const bool bB=bC&&PlaceAt(TEXT("diner"),7995,2206,false)==TOptional<EPlace>(EPlace::Feed)&&PlaceAt(TEXT("saro"),-35,700,false)==TOptional<EPlace>(EPlace::Motel)
   &&!PlaceAt(TEXT("saro"),7975,2206,true).IsSet()&&!PlaceAt(TEXT("diner"),8000,2160,false).IsSet()
   &&PlaceAt(TEXT("road"),7990,2068,true)==TOptional<EPlace>(EPlace::Gas)&&!PlaceAt(TEXT("diner"),7975,2206,false).IsSet();
  Check(bA&&bB,TEXT("the place: in a building's rooms for its windows, within reach of its corners outside its walls (under the gas canopy too, not under the motel's walk or another roof), the church's strip by the sacristy outside it, only in its own area (none in the cinema's street)"));
 }
 // The spot choice.
 {
  // In the street east of the feed store, looking west at its front: a front corner, in the band, in front, never a back one or a window.
  FEye Street;Street.Pos=FVector(7999,12.5,2206);Street.Forward=FVector(-1,0,0);Street.bIndoors=false;
  const TArray<int32> A=Order(EPlace::Feed,Street,47);
  bool bFront=A.Num()>=1;for(int32 I:A)bFront&=!Spots()[I].bWindow&&FString(Spots()[I].Id).StartsWith(TEXT("feed-front"));
  // Turned round (east), nothing: it is never behind the eyes.
  FEye Away=Street;Away.Forward=FVector(1,0,0);
  // Inside the shop looking east at the street windows: a window, near, in front.
  FEye Shop;Shop.Pos=FVector(7981,12.5,2208);Shop.Forward=FVector(1,0,0);Shop.bIndoors=true;
  const TArray<int32> B=Order(EPlace::Feed,Shop,47);
  bool bWin=B.Num()>=1;for(int32 I:B)bWin&=Spots()[I].bWindow;
  // Too near a corner (under the band) or too far: not used.
  FEye Close=Street;Close.Pos=FVector(7988,12.5,2199);Close.Forward=FVector(0,0,-1);
  bool bNear=true;for(int32 I:Order(EPlace::Feed,Close,47))bNear&=FVector2D::Distance(FVector2D(Spots()[I].X,Spots()[I].Z),FVector2D(7988,2199))>=CornerNearM;
  // The edge of the view first: of two usable corners, the one dead ahead is not first.
  FEye Edge;Edge.Pos=FVector(7997.55,0,2212.55);Edge.Forward=FVector(-1,0,0);Edge.bIndoors=false;
  const TArray<int32> C=Order(EPlace::Feed,Edge,3);
  const bool bEdge=C.Num()>=2&&FString(Spots()[C[0]].Id)==TEXT("feed-front-north");
  // The same eyes and salt, the same order (no frame's randomness in it).
  const bool bSame=Order(EPlace::Feed,Street,47)==A;
  Check(bFront&&Order(EPlace::Feed,Away,47).IsEmpty()&&bWin&&bNear&&bEdge&&bSame,
   FString::Printf(TEXT("the spot: a front corner from the street (%d), none behind the eyes, a window from inside the shop (%d), the distance band kept, the edge of the view before dead ahead, the same order for the same eyes"),A.Num(),B.Num()));
 }
 // PEEK-SPOTS-20261124: each window's wall is one of the two ground axes and runs along the side of its building it stands out of; its
 // sides are both ways along that wall; the door spots come in only with Fit: from the middle of the nave looking at the front, the
 // front door's; from the shop looking at its door, the shop door's.
 {
  bool bWall=true;
  for(const FSpot& S:Spots())if(S.bWindow)
  {
   const FVector A=WallAlong(S);const auto Sides=SidesOf(S);
   const FBox2& B=FirstInside(S.Place);
   const double DX=FMath::Max3(B.X0-S.X,0.,S.X-B.X1),DZ=FMath::Max3(B.Z0-S.Z,0.,S.Z-B.Z1);
   bWall&=(A.Equals(FVector(0,0,1))||A.Equals(FVector(1,0,0)))&&Sides.Num()==2&&Sides[0].Equals(-Sides[1]);
   if(DX>.3&&DZ<.05)bWall&=A.Equals(FVector(0,0,1));
   if(DZ>.3&&DX<.05)bWall&=A.Equals(FVector(1,0,0));
  }
  FEye Nave;Nave.Pos=FVector(8026,12.5,2095.5);Nave.Forward=FVector(-1,0,-.4);Nave.bIndoors=true;
  const TArray<int32> Old=Order(EPlace::Church,Nave,47,0),New=Order(EPlace::Church,Nave,47,1);
  bool bOldNoDoor=true;for(int32 I:Old)bOldNoDoor&=!Spots()[I].bFitOnly;
  bool bNewDoor=New.Num()>Old.Num();bool bAnyDoor=false;for(int32 I:New)bAnyDoor|=FString(Spots()[I].Id).StartsWith(TEXT("church-door"));bNewDoor&=bAnyDoor;
  FEye Shop;Shop.Pos=FVector(7979.94,12.5,2067.41);Shop.Forward=FVector(.93,0,.37);Shop.bIndoors=true;
  bool bGasDoor=false;for(int32 I:Order(EPlace::Gas,Shop,47,1))bGasDoor|=FString(Spots()[I].Id)==TEXT("gas-door");
  bool bGasOld=true;for(int32 I:Order(EPlace::Gas,Shop,47,0))bGasOld&=!Spots()[I].bFitOnly;
  Check(bWall&&bOldNoDoor&&bNewDoor&&bGasDoor&&bGasOld,FString::Printf(TEXT("fit: each window's wall along its side of the building, both ways; the door spots only with Fit (church %d -> %d spots, the front door among them; the shop's door from inside)"),Old.Num(),New.Num()));
 }
 // The gates.
 {
  FGate G;G.Seed=47;G.Hour=.5;G.NearFor=60;G.bAtPlace=true;G.bAwayOutdoors=false;
  int32 Night=FromNight;while(!Tonight(G.Seed,Night,G.Share)&&Night<400)++Night;
  G.Night=Night;
  Check(Night<400&&Gate(G)==EWhy::Go,FString::Printf(TEXT("on one of its nights (%d) at 00:30 inside, settled, at the place: it may come"),Night));
  FGate X=G;X.bOn=false;bool bHold=Gate(X)==EWhy::Off;
  X=G;X.bLive=false;bHold&=Gate(X)==EWhy::NotLive;
  X=G;X.bQuiet=false;bHold&=Gate(X)==EWhy::NotQuiet;
  X=G;X.Busy=TEXT("door_visit");bHold&=Gate(X)==EWhy::Busy;
  X=G;X.bAtPlace=false;bHold&=Gate(X)==EWhy::NotHere;
  X=G;X.bCalm=true;bHold&=Gate(X)==EWhy::Calm;
  X=G;X.ShownNight=G.Night;bHold&=Gate(X)==EWhy::Shown;
  X=G;X.RestLeft=30;bHold&=Gate(X)==EWhy::Rest;
  X=G;X.SinceStart=60;X.StartGap=120;bHold&=Gate(X)==EWhy::Spacing;
  X=G;X.NearFor=SettleSeconds-1;bHold&=Gate(X)==EWhy::Settle;
  // the pure gates alone answer before the world is read: a shut hour is shut with the quiet and the ground unknown
  X=G;X.Hour=10.;X.bQuiet=false;X.Busy=TEXT("taken");bHold&=Gate(X,true)==EWhy::Tier;X=G;X.bQuiet=false;bHold&=Gate(X,true)==EWhy::Go&&Gate(X)==EWhy::NotQuiet;
  Check(bHold,TEXT("held by the switch, a dead night, something else on, the ground, being elsewhere, a calm night, once a night, the rest, the spacing and the settling"));
  // The tier: inside or at the motel from midnight (23:00 in the fourth week); out of doors in the town from dark; never by day; never night 1.
  bool bTier=true;
  X=G;X.Hour=23.5;bTier&=X.Night>=S47NightTiers::LateFromNight?Gate(X)==EWhy::Go:Gate(X)==EWhy::Tier;
  X=G;X.Hour=10.;bTier&=Gate(X)==EWhy::Tier;
  X=G;X.bAwayOutdoors=true;X.Hour=19.5;bTier&=Gate(X)==EWhy::Go;
  X=G;X.bAwayOutdoors=true;X.Hour=18.;bTier&=Gate(X)==EWhy::Tier;
  X=G;X.Hour=4.5;bTier&=Gate(X)==EWhy::Go;
  X=G;X.Night=1;bTier&=Gate(X)==EWhy::FirstNights&&!Tonight(G.Seed,1,1.f);
  // a window (the room the player is in) also needs their hours; a corner does not
  X=G;X.bWindow=true;X.bTheirHours=false;bTier&=Gate(X)==EWhy::Tier;X.bTheirHours=true;bTier&=Gate(X)==EWhy::Go;
  X=G;X.bWindow=false;X.bTheirHours=false;bTier&=Gate(X)==EWhy::Go;
  Check(bTier,TEXT("a glimpse: inside from midnight, out of doors in town from dark (19:00), never by day, never the first night; a window only in their hours too"));
  // F10 passes the night, the hour, the draw, once a night and the settling; never the switch, the quiet, the ground or the place.
  X=G;X.bForced=true;X.Night=1;X.Hour=13.;X.ShownNight=1;X.NearFor=0;X.Share=0;bool bForced=Gate(X)==EWhy::Go;
  X.Busy=TEXT("taken");bForced&=Gate(X)==EWhy::Busy;X.Busy=NAME_None;X.bQuiet=false;bForced&=Gate(X)==EWhy::NotQuiet;
  X.bQuiet=true;X.bAtPlace=false;bForced&=Gate(X)==EWhy::NotHere;X.bAtPlace=true;X.bOn=false;bForced&=Gate(X)==EWhy::Off;
  Check(bForced,TEXT("F10 forced: past the night, the hour, the draw and the settling; never past the switch, the quiet, the ground or the place"));
  // Rare: about one night in five over many nights and seeds, more with the curve's glimpse number, never above .6.
  int32 Yes=0,All=0;for(int32 Seed:{1,47,9001})for(int32 N=FromNight;N<FromNight+600;++N){++All;Yes+=Tonight(Seed,N,TonightShare)?1:0;}
  const float Share=float(Yes)/float(All);
  int32 More=0;for(int32 N=FromNight;N<FromNight+600;++N)More+=Tonight(47,N,TonightShare*1.45f)?1:0;
  Check(Share>.15f&&Share<.25f&&More>int32(.25f*600)&&!Tonight(47,FromNight,0.f),FString::Printf(TEXT("rare: on %.3f of nights (want about .2), more in a later week (%d of 600 at x1.45), none at a share of 0"),Share,More));
 }
 // The notebook's line names the place and nothing of what it was.
 {
  bool bPlain=true;
  for(int32 I=0;I<int32(EPlace::Num);++I)for(const bool bW:{true,false})
  {
   const FString R=Record(EPlace(I),bW);
   bPlain&=R.Contains(PlaceTitle(EPlace(I)))&&!R.Contains(TEXT("alien"))&&!R.Contains(TEXT("Roswell"))&&!R.Contains(TEXT("grey"))&&!R.Contains(TEXT("UFO"));
  }
  Check(bPlain,TEXT("the notebook's line says where and what was seen, plainly, no kind named"));
 }
 return OK;
}
}
