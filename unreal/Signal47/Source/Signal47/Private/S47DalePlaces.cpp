#include "S47DalePlaces.h"
#include "S47Dossier.h"
#include "S47Marginalia.h"
#include "S47PredecessorText.h"
#include "S47Happenings.h"
#include "S47FreeformDirector.h"
#include "S47FarmSite.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47ArcadeWakes.h"
#include "S47ScenLive.h"
#include "S47EventPlaces.h"
#include "HAL/IConsoleManager.h"

// DALE-PLACES-20261124: see the header.
namespace S47DalePlacesLocal
{
 TAutoConsoleVariable<int32> CvPlaceHint(TEXT("s47.dale.PlaceHint"),1,TEXT("DALE-PLACES-20261124 (Tom 24 Nov): 1 Dale, called on the walkie while something is going on where the player stands (or about a real minute after), says a practical word about that instead of his grumble: once an event, after the walkie's noise warning and before the lights; his ordinary replies never repeat word for word on consecutive calls. 0 as before. Read each time."));
 using EB=S47DalePlaces::EBucket;
 struct FRow{const TCHAR* Id;EB B;const TCHAR* Special;};
 // Every event the player can stand in: FS47Happenings::Ids (with the floor's), its unease pieces (UneaseDefs), the Director's
 // catalogue and its small hints, and the two of this file. A new id that is in none of these lists fails the self-test.
 const FRow Rows[]={
  // FS47Happenings::Ids
  {TEXT("car_dies"),EB::Machine,TEXT("car")},{TEXT("clock_ahead"),EB::Machine,nullptr},{TEXT("cattle_ring"),EB::Animals,TEXT("cattle")},
  {TEXT("cb_stranded"),EB::Sound,nullptr},{TEXT("cb_echo"),EB::Sound,nullptr},{TEXT("landing"),EB::Light,nullptr},{TEXT("hitchhiker"),EB::Door,nullptr},
  {TEXT("stranded_rv"),EB::Place,TEXT("car")},{TEXT("humor"),EB::Place,nullptr},{TEXT("dogs_hush"),EB::Animals,TEXT("dogs")},{TEXT("phone_empty"),EB::Sound,nullptr},
  {TEXT("carcass"),EB::Animals,TEXT("carcass")},{TEXT("house_lit"),EB::Light,nullptr},{TEXT("horizon_figure"),EB::Door,nullptr},{TEXT("cinema_film"),EB::Machine,nullptr},
  {TEXT("room6_tv"),EB::Machine,nullptr},{TEXT("town_blackout"),EB::Machine,TEXT("lamps")},{TEXT("array_burst"),EB::Array,TEXT("array")},{TEXT("am_caller"),EB::Sound,nullptr},
  {TEXT("hood_warm"),EB::Trace,nullptr},{TEXT("truck_tracks"),EB::Trace,nullptr},{TEXT("animals_flee"),EB::Animals,nullptr},{TEXT("car_light"),EB::Light,nullptr},
  {TEXT("dust_devil"),EB::Place,nullptr},{TEXT("missing_person"),EB::Place,nullptr},{TEXT("figure_near"),EB::Door,nullptr},{TEXT("eyes_window"),EB::Door,nullptr},
  {TEXT("beam_figure"),EB::Light,nullptr},{TEXT("dish_lights"),EB::Light,nullptr},{TEXT("road_glimpse"),EB::Door,nullptr},
  // the big night: Dale is not at his bench (FS47Happenings::DaleHushedForBig); if the hush is ever lifted, the array's lines
  {TEXT("big_night"),EB::Array,TEXT("array")},
  {TEXT("windmill_knock"),EB::Sound,TEXT("windmill")},{TEXT("school_swing"),EB::Sound,nullptr},{TEXT("mine_knock"),EB::Sound,nullptr},{TEXT("bay_door"),EB::Door,nullptr},
  {TEXT("cemetery_lamp"),EB::Light,nullptr},{TEXT("shack_lamp"),EB::Light,nullptr},{TEXT("road_flare"),EB::Light,nullptr},{TEXT("cairn_stones"),EB::Trace,TEXT("cairn")},
  {TEXT("trough_birds"),EB::Animals,TEXT("trough")},{S47ArcadeWakes::Id,EB::Machine,nullptr},
  // the unease pieces (UneaseDefs)
  {TEXT("car_alarm"),EB::Machine,nullptr},{TEXT("knock"),EB::Door,nullptr},{TEXT("name"),EB::Sound,nullptr},{TEXT("steps"),EB::Sound,nullptr},{TEXT("dog_cut"),EB::Animals,TEXT("dogs")},
  {TEXT("tap"),EB::Sound,nullptr},{TEXT("radio_song"),EB::Sound,nullptr},{TEXT("phone_breath"),EB::Sound,nullptr},{TEXT("child"),EB::Sound,nullptr},{TEXT("hum_stops"),EB::Machine,nullptr},
  {TEXT("window_out"),EB::Light,nullptr},{TEXT("chair"),EB::Door,nullptr},{TEXT("car_door"),EB::Light,nullptr},{TEXT("shadow_door"),EB::Door,nullptr},{TEXT("handprint"),EB::Trace,nullptr},
  {TEXT("lamp_spot"),EB::Light,nullptr},{TEXT("clock_stops"),EB::Machine,nullptr},{TEXT("photo_figure"),EB::None,nullptr},{TEXT("mirror"),EB::None,nullptr},{TEXT("note"),EB::None,nullptr},
  {TEXT("stare"),EB::Animals,TEXT("cattle")},{TEXT("roadkill"),EB::Animals,TEXT("carcass")},{TEXT("lamps_out"),EB::Machine,TEXT("lamps")},{TEXT("dark_car"),EB::Door,nullptr},{TEXT("birds"),EB::Animals,nullptr},
  // the Director's catalogue (Narrative/Freeform/generated/FreeformEvents.inl) and its small hints (S47SmallHints)
  {TEXT("extra_pulse"),EB::Sound,nullptr},{TEXT("roof_steps"),EB::Door,nullptr},{TEXT("s03_failure"),EB::Machine,nullptr},{TEXT("observer"),EB::Door,nullptr},
  {TEXT("feeder_fault"),EB::Machine,nullptr},{TEXT("service_presence"),EB::Door,nullptr},{TEXT("wrong_source"),EB::None,nullptr},{TEXT("unsigned_telex"),EB::None,nullptr},
  {TEXT("empty_car"),EB::Place,TEXT("car")},{TEXT("farm_lights"),EB::Light,nullptr},{TEXT("town_lights"),EB::Light,nullptr},{TEXT("response_lights"),EB::Light,nullptr},
  {TEXT("landing_trace"),EB::Trace,nullptr},{TEXT("time_disagreement"),EB::Machine,nullptr},{TEXT("duplicate_print"),EB::None,nullptr},{TEXT("flyover"),EB::Light,nullptr},
  {TEXT("quiet_zone"),EB::Sound,nullptr},{TEXT("close_pass"),EB::Light,nullptr},
  {TEXT("dusk_orb"),EB::None,nullptr}, // the low lights have their own word (S47DaleLights)
  {TEXT("roomlight_return"),EB::Light,nullptr},{TEXT("feeder_presence"),EB::Door,nullptr},{TEXT("array_presence"),EB::Door,nullptr},
  {TEXT("phone_one_ring"),EB::Sound,nullptr},{TEXT("printer_line"),EB::Machine,nullptr},{TEXT("rack_click"),EB::Sound,nullptr},{TEXT("radio_crackle"),EB::Sound,nullptr},
  {TEXT("service_door_open"),EB::Door,nullptr},{TEXT("antenna_creak"),EB::Sound,nullptr},{TEXT("fence_tap"),EB::Door,nullptr},{TEXT("night_hush"),EB::Animals,TEXT("dogs")},
  {TEXT("roof_tick"),EB::Sound,nullptr},
  // this file's own
  {TEXT("alderete_barn"),EB::Light,TEXT("barn")},{TEXT("farm_visit"),EB::Door,nullptr},
  // DALE-SCEN-20261125: the scenario plays (S47ScenLive), each its own lines (scen_<id>_<n>), then the places' (place_place_<n>)
  {TEXT("scen_redhill"),EB::Place,TEXT("scen_redhill")},{TEXT("scen_grade"),EB::Place,TEXT("scen_grade")},{TEXT("scen_pump"),EB::Place,TEXT("scen_pump")},
  {TEXT("scen_haulroad"),EB::Place,TEXT("scen_haulroad")},{TEXT("scen_cattleguard"),EB::Place,TEXT("scen_cattleguard")},{TEXT("scen_tafoya"),EB::Place,TEXT("scen_tafoya")},
  {TEXT("scen_wagon"),EB::Place,TEXT("scen_wagon")},
 };
 const TCHAR* const BucketKey[int32(EB::Num)]={TEXT("light"),TEXT("sound"),TEXT("animals"),TEXT("machine"),TEXT("array"),TEXT("door"),TEXT("place"),TEXT("trace"),TEXT("none")};
 // place_<key>_<n> in the walkie table, as many as are there (a scenario's key is its own stem: scen_<id>_<n>)
 TArray<FString> Numbered(const FString& Key)
 {
  TArray<FString> Out;
  const bool bScen=Key.StartsWith(TEXT("scen_"));
  // (REVIEW3-20261125: a literal format each, as FString::Printf requires)
  for(int32 N=1;N<10;++N){const FString Id=bScen?FString::Printf(TEXT("%s_%d"),*Key,N):FString::Printf(TEXT("place_%s_%d"),*Key,N);if(S47PredecessorText::WalkieLine(*Id).IsEmpty())break;Out.Add(Id);}
  return Out;
 }
}

bool S47DalePlaces::On(){return S47DalePlacesLocal::CvPlaceHint.GetValueOnGameThread()!=0;}
const TCHAR* S47DalePlaces::BucketName(EBucket B){return S47DalePlacesLocal::BucketKey[FMath::Clamp(int32(B),0,int32(EBucket::Num)-1)];}
bool S47DalePlaces::Of(const FString& Id,EBucket& OutBucket,const TCHAR*& OutSpecial)
{
 for(const S47DalePlacesLocal::FRow& R:S47DalePlacesLocal::Rows)if(Id==R.Id){OutBucket=R.B;OutSpecial=R.Special;return true;}
 OutBucket=EBucket::None;OutSpecial=nullptr;return false;
}
TArray<FString> S47DalePlaces::BucketLines(EBucket B){return B==EBucket::None||B==EBucket::Num?TArray<FString>():S47DalePlacesLocal::Numbered(BucketName(B));}
TArray<FString> S47DalePlaces::SpecialLines(const TCHAR* Special){return Special?S47DalePlacesLocal::Numbered(Special):TArray<FString>();}
TArray<FString> S47DalePlaces::ScenLines()
{
 TArray<FString> Out;
 for(const S47PredecessorText::FWalkieLine& L:S47PredecessorText::WalkieLines())if(FString(L.Id).StartsWith(TEXT("scen_")))Out.Add(L.Id);
 return Out;
}
TArray<FString> S47DalePlaces::AllLines()
{
 TArray<FString> Out;
 for(const S47PredecessorText::FWalkieLine& L:S47PredecessorText::WalkieLines())if(FString(L.Id).StartsWith(TEXT("place_")))Out.Add(L.Id);
 return Out;
}
FString S47DalePlaces::Pick(const FString& Id,const FString& Last,const TSet<FString>& Tonight,uint32 Roll)
{
 EBucket B;const TCHAR* Sp=nullptr;
 if(!Of(Id,B,Sp)||B==EBucket::None)return FString();
 const TArray<FString> Own=SpecialLines(Sp),Kind=BucketLines(B);
 // its own lines first, then its kind's: the first set with one not said tonight; else any but the last
 for(const TArray<FString>* Set:{&Own,&Kind})
 {
  TArray<FString> Fresh;for(const FString& L:*Set)if(!Tonight.Contains(L)&&L!=Last)Fresh.Add(L);
  if(!Fresh.IsEmpty())return Fresh[int32(Roll%uint32(Fresh.Num()))];
 }
 TArray<FString> Any=Own;Any.Append(Kind);Any.RemoveAll([&](const FString& L){return L==Last;});
 return Any.IsEmpty()?FString():Any[int32(Roll%uint32(Any.Num()))];
}
bool S47DalePlaces::LiveNow(US47Main* M,FString& OutId,FString& OutKey)
{
 if(!M||!M->IsFreeform()||!M->Freeform)return false;
 FS47FreeformSession& F=*M->Freeform;
 if(F.Director&&F.Director->LiveHere(HereM,OutId,OutKey)&&OutId==TEXT("alderete_barn"))return true;
 if(F.FarmSite&&F.FarmSite->VisitBodyEye()){OutId=TEXT("farm_visit");OutKey=FString::Printf(TEXT("farm_visit@%d"),FS47FreeformSession::NightOf(F.Clock()));return true;}
 // DALE-SCEN-20261125: a scenario play running where the player stands (read from its own state, S47ScenLive), once a night
 {FVector2D Me;if(F.EventPlaces&&F.EventPlaces->PlayerRoad(Me)){FString Key;const FString Scen=S47ScenLive::IsLiveAt(M,Me,Key);if(!Scen.IsEmpty()){OutId=Scen;OutKey=Key;return true;}}}
 if(F.Happenings&&F.Happenings->LiveHere(HereM,OutId,OutKey))return true;
 if(F.Director&&F.Director->LiveHere(HereM,OutId,OutKey))return true;
 return false;
}
FString S47DalePlaces::Variant(const TCHAR* Id,const FString& Last,uint32 Roll)
{
 if(!Id)return FString();
 TArray<FString> All{Id};
 for(int32 N=2;N<6;++N){const FString V=FString::Printf(TEXT("%s_%d"),Id,N);if(S47PredecessorText::WalkieLine(*V).IsEmpty())break;All.Add(V);}
 const int32 Start=int32(Roll%uint32(All.Num()));
 for(int32 K=0;K<All.Num();++K){const FString& V=All[(Start+K)%All.Num()];if(V!=Last)return V;}
 return All[0]; // one form only: said again (nothing else to say)
}
int32 S47DalePlaces::Order(bool bNoise,bool bPlace,bool bLights){return bNoise?1:bPlace?2:bLights?3:0;}
bool S47DalePlaces::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s dale places: %s"),b?TEXT("PASS"):TEXT("FAIL"),*What));bOk&=b;};
 // every event the player can stand in is listed: a bucket, or "none" said on purpose
 TArray<FString> Every=FS47Happenings::Ids();for(const FString& Id:FS47Happenings::FloorIds())Every.AddUnique(Id);for(const FString& Id:FS47FreeformDirector::EventIds())Every.AddUnique(Id);
 FString Missing;int32 Listed=0,Silent=0;
 for(const FString& Id:Every){EBucket B;const TCHAR* Sp;if(!Of(Id,B,Sp))Missing+=Id+TEXT(" ");else{++Listed;Silent+=B==EBucket::None?1:0;}}
 Check(Missing.IsEmpty()&&Listed>60,Missing.IsEmpty()?FString::Printf(TEXT("all %d events map to a kind of thing (%d on purpose without a word)"),Listed,Silent):TEXT("events with no bucket: ")+Missing);
 // every bucket and every special key has its lines
 FString Short;
 for(int32 B=0;B<int32(EBucket::None);++B)if(BucketLines(EBucket(B)).Num()<(EBucket(B)==EBucket::Array?3:2))Short+=BucketName(EBucket(B))+FString(TEXT(" "));
 for(const S47DalePlacesLocal::FRow& R:S47DalePlacesLocal::Rows)if(R.Special&&SpecialLines(R.Special).IsEmpty())Short+=FString(R.Special)+TEXT(" ");
 const TArray<FString> All=AllLines();
 Check(Short.IsEmpty()&&All.Num()>=30&&All.Num()<=40,Short.IsEmpty()?FString::Printf(TEXT("%d lines: two or three for each kind, and the barn, the windmill, the array, the trough, the carcass, the cattle, the dogs, a car, the lamps, the cairn their own"),All.Num()):TEXT("short of lines: ")+Short);
 // the words
 TArray<FString> Words;bool bOut=true,bPlain=true;
 static const TCHAR* const Never[]={TEXT("drone"),TEXT("craft"),TEXT("visitor"),TEXT("alien"),TEXT("ufo"),TEXT("taken"),TEXT("saucer"),TEXT("creature"),TEXT("grey"),TEXT("gray"),TEXT("ship")};
 for(const FString& Id:All){const FString L=S47PredecessorText::WalkieLine(*Id);Words.Add(L);bOut&=L.EndsWith(TEXT("Out."));const FString Low=L.ToLower();for(const TCHAR* W:Never)bPlain&=!Low.Contains(W);}
 for(const TCHAR* Base:{TEXT("array"),TEXT("midnight"),TEXT("evening"),TEXT("late_out"),TEXT("day"),TEXT("again"),TEXT("far")})for(int32 N=2;N<6;++N){const FString L=S47PredecessorText::WalkieLine(*FString::Printf(TEXT("%s_%d"),Base,N));if(!L.IsEmpty())Words.Add(L);}
 const FString Lint=S47Dossier::LintWords(Words);bool bKind=false;for(const FString& W:Words)bKind|=S47Marginalia::NamesKind(W);
 Check(bOut&&bPlain&&!bKind&&Lint.IsEmpty(),Lint.IsEmpty()?TEXT("every line ends Out., names nothing and passes LintWords"):TEXT("words: ")+Lint);
 // the choice: its own first, not twice running, not again tonight while another fits
 TSet<FString> Tonight;FString Last;bool bRun=true,bOwnFirst=true;
 const FString B1=Pick(TEXT("alderete_barn"),Last,Tonight,0);bOwnFirst&=B1.StartsWith(TEXT("place_barn_"));Tonight.Add(B1);Last=B1;
 const FString B2=Pick(TEXT("alderete_barn"),Last,Tonight,0);bOwnFirst&=B2.StartsWith(TEXT("place_barn_"))&&B2!=B1;Tonight.Add(B2);Last=B2;
 const FString B3=Pick(TEXT("alderete_barn"),Last,Tonight,0);bOwnFirst&=B3.StartsWith(TEXT("place_light_"));
 for(uint32 R=0;R<40;++R){const FString P=Pick(TEXT("windmill_knock"),Last,TSet<FString>(),R*2654435761u);bRun&=!P.IsEmpty()&&P!=Last;Last=P;}
 Check(bOwnFirst&&bRun&&Pick(TEXT("dusk_orb"),FString(),Tonight,0).IsEmpty()&&Pick(TEXT("no_such"),FString(),Tonight,0).IsEmpty(),TEXT("a place's own lines first, then its kind's, never the same twice running nor again the same night while another fits; none for the low lights"));
 // DALE-SCEN-20261125: every scenario two or three lines of its own, the same rules for the words; its own first, then the places'
 {
  const TArray<FString> Scen=ScenLines();FString Few;TArray<FString> ScenWords;bool bScenOut=true,bScenPlain=true;
  for(int32 S=0;S<int32(S47ScenLive::EScen::Num);++S)
  {
   const TCHAR* Id=S47ScenLive::Id(S47ScenLive::EScen(S));EBucket B;const TCHAR* Sp=nullptr;
   const int32 N=SpecialLines(Id).Num();if(!Of(Id,B,Sp)||!Sp||N<2||N>3)Few+=FString(Id)+TEXT(" ");
  }
  for(const FString& Id:Scen){const FString L=S47PredecessorText::WalkieLine(*Id);ScenWords.Add(L);bScenOut&=L.EndsWith(TEXT("Out."));const FString Low=L.ToLower();for(const TCHAR* W:Never)bScenPlain&=!Low.Contains(W);}
  const FString ScenLint=S47Dossier::LintWords(ScenWords);
  Check(Few.IsEmpty()&&Scen.Num()>=14&&Scen.Num()<=21&&bScenOut&&bScenPlain&&ScenLint.IsEmpty(),Few.IsEmpty()&&ScenLint.IsEmpty()?FString::Printf(TEXT("%d scenario lines, two or three for each of the seven, each ending Out., naming nothing, passing LintWords"),Scen.Num()):TEXT("scenario lines: ")+Few+ScenLint);
  TSet<FString> Night;FString Prev;bool bScenFirst=true;
  for(int32 K=0;K<5;++K){const FString P=Pick(TEXT("scen_tafoya"),Prev,Night,uint32(K));bScenFirst&=(K<SpecialLines(TEXT("scen_tafoya")).Num())?P.StartsWith(TEXT("scen_tafoya_")):P.StartsWith(TEXT("place_place_"));Night.Add(P);Prev=P;}
  Check(bScenFirst,TEXT("a scenario's own lines first, none twice the same night, then the places' lines"));
 }
 // his ordinary replies
 bool bVar=true;FString Was;for(uint32 R=0;R<30;++R){const FString V=Variant(TEXT("array"),Was,R*7u);bVar&=V!=Was&&V.StartsWith(TEXT("array"));Was=V;}
 Check(bVar&&Variant(TEXT("array"),TEXT("array"),0)!=TEXT("array")&&Variant(TEXT("hail"),TEXT("hail"),0)==TEXT("hail"),TEXT("his ordinary reply is never the same words twice running where he has others"));
 Check(Order(true,true,true)==1&&Order(false,true,true)==2&&Order(false,false,true)==3&&Order(false,false,false)==0,TEXT("one special line a call: the noise warning, then the place, then the lights"));
 return bOk;
}
