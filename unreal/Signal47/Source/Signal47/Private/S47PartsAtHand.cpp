#include "S47PartsAtHand.h"
#include "S47FreeformWorld.h"
#include "S47Freeform.h"
#include "S47ArrayWork.h"
#include "S47ArrayWear.h"
#include "S47Dossier.h"
#include "S47Mail.h"
#include "S47Main.h"
#include "S47Walker.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"

// PARTS-AT-HAND-20261124: see S47PartsAtHand.h.
namespace S47PartsAtHandLocal
{
 TAutoConsoleVariable<int32> CvPartsAtHand(TEXT("s47.loop.PartsAtHand"),1,TEXT("PARTS-AT-HAND-20261124 (Tom, 24 November: \"remove unnecessary extra steps if the player has the parts\"): a repair part counts as at hand in the pouch, in the parcel carried or set down close by, or in the parcel in the truck parked within 40 m of the box; the repair takes it out of the parcel and says so. Parts and small things bought over the counter go straight in the pouch; a parcel opens anywhere in one go; the counts say where the parts are and where to get them. 1 on, 0 exactly as before. Read live."));
 const TCHAR* const Hand[]={TEXT("fuse"),TEXT("relay"),TEXT("drive_motor"),TEXT("foil"),TEXT("cell"),TEXT("film"),TEXT("cigarettes"),TEXT("trail_film"),TEXT("flagging"),TEXT("gloves")};
 // the parcel's parts by name, more than one
 FString Many(const FString& Item,int32 N)
 {
  const FString One=FS47FreeformWorld::SupplyTitle(Item);
  if(N==1)return One;
  return Item==TEXT("relay")?FString(TEXT("drive relays")):Item==TEXT("fuse")?FString(TEXT("control fuses")):Item==TEXT("drive_motor")?FString(TEXT("drive motors"))
   :Item==TEXT("cell")?FString(TEXT("dry cells")):Item==TEXT("foil")?FString(TEXT("pieces of shielding foil")):Item==TEXT("fuel")?FString(TEXT("fuel cans"))
   :Item==TEXT("film")?FString(TEXT("rolls of film")):Item==TEXT("donor")?FString(TEXT("used controllers")):One+TEXT("s");
 }
 FString Cap(const FString& S){return S.IsEmpty()?S:S.Left(1).ToUpper()+S.Mid(1);}
 double Flat(const FVector& A,const FVector& B){return FVector2D(A.X-B.X,A.Z-B.Z).Size();}
 bool Supply(const FString& Item){return Item!=TEXT("fieldlogger")&&Item!=TEXT("service_case");}
}
bool S47PartsAtHand::On(){return S47PartsAtHandLocal::CvPartsAtHand.GetValueOnGameThread()!=0;}
bool S47PartsAtHand::HandItem(const FString& Id){for(const TCHAR* H:S47PartsAtHandLocal::Hand)if(Id==H)return true;return false;}
bool S47PartsAtHand::CounterToPouch(const FString& Id){return On()&&HandItem(Id);}
FString S47PartsAtHand::ParcelNote(int32 Stage,const FString& Item)
{
 if(!On()||!S47PartsAtHandLocal::Supply(Item))return TEXT("One physical parcel, not yet delivered stock. Unpack it at GARAGE RECEIVING.");
 if(Stage==1)return TEXT("Paid, waiting on the Caliche counter: collect it there.");
 return FString::Printf(TEXT("What is in it counts at a repair while you carry it, set down within %.0f m, or in the truck parked within %.0f m. Open it anywhere from parcel handling."),DownReach,TruckReach);
}
FString S47PartsAtHand::CountWord(int32 N)
{
 static const TCHAR* const W[]={TEXT("no"),TEXT("one"),TEXT("two"),TEXT("three"),TEXT("four"),TEXT("five"),TEXT("six"),TEXT("seven"),TEXT("eight"),TEXT("nine"),TEXT("ten"),TEXT("eleven"),TEXT("twelve")};
 return N>=0&&N<=12?FString(W[N]):FString::FromInt(N);
}

// ---- where the parts are ----
bool FS47FreeformWorld::TruckInReach() const
{
 if(TestReach>=0)return TestReach==1;
 if(!Ready()||!M->World)return false;
 // the truck's own area (the motel's lot is SARO's), where the operator is, and within TruckReach of him (on foot at the box)
 const FString Place=M->World->ServicePlace();
 if((Place==TEXT("motel")?FString(TEXT("saro")):Place)!=M->World->Area)return false;
 return S47PartsAtHandLocal::Flat(M->Player->Pos,M->World->ServicePosition())<=S47PartsAtHand::TruckReach;
}
bool FS47FreeformWorld::DownInReach() const
{
 if(TestReach>=0)return TestReach==1;
 return Ready()&&Payload==4&&S47PartsAtHandLocal::Flat(M->Player->Pos,Dropped)<=S47PartsAtHand::DownReach;
}
FS47FreeformWorld::FAtHand FS47FreeformWorld::PartsWhere(const FString& Part,bool bHere) const
{
 FAtHand H;H.Pouch=InventoryCount(Part);
 if(!S47PartsAtHand::On()||!S47PartsAtHandLocal::Supply(Item))return H;
 const int32 N=FMath::Max(0,Contents.FindRef(Part))*SupplyUnits(Part);
 if(N<=0)return H;
 if(Payload==2)H.Carried=N;
 else if(Payload==3&&(!bHere||TruckInReach()))H.Truck=N;
 else if(Payload==4&&(!bHere||DownInReach()))H.Down=N;
 return H;
}
int32 FS47FreeformWorld::PartsAtHand(const FString& Part) const{return PartsWhere(Part,true).Total();}
int32 FS47FreeformWorld::PartsOwned(const FString& Part) const{return PartsWhere(Part,false).Total();}
FString FS47FreeformWorld::PartsHave(const FString& Part,bool bHere) const
{
 if(!S47PartsAtHand::On())return FString::Printf(TEXT("have %d"),InventoryCount(Part));
 const FAtHand H=PartsWhere(Part,bHere);
 if(H.Total()<=0)
 {
  const FAtHand All=bHere?PartsWhere(Part,false):FAtHand();
  if(All.Total()>0)return FString::Printf(TEXT("have 0 here; %d %s, out of reach"),All.Total(),All.Truck>0?TEXT("in the truck"):TEXT("in the parcel you set down"));
  return TEXT("have 0");
 }
 TArray<FString> Where;
 const auto Add=[&Where](int32 N,const TCHAR* At){if(N>0)Where.Add(FString::Printf(TEXT("%d %s"),N,At));};
 Add(H.Pouch,TEXT("in your pouch"));Add(H.Carried,TEXT("in the parcel you carry"));Add(H.Truck,TEXT("in the truck"));Add(H.Down,TEXT("in the parcel you set down"));
 if(Where.Num()==1)return FString::Printf(TEXT("have %d, %s"),H.Total(),*Where[0].Mid(Where[0].Find(TEXT(" "))+1));
 return FString::Printf(TEXT("have %d: %s"),H.Total(),*FString::Join(Where,TEXT(", ")));
}
FString FS47FreeformWorld::PartsSource(const FString& Part,const FString& Old,bool bHere) const
{
 if(!S47PartsAtHand::On())return Old;
 if(Part==TEXT("splice_kit"))return TEXT("Make up the splice at CALIBRATION / REPAIR from two good antenna leads and foil.");
 const FAtHand All=PartsWhere(Part,false);
 if(bHere&&All.Truck>0&&!TruckInReach())return FString::Printf(TEXT("Bring the truck within %.0f m of the box; they come out of its parcel."),S47PartsAtHand::TruckReach);
 if(bHere&&All.Down>0&&!DownInReach())return TEXT("They are in the parcel you set down: bring it here.");
 if(Payload==1&&Contents.FindRef(Part)>0)return TEXT("Your paid parcel with them waits on the Caliche counter.");
 const bool bAfterHours=Part==TEXT("fuse")||Part==TEXT("relay")||Part==TEXT("fuel");
 const FString Caliche=FString(TEXT("the Caliche gas station sells them, 08:00 to 20:00"))+(bAfterHours?TEXT(", and one a day on requisition after hours"):TEXT(""));
 if(Part==TEXT("relay")&&InventoryCount(TEXT("donor"))>0)return TEXT("A donor controller in your stores gives one at CALIBRATION / REPAIR, or ")+Caliche+TEXT(".");
 return S47PartsAtHandLocal::Cap(Caliche)+TEXT(".");
}
FString FS47FreeformWorld::PullParts(const FString& Part,int32 Count)
{
 namespace L=S47PartsAtHandLocal;
 if(!S47PartsAtHand::On()||Count<=0||!L::Supply(Item))return FString();
 const int32 Lack=Count-InventoryCount(Part);
 if(Lack<=0||Payload<2||Payload>4)return FString();
 if((Payload==3&&!TruckInReach())||(Payload==4&&!DownInReach()))return FString();
 int32* In=Contents.Find(Part);
 if(!In||*In<=0)return FString();
 const int32 Units=FMath::Max(1,SupplyUnits(Part));
 const int32 Items=FMath::Min(*In,FMath::DivideAndRoundUp(Lack,Units));
 *In-=Items;if(*In<=0)Contents.Remove(Part);
 Stock.FindOrAdd(Part)=FMath::Clamp(Stock.FindRef(Part)+Items*Units,0,99);
 // the supply route of a work order counts a relay or donor that came in the truck (as GARAGE RECEIVING counts it)
 if(bParcelWasLoaded&&(Part==TEXT("relay")||Part==TEXT("donor")))ServiceDeliveries=FMath::Min(1000000,ServiceDeliveries+1);
 const TCHAR* Where=Payload==2?TEXT("in your hands"):Payload==3?TEXT("in the truck"):TEXT("you set down");
 const bool bEmpty=Contents.IsEmpty();
 if(bEmpty){Delivered=FMath::Min(1000000,Delivered+1);Payload=0;Item.Empty();bParcelWasLoaded=false;}
 else if(!Contents.Contains(Item)){TArray<FString> Keys;Contents.GetKeys(Keys);Item=Keys[0];} // the parcel's look follows what is left
 UE_LOG(LogTemp,Display,TEXT("S47: parts at hand: %d %s out of the parcel %s%s"),Items,*Part,Where,bEmpty?TEXT(" (now empty)"):TEXT(""));
 Change();
 return FString::Printf(TEXT("%s %s out of the parcel %s.%s"),*L::Cap(Items==1?FString(TEXT("a")):S47PartsAtHand::CountWord(Items)),*L::Many(Part,Items),Where,bEmpty?TEXT(" That was the last of it."):TEXT(""));
}

// ---- PARTS-COUNTER-20261125: the feeder and the S-03 panel count what is at hand ----
FString FS47FreeformWorld::FeederNoFuse() const
{
 const FString Old=TEXT("No spare fuse in stock. The CALICHE STORE COUNTER sells a $5 feeder fuse on requisition, any hour, even with a balance standing. Unpack it at GARAGE RECEIVING, then come back here.");
 if(!S47PartsAtHand::On())return Old;
 const FString Fuse(TEXT("fuse"));
 // a fuse in a parcel out of reach, or still on the counter: where it is
 if(PartsOwned(Fuse)>0||(Payload==1&&Contents.FindRef(Fuse)>0))return FString::Printf(TEXT("SERVICE BAY FEEDER: No fuse at hand (%s). %s"),*PartsHave(Fuse,true),*PartsSource(Fuse,Old,true));
 return TEXT("SERVICE BAY FEEDER: No spare fuse at hand. The CALICHE STORE COUNTER sells a $5 feeder fuse on requisition, any hour, even with a balance standing; it goes straight in your pouch. Then come back here.");
}
FString FS47FreeformWorld::ServicePartsLine(bool bKinded,int32 Required) const
{
 const bool bOn=S47PartsAtHand::On();
 if(bKinded)return bOn?FString::Printf(TEXT("PARTS, POUCH AND PARCEL: relays %d / fuses %d / drive motors %d"),PartsOwned(TEXT("relay")),PartsOwned(TEXT("fuse")),PartsOwned(TEXT("drive_motor")))
  :FString::Printf(TEXT("IN YOUR POUCH: relays %d / fuses %d / drive motors %d"),InventoryCount(TEXT("relay")),InventoryCount(TEXT("fuse")),InventoryCount(TEXT("drive_motor")));
 return bOn?FString::Printf(TEXT("DRIVE RELAYS: %s / required: %d"),*PartsHave(TEXT("relay"),true),Required):FString::Printf(TEXT("DRIVE RELAYS IN POUCH: %d / required: %d"),InventoryCount(TEXT("relay")),Required);
}
FString FS47FreeformWorld::ServiceRelayHint() const
{
 if(PartsAtHand(TEXT("relay"))>0)return TEXT("Stock relays can be fitted directly; no upgrade or service case is required.");
 return PartsSource(TEXT("relay"),TEXT("CALICHE GAS STATION: Buy a drive relay. GARAGE RECEIVING: Unload and unpack its parcel. CALIBRATION / REPAIR: Test donor controllers before use."),true);
}

// ---- a parcel unpacked in one go ----
FString FS47FreeformWorld::UnpackParcel()
{
 namespace L=S47PartsAtHandLocal;
 if(Contents.IsEmpty())return FString();
 for(const auto& Pair:Contents)if(InventoryCount(Pair.Key)+Pair.Value*SupplyUnits(Pair.Key)>99)return FString();
 TArray<FString> Pouch,Stores;
 for(const auto& Pair:Contents)if(Pair.Value>0)(S47PartsAtHand::HandItem(Pair.Key)?Pouch:Stores).Add(FString::Printf(TEXT("%d x %s"),Pair.Value,*SupplyTitle(Pair.Key)));
 Delivered=FMath::Min(1000000,Delivered+1);
 if(bParcelWasLoaded){DeliveredByTruck=FMath::Min(1000000,DeliveredByTruck+1);if(Contents.FindRef(TEXT("relay"))>0||Contents.FindRef(TEXT("donor"))>0)ServiceDeliveries=FMath::Min(1000000,ServiceDeliveries+1);}
 // the whole paid contents at once, before one autosave; no partial parcel credit
 for(const auto& Pair:Contents)Stock.FindOrAdd(Pair.Key)+=Pair.Value*SupplyUnits(Pair.Key); // a carton of jars is six jars (TOWN-SHOPS)
 Contents.Reset();bParcelWasLoaded=false;Payload=0;Item.Empty();
 FString Line=TEXT("Parcel unpacked:");
 if(Pouch.Num())Line+=TEXT(" ")+FString::Join(Pouch,TEXT(", "))+TEXT(" in your pouch")+(Stores.Num()?TEXT(";"):TEXT("."));
 if(Stores.Num())Line+=TEXT(" ")+FString::Join(Stores,TEXT(", "))+TEXT(" in SARO's stores.");
 return Line;
}
bool FS47FreeformWorld::OpenParcelHere()
{
 if(!S47PartsAtHand::On()||!S47PartsAtHandLocal::Supply(Item)||Contents.IsEmpty())return false;
 if(Payload!=2&&!(Payload==3&&(TestReach>=0?TestReach==1:Ready()&&M->World&&!M->World->bDriving&&Near(M->World->ServicePosition(),4.8)))&&!(Payload==4&&DownInReach()))return false;
 const FString Line=UnpackParcel();
 if(Line.IsEmpty()){Change(TEXT("Not enough room in the stores for the whole parcel (99 of a supply). Use some first; the parcel stays packed."));return false;}
 UE_LOG(LogTemp,Display,TEXT("S47: parts at hand: a parcel opened where it is"));
 Change(Line);
 return true;
}
bool FS47FreeformWorld::BuyToPouch(const FString& Id,bool bEmergency)
{
 // Purchase's own checks, in its order, for a hand item: no parcel, no room in the rack asked
 if(InventoryCount(Id)+SupplyUnits(Id)>99){Change(TEXT("Your pouch and SARO's stores already hold 99 of that supply, the limit."));return false;}
 if(!bEmergency&&!ShopOpen()){Change(TEXT("The shop counter sells supplies 08:00–20:00. Essential credit requisitions remain available here after hours."));return false;}
 if(bEmergency&&(!(Id==TEXT("fuse")||Id==TEXT("relay")||Id==TEXT("fuel"))||EmergencyDay==M->Freeform->Day())){Change(TEXT("One essential emergency parcel per day; donor equipment is sold during opening hours."));return false;}
 const int32 Cost=!bEmergency&&M->Freeform->Mail?M->Freeform->Mail->CounterPrice(Id,ShopPrice(Id)):ShopPrice(Id);
 if(!M->Freeform->Spend(Cost,bEmergency)){Change(M->Freeform->FeedbackText());return false;}
 if(bEmergency)EmergencyDay=M->Freeform->Day();
 Stock.FindOrAdd(Id)=FMath::Clamp(Stock.FindRef(Id)+SupplyUnits(Id),0,99);
 UE_LOG(LogTemp,Display,TEXT("S47: parts at hand: one %s paid at the counter into the pouch ($%d%s)"),*Id,Cost,bEmergency?TEXT(", requisition"):TEXT(""));
 const FString SmokeNote=Id==TEXT("cigarettes")?TEXT(" Light one at the ashtray on the step outside SARO's fire exit."):TEXT("");
 Change(FString::Printf(TEXT("Paid: one %s. In your pouch.%s%s"),*SupplyTitle(Id),Payload==1&&!Contents.IsEmpty()?TEXT(" The rest is in a parcel on the counter."):TEXT(""),*SmokeNote));
 return true;
}

// ---- the self-test ----
bool FS47FreeformWorld::PartsSelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s parts at hand: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.PartsAtHand"));
 Check(Cv&&(Cv->GetInt()!=0)==S47PartsAtHand::On(),TEXT("s47.loop.PartsAtHand exists and is what On() reads (1 by default; 0 as before)"));
 FS47FreeformSession::FSwitchScope Hold(TEXT("s47.loop.PartsAtHand"),1);
 const auto Fresh=[](FS47FreeformWorld& W,int32 Relays,int32 Stage,int32 InParcel)
 {
  W.Begin();W.Stock.Add(TEXT("relay"),Relays);W.Contents.Reset();W.Payload=Stage;W.Item=InParcel>0?FString(TEXT("relay")):FString();
  if(InParcel>0)W.Contents.Add(TEXT("relay"),InParcel);W.bParcelWasLoaded=Stage==3;
 };
 {
  // the east branch at S-16 (2 x drive relay), the pouch empty, the parcel of two in the truck parked close by
  FS47FreeformWorld W(nullptr);Fresh(W,0,3,2);W.TestReach=1;
  const FS47ArrayWear::FBranch* East=FS47ArrayWear::Branch(TEXT("east"));
  const int32 Deliveries=W.ServiceDeliveries;
  const bool bCounts=W.PartsAtHand(TEXT("relay"))==2&&East&&W.BranchNeeds(*East,true).IsEmpty()&&W.PartsHave(TEXT("relay"),true)==TEXT("have 2, in the truck");
  const FString Said=W.PullParts(TEXT("relay"),2);
  const bool bOut=W.InventoryCount(TEXT("relay"))==2&&W.Payload==0&&W.Contents.IsEmpty()&&Said.Contains(TEXT("Two drive relays out of the parcel in the truck."))&&W.ServiceDeliveries==Deliveries+1;
  const bool bSpent=W.Consume(TEXT("relay"))&&W.Consume(TEXT("relay"))&&!W.Consume(TEXT("relay"))&&W.PartsAtHand(TEXT("relay"))==0;
  Check(bCounts&&bOut&&bSpent,TEXT("two relays in a truck parcel within reach count at the box, come out of it in one line and are spent, two and no more"));
 }
 {
  // the same truck out of reach: not at hand, the PC still counts them, and the box says to bring the truck
  FS47FreeformWorld W(nullptr);Fresh(W,0,3,2);W.TestReach=0;
  const FS47ArrayWear::FBranch* East=FS47ArrayWear::Branch(TEXT("east"));
  const bool bNot=W.PartsAtHand(TEXT("relay"))==0&&W.PartsOwned(TEXT("relay"))==2&&East&&!W.BranchNeeds(*East,true).IsEmpty()&&W.BranchNeeds(*East,false).IsEmpty();
  const bool bWords=W.PartsHave(TEXT("relay"),true)==TEXT("have 0 here; 2 in the truck, out of reach")&&W.PartsSource(TEXT("relay"),TEXT("old"),true).Contains(TEXT("Bring the truck within 40 m"));
  const bool bKept=W.PullParts(TEXT("relay"),1).IsEmpty()&&W.Contents.FindRef(TEXT("relay"))==2&&W.Payload==3&&!W.Consume(TEXT("relay"));
  Check(bNot&&bWords&&bKept,TEXT("the truck out of reach: its relays are not at the box, the box says to bring the truck, the parcel is left as it was"));
 }
 {
  // pouch first: one in the pouch, two in the parcel carried; a job for one takes none out of the parcel, for two one
  FS47FreeformWorld W(nullptr);Fresh(W,1,2,2);W.TestReach=0;
  const bool bFirst=W.PullParts(TEXT("relay"),1).IsEmpty()&&W.Contents.FindRef(TEXT("relay"))==2;
  const bool bCarried=W.PartsAtHand(TEXT("relay"))==3&&W.PartsHave(TEXT("relay"))==TEXT("have 3: 1 in your pouch, 2 in the parcel you carry");
  const FString Said=W.PullParts(TEXT("relay"),2);
  Check(bFirst&&bCarried&&Said==TEXT("A drive relay out of the parcel in your hands.")&&W.InventoryCount(TEXT("relay"))==2&&W.Contents.FindRef(TEXT("relay"))==1&&W.Payload==2,
   TEXT("the pouch first; a carried parcel counts wherever the box is, and only what the pouch lacks comes out of it"));
 }
 {
  // the fault line on the task list counts what is at hand and where (the old line's words with the switch off)
  FS47FreeformWorld W(nullptr);Fresh(W,0,3,2);W.TestReach=0;
  const FString Line=S47ArrayWork::QuickFaultLine(TEXT("S-05"),S47ArrayWork::EFault::None,false,SupplyTitle(TEXT("relay")),W.PartsOwned(TEXT("relay")),W.PartsHave(TEXT("relay")));
  const FString None=S47ArrayWork::QuickFaultLine(TEXT("S-05"),S47ArrayWork::EFault::None,false,SupplyTitle(TEXT("relay")),0,TEXT("have 0"),W.PartsSource(TEXT("fuse"),FString()));
  const FString Old=S47ArrayWork::QuickFaultLine(TEXT("S-05"),S47ArrayWork::EFault::None,false,SupplyTitle(TEXT("relay")),1);
  bool bTask=true;
  if(S47ArrayWork::QuickRepair()){W.TestService(TEXT("S-05"),2);bTask=W.QuickTaskLine().Contains(TEXT("have 2, in the truck"));}
  Check(Line.Contains(TEXT("It takes a drive relay; have 2, in the truck. Next: E at its cabinet"))&&bTask&&None.Contains(TEXT("you have none"))&&None.Contains(TEXT("Caliche gas station sells them, 08:00 to 20:00"))&&!None.Contains(TEXT("GARAGE RECEIVING"))
   &&Old.Contains(TEXT("one is in your pouch")),TEXT("the fault line says how many are at hand and where, and the real source when there are none"));
 }
 {
  // over the counter: a part is a hand item into the pouch, a fuel can stays a parcel; the paid part lands in the pouch, not a parcel
  FS47FreeformWorld W(nullptr);Fresh(W,0,0,0);
  const bool bKinds=S47PartsAtHand::HandItem(TEXT("relay"))&&S47PartsAtHand::HandItem(TEXT("fuse"))&&S47PartsAtHand::HandItem(TEXT("drive_motor"))&&S47PartsAtHand::HandItem(TEXT("film"))&&S47PartsAtHand::HandItem(TEXT("cigarettes"))
   &&!S47PartsAtHand::HandItem(TEXT("fuel"))&&!S47PartsAtHand::HandItem(TEXT("donor"))&&!S47PartsAtHand::HandItem(TEXT("spare"))&&!S47PartsAtHand::HandItem(TEXT("feed"));
  // (BuyToPouch's own commit; the counter and the budget need a live session)
  W.Stock.FindOrAdd(TEXT("relay"))+=SupplyUnits(TEXT("relay"));W.Stock.FindOrAdd(TEXT("cigarettes"))+=SupplyUnits(TEXT("cigarettes"));
  Check(bKinds&&W.InventoryCount(TEXT("relay"))==1&&W.InventoryCount(TEXT("cigarettes"))==20&&W.Payload==0&&W.Contents.IsEmpty(),TEXT("parts, film and cigarettes are paid into the pouch; fuel cans, donors and feed stay a parcel"));
 }
 {
  // a parcel opened in one go: parts to the pouch, the rest to the stores, one line; the old save's sealed parcel in the truck still counts
  FS47FreeformWorld W(nullptr);Fresh(W,0,3,2);W.Contents.Add(TEXT("fuel"),1);W.TestReach=1;
  const bool bOld=W.PartsAtHand(TEXT("relay"))==2;
  const bool bOpen=W.OpenParcelHere();
  Check(bOld&&bOpen&&W.InventoryCount(TEXT("relay"))==2&&W.InventoryCount(TEXT("fuel"))==3&&W.Payload==0,TEXT("a sealed parcel in the truck (as an old save has it) counts, and opens anywhere in one go into the pouch and the stores"));
 }
 {
  // with the switch off nothing of it: the parcel does not count and nothing comes out of it
  FS47FreeformWorld W(nullptr);Fresh(W,0,3,2);W.TestReach=1;
  FS47FreeformSession::FSwitchScope Off(TEXT("s47.loop.PartsAtHand"),0);
  const FS47ArrayWear::FBranch* East=FS47ArrayWear::Branch(TEXT("east"));
  Check(W.PartsAtHand(TEXT("relay"))==0&&W.PullParts(TEXT("relay"),2).IsEmpty()&&W.Payload==3&&!W.OpenParcelHere()&&East&&W.BranchNeeds(*East,true)==TEXT("2 x drive relay (have 0)")&&W.PartsSource(TEXT("relay"),TEXT("old"))==TEXT("old"),
   TEXT("s47.loop.PartsAtHand 0: the pouch only, the old words"));
 }
 {
  // PARTS-COUNTER-20261125 (Tom, 24 November: parts bought over the counter lay in the parcel and the box said "have 0" until GARAGE
  // RECEIVING): the counter's promise is one rule, and what it pays into the pouch counts at a branch box at once, no truck near
  FS47FreeformWorld W(nullptr);Fresh(W,0,0,0);W.TestReach=0;W.Stock.FindOrAdd(TEXT("fuse"))=0;
  const bool bRule=S47PartsAtHand::CounterToPouch(TEXT("fuse"))&&S47PartsAtHand::CounterToPouch(TEXT("relay"))&&S47PartsAtHand::CounterToPouch(TEXT("drive_motor"))
   &&S47PartsAtHand::CounterToPouch(TEXT("foil"))&&S47PartsAtHand::CounterToPouch(TEXT("cell"))&&!S47PartsAtHand::CounterToPouch(TEXT("fuel"))&&!S47PartsAtHand::CounterToPouch(TEXT("donor"));
  bool bOffRule=false;{FS47FreeformSession::FSwitchScope Off(TEXT("s47.loop.PartsAtHand"),0);bOffRule=!S47PartsAtHand::CounterToPouch(TEXT("fuse"))&&!S47PartsAtHand::CounterToPouch(TEXT("relay"));}
  const FS47ArrayWear::FBranch* West=FS47ArrayWear::Branch(TEXT("west"));
  const bool bShort=West&&W.BranchNeeds(*West,true)==TEXT("2 x control fuse (have 0)");
  for(int32 I=0;I<2;++I)W.Stock.FindOrAdd(TEXT("fuse"))+=SupplyUnits(TEXT("fuse")); // (BuyToPouch's commit, twice; its counter and budget need a live session)
  const bool bCounts=W.Payload==0&&W.Contents.IsEmpty()&&W.PartsAtHand(TEXT("fuse"))==2&&West&&W.BranchNeeds(*West,true).IsEmpty()&&W.PartsHave(TEXT("fuse"),true)==TEXT("have 2, in your pouch");
  Check(bRule&&bOffRule&&bShort&&bCounts,TEXT("counter parts are one rule (CounterToPouch: parts, cells, foil, film; not fuel cans or donors) and count at the branch box at once"));
 }
 {
  // PARTS-COUNTER-20261125: the feeder, the S-03 panel and the notebook say where the parts are, not "unpack it at GARAGE RECEIVING"
  FS47FreeformWorld W(nullptr);Fresh(W,0,3,2);W.TestReach=1;W.Stock.FindOrAdd(TEXT("fuse"))=0;W.Stock.FindOrAdd(TEXT("drive_motor"))=0;
  const bool bS03=W.ServicePartsLine(false,1)==TEXT("DRIVE RELAYS: have 2, in the truck / required: 1")&&W.ServiceRelayHint().StartsWith(TEXT("Stock relays can be fitted directly"))
   &&W.ServicePartsLine(true,0).StartsWith(TEXT("PARTS, POUCH AND PARCEL: relays 2 / fuses 0"));
  W.TestReach=0;
  const bool bFar=W.ServiceRelayHint().Contains(TEXT("Bring the truck within 40 m"))&&W.ServicePartsLine(false,1)==TEXT("DRIVE RELAYS: have 0 here; 2 in the truck, out of reach / required: 1");
  const FString NoFuse=W.FeederNoFuse();
  W.Contents.Add(TEXT("fuse"),1);
  const FString FarFuse=W.FeederNoFuse();
  const bool bFeeder=!NoFuse.Contains(TEXT("GARAGE RECEIVING"))&&NoFuse.Contains(TEXT("straight in your pouch"))&&FarFuse.Contains(TEXT("1 in the truck, out of reach"))&&FarFuse.Contains(TEXT("Bring the truck"));
  const bool bNote=!S47PartsAtHand::ParcelNote(3,TEXT("relay")).Contains(TEXT("GARAGE RECEIVING"))&&S47PartsAtHand::ParcelNote(3,TEXT("relay")).Contains(TEXT("Open it anywhere"))
   &&S47PartsAtHand::ParcelNote(1,TEXT("relay")).Contains(TEXT("Caliche counter"))&&S47PartsAtHand::ParcelNote(2,TEXT("service_case")).Contains(TEXT("GARAGE RECEIVING"));
  bool bOff=false;
  {
   FS47FreeformSession::FSwitchScope Off(TEXT("s47.loop.PartsAtHand"),0);
   bOff=W.ServicePartsLine(false,1)==TEXT("DRIVE RELAYS IN POUCH: 0 / required: 1")&&W.ServiceRelayHint().Contains(TEXT("GARAGE RECEIVING: Unload and unpack its parcel"))
    &&W.ServicePartsLine(true,0)==TEXT("IN YOUR POUCH: relays 0 / fuses 0 / drive motors 0")&&W.FeederNoFuse().Contains(TEXT("Unpack it at GARAGE RECEIVING"))&&S47PartsAtHand::ParcelNote(3,TEXT("relay")).Contains(TEXT("Unpack it at GARAGE RECEIVING"));
  }
  Check(bS03&&bFar&&bFeeder&&bNote&&bOff,TEXT("the feeder, the S-03 panel and the notebook count the parts at hand and say where they are (the old words with the switch off)"));
 }
 {
  FS47FreeformWorld W(nullptr);Fresh(W,1,3,2);W.TestReach=0;
  const TArray<FString> Said={W.PartsHave(TEXT("relay")),W.PartsHave(TEXT("relay"),true),W.PartsSource(TEXT("relay"),FString(),true),W.PartsSource(TEXT("fuse"),FString()),W.PartsSource(TEXT("drive_motor"),FString()),W.PartsSource(TEXT("splice_kit"),FString()),
   TEXT("Two drive relays out of the parcel in the truck. That was the last of it."),TEXT("Paid: one drive relay. In your pouch. The rest is in a parcel on the counter."),TEXT("Parcel unpacked: 2 x drive relay in your pouch; 1 x six-hour fuel can in SARO's stores."),
   W.FeederNoFuse(),W.ServicePartsLine(false,1),W.ServicePartsLine(true,0),W.ServiceRelayHint(),S47PartsAtHand::ParcelNote(1,TEXT("relay")),S47PartsAtHand::ParcelNote(3,TEXT("relay")),
   TEXT("It needs a fuse, none at hand (have 0). The Caliche gas station sells them, 08:00 to 20:00, and one a day on requisition after hours.")};
  const FString Lint=S47Dossier::LintWords(Said);
  bool bNoTaken=true;for(const FString& S:Said)bNoTaken&=!S.Contains(TEXT("taken"));
  Check(Lint.IsEmpty()&&bNoTaken,TEXT("the new words pass the word check"));
 }
 return OK;
}
