#include "S47ArrayWear.h"

const TArray<FS47ArrayWear::FBranch>& FS47ArrayWear::Branches()
{
 static const TArray<FBranch> B={
  {TEXT("west"),TEXT("WEST BRANCH"),TEXT("S-13"),TEXT("Blown control fuses in the branch junction."),{TEXT("S-13"),TEXT("S-15"),TEXT("S-21")},{{TEXT("fuse"),2}},TEXT("the hand spotlight for the truck on the stores list")},
  {TEXT("east"),TEXT("EAST BRANCH"),TEXT("S-16"),TEXT("Burned-out command relays in the branch junction."),{TEXT("S-16"),TEXT("S-20"),TEXT("S-23"),TEXT("S-26")},{{TEXT("relay"),2}},TEXT("$8 to $12 a week off the power bill")},
  {TEXT("centre"),TEXT("CENTER BRANCH"),TEXT("S-14"),TEXT("Water in the feed cable. It needs a made-up splice from the workshop."),{TEXT("S-14"),TEXT("S-18"),TEXT("S-19"),TEXT("S-22")},{{TEXT("splice_kit"),1}},TEXT("bearings one step narrower")},
  {TEXT("far"),TEXT("FAR BRANCH"),TEXT("S-17"),TEXT("Seized drive motor and its relay on the long run out."),{TEXT("S-17"),TEXT("S-24"),TEXT("S-25"),TEXT("S-27")},{{TEXT("drive_motor"),1},{TEXT("relay"),1}},TEXT("27 of 27, and two points with Dr. Ward")}};
 return B;
}
double FS47ArrayWear::SlewSeconds(double DAz,double DEl,double Slew)
{
 if(!(Slew>0)||!FMath::IsFinite(Slew)||!FMath::IsFinite(DAz)||!FMath::IsFinite(DEl))return 0;
 return FMath::Max(FMath::Abs(DAz)/Slew,FMath::Abs(DEl)/(Slew*.6)); // as AS47Web::Tick: azimuth at Slew, elevation at 0.6 of it
}
double FS47ArrayWear::RepairSlew(double DAz,double DEl)
{
 const double Need=SlewSeconds(DAz,DEl,1)/RepairTurnSeconds; // the rate that finishes in RepairTurnSeconds
 return FMath::Clamp(Need,NormalSlew,RepairSlewMax);
}
const FS47ArrayWear::FBranch* FS47ArrayWear::Branch(const FString& Id){return Branches().FindByPredicate([&](const FBranch& B){return Id==B.Id;});}
double FS47ArrayWear::RateForCount(int32 Count)
{
 const int32 N=FMath::Clamp(Count,0,27);
 if(N<MinDishes)return 0;
 // Pairs alone would make early observing unbearably slow at 12 antennas (19%). LOOP-R7B-20261116: the floor .25 -> .35 (the tempo
 // critic: 42 s x 3 a night at 12 antennas); each branch still gives at least seven points (the self-test).
 // PT-RATECURVE-20261117 (Tom, d98: "the scanning speed must go up a bit more after you fix broken arrays"): from the twelve the game
 // starts with (half, as before) to the whole array (1, as before) a curve that rises early, so each repaired antenna counts for
 // more: 14 54->61%, 18 64->75%, 20 69->81%, 24 79->92%. Below twelve as before, the floor at six to half.
 constexpr double Floor=.35,AtStart=.5,Bend=.75;constexpr int32 Start=12;
 if(N<=Start)return FMath::Lerp(Floor,AtStart,double(N-MinDishes)/double(Start-MinDishes));
 return FMath::Lerp(AtStart,1.,FMath::Pow(double(N-Start)/double(27-Start),Bend));
}
const FS47ArrayWear::FBranch* FS47ArrayWear::BranchOfDish(const FString& Dish) const
{
 if(!bActive)return nullptr;
 for(const auto& B:Branches())if(!IsRestored(B.Id))for(const TCHAR* D:B.Dishes)if(Dish==D)return &B;
 return nullptr;
}
const FS47ArrayWear::FBranch* FS47ArrayWear::DownJunction(const FString& Dish) const
{
 const FBranch* B=BranchOfDish(Dish);return B&&Dish==B->Junction?B:nullptr;
}
const FS47ArrayWear::FBranch* FS47ArrayWear::NextBranch() const
{
 if(!bActive)return nullptr;
 // D45-20261110: the operator's order first; an empty plan is the old table order
 for(const FString& Id:Plan)if(const FBranch* B=Branch(Id);B&&!IsRestored(Id))return B;
 for(const auto& B:Branches())if(!IsRestored(B.Id))return &B;
 return nullptr;
}
TArray<const FS47ArrayWear::FBranch*> FS47ArrayWear::Ordered() const
{
 TArray<const FBranch*> Out;if(!bActive)return Out;
 for(const FString& Id:Plan)if(const FBranch* B=Branch(Id);B&&!IsRestored(Id))Out.AddUnique(B);
 for(const auto& B:Branches())if(!IsRestored(B.Id))Out.AddUnique(&B);
 return Out;
}
bool FS47ArrayWear::Move(const FString& Id,int32 To)
{
 if(!bActive||!Branch(Id)||IsRestored(Id))return false;
 // D45-20261110: once the operator touches the order the plan holds all of it, so MOVE UP and MOVE DOWN always have a neighbour
 TArray<FString> Order;for(const FBranch* B:Ordered())Order.Add(B->Id);
 const int32 From=Order.IndexOfByKey(Id),Place=FMath::Clamp(To,0,Order.Num()-1);
 if(From==INDEX_NONE||From==Place)return false;
 Order.RemoveAt(From);Order.Insert(Id,Place);Plan=MoveTemp(Order);return true;
}
int32 FS47ArrayWear::NeedUnits(const FString& Id) const
{
 int32 N=0;if(const FBranch* B=Branch(Id))for(const auto& Need:B->Needs)N+=Need.Count;
 return N;
}
int32 FS47ArrayWear::DownCount() const
{
 if(!bActive)return 0;
 int32 N=0;for(const auto& B:Branches())if(!IsRestored(B.Id))N+=B.Dishes.Num();
 return N;
}
bool FS47ArrayWear::Restore(const FString& Id)
{
 if(!bActive||!Branch(Id)||IsRestored(Id))return false;
 Restored.Add(Id);Plan.Remove(Id);if(Job==Id){Job.Empty();JobSeconds=0;Step=Swapped=0;}return true;
}
S47J::FObj FS47ArrayWear::Save() const
{
 auto O=S47J::New();S47J::Set(O,TEXT("v"),1);S47J::Set(O,TEXT("active"),bActive);S47J::Set(O,TEXT("restored"),Restored);S47J::Set(O,TEXT("job"),Job);S47J::Set(O,TEXT("jobSeconds"),JobSeconds);
 S47J::Set(O,TEXT("plan"),Plan); // D45-20261110: optional; v stays 1, older builds ignore it
 S47J::Set(O,TEXT("step"),Step);S47J::Set(O,TEXT("swapped"),Swapped); // ARRAY-WORK-20261120: optional too
 return O;
}
void FS47ArrayWear::Load(const S47J::FObj& O)
{
 *this=FS47ArrayWear();if(!O||S47J::Int(O,TEXT("v"))!=1)return;
 bActive=S47J::Bool(O,TEXT("active"),false);
 for(const auto& R:S47J::Strs(O,TEXT("restored")))if(Branch(R))Restored.AddUnique(R);
 for(const auto& R:S47J::Strs(O,TEXT("plan")))if(Branch(R)&&!IsRestored(R))Plan.AddUnique(R); // D45-20261110: missing is the table order
 const FString J=S47J::Str(O,TEXT("job"));if(Branch(J)&&!IsRestored(J)&&bActive){Job=J;const double S=S47J::Num(O,TEXT("jobSeconds"));JobSeconds=FMath::IsFinite(S)?FMath::Clamp(S,0.,30.):0;}
 // ARRAY-WORK-20261120: the step the job stood at; an older save's running test (no step) is taken up again with the hatch open and nothing
 // fitted (its parts were still in the pouch then), so nothing is spent twice and nothing is given
 if(!Job.IsEmpty())
 {
  if(O->HasField(TEXT("step"))){Step=FMath::Clamp(S47J::Int(O,TEXT("step")),0,6);Swapped=FMath::Clamp(S47J::Int(O,TEXT("swapped")),0,NeedUnits(Job));}
  else{Step=2;Swapped=0;JobSeconds=0;}
 }
}
bool FS47ArrayWear::SelfTest(TArray<FString>& Lines)
{
 bool Good=true;auto C=[&](bool Ok,const TCHAR* Text){Lines.Add(FString(Ok?TEXT("PASS "):TEXT("FAIL "))+Text);Good&=Ok;};
 FS47ArrayWear W;C(W.DownCount()==0&&!W.BranchOfDish(TEXT("S-13")),TEXT("array wear: an inactive state leaves every antenna working"));
 TSet<FString> Seen;int32 Total=0;for(const auto& B:Branches())for(const TCHAR* D:B.Dishes){Seen.Add(D);++Total;}
 C(Total==15&&Seen.Num()==15&&!Seen.Contains(TEXT("S-03")),TEXT("array wear: fifteen distinct outer antennas, never the tutorial's S-03"));
 W.Start();C(W.DownCount()==15&&27-W.DownCount()==12,TEXT("array wear: a new station starts on twelve of twenty-seven"));
 C(W.DownJunction(TEXT("S-13"))&&!W.DownJunction(TEXT("S-15"))&&W.BranchOfDish(TEXT("S-15"))&&!W.BranchOfDish(TEXT("S-03")),TEXT("array wear: only the junction antenna opens its branch"));
 C(W.Restore(TEXT("west"))&&W.DownCount()==12&&!W.Restore(TEXT("west"))&&!W.Restore(TEXT("nowhere")),TEXT("array wear: a branch is restored once and only known branches count"));
 W.Job=TEXT("east");W.JobSeconds=1.5;FS47ArrayWear R;R.Load(S47J::Read(S47J::Write(W.Save())));
 C(R.bActive&&R.IsRestored(TEXT("west"))&&R.DownCount()==12&&R.Job==TEXT("east")&&R.JobSeconds==1.5,TEXT("array wear: progress and a running repair survive save"));
 // D45-20261110: the operator's repair order
 {
  FS47ArrayWear P;P.Start();const TArray<const FBranch*> Table=P.Ordered();
  C(Table.Num()==4&&Table[0]->Id==FString(TEXT("west"))&&Table[3]->Id==FString(TEXT("far"))&&P.NextBranch()==Table[0],TEXT("array wear: an empty plan is the table order"));
  C(P.Move(TEXT("far"),0)&&P.NextBranch()==Branch(TEXT("far"))&&P.Ordered()[1]==Branch(TEXT("west"))&&!P.Move(TEXT("far"),0)&&!P.Move(TEXT("nowhere"),1),TEXT("array wear: MAKE THIS NEXT puts a branch first; unknown branches and no-change moves do nothing"));
  C(P.Move(TEXT("west"),2)&&P.Ordered()[1]==Branch(TEXT("east"))&&P.Ordered()[2]==Branch(TEXT("west"))&&P.Move(TEXT("west"),-5)&&P.NextBranch()==Branch(TEXT("west")),TEXT("array wear: MOVE UP and MOVE DOWN reorder and clamp at the ends"));
  P.Restore(TEXT("west"));C(!P.Plan.Contains(FString(TEXT("west")))&&P.NextBranch()==Branch(TEXT("far"))&&!P.Move(TEXT("west"),0),TEXT("array wear: a restored branch leaves the plan and cannot be planned"));
  FS47ArrayWear Q;Q.Load(S47J::Read(S47J::Write(P.Save())));C(Q.Plan==P.Plan&&Q.NextBranch()==Branch(TEXT("far")),TEXT("array wear: the plan survives save"));
  auto Bad=P.Save();S47J::Set(Bad,TEXT("plan"),TArray<FString>{TEXT("nowhere"),TEXT("west"),TEXT("centre"),TEXT("centre")});
  FS47ArrayWear R2;R2.Load(S47J::Read(S47J::Write(Bad)));C(R2.Plan.Num()==1&&R2.Plan[0]==TEXT("centre")&&R2.NextBranch()==Branch(TEXT("centre")),TEXT("array wear: unknown, restored and repeated plan entries are dropped on load"));
  auto NoPlan=P.Save();NoPlan->RemoveField(TEXT("plan"));FS47ArrayWear R3;R3.Load(S47J::Read(S47J::Write(NoPlan)));
  C(R3.Plan.IsEmpty()&&R3.NextBranch()==Branch(TEXT("east")),TEXT("array wear: a save without a plan keeps the table order"));
 }
 FS47ArrayWear Old;Old.Load(nullptr);C(!Old.bActive&&Old.DownCount()==0,TEXT("array wear: older saves keep their fully working array"));
 // LOOP-R4A-20261117: each branch says what it gives
 {
  bool bGives=true;for(const auto& B:Branches())bGives&=B.Gives&&FCString::Strlen(B.Gives)>8;
  C(bGives&&FString(Branch(TEXT("west"))->Gives).Contains(TEXT("spotlight"))&&FString(Branch(TEXT("east"))->Gives).Contains(TEXT("power bill"))
   &&FString(Branch(TEXT("centre"))->Gives).Contains(TEXT("narrower"))&&FString(Branch(TEXT("far"))->Gives).Contains(TEXT("27 of 27")),TEXT("array wear: LOOP-R4A every branch says what it gives"));
 }
 C(RateForCount(5)==0&&FMath::IsNearlyEqual(RateForCount(6),.35)&&FMath::IsNearlyEqual(RateForCount(12),.5)&&RateForCount(27)==1.&&RateForCount(99)==1.,TEXT("array wear: measurement floor at six, half at twelve, whole at twenty-seven"));
 {
  // PT-RATECURVE-20261117: each repair counts for more than the old line did, from 14 to 20 clearly faster, and the full array unchanged
  auto WasRate=[](int32 K){return K>=24?double(K*(K-1))/(27.*26.):FMath::Lerp(.35,552./702.,double(K-6)/18.);};
  bool bMore=true;FString Table;for(const int32 K:{12,14,18,20,24,27}){Table+=FString::Printf(TEXT(" %d: %.0f%%->%.0f%%"),K,100*WasRate(K),100*RateForCount(K));if(K>12&&K<27)bMore&=RateForCount(K)>=WasRate(K)+.05;}
  C(bMore&&RateForCount(20)/RateForCount(14)>1.3&&FMath::IsNearlyEqual(RateForCount(27),WasRate(27)),*(FString(TEXT("array wear: PT-RATECURVE repaired antennas count for more:"))+Table));
 }
 {
  // LOOP-R7B-20261116: from twelve, each branch in table order (3, 4, 4, 4 antennas) still gives a measurable gain
  int32 N=12;bool bGain=true;FString Steps;for(const auto& B:Branches()){const int32 To=FMath::Min(N+B.Dishes.Num(),27);bGain&=RateForCount(To)-RateForCount(N)>=.07;Steps+=FString::Printf(TEXT(" %d->%d %.0f%%->%.0f%%"),N,To,100*RateForCount(N),100*RateForCount(To));N=To;}
  C(bGain&&RateForCount(12)>.45&&RateForCount(12)<.55,*(FString(TEXT("array wear: LOOP-R7B twelve antennas measure at about half, every branch still gives 7 points or more"))+Steps));
 }
 bool Rising=true;for(int32 N=6;N<27;++N)Rising&=RateForCount(N+1)>RateForCount(N);C(Rising,TEXT("array wear: every repaired antenna makes measuring faster"));
 {
  // PT-DISHMOTOR-20261117: the test slew after a repair: the normal 2.2 for a short turn, quicker only to finish in 15 s, bounded
  const double Short=SlewSeconds(10,5,RepairSlew(10,5)),Up=SlewSeconds(0,33,RepairSlew(0,33)),Wide=SlewSeconds(180,33,RepairSlew(180,33)),Worst=SlewSeconds(359,78,RepairSlew(359,78));
  const bool bSlew=RepairSlew(10,5)==NormalSlew&&FMath::IsNearlyEqual(Up,RepairTurnSeconds,.01)&&FMath::IsNearlyEqual(Wide,RepairTurnSeconds,.01)
   &&Worst<=30.01&&RepairSlew(359,78)==RepairSlewMax&&SlewSeconds(180,33,NormalSlew)>80&&SlewSeconds(0,33,NormalSlew)>24&&SlewSeconds(5,5,0)==0;
  C(bSlew,*FString::Printf(TEXT("array wear: PT-DISHMOTOR the repair test slew: short %.1f s at 2.2, el 12 to 45 %.1f s (was %.1f), 180 deg %.1f s (was %.1f), worst %.1f s"),Short,Up,SlewSeconds(0,33,NormalSlew),Wide,SlewSeconds(180,33,NormalSlew),Worst));
 }
 return Good;
}
