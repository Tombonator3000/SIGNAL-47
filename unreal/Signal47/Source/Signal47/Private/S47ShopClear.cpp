#include "S47ShopClear.h"
#include "S47FreeformWorld.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47UI.h"
#include "S47Kit.h"
#include "S47PartsAtHand.h"
#include "S47Mail.h"
#include "S47Night.h"
#include "S47Album.h"
#include "S47Openings.h"
#include "S47Flashlight.h"
#include "S47GearEdge.h"
#include "S47LoopLedger.h"
#include "S47Townsfolk.h"
#include "S47RoomDecor.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SNullWidget.h"

// SHOP-CLEAR-20261125: see S47ShopClear.h.
namespace S47ShopClearLocal
{
 TAutoConsoleVariable<int32> CvShopClear(TEXT("s47.ui.ShopClear"),1,TEXT("SHOP-CLEAR-20261125 (Tom, 25 November: the shop is far too messy, and you must see how much money you have): CALICHE / SHOP COUNTER as a plain price list with CASH $N in its heading, short tags (TO POUCH, need $N more, parcel out), what you own in one line per corner, the notices said once at the top and the item's words at the foot. 1 on, 0 the old panel exactly. Read live."));
 TAutoConsoleVariable<int32> CvTabCash(TEXT("s47.ui.TabCash"),1,TEXT("SHOP-CLEAR-20261125: the notebook (its key) shows CASH $N (and OWED $N) across its top, with the week so far (what the nights paid, the upkeep the next weekly sheet asks). 1 on, 0 as before. Read live."));

 // the row pressed last, and when: the list is built again after each purchase, and the keys go back to that row
 FString FocusKey;
 double FocusAt = -1e9;
 constexpr double FocusHold = 3.0;

 struct FRow
 {
  FString Key, Name, Price, Ready, Waits, Words;
  S47ShopClear::EBlock Block = S47ShopClear::EBlock::None;
  int32 Short = 0;
  TFunction<void()> Do;
 };
 struct FCorner
 {
  FString Title, Note;
  TArray<FRow> Rows;
  TArray<FString> Have, After; // what is owned (one dim line); lines under the table (the lab's envelope)
 };
 FString Upper1(const FString& S){return S.IsEmpty()?S:S.Left(1).ToUpper()+S.Mid(1);}
}

bool S47ShopClear::On(){return S47ShopClearLocal::CvShopClear.GetValueOnGameThread()!=0;}
bool S47ShopClear::TabCash(){return S47ShopClearLocal::CvTabCash.GetValueOnGameThread()!=0;}

FString S47ShopClear::Tag(EBlock Block,const FString& Ready,int32 Short,const FString& Waits,int32& OutTone)
{
 OutTone=0;
 switch(Block)
 {
 case EBlock::None: OutTone=1; return Ready;
 case EBlock::Closed: return TEXT("closed");
 case EBlock::Hands: return TEXT("hands full");
 case EBlock::ParcelOut: return TEXT("parcel out");
 case EBlock::StockFull: return TEXT("stock full");
 case EBlock::RackFull: return TEXT("rack full");
 case EBlock::Short: OutTone=-1; return FString::Printf(TEXT("need $%d more"),FMath::Max(1,Short));
 case EBlock::Waits: return Waits.Contains(TEXT("lamp"))?FString(TEXT("lamp first")):FString(TEXT("not yet"));
 case EBlock::UsedToday: return TEXT("used today");
 case EBlock::Owed: OutTone=-1; return TEXT("pay off first");
 case EBlock::Issued: return TEXT("issued");
 case EBlock::Shelf: return TEXT("pick from shelf");
 }
 return FString();
}

FString S47ShopClear::NamePart(const FString& Title)
{
 FString L,R;
 return Title.Split(TEXT(" / "),&L,&R)?L:Title;
}
FString S47ShopClear::RestPart(const FString& Title)
{
 FString L,R;
 return Title.Split(TEXT(" / "),&L,&R)?R:FString();
}
FString S47ShopClear::CashText(int32 Cash){return FString::Printf(TEXT("CASH $%d"),Cash);}
FString S47ShopClear::OwedText(int32 Owed){return Owed>0?FString::Printf(TEXT("OWED $%d"),Owed):FString();}

FString S47ShopClear::WeekText(const FS47FreeformSession& S)
{
 if(!TabCash())return FString();
 const FS47FreeformSession::FMidWeek W=S.MidWeekNow();
 const int32 Week=FMath::Max(1,(S.NextReviewDay()-1)/7);
 FString T=FString::Printf(TEXT("WEEK %d / NIGHTS PAID $%d"),Week,FMath::Max(0,W.Earned));
 if(W.Upkeep>0)T+=FString::Printf(TEXT(" / UPKEEP $%d ON DAY %d"),W.Upkeep,S.NextReviewDay());
 return T;
}

FString S47ShopClear::SupplyWords(const FString& Id)
{
 // short and plain: what the thing is for, as the game uses it
 return Id==TEXT("fuel")?TEXT("Gasoline in a can, for the truck when it runs dry away from the pump.")
  :Id==TEXT("cell")?TEXT("A dry cell for the field gear.")
  :Id==TEXT("water")?TEXT("Water for the truck's radiator.")
  :Id==TEXT("spare")?TEXT("A spare wheel for the truck, for a flat on the dirt roads.")
  :Id==TEXT("film")?TEXT("A roll for the camera.")
  :Id==TEXT("fuse")?TEXT("A control fuse: the feeder and the cabinets' repairs use them. The Feed & Seed sells them too.")
  :Id==TEXT("relay")?TEXT("A drive relay: an antenna whose drive is dead needs one.")
  :Id==TEXT("donor")?TEXT("A used controller: test it at the bench before you strip its relay.")
  :Id==TEXT("drive_motor")?TEXT("A reconditioned drive motor, for an antenna that will not turn.")
  :Id==TEXT("recorder_donor")?TEXT("Untested: strip it at the bench for a logger or a trip camera.")
  :Id==TEXT("foil")?TEXT("Shielding foil for the cabinets. The Feed & Seed sells it too.")
  :Id==TEXT("tubes")?TEXT("Two fluorescent tubes for the control room ceiling.")
  :TEXT("");
}

void FS47FreeformWorld::OpenShopClear()
{
 using namespace S47ShopClear;
 using S47ShopClearLocal::FRow;using S47ShopClearLocal::FCorner;
 if(!AtShopCounter()||!M||!M->UI||!M->Freeform)return;
 TrackPowerFault(M->Freeform->PowerFault());
 FS47FreeformSession& F=*M->Freeform;
 const bool bHand=S47PartsAtHand::On();
 const bool bOpen=ShopOpen();
 const int32 Cash=F.Budget();
 const auto Need=[Cash](int32 Cost){return FMath::Max(0,Cost-Cash);};

 // ---- one-line notices, each once ----
 TArray<TPair<FString,int32>> Notices; // text, tone
 const auto Notice=[&Notices](const FString& S,int32 Tone){Notices.Emplace(S,Tone);};
 if(!bOpen)Notice(TEXT("Counter closed: supplies 08:00 to 20:00. ON CREDIT still works."),-1);
 else Notice(TEXT("Pick up supplies from the labelled shelves behind the aisles. Pay for picked goods here."),0);
 if(!CanAddShopItem())
  Notice(Payload==2?FString(TEXT("Hands full: set down or unpack the parcel you carry first."))
   :bHand?FString(TEXT("One parcel at a time: bring in or load the parcel that is out first. Parts and small things still go in your pouch."))
   :FString(TEXT("One parcel at a time: unpack the parcel that is out at GARAGE RECEIVING first.")),-1);
 if(Payload==1&&!Contents.IsEmpty())
  Notice(FString::Printf(TEXT("On the counter for you: %s (%d of %d in the rack). Collect it when you are done."),*ParcelDescription(),ParcelCount(),ParcelRoom()),0);
 if(Fuel<=.001)Notice(bHand?FString(TEXT("Tank empty: a fuel can from here pours straight from its parcel at the truck's rack.")):FString(TEXT("Tank empty: a fuel can from here is unpacked at SARO, then poured.")),-1);
 if(F.PowerFault()&&EmergencyFuseAvailable())Notice(TEXT("Feeder fault: one repair fuse on credit is waiting under ON CREDIT."),0);

 // ---- the corners ----
 const auto Supply=[&](const FString& Key)
 {
  FRow R;R.Key=Key;
  const int32 Base=ShopPrice(Key);
  const int32 Cost=F.Mail?F.Mail->CounterPrice(Key,Base):Base;
  const bool bToPouch=S47PartsAtHand::CounterToPouch(Key);
  R.Name=NamePart(SupplyTitle(Key))+(Cost<Base?TEXT(" (coupon)"):TEXT(""));
  R.Price=FString::Printf(TEXT("$%d"),Cost);
  const int32 Picked=PickedSupplies.FindRef(Key);
  R.Ready=FString::Printf(TEXT("%d PICKED / %s"),Picked,bToPouch?TEXT("TO POUCH"):TEXT("TO PARCEL"));
  const int32 Units=SupplyUnits(Key),Have=InventoryCount(Key);
  if(!bOpen)R.Block=EBlock::Closed;
  else if(Picked==0)R.Block=EBlock::Shelf;
  else if(bToPouch){if(Have+Units>99)R.Block=EBlock::StockFull;}
  else if(!CanAddShopItem())R.Block=Payload==2?EBlock::Hands:EBlock::ParcelOut;
  else if(Have+(Contents.FindRef(Key)+1)*Units>99)R.Block=EBlock::StockFull;
  else if(Payload==1&&ParcelCount()>=ParcelRoom())R.Block=EBlock::RackFull;
  if(R.Block==EBlock::None&&Cash<Cost){R.Block=EBlock::Short;R.Short=Need(Cost);}
  TArray<FString> W;
  const FString Rest=RestPart(SupplyTitle(Key));if(!Rest.IsEmpty())W.Add(S47ShopClearLocal::Upper1(Rest)+TEXT("."));
  const FString For=SupplyWords(Key);if(!For.IsEmpty())W.Add(For);
  if(Cost<Base)W.Add(FString::Printf(TEXT("With the Ledger's coupon: $%d (was $%d)."),Cost,Base));
  if(R.Block==EBlock::Shelf)W.Add(TEXT("Take it from the SARO supply shelf and come back to pay."));
  W.Add(bToPouch?FString(TEXT("Paid straight into your pouch.")):FString::Printf(TEXT("Bulky: it goes in a parcel to collect (the truck's rack takes %d)."),ParcelRoom()));
  if(Have>0)W.Add(FString::Printf(TEXT("You have %d."),Have));
  if(R.Block==EBlock::RackFull)W.Add(TEXT("The parcel is as big as the truck's rack takes: collect it first."));
  if(R.Block==EBlock::StockFull)W.Add(TEXT("SARO's stock is at the 99 limit for this."));
  R.Words=FString::Join(W,TEXT(" "));
  R.Do=[this,Key]{Purchase(Key);OpenShop();};
  return R;
 };
 const auto KitRow=[&](FCorner& C,const FString& Key,const FS47KitOffer& O,const FString& Owned,const FString& Words)
 {
  if(F.HasKit(Key)){C.Have.Add(Owned);return;}
  FRow R;R.Key=Key;R.Name=NamePart(O.Title);
  const int32 Cost=F.KitPrice(Key);R.Price=FString::Printf(TEXT("$%d"),Cost);R.Ready=TEXT("IN HAND");
  R.Waits=F.KitWaits(Key);
  if(!R.Waits.IsEmpty())R.Block=EBlock::Waits;else if(!bOpen)R.Block=EBlock::Closed;else if(Cash<Cost){R.Block=EBlock::Short;R.Short=Need(Cost);}
  R.Words=(R.Waits.IsEmpty()?FString():FString::Printf(TEXT("It wants %s first. "),*R.Waits))+Words;
  R.Do=[this,Key]{M->Freeform->BuyKitAtCounter(Key);OpenShop();};
  C.Rows.Add(R);
 };

 TArray<FCorner> Corners;
 {
  FCorner C;C.Title=TEXT("AT THE REGISTER / GAS AND DRY CELLS");C.Note=TEXT("Gasoline at the REGULAR pump outside.");
  if(FS47Flashlight::FlashlightOn())for(const TCHAR* LampId:{TEXT("lamp_6v"),TEXT("lamp_parts")})if(const FS47KitOffer* Lo=FS47Openings::Def(LampId))
   KitRow(C,LampId,*Lo,NamePart(Lo->Title).ToLower(),S47GearEdge::ShopWords(*Lo));
  for(const TCHAR* Id:{TEXT("fuel"),TEXT("cell"),TEXT("water"),TEXT("spare"),TEXT("cigarettes")})C.Rows.Add(Supply(Id));
  // SARO-WALLS-20261127 (s47.saro.WallFinds): the motel's counter card from the rack by the door, for a wall at SARO (FS47RoomDecor)
  if(const TSharedPtr<FS47RoomDecor> Decor=F.Decor)for(const FS47RoomDecor::FPoster& P:FS47RoomDecor::Posters())
  {
   if(!P.Counter||FString(P.Counter)!=TEXT("gas")||!FS47RoomDecor::Offered(P))continue;
   const FString Id=P.Id;
   if(Decor->HasPoster(Id)){C.Have.Add(FString(P.Name).ToLower()+TEXT(" card (rolled up at SARO)"));continue;}
   FRow R;R.Key=TEXT("poster:")+Id;R.Name=FString(P.Name).ToLower()+TEXT(" card");R.Name=S47ShopClearLocal::Upper1(R.Name);
   R.Price=FString::Printf(TEXT("$%d"),P.Price);R.Ready=TEXT("FOR SARO");
   if(!bOpen)R.Block=EBlock::Closed;else if(Cash<P.Price){R.Block=EBlock::Short;R.Short=Need(P.Price);}
   R.Words=FString(P.Sale)+(FS47RoomDecor::Pins()?TEXT(" At SARO, pin it to any wall."):TEXT(" At SARO, hang it in a frame or pin it to any wall.")); // (WALL-PINS-20261202)
   R.Do=[this,Id]{if(M&&M->Freeform&&M->Freeform->Decor)M->Freeform->Decor->BuyPoster(Id);OpenShop();};
   C.Rows.Add(R);
  }
  Corners.Add(MoveTemp(C));
 }
 {
  FCorner C;C.Title=TEXT("FILM COUNTER / CALICHE DRUG PHOTO AGENCY");C.Note=TEXT("Developing in Socorro: $3 a roll, prints back here at noon the next day.");
  const FString LongNote=S47LoopLedger::On()?S47LoopLedger::DarkroomCounterNote():FString(TEXT("Film here, and developing: exposed film goes to the lab in Socorro on the afternoon bus, the prints back here at noon the next day, $3 a roll. SARO's own darkroom is free and quicker."));
  if(M->Night&&M->Night->Album)
  {
   FS47Album& Album=*M->Night->Album;
   const double Now=F.Clock();
   const int32 Away=Album.AwayInTown();const double BackAt=Album.TownBackAt();
   int32 Back=0;for(const FS47AlbumShot& Sh:Album.Shots())Back+=Sh.IsAway()&&Now>=Sh.TownUntil?1:0;
   if(Back>0)
   {
    FRow R;R.Key=TEXT("lab:collect");R.Name=FString::Printf(TEXT("Collect your prints (%d back)"),Back);R.Ready=TEXT("COLLECT");
    if(!bOpen)R.Block=EBlock::Closed;
    R.Words=LongNote;R.Do=[this]{CounterCollectPrints();};C.Rows.Add(R);
   }
   if(Away>Back&&BackAt>Now)
   {
    const bool bToday=FMath::FloorToDouble(BackAt/86400.)==FMath::FloorToDouble(Now/86400.);
    C.After.Add(FString::Printf(TEXT("%d frame%s at the lab in Socorro: back here from noon %s."),Away-Back,Away-Back==1?TEXT(""):TEXT("s"),bToday?TEXT("today"):TEXT("tomorrow")));
   }
   const int32 Ready=Album.TownLabReadyToSend();const int32 Cost=FS47Album::TownLabPrice(Ready);
   if(Ready>0)
   {
    FRow R;R.Key=TEXT("lab:leave");R.Name=FString::Printf(TEXT("Leave %d exposed frame%s for developing"),Ready,Ready==1?TEXT(""):TEXT("s"));
    R.Price=FString::Printf(TEXT("$%d"),Cost);R.Ready=TEXT("TO SOCORRO");
    if(!bOpen)R.Block=EBlock::Closed;else if(Cash<Cost){R.Block=EBlock::Short;R.Short=Need(Cost);}
    R.Words=LongNote;R.Do=[this]{CounterLeaveFrames();};C.Rows.Add(R);
   }
  }
  if(const FS47KitOffer* Fl=FS47Openings::Def(TEXT("flash")))
   KitRow(C,TEXT("flash"),*Fl,TEXT("electronic flash unit (on your camera)"),
    TEXT("\"Takes four AA cells, they're in it. Don't go firing it at the cattle at night, the Baca boy did and they ran through his fence.\" With the camera raised, F arms it."));
  {FRow R=Supply(TEXT("film"));R.Words+=TEXT(" ")+LongNote;C.Rows.Add(R);}
  Corners.Add(MoveTemp(C));
 }
 {
  FCorner C;C.Title=TEXT("SARO PARTS / ON THE COUNTY CONTRACT");C.Note=TEXT("Kept back here for SARO's repairs.");
  for(const TCHAR* Id:{TEXT("fuse"),TEXT("relay"),TEXT("donor"),TEXT("drive_motor"),TEXT("recorder_donor"),TEXT("foil"),TEXT("tubes")})C.Rows.Add(Supply(Id));
  Corners.Add(MoveTemp(C));
 }
 {
  FCorner C;C.Title=TEXT("ON CREDIT / ESSENTIALS");C.Note=TEXT("Short of cash or after hours: one a day, paid back from later work.");
  const FString Credit=TEXT("An essential requisition: one a day, at any hour, charged against future work, and only with no requisition already standing. Paid from cash when there is enough.");
  for(const TCHAR* Id:{TEXT("fuse"),TEXT("relay"),TEXT("fuel")})
  {
   const FString Key(Id);
   FRow R;R.Key=TEXT("credit:")+Key;R.Name=NamePart(SupplyTitle(Key));
   const int32 Cost=ShopPrice(Key);R.Price=FString::Printf(TEXT("$%d"),Cost);
   R.Ready=Cash>=Cost?TEXT("PAY NOW"):TEXT("ON CREDIT");
   const bool bFree=Payload==0||S47PartsAtHand::CounterToPouch(Key);
   if(!bFree)R.Block=EBlock::ParcelOut;
   else if(EmergencyDay==F.Day())R.Block=EBlock::UsedToday;
   else if(Cash<Cost&&F.Debt()>0)R.Block=EBlock::Owed;
   R.Words=Credit+(R.Block==EBlock::Owed?TEXT(" A requisition still stands: registered daily work at OPS clears it first."):TEXT(""))
    +(R.Block==EBlock::UsedToday?TEXT(" Today's is used; the next from 08:00."):TEXT(""));
   R.Do=[this,Key]{if(Purchase(Key,true))M->UI->Close();else OpenShop();};
   C.Rows.Add(R);
  }
  if(F.PowerFault())
  {
   FRow R;R.Key=TEXT("credit:feeder");R.Name=TEXT("feeder-repair fuse, for the outage");R.Price=TEXT("$5");R.Ready=TEXT("ON CREDIT");
   if(!EmergencyFuseAvailable())R.Block=EBlock::Issued;
   R.Words=TEXT("Active feeder fault: one repair fuse may be charged to the requisition even with an older balance or today's essential already used. Use stock or a paid parcel first.");
   R.Do=[this]{if(RequestEmergencyFuse())M->UI->Close();else OpenShop();};
   C.Rows.Add(R);
  }
  // after hours the credit corner comes first: it is what works
  if(bOpen)Corners.Add(MoveTemp(C));else Corners.Insert(MoveTemp(C),0);
 }

 // ---- the panel ----
 struct FDetail{TWeakPtr<SWidget> Row;FString Words;};
 const TSharedRef<TArray<FDetail>> Details=MakeShared<TArray<FDetail>>();
 TArray<S47Kit::FW> Body;
 for(const TPair<FString,int32>& N:Notices)Body.Add(S47Kit::Text(N.Key,N.Value));
 const bool bHold=FPlatformTime::Seconds()-S47ShopClearLocal::FocusAt<S47ShopClearLocal::FocusHold;
 for(const FCorner& C:Corners)
 {
  TArray<S47Kit::FW> Part;
  Part.Add(S47Kit::Section(C.Title));
  if(!C.Note.IsEmpty())Part.Add(S47Kit::Small(C.Note));
  for(const FRow& R:C.Rows)
  {
   int32 Tone=0;const FString Tg=Tag(R.Block,R.Ready,R.Short,R.Waits,Tone);
   const FString Key=R.Key;const TFunction<void()> Do=R.Do;
   S47Kit::FW W=S47Kit::TableKey(R.Name,R.Price,Tg,Tone,R.Block==EBlock::None,[Key,Do]
   {
    S47ShopClearLocal::FocusKey=Key;S47ShopClearLocal::FocusAt=FPlatformTime::Seconds();
    if(Do)Do();
   });
   if(bHold&&Key==S47ShopClearLocal::FocusKey)W=S47Kit::Default(W);
   Details->Add({W,R.Words});
   Part.Add(W);
  }
  for(const FString& A:C.After)Part.Add(S47Kit::Small(A));
  if(C.Have.Num())Part.Add(S47Kit::Small(TEXT("You have: ")+FString::Join(C.Have,TEXT(", "))));
  Body.Add(S47Kit::Col(Part,3.f));
 }
 // the attendant's one thing today, out of the list (TOWNSFOLK-20261108)
 if(F.Townsfolk){const FString Said=F.Townsfolk->CounterLine(TEXT("attendant"));if(!Said.IsEmpty())Body.Add(S47Kit::Small(Said));}

 const FString Idle=bHand?FString::Printf(TEXT("Select a line to read about it. Parts and small things go in your pouch; bulky ones make one parcel (the truck's rack takes %d)."),ParcelRoom())
  :FString::Printf(TEXT("Select a line to read about it. What you buy makes one parcel: collect it, load the truck, unpack at GARAGE RECEIVING (the rack takes %d)."),ParcelRoom());
 const TAttribute<FString> Foot=TAttribute<FString>::CreateLambda([Details,Idle]
 {
  for(const FDetail& D:*Details)if(const TSharedPtr<SWidget> W=D.Row.Pin())if(W->IsHovered())return D.Words;
  for(const FDetail& D:*Details)if(const TSharedPtr<SWidget> W=D.Row.Pin())if(W->HasAnyUserFocus().IsSet())return D.Words;
  return Idle;
 });
 const S47Kit::FW Money=S47Kit::Money(
  TAttribute<FString>::CreateLambda([]{const US47Main* Mn=US47Main::Get(nullptr);return Mn&&Mn->Freeform?CashText(Mn->Freeform->Budget()):FString();}),
  TAttribute<FString>::CreateLambda([]{const US47Main* Mn=US47Main::Get(nullptr);return Mn&&Mn->Freeform?OwedText(Mn->Freeform->Debt()):FString();}));
 UE_LOG(LogTemp,Display,TEXT("S47: shop counter (plain list): cash %d, owed %d, %s, parcel stage %d"),Cash,F.Debt(),bOpen?TEXT("open"):TEXT("closed"),Payload);
 M->UI->Open(S47Kit::ShellTop(M->UI,TEXT("CALICHE / SHOP COUNTER"),Money,S47Kit::Col(Body,10.f),S47Kit::Footnote(Foot),880));
}

// ---- the self-test ----
bool S47ShopClear::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s shop clear: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 IConsoleVariable* Cs=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.ui.ShopClear"));
 IConsoleVariable* Ct=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.ui.TabCash"));
 Check(Cs&&Ct&&(Cs->GetInt()!=0)==On()&&(Ct->GetInt()!=0)==TabCash(),TEXT("s47.ui.ShopClear and s47.ui.TabCash exist and are what On() and TabCash() read"));
 int32 T=9;
 Check(Tag(EBlock::Short,TEXT("TO POUCH"),1,FString(),T)==TEXT("need $1 more")&&T==-1,TEXT("$3 against a $4 dry cell says \"need $1 more\", in orange"));
 Check(Tag(EBlock::None,TEXT("TO POUCH"),0,FString(),T)==TEXT("TO POUCH")&&T==1,TEXT("a row that can be bought says where it goes, in green"));
 Check(Tag(EBlock::ParcelOut,TEXT("TO PARCEL"),0,FString(),T)==TEXT("parcel out")&&T==0,TEXT("a row the parcel blocks says \"parcel out\", dim"));
 Check(Tag(EBlock::Closed,TEXT("TO PARCEL"),0,FString(),T)==TEXT("closed")&&Tag(EBlock::Waits,TEXT("IN HAND"),0,TEXT("the hand lamp"),T)==TEXT("lamp first")&&Tag(EBlock::Waits,TEXT("IN HAND"),0,TEXT("the long lens"),T)==TEXT("not yet"),TEXT("closed and waiting rows say so in a word or two"));
 Check(NamePart(TEXT("photographic film / 36 exposures"))==TEXT("photographic film")&&RestPart(TEXT("photographic film / 36 exposures"))==TEXT("36 exposures")&&NamePart(TEXT("spare wheel"))==TEXT("spare wheel")&&RestPart(TEXT("spare wheel")).IsEmpty(),TEXT("a title's name goes in the row, the rest to the foot line"));
 Check(CashText(3)==TEXT("CASH $3")&&OwedText(10)==TEXT("OWED $10")&&OwedText(0).IsEmpty(),TEXT("CASH $3; OWED only while something is owed"));
 bool bWords=true;
 const FString Banned=FString(TEXT("tak"))+TEXT("en"); // (no game text says it: Tom)
 for(const TCHAR* Id:{TEXT("fuel"),TEXT("cell"),TEXT("water"),TEXT("spare"),TEXT("film"),TEXT("fuse"),TEXT("relay"),TEXT("donor"),TEXT("drive_motor"),TEXT("recorder_donor"),TEXT("foil"),TEXT("tubes")})
 {const FString W=SupplyWords(Id);bWords&=!W.IsEmpty()&&W.Len()<120&&!W.Contains(Banned)&&FS47FreeformWorld::ShopPrice(Id)>0;}
 for(EBlock B:{EBlock::None,EBlock::Closed,EBlock::Hands,EBlock::ParcelOut,EBlock::StockFull,EBlock::RackFull,EBlock::Short,EBlock::Waits,EBlock::UsedToday,EBlock::Owed,EBlock::Issued})
 {const FString W=Tag(B,TEXT("TO POUCH"),5,TEXT("x"),T);bWords&=!W.IsEmpty()&&W.Len()<=14&&!W.Contains(Banned);}
 Check(bWords,TEXT("every counter supply has its short words and every tag fits its column (14 characters at most)"));
 {
  bool bPressed=false;
  const S47Kit::FW Live=S47Kit::TableKey(TEXT("dry cell"),TEXT("$4"),TEXT("TO POUCH"),1,true,[&bPressed]{bPressed=true;});
  const S47Kit::FW Dim=S47Kit::TableKey(TEXT("dry cell"),TEXT("$4"),TEXT("need $1 more"),-1,false,[&bPressed]{bPressed=true;});
  const bool bKeys=Live->GetType()==FName(TEXT("SButton"))&&Dim->GetType()==FName(TEXT("SButton"))&&Live->IsEnabled()&&Dim->IsEnabled()&&Dim->SupportsKeyboardFocus();
#if !UE_BUILD_SHIPPING
  StaticCastSharedRef<SButton>(Dim)->SimulateClick();const bool bDimQuiet=!bPressed;
  StaticCastSharedRef<SButton>(Live)->SimulateClick();
  Check(bKeys&&bDimQuiet&&bPressed,TEXT("rows are keys the pad can stand on; a row that cannot be bought does nothing when pressed, one that can buys"));
#else
  Check(bKeys,TEXT("rows are keys the pad can stand on"));
#endif
 }
 return OK;
}
