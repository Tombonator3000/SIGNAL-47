#include "S47FieldSamples.h"
#include "S47Dossier.h"
#include "HAL/IConsoleManager.h"

// FIELD-SOURCES-20261114 trinn 3: samples as evidence (S47FieldSamples.h). Every word here is a reading or an opinion, never an
// answer; S47Dossier::LintWords checks them all in the self-test.

namespace S47SamplesLocal
{
 TAutoConsoleVariable<int32> CVarHairOut(TEXT("s47.body.HairOut"),1,TEXT("N-88: after a taking the hair that was cut where the head lay can be sampled, the bench reads it cut or shed, and Dr. Ward asks who cut it. 0: blood only."));
 using namespace S47Samples;
 const TCHAR* const KindIds[]={TEXT("soil"),TEXT("plant"),TEXT("hair"),TEXT("fluid"),TEXT("blood")};
 const TCHAR* const TraceIds[]={TEXT("ordinary"),TEXT("ring"),TEXT("carcass"),TEXT("marked"),TEXT("taken"),TEXT("strike")};
 // The jar's label: [kind][trace]
 const TCHAR* const Labels[5][6]={
  {TEXT("soil"),TEXT("soil from inside the ring"),TEXT("soil from under the carcass"),TEXT("soil from the marked ground"),TEXT("soil"),TEXT("fused sand from a strike")},
  {TEXT("plant matter"),TEXT("scorched plant matter from the ring"),TEXT("plant matter by the carcass"),TEXT("bent plant matter from the marked ground"),TEXT("plant matter"),TEXT("scorched brush from a strike")},
  {TEXT("hair"),TEXT("hair"),TEXT("hair from the edge of the open place on the hide"),TEXT("hair"),TEXT("my own hair, from where my head lay"),TEXT("hair")},
  {TEXT("residue"),TEXT("residue off the stones in the ring"),TEXT("fluid from the carcass"),TEXT("residue"),TEXT("dust swabbed from my sleeve"),TEXT("residue")}, // (the last: GEIGER-USE-20261114)
  {TEXT("blood"),TEXT("blood"),TEXT("blood"),TEXT("blood"),TEXT("dried blood from under my nose, on the handkerchief"),TEXT("blood")}};
 // The bench: two wordings each where the ground holds something, one where it does not ([kind][trace][variant]; empty: the
 // ordinary reading)
 const TCHAR* const Bench[5][6][2]={
  {{TEXT("Sand and caliche, a few roots. The counter over the jar reads what it reads over the bench. Nothing in it the road shoulder would not give."),nullptr},
   {TEXT("The top few millimetres are fused to a brittle crust, glassy where it catches the lamp. Below it the sand is loose. The counter ticks faster over the jar than over the bench."),
    TEXT("Dry as powder, drier than the sand a step outside the ring. A compass laid beside the jar swings a few degrees and comes back. The counter: a little over background.")},
   {TEXT("Dry. No stain in it at all, from under an animal that size."),TEXT("Dry and pale. Not a mark of anything soaking into it.")},
   {TEXT("A crust on top, pressed flat, as if something heavy stood on it. The counter: over background, only just."),TEXT("Pressed hard in one shape and loose around it. Cold to the hand for longer than the bench.")},
   {nullptr,nullptr},
   {TEXT("A hollow tube of glass as thick as a finger, branching once, rough with sand outside and smooth and bubbled inside. The counter over it reads what it reads over the bench."),
    TEXT("Fused sand, a crooked tube with a fork near the bottom. Laid beside it, the compass swings a few degrees and comes back slower than it should.")}},
  {{TEXT("Creosote and grass, as dry as the season. Nothing on it."),nullptr},
   {TEXT("The stems are charred on one side only, all on the same side. Under the lens the cells along the burn are burst outward, not crushed."),
    TEXT("Brittle and bleached, not blackened. It smells of nothing. It snaps like dry glass.")},
   {TEXT("Grass flattened where the animal lay. Nothing on it."),nullptr},
   {TEXT("Bent flat one way, the stems kinked but not broken. Green inside."),TEXT("Every stem bent at the same height from the ground. Still green.")},
   {nullptr,nullptr},
   {TEXT("Sagebrush burnt to the root on one plant and green on the next. The bark is split along the stems in straight lines."),TEXT("Charred stems, split lengthwise, that still smell of sage when broken.")}},
  {{TEXT("Hair, the animal's own. Nothing on it."),nullptr},{nullptr,nullptr},
   {TEXT("Under the lens the ends are smooth and rounded, as if melted. Not cut, not torn."),TEXT("It comes away from the hide along a clean line. No blood at the roots.")},
   {nullptr,nullptr},{TEXT("Shed at the root. It happens after a shock."),TEXT("Cut, not fallen out. Square ends close to the root, as from a fine blade.")},{nullptr,nullptr}}, // (Taken: N-88, variant 1 is the cut one)
  {{TEXT("Dew and dust. It dries on the slide to nothing."),nullptr},
   {TEXT("A clear film, a little oily. It has not dried in the jar. It does not burn on the spatula."),TEXT("Clear and thin. It beads on the glass and will not wet it.")},
   {TEXT("Pale and thin, nearly clear. Not blood, or not any more. It does not clot on the slide."),TEXT("Clear, with no smell of what it came out of.")},
   {nullptr,nullptr},
   {TEXT("Fine pale dust, finer than the road's. It clings to the swab and will not tap off. The counter over the jar: over background."),TEXT("A pinch of dust, almost white, that sticks to the glass where it touches it.")},
   {nullptr,nullptr}},
  {{nullptr,nullptr},{nullptr,nullptr},{nullptr,nullptr},{nullptr,nullptr},
   {TEXT("Clotted right through. Nothing the bench can say about it. I do not remember it bleeding."),TEXT("Darker at the edge than in the middle. A hospital could type it. The bench cannot.")},{nullptr,nullptr}}};
 // Dr. Ward's middle line: [kind][trace]
 const TCHAR* const Ward[5][6]={
  {TEXT("Nothing out of the way in it. That is a result as well: it closes one explanation."),TEXT("Fusion at the surface only, under three millimetres. Heat from above, brief and even. Nothing in the soil that should not be there."),
   TEXT("No trace of blood in the soil at all. An animal that size bleeds into the ground whatever kills it."),TEXT("Compressed, not heated. Something heavy, and not for long."),TEXT(""),
   TEXT("Lightning glass, as it looks: sand melted along the path of a strike and cooled in a moment. Nothing in the sand that should not be there. What I cannot tell you from one tube is why it came down there.")},
  {TEXT("Ordinary range grass. That is a result as well: it closes one explanation."),TEXT("Burnt from one side, by something hotter and quicker than a grass fire. The cell walls failed from the inside."),
   TEXT("Ordinary range grass. That is a result as well."),TEXT("Bent at the joints, the way plants bend toward light, but in a night."),TEXT(""),TEXT("Burnt from the inside out along the stems, as lightning burns. Ordinary sage otherwise.")},
  {TEXT("Cattle hair. Nothing on it."),TEXT(""),TEXT("The ends are sealed by heat. No blade does that, and no animal I know of."),TEXT(""),TEXT("Your own, shed at the root, the way it goes after a shock. Eat, sleep, and let it be."),TEXT("")},
  {TEXT("Water and road dust."),TEXT("A light oil, nothing we stock or use. It did not come from your truck."),TEXT("Plasma, without the cells. I cannot tell you where the rest went."),TEXT(""),TEXT("Mineral dust, very fine, not the kind on the roads out there. I cannot say where you walked through it, or what put it on you."),TEXT("")},
  {TEXT(""),TEXT(""),TEXT(""),TEXT(""),TEXT("Your own type, as your medical card has it. A little low in iron. Eat something, and do not go out there alone at that hour."),TEXT("")}};
 const TCHAR* const WardCut=TEXT("Who cut your hair?"); // N-88: her reply on the hair the bench read as cut, whole
 const TCHAR* const WardTail=TEXT(" I will not put a cause to it from one jar. Keep the next one sealed, and note the hour.");
 const TCHAR* const WardBefore=TEXT(" A jar of this kind from that place and night is already paid for.");
 const TCHAR* const WardCapped=TEXT(" This week's field allowance is used up.");
 const TCHAR* const BenchTail=TEXT(" Sealed again and put out for the morning courier to Dr. Ward.");
 const TCHAR* const Full=TEXT("SAMPLE KIT / All six jars are full. They go to the TEST LAB at SARO first.");
 const TCHAR* const Nothing=TEXT("Nothing here worth a jar.");
 const TCHAR* const AllTaken=TEXT("I have a jar of everything here already.");
 const TCHAR* const NoneToRead=TEXT("SAMPLE KIT / No jar waiting for the TEST LAB.");
 const TCHAR* const Help=TEXT("The sample kit: six screw-top jars, a trowel and swabs. Out where something left its mark, it takes what is there, one jar each. At SARO the jars go in the sample holder on the GENERAL TEST LAB bench in the east wing.");
 FString Clock(double At)
 {
  if(!FMath::IsFinite(At)||At<0)return TEXT("--:--");
  const int32 Min=int32(FMath::Fmod(At,86400.)/60.);
  return FString::Printf(TEXT("%02d:%02d"),Min/60,Min%60);
 }
 bool Valid(EKind K){return int32(K)>=0&&int32(K)<int32(EKind::Count);}
 bool Valid(ETrace T){return int32(T)>=0&&int32(T)<int32(ETrace::Count);}
}

namespace S47Samples
{
const TCHAR* KindId(EKind Kind){return S47SamplesLocal::Valid(Kind)?S47SamplesLocal::KindIds[int32(Kind)]:TEXT("");}
EKind KindOfId(const FString& Id){for(int32 K=0;K<int32(EKind::Count);++K)if(Id==S47SamplesLocal::KindIds[K])return EKind(K);return EKind::None;}
const TCHAR* TraceId(ETrace Trace){return S47SamplesLocal::Valid(Trace)?S47SamplesLocal::TraceIds[int32(Trace)]:TEXT("ordinary");}
ETrace TraceOfId(const FString& Id){for(int32 T=0;T<int32(ETrace::Count);++T)if(Id==S47SamplesLocal::TraceIds[T])return ETrace(T);return ETrace::Ordinary;}
const TCHAR* PayType(EKind Kind)
{
 return Kind==EKind::Soil||Kind==EKind::Plant?TEXT("sample-ground"):Kind==EKind::Hair||Kind==EKind::Fluid?TEXT("sample-residue"):Kind==EKind::Blood?TEXT("sample-blood"):TEXT("");
}
ETrace TraceFor(const FString& SourceKind,const FString& Cause)
{
 // Trinn 2's causes first: the station's own equipment and a transmitter out there leave ordinary ground; one with no cause found
 // leaves its marks. Then the happening itself.
 if(Cause==TEXT("equipment")||Cause==TEXT("transmitter"))return ETrace::Ordinary;
 if(SourceKind==TEXT("landing"))return ETrace::Ring;
 if(SourceKind==TEXT("carcass"))return ETrace::Carcass;
 if(Cause==TEXT("unknown"))return ETrace::Marked;
 return ETrace::Ordinary;
}
bool HairOn(){return S47SamplesLocal::CVarHairOut.GetValueOnAnyThread()!=0;}
FString HairWakeLine(){return TEXT("Hair where your head lay. Yours, and too much of it.");}
TArray<EKind> KindsAt(ETrace Trace){return KindsAtWith(Trace,HairOn());}
TArray<EKind> KindsAtWith(ETrace Trace,bool bHair)
{
 switch(Trace)
 {
  case ETrace::Ring:return {EKind::Soil,EKind::Plant,EKind::Fluid};
  case ETrace::Carcass:return {EKind::Hair,EKind::Fluid,EKind::Soil};
  case ETrace::Marked:return {EKind::Soil,EKind::Plant};
  case ETrace::Taken:if(bHair)return {EKind::Blood,EKind::Hair};return {EKind::Blood};
  case ETrace::Strike:return {EKind::Soil,EKind::Plant}; // STRIKE-FIELD-20261116: the fulgurite, then the scorched brush
  default:return {EKind::Soil};
 }
}
FString Label(EKind Kind,ETrace Trace)
{
 if(!S47SamplesLocal::Valid(Kind)||!S47SamplesLocal::Valid(Trace))return FString();
 return S47SamplesLocal::Labels[int32(Kind)][int32(Trace)];
}
FString JarLine(int32 Jar,EKind Kind,ETrace Trace,const FString& Place,double At)
{
 return FString::Printf(TEXT("JAR %d / %s / %s / %s. Sealed and labelled in the field."),Jar,*Label(Kind,Trace).ToUpper(),Place.IsEmpty()?TEXT("OUT ON THE LAND"):*Place.ToUpper(),*S47SamplesLocal::Clock(At));
}
int32 NextJar(int32 After)
{
 int32 N=FMath::Max(0,After)+1;
 while(FString::FromInt(N).Contains(TEXT("47")))++N;
 return N;
}
FString BenchText(int32 Jar,EKind Kind,ETrace Trace,int32 Variant)
{
 using namespace S47SamplesLocal;
 if(!Valid(Kind)||!Valid(Trace))return FString();
 const TCHAR* Said=Bench[int32(Kind)][int32(Trace)][Variant&1]; // (hair Taken, N-88: Variant 1 is the one read as cut)
 if(!Said)Said=Bench[int32(Kind)][int32(Trace)][0];
 if(!Said)Said=Bench[int32(Kind)][0][0];
 if(!Said)Said=Bench[0][0][0];
 return FString::Printf(TEXT("TEST LAB / EAST WING / JAR %d, %s. "),Jar,*Label(Kind,Trace).ToUpper())+Said+BenchTail;
}
FString WardText(int32 Jar,EKind Kind,ETrace Trace,int32 Variant,int32 Paid)
{
 using namespace S47SamplesLocal;
 if(!Valid(Kind)||!Valid(Trace))return FString();
 const bool bHairTaken=Kind==EKind::Hair&&Trace==ETrace::Taken;
 FString Mid=bHairTaken&&(Variant&1)?FString(WardCut):FString(Ward[int32(Kind)][int32(Trace)]);
 if(Mid.IsEmpty())Mid=Ward[int32(Kind)][0];
 if(Mid.IsEmpty())Mid=Ward[0][0];
 FString Out=FString::Printf(TEXT("DR. E. WARD / MAIN SITE / RE: JAR %d, %s. Received with the morning courier. "),Jar,*Label(Kind,Trace).ToUpper())+Mid;
 // an ordinary reading closes something: she does not wonder about it
 if(Trace!=ETrace::Ordinary&&!(Variant&2)&&!bHairTaken)Out+=WardTail;
 Out+=Paid>0?FString::Printf(TEXT(" Field allowance: $%d."),Paid):Paid==-1?FString(WardBefore):Paid==-2?FString(WardCapped):FString();
 return Out;
}
double WardDue(double ReadAt)
{
 if(!FMath::IsFinite(ReadAt))return -1;
 const double Want=FMath::Max(0.,ReadAt)+6*3600.;
 const double Day=FMath::FloorToDouble((Want-8*3600.)/86400.);
 double Due=Day*86400.+8*3600.;
 if(Due<Want)Due+=86400.;
 return Due;
}
FString TookToast(int32 Jar,EKind Kind,ETrace Trace){return FString::Printf(TEXT("SAMPLE KIT / Jar %d: %s. Labelled with the place and the time."),Jar,*Label(Kind,Trace));}
FString FullToast(){return S47SamplesLocal::Full;}
FString NothingToast(){return S47SamplesLocal::Nothing;}
bool Baggable(EKind Kind){return Kind==EKind::Plant||Kind==EKind::Hair||Kind==EKind::Fluid;}
FString BagNote(){return TEXT(" It goes in a sample bag; the jar stays empty for soil.");}
FString BareHandsNote(){return TEXT(" Bare hands. I wash them twice.");}
FString NoJarToast(){return TEXT("No empty jar left in the case: the ones I filled went on to Dr. Ward. Caliche Feed & Seed sells them by the carton of six, 7 AM to 6 PM.");}
FString AllTakenToast(){return S47SamplesLocal::AllTaken;}
FString NoneToReadToast(){return S47SamplesLocal::NoneToRead;}
FString BenchToast(int32 Jar){return FString::Printf(TEXT("TEST LAB / Jar %d read. It goes on to Dr. Ward with the morning courier."),Jar);}
FString KeyHelp(){return S47SamplesLocal::Help;}
FString AtBenchToast(){return TEXT("SAMPLE KIT / The jars go in the sample holder on the GENERAL TEST LAB bench in the east wing.");}
FString BenchShort(EKind Kind,ETrace Trace,int32 Variant)
{
 // the reading without its head and tail: its first sentence
 const FString Full=BenchText(0,Kind,Trace,Variant);
 int32 Head=Full.Find(TEXT(". "));FString Body=Head==INDEX_NONE?Full:Full.Mid(Head+2);
 const int32 End=Body.Find(TEXT(". "));
 return End==INDEX_NONE?Body:Body.Left(End+1);
}
TArray<FString> Words()
{
 TArray<FString> Out={HairWakeLine(),BenchText(5,EKind::Hair,ETrace::Taken,0),BenchText(5,EKind::Hair,ETrace::Taken,1),BenchShort(EKind::Hair,ETrace::Taken,1),WardText(5,EKind::Hair,ETrace::Taken,0,8),WardText(5,EKind::Hair,ETrace::Taken,1,8),FullToast(),NoJarToast(),BagNote(),BareHandsNote(),NothingToast(),AllTakenToast(),NoneToReadToast(),BenchToast(12),KeyHelp(),AtBenchToast()};
 for(int32 T=0;T<int32(ETrace::Count);++T)for(const EKind K:KindsAt(ETrace(T)))
 {
  Out.Add(JarLine(48,K,ETrace(T),TEXT("the dry wash"),23*3600.+41*60.));Out.Add(TookToast(3,K,ETrace(T)));
  for(int32 V=0;V<4;++V){Out.Add(BenchText(5,K,ETrace(T),V));Out.Add(BenchShort(K,ETrace(T),V));for(const int32 Paid:{8,3,0,-1,-2})Out.Add(WardText(5,K,ETrace(T),V,Paid));}
 }
 return Out;
}
}

int32 FS47FieldSamples::Carried() const
{
 int32 N=0;for(const FSample& S:List)N+=S.bIn?0:1;
 return N;
}
bool FS47FieldSamples::Has(const FString& Ref,S47Samples::EKind Kind) const
{
 return List.ContainsByPredicate([&](const FSample& S){return S.Ref==Ref&&S.Kind==Kind;});
}
int32 FS47FieldSamples::Take(S47Samples::EKind Kind,S47Samples::ETrace Trace,const FString& Ref,const FString& SourceId,const FString& Place,double X,double Z,double At,int32 Night)
{
 if(!S47SamplesLocal::Valid(Kind)||!S47SamplesLocal::Valid(Trace)||Ref.IsEmpty()||Ref.Len()>64||SourceId.Len()>40||!FMath::IsFinite(X)||!FMath::IsFinite(Z)||!FMath::IsFinite(At)
  ||Free()<=0||Has(Ref,Kind)||!S47Samples::KindsAt(Trace).Contains(Kind))return 0;
 if(List.Num()>=MaxSamples)
 {
  // the oldest that has had its reply goes out of the list (its records stay in the notebook)
  const int32 Old=List.IndexOfByPredicate([](const FSample& S){return S.WardAt>=0;});
  if(Old==INDEX_NONE)return 0;
  List.RemoveAt(Old);
 }
 int32 Last=0;for(const FSample& S:List)Last=FMath::Max(Last,S.Jar);
 FSample S;S.Jar=S47Samples::NextJar(Last);S.Kind=Kind;S.Trace=Trace;S.Ref=Ref;S.SourceId=SourceId;S.Place=Place.Left(80);S.X=X;S.Z=Z;S.At=At;S.Night=FMath::Max(1,Night);
 List.Add(S);
 return S.Jar;
}
int32 FS47FieldSamples::TakeSleeve(const FString& Ref,const FString& SourceId,const FString& Place,double X,double Z,double At,int32 Night)
{
 using namespace S47Samples;
 if(Ref.IsEmpty()||Ref.Len()>64||SourceId.Len()>40||!FMath::IsFinite(X)||!FMath::IsFinite(Z)||!FMath::IsFinite(At)||Free()<=0||Has(Ref,EKind::Fluid))return 0;
 if(List.Num()>=MaxSamples)
 {
  const int32 Old=List.IndexOfByPredicate([](const FSample& S){return S.WardAt>=0;});
  if(Old==INDEX_NONE)return 0;
  List.RemoveAt(Old);
 }
 int32 Last=0;for(const FSample& S:List)Last=FMath::Max(Last,S.Jar);
 FSample S;S.Jar=NextJar(Last);S.Kind=EKind::Fluid;S.Trace=ETrace::Taken;S.Ref=Ref;S.SourceId=SourceId;S.Place=Place.Left(80);S.X=X;S.Z=Z;S.At=At;S.Night=FMath::Max(1,Night);
 List.Add(S);
 return S.Jar;
}
int32 FS47FieldSamples::BringIn()
{
 int32 N=0;for(FSample& S:List)if(!S.bIn){S.bIn=true;++N;}
 return N;
}
FS47FieldSamples::FSample* FS47FieldSamples::NextToRead()
{
 return List.FindByPredicate([](const FSample& S){return S.bIn&&S.ReadAt<0;});
}
TArray<int32> FS47FieldSamples::WardDueBy(double Clock) const
{
 TArray<int32> Out;
 for(const FSample& S:List)if(S.ReadAt>=0&&S.WardDue>=0&&S.WardAt<0&&Clock>=S.WardDue)Out.Add(S.Jar);
 return Out;
}
FS47FieldSamples::FSample* FS47FieldSamples::Find(int32 Jar){return List.FindByPredicate([Jar](const FSample& S){return S.Jar==Jar;});}
const FS47FieldSamples::FSample* FS47FieldSamples::Find(int32 Jar) const{return List.FindByPredicate([Jar](const FSample& S){return S.Jar==Jar;});}
TArray<const FS47FieldSamples::FSample*> FS47FieldSamples::OfSource(const FString& SourceId) const
{
 TArray<const FSample*> Out;
 if(SourceId.IsEmpty())return Out;
 for(const FSample& S:List)if(S.SourceId==SourceId)Out.Add(&S);
 return Out;
}
S47J::FObj FS47FieldSamples::Save() const
{
 if(List.IsEmpty())return nullptr;
 TArray<TSharedPtr<FJsonValue>> Rows;
 for(const FSample& S:List)
 {
  const S47J::FObj R=S47J::New();
  S47J::Set(R,TEXT("jar"),S.Jar);S47J::Set(R,TEXT("k"),S47Samples::KindId(S.Kind));S47J::Set(R,TEXT("tr"),S47Samples::TraceId(S.Trace));S47J::Set(R,TEXT("ref"),S.Ref);
  if(!S.SourceId.IsEmpty())S47J::Set(R,TEXT("src"),S.SourceId);
  S47J::Set(R,TEXT("place"),S.Place);S47J::Set(R,TEXT("x"),S.X);S47J::Set(R,TEXT("z"),S.Z);S47J::Set(R,TEXT("at"),S.At);S47J::Set(R,TEXT("night"),S.Night);
  if(S.bIn)S47J::Set(R,TEXT("in"),true);
  if(S.ReadAt>=0)S47J::Set(R,TEXT("read"),S.ReadAt);
  if(S.WardDue>=0)S47J::Set(R,TEXT("due"),S.WardDue);
  if(S.WardAt>=0)S47J::Set(R,TEXT("ward"),S.WardAt);
  if(S.Paid>=0)S47J::Set(R,TEXT("paid"),S.Paid);
  if(S.bCut)S47J::Set(R,TEXT("cut"),true);
  Rows.Add(MakeShared<FJsonValueObject>(R));
 }
 const S47J::FObj O=S47J::New();O->SetArrayField(TEXT("list"),Rows);
 return O;
}
void FS47FieldSamples::Load(const S47J::FObj& Saved)
{
 Reset();
 if(!Saved.IsValid())return;
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(Saved,TEXT("list")))
 {
  if(!V.IsValid()||V->Type!=EJson::Object||List.Num()>=MaxSamples)continue;
  const S47J::FObj R=V->AsObject();if(!R.IsValid())continue;
  FSample S;S.Jar=S47J::Int(R,TEXT("jar"));S.Kind=S47Samples::KindOfId(S47J::Str(R,TEXT("k")));S.Trace=S47Samples::TraceOfId(S47J::Str(R,TEXT("tr")));
  S.Ref=S47J::Str(R,TEXT("ref")).Left(64);S.SourceId=S47J::Str(R,TEXT("src")).Left(40);S.Place=S47J::Str(R,TEXT("place")).Left(80);
  S.X=S47J::Num(R,TEXT("x"));S.Z=S47J::Num(R,TEXT("z"));S.At=S47J::Num(R,TEXT("at"),-1);S.Night=FMath::Max(1,S47J::Int(R,TEXT("night"),1));
  S.bIn=S47J::Bool(R,TEXT("in"));S.ReadAt=S47J::Num(R,TEXT("read"),-1);S.WardDue=S47J::Num(R,TEXT("due"),-1);S.WardAt=S47J::Num(R,TEXT("ward"),-1);S.Paid=S47J::Int(R,TEXT("paid"),-1);S.bCut=S47J::Bool(R,TEXT("cut"));
  if(S.Jar<1||!S47SamplesLocal::Valid(S.Kind)||S.Ref.IsEmpty()||!FMath::IsFinite(S.X)||!FMath::IsFinite(S.Z)||!FMath::IsFinite(S.At)||!FMath::IsFinite(S.ReadAt)||!FMath::IsFinite(S.WardDue)||!FMath::IsFinite(S.WardAt)
   ||Find(S.Jar)||Has(S.Ref,S.Kind))continue;
  List.Add(S);
 }
}
bool FS47FieldSamples::SelfTest(TArray<FString>& Lines)
{
 using namespace S47Samples;
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("FIELD-SAMPLES: ")+Name);};
 { // the words
  const FString Why=S47Dossier::LintWords(Words());
  bool bPlain=true;
  for(const FString& W:Words()){const FString L=W.ToLower();bPlain&=!L.Contains(TEXT("alien"))&&!L.Contains(TEXT("ufo"))&&!W.IsEmpty();}
  Check(Why.IsEmpty()&&bPlain,TEXT("no sample text says alien or UFO, names what they are, or fails Freeform's word checks"));
  if(!Why.IsEmpty())Lines.Add(TEXT("     ")+Why);
 }
 Check(TraceFor(TEXT("landing"),FString())==ETrace::Ring&&TraceFor(TEXT("carcass"),FString())==ETrace::Carcass&&TraceFor(TEXT("landing"),TEXT("transmitter"))==ETrace::Ordinary
  &&TraceFor(TEXT("extra_pulse"),TEXT("unknown"))==ETrace::Marked&&TraceFor(TEXT("stranded_rv"),FString())==ETrace::Ordinary&&KindsAtWith(ETrace::Taken,false)==TArray<EKind>{EKind::Blood}
  &&KindsAt(ETrace::Carcass).Contains(EKind::Hair)&&!KindsAt(ETrace::Carcass).Contains(EKind::Blood)&&FString(PayType(EKind::Plant))==TEXT("sample-ground")&&FString(PayType(EKind::Hair))==TEXT("sample-residue"),
  TEXT("what a source leaves to take follows its kind and cause: the ring, the carcass (no blood in it), marked ground, plain ground; blood only from the taking"));
 {
  FS47FieldSamples K;
  const double At=2*86400.+23*3600.+41*60.;
  const int32 A=K.Take(EKind::Soil,ETrace::Ring,TEXT("src.n3.1"),TEXT("src.n3.1"),TEXT("the dry wash"),812,-1440,At,3);
  const bool bOnce=A==1&&K.Take(EKind::Soil,ETrace::Ring,TEXT("src.n3.1"),TEXT("src.n3.1"),TEXT("the dry wash"),812,-1440,At,3)==0
   &&K.Take(EKind::Hair,ETrace::Ring,TEXT("src.n3.1"),TEXT("src.n3.1"),TEXT("x"),0,0,At,3)==0&&K.Take(EKind::Plant,ETrace::Ring,TEXT("src.n3.1"),TEXT("src.n3.1"),TEXT("the dry wash"),812,-1440,At+60,3)==2;
  for(int32 I=0;I<4;++I)K.Take(EKind::Soil,ETrace::Ordinary,FString::Printf(TEXT("o%d"),I),FString(),TEXT("x"),0,0,At,3);
  const bool bFull=K.Free()==0&&K.Take(EKind::Soil,ETrace::Ordinary,TEXT("o9"),FString(),TEXT("x"),0,0,At,3)==0;
  Check(bOnce&&bFull&&K.OfSource(TEXT("src.n3.1")).Num()==2,TEXT("a jar each kind a place has, once; six jars and the kit is full"));
  const bool bIn=K.NextToRead()==nullptr&&K.BringIn()==6&&K.Free()==Jars&&K.NextToRead()&&K.NextToRead()->Jar==1;
  FSample* R=K.NextToRead();R->ReadAt=At;R->WardDue=WardDue(R->ReadAt);
  const bool bDue=FMath::IsNearlyEqual(R->WardDue,3*86400.+8*3600.)&&K.WardDueBy(R->WardDue-1).IsEmpty()&&K.WardDueBy(R->WardDue)==TArray<int32>{1}&&FMath::IsNearlyEqual(WardDue(3*86400.+7*3600.),4*86400.+8*3600.);
  Check(bIn&&bDue,TEXT("brought in to SARO the jars are free again; read at the bench, Dr. Ward's reply is due the first 08:00 six hours on"));
  R->WardAt=R->WardDue;R->Paid=8;
  FS47FieldSamples Back;Back.Load(S47J::Read(S47J::Write(K.Save())));
  const FSample* B=Back.Find(1);
  Check(B&&B->Kind==EKind::Soil&&B->Trace==ETrace::Ring&&B->SourceId==TEXT("src.n3.1")&&B->Place==TEXT("the dry wash")&&B->bIn&&B->Paid==8&&FMath::IsNearlyEqual(B->At,At)&&Back.All().Num()==6&&Back.Has(TEXT("src.n3.1"),EKind::Plant),
   TEXT("the jars, where, when and from what, and how far each has come, survive a save"));
  { // N-88: the hair of the taking (s47.body.HairOut)
   const bool bBoth=KindsAtWith(ETrace::Taken,true)==TArray<EKind>{EKind::Blood,EKind::Hair}&&KindsAtWith(ETrace::Taken,false)==TArray<EKind>{EKind::Blood}&&KindsAt(ETrace::Taken)==KindsAtWith(ETrace::Taken,HairOn());
   Check(bBoth&&KindsAtWith(ETrace::Ring,true)==KindsAtWith(ETrace::Ring,false),TEXT("N-88: a taking gives {blood, hair} with the switch on and {blood} with it 0; other traces are unchanged"));
   Check(HairFresh(59*3600.)&&!HairFresh(61*3600.)&&!HairFresh(-1),TEXT("N-88: hair 59 h after the taking is a sample, 61 h after is none"));
   Check(HairIsCut(true,false)&&!HairIsCut(true,true)&&!HairIsCut(false,false)&&!HairIsCut(false,true),TEXT("N-88: the bench reads the hair cut only on a night free for a study (the one-per-night gate), else shed; switch 0 never cut"));
   const FString Cut=BenchText(5,EKind::Hair,ETrace::Taken,1),Shed=BenchText(5,EKind::Hair,ETrace::Taken,0),WCut=WardText(5,EKind::Hair,ETrace::Taken,1,8),WShed=WardText(5,EKind::Hair,ETrace::Taken,0,8);
   Check(Cut.Contains(TEXT("Cut, not fallen out. Square ends close to the root, as from a fine blade."))&&Shed.Contains(TEXT("Shed at the root. It happens after a shock."))&&BenchShort(EKind::Hair,ETrace::Taken,1).StartsWith(TEXT("Cut, not"))
    &&WCut.Contains(TEXT("Who cut your hair?"))&&!WCut.Contains(TEXT("will not put a cause"))&&!WShed.Contains(TEXT("Who cut"))&&WShed.Contains(TEXT("shed at the root"))&&WCut.EndsWith(TEXT("$8.")),TEXT("N-88: the cut hair gets the question from Dr. Ward, the shed one the usual answer"));
   FString Bad;for(const FString& W:{Cut,Shed,WCut,WShed,HairWakeLine()})if(W.Contains(TEXT("47")))Bad=W;
   Check(Bad.IsEmpty()&&S47Dossier::LintWords(TArray<FString>{Cut,Shed,WCut,WShed,HairWakeLine()}).IsEmpty(),TEXT("N-88: the hair texts have no 47 and pass the word checks"));
   FS47FieldSamples H;const int32 J=H.Take(EKind::Hair,ETrace::Taken,TEXT("taken-3-100"),FString(),TEXT("x"),0,0,100,3);H.BringIn();
   if(FSample* HS=H.Find(J))HS->bCut=true;
   FS47FieldSamples HB;HB.Load(S47J::Read(S47J::Write(H.Save())));
   Check((J>0)==HairOn()&&(J<=0||(HB.Find(J)&&HB.Find(J)->bCut)),TEXT("N-88: a hair jar can be taken only with the switch on, and its cut flag survives a save"));
  }
  FS47FieldSamples None;None.Load(nullptr);
  Check(!None.Save().IsValid()&&None.IsEmpty()&&NextJar(46)==48&&NextJar(146)==148&&NextJar(469)==480,TEXT("no jar writes nothing (an older save reads as none); a jar is never numbered 47"));
  const FString Bench=BenchText(1,EKind::Soil,ETrace::Ring,0),Plain=BenchText(9,EKind::Soil,ETrace::Ordinary,1),Reply=WardText(1,EKind::Blood,ETrace::Taken,0,-1);
  Check(Bench.StartsWith(TEXT("TEST LAB / EAST WING / JAR 1, SOIL FROM INSIDE THE RING."))&&Plain.Contains(TEXT("road shoulder"))&&Reply.Contains(TEXT("Your own type"))&&Reply.Contains(TEXT("already paid"))
   &&WardText(2,EKind::Soil,ETrace::Ordinary,0,8).Contains(TEXT("closes one explanation"))&&WardText(2,EKind::Soil,ETrace::Ordinary,0,8).EndsWith(TEXT("$8.")),
   TEXT("the bench reads, Dr. Ward gives an opinion and what it pays; an ordinary jar closes an explanation"));
 }
 return bOk;
}
