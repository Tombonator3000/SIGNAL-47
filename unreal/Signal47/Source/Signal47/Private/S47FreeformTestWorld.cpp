#include "S47FreeformTestInternal.h"

#if !UE_BUILD_SHIPPING
void S47FreeformTestLocal::RunTickerLiveTest(FS47FreeformTestCtx& S47Ctx)
{
	const double Dt = S47Ctx.Dt;
	const bool Payout = S47Ctx.Payout;
	US47Main*& M = S47Ctx.M;
	bool& bOriginalsTab = S47Ctx.bOriginalsTab;
	bool& bStatusTab = S47Ctx.bStatusTab;
	int32& WatchDish = S47Ctx.WatchDish;
	bool& bInit = S47Ctx.bInit;
	bool& bDone = S47Ctx.bDone;
	bool& bFieldResume = S47Ctx.bFieldResume;
	bool& bCarRoundTrip = S47Ctx.bCarRoundTrip;
	int32& Stage = S47Ctx.Stage;
	int32& Restores = S47Ctx.Restores;
	int32& JobIndex = S47Ctx.JobIndex;
	int32& EventIndex = S47Ctx.EventIndex;
	int32& DayRuns = S47Ctx.DayRuns;
	int32& TripHoldSamples = S47Ctx.TripHoldSamples;
	double& Age = S47Ctx.Age;
	double& At = S47Ctx.At;
	double& Hold = S47Ctx.Hold;
	double& InitialAz = S47Ctx.InitialAz;
	double& InitialEl = S47Ctx.InitialEl;
	FString& Root = S47Ctx.Root;
	FString& PhotoClaimId = S47Ctx.PhotoClaimId;
	FString& RetainedPhotoId = S47Ctx.RetainedPhotoId;
	FString& RetainedPhotoUrl = S47Ctx.RetainedPhotoUrl;
	FString& PhotoEvent = S47Ctx.PhotoEvent;
	int32& CameraShots = S47Ctx.CameraShots;
	int32& CameraFilm = S47Ctx.CameraFilm;
	int32& OpsNavStep = S47Ctx.OpsNavStep;
	int32& ServiceTrial = S47Ctx.ServiceTrial;
	int32& ServiceBefore = S47Ctx.ServiceBefore;
	int32& ServiceRelays = S47Ctx.ServiceRelays;
	bool& ServiceMoved = S47Ctx.ServiceMoved;
	FString& ServiceTarget = S47Ctx.ServiceTarget;
	TWeakPtr<SWidget>& OpsModal = S47Ctx.OpsModal;
	int32& ShopCash = S47Ctx.ShopCash;
	int32& ShopFuses = S47Ctx.ShopFuses;
	int32& ShopRelays = S47Ctx.ShopRelays;
	int32& ShopDelivered = S47Ctx.ShopDelivered;
	int32& ShopCargo = S47Ctx.ShopCargo;
	int32& ShopClick = S47Ctx.ShopClick;
	int32& PhotoBudget = S47Ctx.PhotoBudget;
	int32& PrinterBudget = S47Ctx.PrinterBudget;
	int32& WorkBudget = S47Ctx.WorkBudget;
	double& PrinterHeld = S47Ctx.PrinterHeld;
	FString& PrinterId = S47Ctx.PrinterId;
	FString& PrinterOriginal = S47Ctx.PrinterOriginal;
	FString& PrinterStamp = S47Ctx.PrinterStamp;
	FString& GuidanceExpected = S47Ctx.GuidanceExpected;
	FString& TutorialId = S47Ctx.TutorialId;
	S47J::FObj& Snapshot = S47Ctx.Snapshot;
	TFunction<void(const S47J::FObj&)>& RestorePatch = S47Ctx.RestorePatch;
	TArray<TSharedPtr<FJsonValue>>& Evidence = S47Ctx.Evidence;
	const auto& Check = S47Ctx.Check;
	const auto Go = [&](int32 Next, double Delay = 0.) { S47Ctx.Go(Next, Delay); };
	const auto& Restore = S47Ctx.Restore;
	const auto& FileAtBinder = S47Ctx.FileAtBinder;
	const auto& PoseForEvent = S47Ctx.PoseForEvent;
	const auto& PosePhotoFigure = S47Ctx.PosePhotoFigure;
	const auto& LogPhotoFrame = S47Ctx.LogPhotoFrame;
	const auto& Shot = S47Ctx.Shot;
	const auto Finish = [&](bool Good, const FString& Why = FString()) { S47Ctx.Finish(Good, Why); };
	(void)Dt; (void)Payout; (void)bOriginalsTab; (void)bStatusTab; (void)WatchDish; (void)bInit; (void)bDone;
	(void)bFieldResume; (void)bCarRoundTrip; (void)Stage; (void)Restores; (void)JobIndex; (void)EventIndex;
	(void)DayRuns; (void)TripHoldSamples; (void)Age; (void)At; (void)Hold; (void)InitialAz; (void)InitialEl;
	(void)Root; (void)PhotoClaimId; (void)RetainedPhotoId; (void)RetainedPhotoUrl; (void)PhotoEvent;
	(void)CameraShots; (void)CameraFilm; (void)OpsNavStep; (void)ServiceTrial; (void)ServiceBefore;
	(void)ServiceRelays; (void)ServiceMoved; (void)ServiceTarget; (void)OpsModal; (void)ShopCash;
	(void)ShopFuses; (void)ShopRelays; (void)ShopDelivered; (void)ShopCargo; (void)ShopClick;
	(void)PhotoBudget; (void)PrinterBudget; (void)WorkBudget; (void)PrinterHeld; (void)PrinterId;
	(void)PrinterOriginal; (void)PrinterStamp; (void)GuidanceExpected; (void)TutorialId; (void)Snapshot;
	(void)RestorePatch; (void)Evidence; (void)Check; (void)Go; (void)Restore; (void)FileAtBinder;
	(void)PoseForEvent; (void)PosePhotoFigure; (void)LogPhotoFrame; (void)Shot; (void)Finish;
 if(FParse::Param(FCommandLine::Get(),TEXT("S47TickerLiveTest")))
 {
  FString CarrierArg;
  const bool DriveProbe=FParse::Param(FCommandLine::Get(),TEXT("TickerDrive"));
  const bool DrivePhoto=FParse::Param(FCommandLine::Get(),TEXT("TickerDrivePhoto"));
  const bool BlockTest=FParse::Param(FCommandLine::Get(),TEXT("TickerBlock"));
  const bool CarrierTest=FParse::Value(FCommandLine::Get(),TEXT("-TickerCarrier="),CarrierArg);
  const bool RadioProbe=FParse::Param(FCommandLine::Get(),TEXT("TickerReturnRadio"));
  const bool WindowProbe=FParse::Param(FCommandLine::Get(),TEXT("TickerReturnWindow"));
  const bool PrintProbe=FParse::Param(FCommandLine::Get(),TEXT("TickerReturnPrint"));
  const bool ReturnProbe=PrintProbe||RadioProbe||WindowProbe||FParse::Param(FCommandLine::Get(),TEXT("TickerReturn"));
  const bool BigTest=FParse::Param(FCommandLine::Get(),TEXT("TickerBig"));
  const bool FollowTest=FParse::Param(FCommandLine::Get(),TEXT("TickerFollow"));
  FString SkipCase;FParse::Value(FCommandLine::Get(),TEXT("-TickerSkip="),SkipCase);
  FString PhotoCase;FParse::Value(FCommandLine::Get(),TEXT("-TickerPhoto="),PhotoCase);
  const bool ActivePhoto=PhotoCase==TEXT("ActivePhoto");
  FString PointCase;FParse::Value(FCommandLine::Get(),TEXT("-TickerPoint="),PointCase);
  const bool EdgeShift=FParse::Param(FCommandLine::Get(),TEXT("TickerEdgeShift"));
  const bool RoadEdit=FParse::Param(FCommandLine::Get(),TEXT("TickerRoadEdit"));
  const bool RoadWider=FParse::Param(FCommandLine::Get(),TEXT("TickerRoadWider"));
  const bool RoadStock=FParse::Param(FCommandLine::Get(),TEXT("TickerRoadStock"));
  const bool North=PointCase==TEXT("saro_north");
  const bool FenceCycle965=FParse::Param(FCommandLine::Get(),TEXT("TickerFenceCycle"));
  const bool RoadCycle=FParse::Param(FCommandLine::Get(),TEXT("TickerRoadCycle"));
  const bool Arc=PointCase==TEXT("substation_fence"),Culvert=PointCase==TEXT("culvert_east");
  const bool T02=Arc||Culvert,Alarm=North||T02;
  const bool Pole=PointCase==TEXT("caliche_pole"),Edge=PointCase==TEXT("caliche_edge"),TownPoint=Pole||Edge;
  const bool Bearing=PointCase==TEXT("mile_post_7"),RoadPoint=T02||Bearing||TownPoint;
  const bool Triangle=Bearing||Pole,AirPoint=Triangle||Edge;
  const bool Apron=PointCase==TEXT("array_apron"),ArroyoPoint=PointCase==TEXT("arroyo_bend"),OncePoint=Apron||ArroyoPoint;
  const int32 PointSeed=BigTest?6938:CarrierTest?FCString::Atoi(*CarrierArg):Apron?133:ArroyoPoint?398:Pole?85:Edge?221:Bearing?164:Arc?58:Culvert?69:North?7:PointCase==TEXT("windmill_pad")?39:PointCase==TEXT("barn_yard")?65:PointCase==TEXT("gate_west")?1211:1;
  if(!bInit)
  {
   bInit=true;
   const TCHAR* Line=FCommandLine::Get();
   FString User;
   TArray<FString> Tokens,Switches;FCommandLine::Parse(Line,Tokens,Switches);
   // Strip only this exact opt-in from these local lists. The existing exclusive fixture still validates all other args.
   // Only the exact opt-in and this one T02 fixture. Keep the regular command guard below.
   if(FenceCycle965||FCString::Stristr(Line,TEXT("TickerFenceCycle")))
   {
    int32 Args965=0;
    for(const FString& Word965:Tokens)
     if(Word965.StartsWith(TEXT("Ticker"))||Word965.StartsWith(TEXT("/Ticker")))++Args965;
    if(!FenceCycle965||!Arc||Args965!=2||!Switches.Contains(FString(TEXT("TickerPoint=substation_fence")))
       ||Tokens.Remove(FString(TEXT("TickerFenceCycle")))!=1||Switches.Remove(FString(TEXT("TickerFenceCycle")))!=1)
    {Finish(false,TEXT("fence cycle requires exactly one substation_fence fixture"));return;}
   }
   if(RoadCycle&&(!Bearing||Tokens.Remove(FString(TEXT("TickerRoadCycle")))!=1
      ||Switches.Remove(FString(TEXT("TickerRoadCycle")))!=1
      ||!Switches.ContainsByPredicate([](const FString& Arg){return Arg.StartsWith(TEXT("TickerRoad"));})))
   {Finish(false,TEXT("road area cycle requires exactly one road fixture"));return;}
   int32 SkipArgs=0;
   for(const FString& Flag:Switches)if(Flag.StartsWith(TEXT("TickerSkip")))++SkipArgs;
   const bool KnownSkip=SkipCase==TEXT("LeadSame")||SkipCase==TEXT("LeadNext")
     ||SkipCase==TEXT("ActiveSame")||SkipCase==TEXT("ActiveNext");
   bool Exclusive=SkipArgs==0?SkipCase.IsEmpty():SkipArgs==1&&KnownSkip;
   int32 PhotoArgs=0;
   for(const FString& Flag:Switches)if(Flag.StartsWith(TEXT("TickerPhoto")))++PhotoArgs;
   Exclusive&=PhotoArgs==0?PhotoCase.IsEmpty():PhotoArgs==1&&ActivePhoto&&SkipArgs==0;
   int32 PointArgs=0;
   for(const FString& Flag:Switches)if(Flag.StartsWith(TEXT("TickerPoint")))++PointArgs;
   Exclusive&=PointArgs==0?PointCase.IsEmpty():PointArgs==1&&PointSeed!=1&&SkipArgs==0&&PhotoArgs==0;
   int32 FollowArgs=0;
   for(const FString& Flag:Switches)if(Flag.StartsWith(TEXT("TickerFollow")))++FollowArgs;
   Exclusive&=FollowTest?FollowArgs==1&&SkipArgs==0&&PhotoArgs==0&&PointArgs==0:FollowArgs==0;
   int32 BigArgs=0,ReturnArgs=0,AllTickerArgs=0;
   for(const FString& Flag:Switches)
   {
    if(Flag.StartsWith(TEXT("Ticker")))++AllTickerArgs;
    if(Flag.StartsWith(TEXT("TickerReturn")))++ReturnArgs;
    if(Flag.StartsWith(TEXT("TickerBig")))++BigArgs;
   }
   // Parse also includes de-prefixed switches in Tokens. Keep the moved fixture exclusive.
   int32 EdgeShiftArgs=0,EdgeTickerTokens=0,RoadArgs=0;
   for(const FString& Token:Tokens)
   {
    if(Token.StartsWith(TEXT("TickerEdgeShift")))++EdgeShiftArgs;
    if(Token.StartsWith(TEXT("TickerRoad")))++RoadArgs;
    if(Token.StartsWith(TEXT("Ticker")))++EdgeTickerTokens;
   }
   if(RoadEdit||RoadWider||RoadStock||RoadArgs)
    Exclusive&=(int32(RoadEdit)+int32(RoadWider)+int32(RoadStock)==1)&&Bearing&&RoadArgs==1&&EdgeTickerTokens==2&&AllTickerArgs==2&&PointArgs==1
       &&Switches.Contains(FString(RoadEdit?TEXT("TickerRoadEdit"):RoadWider?TEXT("TickerRoadWider"):TEXT("TickerRoadStock")))
       &&Switches.Contains(FString(TEXT("TickerPoint=mile_post_7")));
   if(EdgeShift||EdgeShiftArgs)
    Exclusive&=EdgeShift&&Edge&&EdgeShiftArgs==1&&EdgeTickerTokens==2&&AllTickerArgs==2&&PointArgs==1
       &&Switches.Contains(FString(TEXT("TickerEdgeShift")))&&Switches.Contains(FString(TEXT("TickerPoint=caliche_edge")));
   Exclusive&=ReturnProbe?ReturnArgs==1&&AllTickerArgs==1:ReturnArgs==0;
   Exclusive&=BigTest?BigArgs==1&&AllTickerArgs==1:BigArgs==0;
   int32 DriveArgs=0,DrivePhotoArgs=0;
   for(const FString& Flag:Switches)if(Flag.StartsWith(TEXT("TickerDrive")))
   {
    if(Flag.Equals(TEXT("TickerDrivePhoto"),ESearchCase::IgnoreCase))++DrivePhotoArgs;
    else if(Flag.Equals(TEXT("TickerDrive"),ESearchCase::IgnoreCase))++DriveArgs;
    else Exclusive=false;
   }
   Exclusive&=DrivePhoto?DrivePhotoArgs==1&&DriveProbe:DrivePhotoArgs==0;
   Exclusive&=DriveProbe?DriveArgs==1&&CarrierTest&&CarrierArg==TEXT("41472"):DriveArgs==0;
   int32 BlockArgs=0;
   for(const FString& Flag:Switches)if(Flag.StartsWith(TEXT("TickerBlock")))++BlockArgs;
   Exclusive&=BlockTest?BlockArgs==1&&AllTickerArgs==2&&CarrierTest&&CarrierArg==TEXT("41472")&&!DriveProbe&&!DrivePhoto:BlockArgs==0;
   int32 CarrierArgs=0;
   for(const FString& Flag:Switches)if(Flag.StartsWith(TEXT("TickerCarrier")))++CarrierArgs;
   Exclusive&=CarrierTest?CarrierArgs==1&&FollowArgs==0&&PointArgs==0&&PhotoArgs==0&&SkipArgs==0
      &&(CarrierArg==TEXT("41472")||CarrierArg==TEXT("56318")):CarrierArgs==0;
   for(const FString& Flag:Switches)
    if(Flag.StartsWith(TEXT("S47"))&&!Flag.Equals(TEXT("S47TickerLiveTest"),ESearchCase::IgnoreCase)
       &&!Flag.Equals(TEXT("S47FreeformTest"),ESearchCase::IgnoreCase)&&!Flag.Equals(TEXT("S47Freeform"),ESearchCase::IgnoreCase)
       &&!Flag.Equals(TEXT("S47Relaunched"),ESearchCase::IgnoreCase))Exclusive=false;
   Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("FreeformTest"));
   if(!Exclusive||!FParse::Param(Line,TEXT("unattended"))||!FParse::Param(Line,TEXT("S47Freeform"))
      ||!FParse::Param(Line,TEXT("S47FreeformTest"))||!FParse::Value(Line,TEXT("UserDir="),User)
      ||!User.StartsWith(TEXT("/tmp/s47-ticker-"))||User.Len()!=22||User.Right(6).Contains(TEXT("/"))
      ||User.Contains(TEXT(".."))||!FPaths::IsUnderDirectory(Root,User)
      ||IFileManager::Get().DirectoryExists(*Root)||!IFileManager::Get().MakeDirectory(*Root,true))
   {
    UE_LOG(LogTemp,Error,TEXT("S47 ticker test rejected: use only -unattended -S47Freeform -S47FreeformTest -S47TickerLiveTest and a fresh /tmp/s47-ticker-XXXXXX profile"));
    bDone=true;FPlatformMisc::RequestExitWithStatus(false,1);return;
   }
  }
  Age+=FMath::Min(Dt,.2);
  if(Age>(BigTest?230.:DriveProbe&&Stage>=82?160.:75.)){Finish(false,FString::Printf(TEXT("ticker timeout waiting for stage %d"),Stage));return;}
  if(!M||!M->Web||!M->Web->IsLoaded()||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()
     ||!M->Freeform||!M->Freeform->Active()||!M->World||!M->UI||!M->Player)return;
  if(!M->IsFreeform()||!M->Flow->bDevRun||M->Flow->CaseId!=0)
  {Finish(false,TEXT("requires isolated Freeform developer case zero"));return;}
  auto& F=*M->Freeform;
  const FString Id=TEXT("ft_outpost_horizon_light");
  const FString Source=TEXT("ufo:")+Id;
  const auto JoinedFieldRow=[](const FString& Rule,const FString& Subject,S47LoudSlots::ESys Slot,int32 Night,bool Photo)
  {
   const auto Book=S47NightPage::Collect();
   const FString SlotKey=FString::Printf(TEXT("%s:%s"),S47LoudSlots::SysName(Slot),*Rule);
   if(Book.Night!=Night||!Book.Granted.Contains(SlotKey))return false;
   const auto Records=Book.Gaze.FilterByPredicate([&](const S47Gaze::FRecord& G){return G.Night==Night&&G.Id==Subject;});
   if(Records.Num()!=1||Records[0].Verdict!=S47Gaze::EVerdict::Seen)return false;
   const auto Lines=S47NightPage::Build(Book).FilterByPredicate([&](const S47NightPage::FRow& R)
    {return R.Id==Rule||R.Id==Subject;});
   return Lines.Num()==1&&Lines[0].Id==Rule&&Lines[0].bStarted&&Lines[0].bEnded&&Lines[0].bGaze
      &&Lines[0].Claim==S47NightPage::EClaim::Claimed&&Lines[0].Verdict==S47Gaze::EVerdict::Seen
      &&Lines[0].Secs==Records[0].Secs&&Lines[0].bPhoto==Photo&&(Photo?Lines[0].Secs<S47Gaze::SeenSecs:Lines[0].Secs>=S47Gaze::SeenSecs);
  };
  const auto Sys=S47LoudSlots::ESys::Light;
  const bool Lead=FS47FieldTicker::Busy(),Up=FS47HiveFieldManifest::Active();
  const bool Own=S47NightTally::Owns(Sys,Id);
  if(ReturnProbe)
  {
   using K=FS47SaroMoved::EKind;
   constexpr int32 Previous=23,Next=24;
   const FString Subject=TEXT("lure:barn_yard"),Finding=TEXT("field_manifest_d23_barn_yard");
   if(Stage==0)
   {
    if(Age<3.)return;
    FString Text;
    if(!Check(F.Day()==1&&!Lead&&!Up&&FFileHelper::LoadFileToString(Text,*(FPaths::ProjectSavedDir()/TEXT("CarrierProof.json"))),
       TEXT("fresh profile and existing Carrier save")))return;
    const auto Disk=S47J::Read(Text);
    if(!Disk){Finish(false,TEXT("missing or corrupt Carrier save"));return;}
    const auto Session=S47J::Obj(Disk,TEXT("freeform"));
    const auto MovedState=S47J::Obj(S47J::Obj(Session,TEXT("indoorDread")),TEXT("moved"));
    if(!Check(Session&&MovedState&&S47J::Str(Disk,TEXT("sessionMode"))==TEXT("freeform")&&S47J::Int(Session,TEXT("jobSeed"))==41472
       &&S47J::Int(MovedState,TEXT("owed"))==Previous&&!MovedState->HasField(TEXT("kind")),
       TEXT("prior photo session carries only a pending disturbance")))return;
    M->UI->Close(true);
    RestorePatch=[Disk](const S47J::FObj& O){O->Values=Disk->Values;};
    if(!Restore(TEXT("returned")))return;
    Go(1);return;
   }
   if(Age-At<.5)return;
   if(WindowProbe&&Stage>=7)
   {
    if(M->World->bBusy||FScreenshotRequest::IsScreenshotRequested())return;
    if(!M->Inter||!M->Hud||!F.Townsfolk||F.Day()!=Next||!F.RulesLive()||M->World->bDriving
       ||M->World->Area!=TEXT("diner")||M->Web->Area()!=TEXT("diner")||!F.HasFinding(Finding))
    {Finish(false,TEXT("lost Caliche or the saved lure before the night window"));return;}
    const FString Use=TEXT("town:gasWindow"),Who=TEXT("attendant"),Told=TEXT("attendant:rumor:barn:23");
    if(Stage==7)
    {
     const auto* It=M->Inter->Get(Use);
     if(!It||!It->Object){Finish(false,TEXT("no night window proxy"));return;}
     const FVector Center=It->Object.WorldPosition();
     const double X=Center.X+1.55;
     if(!Check(M->Player->Walkable(X,Center.Z),TEXT("walkable approach outside the station window")))return;
     M->Player->Place(X,Center.Z,UE_DOUBLE_HALF_PI);
     Go(71);return;
    }
    if(Stage==71)
    {
     // Place changes the walker immediately. The eye follows on its next tick.
     const auto* It=M->Inter->Get(Use);
     if(!It||!It->Object){Finish(false,TEXT("night window unloaded before aim"));return;}
     const FVector Center=It->Object.WorldPosition();
     const FVector Eye=S47Three::ToThree(M->Player->EyeUE());
     const FVector D=Center-Eye;
     UE_LOG(LogTemp,Display,TEXT("S47 Night window position %s, eye %s, bounds %s"),*Center.ToString(),*Eye.ToString(),*It->Object.WorldBox().ToString());
     M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
     Go(8);return;
    }
    const auto Said=F.Townsfolk->Save();
    const bool Asked=S47J::Int(S47J::Obj(Said,TEXT("saidDay")),*Who)==Next;
    const bool Barn=S47J::Strs(Said,TEXT("told")).Contains(Told);
    if(Stage==8)
    {
     if(Age-At<2.)return;
     // The window really closes while the attendant steps out or walks back.
     // Keep the normal schedule and wait at the glass. Never pin or move the NPC.
     if(!S47TownDay::StandsAt(Who,TEXT("gas.counter")))
     {
      if(Age-At>44.)Finish(false,TEXT("attendant did not return to the counter, target ")+S47TownDay::SpotNow(Who));
      return;
     }
     UE_LOG(LogTemp,Display,TEXT("S47 Night window staffed after %.2fs at clock %.2f"),Age-At,F.Clock());
     const FString Picked=M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE());
     if(!Check(!Barn&&!Asked&&M->Player->OnUse&&Picked==Use&&M->Inter->LabelOf(Picked)==TEXT("Night window"),
        TEXT("first interaction through the night window eye ray, hit ")+Picked))return;
     if(!Check(!F.HasFinding(TEXT("gearnote_d24_1")),TEXT("no prior gear note on the evening of the conversation")))return;
     M->Player->OnUse(Picked);Go(9);return;
    }
    const auto Panel=M->Hud->ModalWidget();
    const FString Heard=S47J::Str(S47J::Obj(Said,TEXT("lastSaid")),*Who);
    const FString Note=F.FindingText(TEXT("gearnote_d24_1"));
    if(!Note.StartsWith(TEXT("At 20:"))||Note.Len()<9||F.HasFinding(TEXT("gearnote_d24_2")))
    {Finish(false,TEXT("expected one new evening gear note while talking, found ")+Note);return;}
    const FString Receipt=TEXT("You write down the time: ")+Note.Mid(3,5)+TEXT(".");
    auto* Hud=M->Hud->HudWidget();
    int32 Count=0;
    const bool UpNow=Hud&&VisibleNotice(Hud->AsShared(),Receipt,Count);
    if(Stage==11)
    {
     if(Age-At<.6)return;
     if(!UpNow&&Age-At<6.)return;
     if(!Check(UpNow&&!Panel&&Asked&&Barn&&Snapshot&&S47J::Str(Snapshot,TEXT("note"))==Note,
        TEXT("watch receipt visible after leaving with one unchanged finding: ")+Receipt))return;
     Shot(TEXT("return-note"));Go(12);return;
    }
    if(Stage==12)
    {
     if(!Check(!Panel&&IFileManager::Get().FileSize(*(Root/TEXT("return-note.png")))>0,TEXT("watch receipt frame written")))return;
     Finish(true,TEXT("PARTIAL: positioned observer, night window conversation and deferred watch receipt."));return;
    }
    if(UpNow){Finish(false,TEXT("watch receipt overlaps the conversation"));return;}
    if(!Barn||!Asked||!Panel||!Heard.Contains(TEXT("lights out by the Alderete barn")))
    {Finish(false,TEXT("no first barn conversation at the window: ")+Heard);return;}
    if(Stage==9)
    {
     const FString Words=TEXT("\"")+Heard+TEXT("\"");
     TFunction<bool(TSharedRef<SWidget>)> Visible=[&](TSharedRef<SWidget> W)
     {
      if(!W->GetVisibility().IsVisible()||W->GetRenderOpacity()<=0.f)return false;
      if(W->GetTypeAsString()==TEXT("STextBlock"))
      {
       const auto Text=StaticCastSharedRef<STextBlock>(W);
       const auto Size=W->GetCachedGeometry().GetLocalSize();
       return Size.X>0&&Size.Y>0&&Text->GetColorAndOpacity().GetColor(FWidgetStyle()).A>.5f&&Text->GetText().ToString()==Words;
      }
      auto* Children=W->GetChildren();
      for(int32 I=0;Children&&I<Children->Num();++I)if(Visible(Children->GetChildAt(I)))return true;
      return false;
     };
     if(!Visible(Panel.ToSharedRef()))
     {
      if(Age-At<.75)return;
      if(Panel->GetTypeAsString()!=TEXT("SS47NpcSubs")||!Panel->OnKeyDown(Panel->GetCachedGeometry(),FKeyEvent(EKeys::Enter,FModifierKeysState(),0,false,0,0)).IsEventHandled())
      {Finish(false,TEXT("unexpected night window panel: ")+Panel->GetTypeAsString());return;}
      Go(9);return;
     }
     if(!Check(Asked&&Barn,TEXT("visible night window subtitle matches first stored statement: ")+Heard))return;
     Shot(TEXT("return-window"));Go(10);return;
    }
    if(!Check(Stage==10&&IFileManager::Get().FileSize(*(Root/TEXT("return-window.png")))>0,TEXT("window frame written")))return;
    Snapshot=S47J::New();S47J::Set(Snapshot,TEXT("note"),Note);
    if(!Panel->OnKeyDown(Panel->GetCachedGeometry(),FKeyEvent(EKeys::Escape,FModifierKeysState(),0,false,0,0)).IsEventHandled())
    {Finish(false,TEXT("night window did not accept leaving"));return;}
    Go(11);return;
   }
   auto* Moved=F.IndoorDread?F.IndoorDread->Moved():nullptr;
   const auto& History=FS47HiveFieldManifest::Consequences();
   if(!Moved||F.Seed()!=41472||History.Num()!=1||History[0].SourceId!=Subject||History[0].Night!=Previous
     ||!History[0].bFollowed||History[0].bNextNightAtSaro||!F.HasFinding(Finding)||!M->Night||!M->Night->Album
     ||M->Night->Album->Shots().Num()!=1||M->Night->Album->Shots()[0].GazeSeen!=Subject||Up||Lead
     ||M->World->Area!=TEXT("saro")||M->World->bDriving||M->Web->IsHidden())
   {Finish(false,TEXT("lost original photograph, consequence or SARO session"));return;}
   if(PrintProbe)
   {
    if(M->World->bBusy||FScreenshotRequest::IsScreenshotRequested())return;
    if(!M->Hud||!M->Inter||!F.Darkroom||!F.Director||F.Day()!=Previous)
    {Finish(false,TEXT("missing SARO lab session"));return;}
    auto& Album=*M->Night->Album;
    const auto& Original=Album.Shots()[0];
    if(Stage==1)
    {
     M->UI->Close(true);F.TestLiveRules();
     const auto View=Album.View(F.Clock());
     if(!Check(Original.LabStage==0&&Original.Grade==S47PhotoLoop::GradeClear&&Original.Text==S47PhotoOwn::EmptyCaption(true)
       &&!Original.Url.IsEmpty()&&!Original.bUnavailable&&View.Shots.Num()==1&&View.Shots[0].Url.IsEmpty()
       &&!View.Shots[0].Text.Contains(S47PhotoGaze::FieldCaption)&&S47PhotoOwn::PayAtOps()
       &&S47PhotoGaze::On()&&S47PhotoLoop::Grade(),TEXT("D334 exposed film, no preview or caption before development")))return;
     RetainedPhotoId=Original.Id;RetainedPhotoUrl=Original.Url;PhotoBudget=F.Budget();
     const auto* Bench=M->Inter->Get(TEXT("wetBench"));
     if(!Check(Bench&&bool(Bench->Object),TEXT("native wet bench loaded")))return;
     M->Web->SetDoorOpen(TEXT("lab"),false,true);F.Darkroom->SetSafelight(true,true);
     const FVector BenchAt=Bench->Object.WorldPosition();M->Player->Place(BenchAt.X,BenchAt.Z+1,0);
     Go(2);return;
    }
    if(Original.Id!=RetainedPhotoId||Original.Url!=RetainedPhotoUrl||Original.Grade!=S47PhotoLoop::GradeClear
      ||Original.Text!=S47PhotoOwn::EmptyCaption(true)||F.Budget()!=PhotoBudget)
    {Finish(false,TEXT("source exposure, grade or balance changed"));return;}
    if(Stage==2)
    {
     if(!Check(F.Darkroom->Block().IsEmpty()&&!M->Inter->LabelOf(TEXT("wetBench")).IsEmpty(),TEXT("wet bench usable under safelight")))return;
     FS47Darkroom::StepsForTest(TEXT("the Freeform test"));M->Inter->UseId(TEXT("wetBench"));Go(3);return;
    }
    if(Stage>=3&&Stage<=5)
    {
     const int32 Before=Stage-3;
     const FString Label=Before==0?TEXT("LOAD SEALED FILM INTO TANK"):Before==1?TEXT("TRANSFER CONTACT PRINT TO FIXER"):TEXT("COLLECT AND EXAMINE PRINT");
     TArray<TSharedRef<SButton>> Buttons;
     if(const auto Panel=M->Hud->ModalWidget())PhotoButtons(Panel.ToSharedRef(),Label,Buttons);
     if(!Check(Original.LabStage==Before&&Buttons.Num()==1&&Buttons[0]->IsEnabled(),TEXT("one wet-bench action: ")+Label))return;
#if !UE_BUILD_SHIPPING
     Buttons[0]->SimulateClick();
#else
     Finish(false,TEXT("wet bench test needs a development build"));return;
#endif
     if(!Check(Album.Shots().Num()==1&&Album.Shots()[0].LabStage==Before+1&&F.Budget()==PhotoBudget,
       TEXT("one processing step without payment")))return;
     Go(Stage+1);return;
    }
    if(Stage==6)
    {
     if(!Check(Original.IsDeveloped()&&M->Hud->ModalWidget().IsValid(),TEXT("developed field print at the wet bench")))return;
     Shot(TEXT("field-lab"));Go(7);return;
    }
    if(Stage==7)
    {
     M->UI->Close(true);
     if(!Restore(TEXT("field-developed")))return;
     Go(8);return;
    }
    if(Stage==8)
    {
     M->UI->Close(true);
     const auto View=Album.View(F.Clock());
     if(!Check(Original.LabStage==3&&View.Shots.Num()==1&&View.Shots[0].Dev==1.&&View.Shots[0].Url==RetainedPhotoUrl
        &&View.Shots[0].Text==S47PhotoGaze::FieldCaption&&View.Shots[0].Meta.Contains(TEXT("CLEAR / SEEN")),
        TEXT("developed notebook print matches its grade and seen subject after disk Continue")))return;
     bool Waiting=false;
     const auto Week=S47WardPhoto::Gather(M,Previous,Previous,Waiting);
     if(!Check(!Waiting&&Week.Num()==1&&Week[0].Id==RetainedPhotoId&&!Week[0].bRegistrable&&!S47WardPhoto::Good(Week[0])
        &&S47WardPhoto::Score(Week[0])==0.&&S47WardPhoto::Read(&Week[0],false).Contains(TEXT("against the dark")),
        TEXT("Ward can see the subject without awarding trust or a claim")))return;
     const FVector Ops=S47Three::ToThree(M->Web->PropLocation(TEXT("opsTerminal")));
     M->Player->Place(Ops.X,Ops.Z+1,0);Go(9);return;
    }
    if(Stage==9)
    {
     TArray<S47PhotoLoop::FFiled> Due;F.FiledPrints(Due);
     if(!Check(F.CanRegisterPhotoEvidence()&&Due.IsEmpty()&&F.Director->PhotoClaims().IsEmpty()
        &&F.PayFiledPrints()==0&&F.PayFiledPrints()==0&&F.Budget()==PhotoBudget,
        TEXT("powered OPS has no payable incident for this field photo, including repeat submission")))return;
     M->UI->NotebookAt(TEXT("photos"));M->Flow->OpenNotebook();Go(10);return;
    }
    if(Stage==10)
    {
     if(!Check(M->Hud->ModalWidget().IsValid(),TEXT("notebook open for screen inspection")))return;
     Shot(TEXT("field-album"));Go(11);return;
    }
    const auto Book=M->Hud->ModalWidget();
    if(!Book||Book->GetTypeAsString()!=TEXT("SS47Notebook")){Finish(false,TEXT("expected the photo notebook"));return;}
    if(Stage==11)
    {
     if(!Check(Book->OnKeyDown(Book->GetCachedGeometry(),FKeyEvent(EKeys::Enter,FModifierKeysState(),0,false,0,0)).IsEventHandled(),
        TEXT("native notebook accepts opening the selected print")))return;
     Go(12);return;
    }
    if(Stage==12)
    {
     bool Back=false,Grade=false,Caption=false;
     TFunction<void(TSharedRef<SWidget>)> Read=[&](TSharedRef<SWidget> W)
     {
      if(!W->GetVisibility().IsVisible()||W->GetRenderOpacity()<=0.f)return;
      if(W->GetTypeAsString()==TEXT("STextBlock"))
      {
       const auto Size=W->GetCachedGeometry().GetLocalSize();
       if(Size.X<=0||Size.Y<=0)return;
       const auto Line=StaticCastSharedRef<STextBlock>(W)->GetText().ToString();
       Back|=Line.Contains(TEXT("Back to the album"));
       Grade|=Line.Contains(TEXT("CLEAR / SEEN"));
       Caption|=Line==S47PhotoGaze::FieldCaption;
       return;
      }
      auto* Children=W->GetChildren();
      for(int32 I=0;Children&&I<Children->Num();++I)Read(Children->GetChildAt(I));
     };
     Read(Book.ToSharedRef());
     if(!Check(Back&&Grade&&Caption,TEXT("open print has back control, grade and caption for visual inspection")))return;
     Shot(TEXT("field-large"));Go(13);return;
    }
    if(!Check(Stage==13&&IFileManager::Get().FileSize(*(Root/TEXT("field-lab.png")))>0
       &&IFileManager::Get().FileSize(*(Root/TEXT("field-album.png")))>0
       &&IFileManager::Get().FileSize(*(Root/TEXT("field-large.png")))>0,TEXT("all three print frames written")))return;
    Finish(true,TEXT("PARTIAL: field print developed, restored and read at SARO"));return;
   }
   if(Stage==1)
   {
    M->UI->Close(true);F.TestLiveRules();
    if(!Check(F.Day()==Previous&&F.RulesLive()&&S47SaroDisturbed::On()&&Moved->OwedNight()==Previous
      &&Moved->PlacedKind()==K::None&&Moved->DoneNights().IsEmpty()&&!F.HasFinding(TEXT("saro_moved_first"))
      &&S47SaroDisturbed::After(F.Seed(),Previous,Next,0)&&F.TestAdvance(Previous*86400.+20.*3600.-F.Clock()),
      TEXT("loaded live debt and native draw, advance to next evening without forcing placement")))return;
    Go(2);return;
   }
   if(F.Day()!=Next||!F.RulesLive()){Finish(false,TEXT("wrong evening or rules"));return;}
   if(Stage==2)
   {
    if(Moved->PlacedKind()==K::None&&Moved->OwedNight()==Previous&&Age-At<20.)return;
    const auto Pending=Moved->Save();
    UE_LOG(LogTemp,Display,TEXT("S47 Carrier return: %s"),*S47J::Write(Pending));
    if(!Check(Moved->PlacedNight()==Next&&Moved->PlacedAfter()&&Moved->PlacedUntil()>F.Clock()
       &&Moved->OwedNight()==0&&!Moved->PlacedSeen()&&Moved->DoneNights().Num()==1&&Moved->DoneNights()[0]==Next
       &&S47J::Int(Pending,TEXT("room"),-1)==int32(FS47SaroMoved::ERoom::Control),
       TEXT("one native disturbance laid out of sight in control on night 24")))return;
    if(!F.Townsfolk||!F.EventPlaces||F.EventPlaces->TimesUsed(TEXT("barn"))!=1
       ||F.EventPlaces->LastNight(TEXT("barn"))!=Previous||F.EventPlaces->LastKind(TEXT("barn"))!=TEXT("lights"))
    {Finish(false,TEXT("missing previous night barn report"));return;}
    const auto Talk=F.Townsfolk->Candidates(TEXT("attendant"));
    const FString* Rumour=Talk.FindByPredicate([](const FString& Line){return Line.StartsWith(TEXT("rumor:barn:23 / "));});
    if(!Rumour||F.Townsfolk->Away(TEXT("attendant"))){Finish(false,TEXT("barn rumour unavailable on night 24"));return;}
    UE_LOG(LogTemp,Display,TEXT("S47 Carrier return attendant candidate: %s"),**Rumour);
    if(RadioProbe)
    {
     const auto Before=F.Townsfolk->Save();
     if(!Check(!S47J::Strs(Before,TEXT("told")).Contains(TEXT("attendant:rumor:barn:23"))
        &&S47J::Int(S47J::Obj(Before,TEXT("saidDay")),TEXT("attendant"))!=Next,
        TEXT("no cached barn line or previous conversation with the attendant today")))return;
    }
    const FString Spoken=WindowProbe?FString():F.Townsfolk->Gossip(TEXT("attendant"));
    if(!WindowProbe)UE_LOG(LogTemp,Display,TEXT("S47 Carrier return attendant first line: %s"),*Spoken);
    if(RadioProbe)
    {
     const auto Said=F.Townsfolk->Save();
     const FString Heard=Rumour->RightChop(FString(TEXT("rumor:barn:23 / ")).Len());
     if(!Check(Heard.Contains(TEXT("lights out by the Alderete barn"))&&Spoken==FS47Townsfolk::Speaker(TEXT("attendant"))+TEXT(": ")+Heard&&F.Townsfolk->Gossip(TEXT("attendant"))==Spoken
        &&S47J::Strs(Said,TEXT("told")).Contains(TEXT("attendant:rumor:barn:23"))
        &&S47J::Str(S47J::Obj(Said,TEXT("lastSaid")),TEXT("attendant"))==Heard
        &&S47J::Int(S47J::Obj(Said,TEXT("saidDay")),TEXT("attendant"))==Next,
        TEXT("attendant spoke the barn line first and retained it for the day")))return;
    }
    FVector Aim,Home;
    if(Moved->PlacedKind()==K::Mug&&F.Handling&&F.Handling->Coffee()>0&&F.Handling->MugWhere(Home,Aim))Aim.Y+=.08;
    else if(Moved->PlacedKind()==K::Chair&&Moved->ConsoleChairFloor(S47J::Int(Pending,TEXT("chair"),-1),Aim))Aim.Y+=.55;
    else {Finish(false,TEXT("expected physical mug or chair in control"));return;}
    // Position only after the room has changed. Gaze and discovery use normal sight checks.
    bool Placed=false;
    for(double Z:{1.55,1.9,1.2,2.3,-1.5})
    {
     if(!M->Player->Walkable(Aim.X,Aim.Z+Z))continue;
     M->Player->Place(Aim.X,Aim.Z+Z,Z>0?0.:UE_DOUBLE_PI);
     const FVector Offset=Aim-(M->Player->Pos+FVector(0,1.62,0));
     M->Player->Pitch=FMath::Atan2(Offset.Y,FVector2D(Offset.X,Offset.Z).Size());
     Placed=true;break;
    }
    if(!Check(Placed&&M->Night->Flashlight&&(M->Night->Flashlight->bOn||M->Night->Flashlight->Toggle()),
       TEXT("positioned inspector with actual flashlight in control")))return;
    Go(3);return;
   }
   if(Stage==3)
   {
    if(!Moved->PlacedSeen()&&Age-At<4.)return;
    Shot(TEXT("return-control"));Go(4);return;
   }
   if(FScreenshotRequest::IsScreenshotRequested())return;
   if(RadioProbe&&Stage==5)
   {
    if(!M->Radio||!M->CarRadio||!Snapshot){Finish(false,TEXT("lost truck radio or observation state"));return;}
    const auto Station=M->Radio->Stations.FindRef(TEXT("caliche"));
    const FString Line=TEXT("About that hum out by the Alderete barn last night. If it starts up again, hold the phone out the window. I'd like to hear it myself.");
    auto* Hud=M->Hud?M->Hud->HudWidget():nullptr;
    int32 Count=0;
    // SS47Hud::SyncToasts splits a caption into its label and the quoted words.
    // Require both on screen in the same frames as the live transmission.
    if(!Station||!Hud||!VisibleNotice(Hud->AsShared(),TEXT("RADIO"),Count)
       ||!VisibleNotice(Hud->AsShared(),TEXT("\"")+Line+TEXT("\""),Count))
    {
     S47J::Set(Snapshot,TEXT("visibleAt"),0.);
     if(Age-At>30.)Finish(false,TEXT("no visible nine o'clock 1420 AM follow-up at the parked truck"));
     return;
    }
    const double VisibleAt=S47J::Num(Snapshot,TEXT("visibleAt"));
    if(VisibleAt<=0.){S47J::Set(Snapshot,TEXT("visibleAt"),Age);return;}
    if(Age-VisibleAt<.3)return;
    const double Signal=Station->Strength(M->Radio->Clock,M->Radio->Time);
    if(!Check(M->RadioTest.IsEmpty()&&M->World->TruckHere()&&M->bCarNear&&M->CarRadio->Live()&&!M->CarRadio->Carrying()
       &&M->CarRadio->Station==TEXT("caliche")&&M->CarRadio->Power>0&&Station->Awake()&&Station->Listeners>0
       &&Station->OnAir()&&Signal>=.35&&Station->Seg().Kind==TEXT("talk")&&Station->Seg().Lines.Num()==1
       &&Station->Seg().Lines[0].At(M->Radio->Clock)==Line&&F.Clock()>=Previous*86400.+21.*3600.&&F.Clock()<Previous*86400.+22.*3600.,
       FString::Printf(TEXT("live nine o'clock follow-up on 1420 AM and visible caption, strength %.3f"),Signal)))return;
    Shot(TEXT("return-radio"));Go(6);return;
   }
   if(RadioProbe&&Stage==6)
   {
    if(!Check(IFileManager::Get().FileSize(*(Root/TEXT("return-radio.png")))>0,TEXT("radio frame written")))return;
    Finish(true,TEXT("PARTIAL: positioned observation, attendant gossip and live 1420 AM caption."));return;
   }
   FVector KeptAt,KeptHome;
   const bool StillHere=Moved->PlacedKind()==K::Mug?F.Handling&&F.Handling->Coffee()>0&&F.Handling->MugWhere(KeptHome,KeptAt):
      Moved->PlacedKind()==K::Chair&&Moved->ConsoleChairFloor(S47J::Int(Moved->Save(),TEXT("chair"),-1),KeptAt);
   if(!Check(Stage==4&&StillHere&&Moved->PlacedSeen()&&Moved->PlacedAfter()&&Moved->PlacedNight()==Next
      &&Moved->PlacedUntil()>F.Clock()&&IFileManager::Get().FileSize(*(Root/TEXT("return-control.png")))>0,
      TEXT("night 24 disturbance actually noticed by the production observer")))return;
   if(WindowProbe)
   {
    M->World->PlaceTruck(TEXT("diner"));M->World->Enter(TEXT("diner"));Go(7);return;
   }
   if(RadioProbe)
   {
    if(!Check(M->World->TruckHere()&&M->CarRadio&&M->Radio&&M->RadioTest.IsEmpty()&&F.TestAdvance(Previous*86400.+21.*3600.-F.Clock()),
       TEXT("advance to nine with a real truck and no test radio")))return;
    const FVector Truck=M->World->TruckHere()->Group.WorldPosition();
    M->Player->Place(Truck.X,Truck.Z+3.,0.);
    M->Player->Pitch=0.;
    Snapshot=S47J::New();
    M->CarRadio->Set(true,TEXT("caliche"));
    Go(5);return;
   }
   Finish(true,TEXT("PARTIAL: Carrier save to next evening, native disturbance and positioned observation."));return;
  }
  if(BigTest&&Stage>=90)
  {
   auto* H=F.Happenings.Get();
   const auto Spine=S47LoudSlots::ESys::Spine;
   const FString Key=TEXT("big_night");
   const double Hour=FS47Happenings::NightHour(F.Clock());
   const int32 Bucket=FMath::FloorToInt(Hour*2.);
   if(Stage==95&&!F.RulesLive())F.TestLiveRules();
   if(!H||F.Seed()!=6938||FS47FreeformSession::NightOf(F.Clock())!=2||!F.RulesLive()||F.InTutorial()
      ||M->Web->Area()!=TEXT("saro")||!H->BigOwns(2)||H->BigHas(TEXT("forced"))||H->BigHas(TEXT("unseen"))
      ||Lead||Up||FS47FieldTicker::Save()||FS47FieldTicker::PreRollAllows(M,F,2,Hour)
      ||!FS47HiveFieldManifest::Consequences().IsEmpty())
   {Finish(false,FString::Printf(TEXT("M7 guard failed stage %d hour %.6f lead %d up %d"),Stage,Hour,int32(Lead),int32(Up)));return;}
   const auto Rows=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E)
    {return E.Night==2&&E.Sys==Spine&&E.What==Key;});
   const bool HeldByBig=S47NightTally::Owns(Spine,Key);
   if(Stage==91&&!H->BigLive()){if(Bucket!=53)Finish(false,TEXT("M7 never started in bucket 53"));return;}
   if(Stage<=93||(Stage==94&&H->BigLive()))
   {
    FVector Site;
    if(!H->BigLive()||H->BigHappened()!=2||!HeldByBig||!S47NightTally::Busy()||S47NightTally::Active()!=1
       ||Rows.Num()!=1||Rows[0].End>=0||!Rows[0].bExempt||!S47LoudSlots::Tonight().Had(Spine,Key)||!H->LiveAt(Site))
    {Finish(false,TEXT("M7 missing live location, sole tally or spine slot"));return;}
    const FVector Aim=Site+FVector(0,220,0)-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
    M->Player->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);M->Player->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
    if(Stage==91)
    {
     if(!Check(Bucket==53&&Hour>=26.92436,TEXT("unforced M7 holds Spine before bucket boundary")))return;
     Go(92);
    }
    if(Stage==92&&Bucket==54)
    {
     if(!Check(!FS47FieldTicker::Save()&&!Lead&&!Up,TEXT("live M7 crossed 03:00 without consuming a roll or spawning")))return;
     Go(93);
    }
    if(Stage==93&&H->BigCameUp()&&H->BigHas(TEXT("seen")))
    {
     if(!Check(!FScreenshotRequest::IsScreenshotRequested()&&H->BigHas(TEXT("turned")),
        TEXT("live climax seen at SARO after array turned")))return;
     Shot(TEXT("big-climax"));Go(94);
    }
    return;
   }
   if(Stage==95&&Age-At<2.)return;
   const auto State=S47J::Obj(H->Save(),TEXT("big"));
   if(!Check(State&&S47J::Int(State,TEXT("night"))==2&&S47J::Int(State,TEXT("variant"),-1)==0
      &&!S47J::Str(State,TEXT("place")).IsEmpty()&&H->BigHappened()==2&&!H->BigLive()&&!HeldByBig
      &&H->BigHas(TEXT("seen"))&&H->BigHas(TEXT("turned"))&&H->BigHas(TEXT("array"))
      &&F.HasFinding(TEXT("landing_seen_d2_wide"))&&F.HasFinding(TEXT("array_burst_d2_turn"))
      &&IFileManager::Get().FileSize(*(Root/TEXT("big-climax.png")))>0,TEXT("settled M7 with array, sighting, evidence and screenshot")))return;
   if(Stage==94)
   {
    if(!Check(Rows.Num()==1&&Rows[0].End>Rows[0].Start&&Rows[0].Why==TEXT("big night over"),
       TEXT("single M7 End after normal completion")))return;
    Snapshot=State;
    if(!Restore(TEXT("ticker-big")))return;
    Go(95);return;
   }
   if(Stage!=95||!Snapshot){Finish(false,TEXT("unexpected M7 stage"));return;}
   bool Same=Restores==2&&S47J::Str(State,TEXT("place"))==S47J::Str(Snapshot,TEXT("place"));
   for(const TCHAR* Field:{TEXT("x"),TEXT("z"),TEXT("clock"),TEXT("az"),TEXT("el")})
    Same&=FMath::IsNearlyEqual(S47J::Num(State,Field),S47J::Num(Snapshot,Field),.0001);
   // LoadBig intentionally drops an in-flight hail. No pending call may be replayed.
   for(const FString& Flag:S47J::Strs(Snapshot,TEXT("follow")))Same&=Flag==TEXT("hail")?!H->BigHas(Flag):H->BigHas(Flag);
   if(!Check(Same,TEXT("disk Continue retains site, bearing, clock, follow flags and does not replay M7")))return;
   Finish(true,TEXT("PARTIAL M7, live ticker exclusion, evidence and disk Continue"));return;
  }
  if(Stage==0)
  {
   if(Age<3.)return;
   if(!Check(F.Day()==1&&F.Clock()<19*3600.&&M->Web->Area()==TEXT("saro")&&!Lead&&!Up&&!S47NightTally::Busy(),
      TEXT("fresh first morning at SARO, no existing loud act")))return;
   M->UI->Close(true);
   RestorePatch=[PointSeed,Garage=DriveProbe||BlockTest](const S47J::FObj& State)
   {
    if(const auto Session=S47J::Obj(State,TEXT("freeform")))S47J::Set(Session,TEXT("jobSeed"),PointSeed);
    if(Garage)
    {
     // Dev starts park outside. Reproduce StartGame's closed garage and Jeep before Continue.
     auto Wing=S47J::Obj(State,TEXT("eastWingDoors")),Jeep=S47J::Obj(State,TEXT("truckPose"));
     if(!Wing||!Jeep)return; // the garage and pose assertions below must still pass
     S47J::Set(Wing,TEXT("personnel"),false);S47J::Set(Wing,TEXT("service"),false);
     S47J::Set(Wing,TEXT("garage"),0.);S47J::Set(Wing,TEXT("garageUp"),false);
     S47J::Set(Jeep,TEXT("at"),TEXT("saro"));S47J::Set(Jeep,TEXT("x"),35.4);
     S47J::Set(Jeep,TEXT("y"),0.);S47J::Set(Jeep,TEXT("z"),-.4);S47J::Set(Jeep,TEXT("h"),UE_DOUBLE_PI);
    }
   };
   if(!Restore(TEXT("ticker-seed")))return;
   Go(1);return;
  }
  if(Stage==1)
  {
   if(Age-At<.5)return;
   M->UI->Close(true);F.TestEndFirstShift();F.TestLiveRules();
   if(BigTest)
   {
    UWorld* W=M->Web->GetWorld();
    if(!Check(IsValid(W)&&S47CountyMap::IsCountyE(W)
       &&F.Happenings&&F.Seed()==6938&&S47NightTally::Seed(0)==6938&&F.RulesLive()&&!F.InTutorial()
       &&S47NightTally::OneTallyOn()&&S47LoudSlots::On()&&S47NightShape::On()&&!F.Happenings->BigHappened()
       &&!F.Happenings->EventOn()&&!Lead&&!Up&&!S47NightTally::Busy()&&!FS47FieldTicker::Save(),
       TEXT("Main ready with fresh M7 planner and live rules")))return;
    // M7's developer opt-in. Never start, force, end or clear the act in the driver.
    F.Happenings->DevBigNatural();
    const auto Plan=F.Happenings->BigPlan();
    const auto* Draw=FS47FieldTicker::PickForRoll(6938,2,27.,TSet<FName>(),true);
    if(!Check(Plan.Night==2&&Plan.Variant==0&&FMath::IsNearlyEqual(Plan.Hour,26.92437,.00001)
       &&F.Happenings->BigOwns(2)&&Draw&&Draw->Id==FName(TEXT("ft_substation_arc")),
       TEXT("M7 night two, seed-only control draw for bucket 54 is ft_substation_arc")))return;
    M->Player->Place(7.,19.,UE_DOUBLE_PI);
    // As in the M7 sweep, enter at the planned hour. Check exclusion now, before
    // StepBigDue can start the act and make the general busy gate sufficient.
    if(!Check(F.TestAdvance(86400.+Plan.Hour*3600.-F.Clock()),TEXT("entered bucket 53 at the planned time")))return;
    Go(90);
    const double Scheduled=FS47Happenings::NightHour(F.Clock());
    if(!Check(FS47FreeformSession::NightOf(F.Clock())==2&&FMath::FloorToInt(Scheduled*2.)==53
      &&F.Happenings->BigOwns(2)&&!F.Happenings->BigLive()&&!F.Happenings->BigHappened()
      &&!F.Happenings->BigHas(TEXT("forced"))&&!F.Happenings->BigHas(TEXT("unseen"))
      &&!S47NightTally::Owns(S47LoudSlots::ESys::Spine,TEXT("big_night"))
      &&!S47NightTally::Events().ContainsByPredicate([](const S47NightTally::FEvent& E)
       {return E.Night==2&&E.Sys==S47LoudSlots::ESys::Spine&&E.What==TEXT("big_night");})
      &&!FS47FieldTicker::Save()&&FS47HiveFieldManifest::Consequences().IsEmpty()
      &&FS47FieldTicker::PreRollAllows(M,F,1,Scheduled)&&!FS47FieldTicker::PreRollAllows(M,F,2,Scheduled),
       TEXT("pre-roll permitted by other gates and refused for the planned night")))return;
    Go(91);return;
   }
   if(CarrierTest)
   {
    if(DriveProbe||BlockTest)
    {
     const auto* Pickup=M->Inter?M->Inter->Get(TEXT("fieldCamera")):nullptr;
     if(!Check(M->FieldCamera&&!M->FieldCamera->bHave&&Pickup&&bool(Pickup->Use),TEXT("photolab fixture pickup available")))return;
     // Before the seeded night and before the measured journey. Use the same camera fixture as ActivePhoto.
     M->Player->Place(17.25,-1.9,0);
     Pickup->Use();
     M->Player->Place(37.5,3.6,UE_DOUBLE_PI);
     if(!Check(M->FieldCamera->bHave&&!M->FieldCamera->bRaised&&M->Night&&M->Night->Album&&M->Night->Album->Left()>0,
       TEXT("collected field camera and film before Carrier window")))return;
    }
    if(!Check(F.Seed()==PointSeed&&S47NightTally::Seed(0)==PointSeed&&F.RulesLive()&&!F.InTutorial()
       &&S47HiveLures::On()&&S47NightTally::OneTallyOn()&&S47NightShape::On()&&S47LoudSlots::On()
       &&FS47HiveFieldManifest::Consequences().IsEmpty()&&F.TestAdvance(22.*86400.+22.55*3600.-F.Clock()),
       TEXT("live rules on before the night 23 carrier window")))return;
    Go(80);return;
   }
   if(ActivePhoto)
   {
    if(!Check(M->Inter&&M->Night&&M->Night->Album&&M->FieldCamera&&M->PhotoLab&&!M->FieldCamera->bHave
       &&S47Gaze::LogOn()&&S47PhotoGaze::On()&&S47PhotoLoop::Grade()&&!F.HasFinding(TEXT("field_manifest_d1_east_ridge")),
       TEXT("fresh camera, no ridge finding and ordinary photo grading and gaze enabled")))return;
    const FVector Prev=M->Player->Pos;const double Heading=M->Player->Yaw;
    M->Player->Place(17.25,-1.9,0);
    const auto* Pickup=M->Inter->Get(TEXT("fieldCamera"));
    if(!Check(Pickup&&bool(Pickup->Use),TEXT("photolab camera interaction exists")))return;
    Pickup->Use();
    M->Player->Place(Prev.X,Prev.Z,Heading);
    CameraShots=M->Night->Album->Shots().Num();CameraFilm=M->Night->Album->Left();
    if(!Check(M->FieldCamera->bHave&&!M->FieldCamera->bRaised&&CameraShots==0&&CameraFilm>0,
       TEXT("production pickup supplied camera with fresh album and loaded film")))return;
   }
   // Enter the Signs phase after the separate 18:30-19:15 dusk visit window, before roll bucket 39.
   // A missed dusk reschedules normally. Never interrupt an active visit or bypass live rules.
   if(!PointCase.IsEmpty())
   {
    const double Dusk=(AirPoint?8.*86400.:Culvert?86400.:Arc||North||PointCase==TEXT("windmill_pad")?0.:5.*86400.)+19.35*3600.;
    if(!Check(F.Seed()==PointSeed&&S47NightTally::Seed(0)==PointSeed&&S47NightTally::OneTallyOn()&&S47NightShape::On()
       &&S47LoudSlots::On()&&FS47HiveFieldManifest::Consequences().IsEmpty()&&F.TestAdvance(Dusk-F.Clock()),
       TEXT("live seeded point at dusk: ")+PointCase))return;
    if(OncePoint)
    {
     if(!Check(M->World->Area==TEXT("saro")&&M->Web->Area()==TEXT("saro")&&!M->World->bDriving,
        TEXT("one-shot starts on foot at SARO")))return;
     if(ArroyoPoint)
     {
      M->World->Enter(TEXT("road"));
      const auto* Wash=F.EventPlaces?F.EventPlaces->Find(TEXT("land:wash_mine")):nullptr;
      if(!Check(Wash&&FMath::Abs(Wash->X+686.769553)<.01&&FMath::Abs(Wash->Z-1613.230447)<.01,
         TEXT("live mine wash matches the surveyed approach")))return;
      M->Player->Place(8000.+Wash->X,Wash->Z,1.77);
     }
     else M->Player->Place(-4.,-15.5,-1.835);
    }
    if(RoadPoint)
    {
     if(!Check(M->World->Area==TEXT("saro")&&M->Web->Area()==TEXT("saro")&&!M->World->bDriving,
        TownPoint?TEXT("town point begins at SARO before road entry"):Bearing?TEXT("bearing begins at SARO before road entry"):TEXT("T02 starts on foot at SARO before road entry")))return;
     M->World->Enter(TEXT("road"));
     if(Pole)M->Player->Place(8006.5,2181.274600963705,-2.626043646);
     else if(Edge)M->Player->Place(8000.,2255.,-2.999228963);
     else if(Bearing)M->Player->Place(8000.,580.,0.);else M->Player->Place(7879.,520.5,PI);
     if(RoadCycle)
     {
      // Web-only transition, not player travel. Enter flushes level visibility synchronously.
      auto* CycleWeb=M->Web.Get();
      UWorld* CycleWorld=CycleWeb->GetWorld();
      const auto* OldNode=CycleWeb->Node(1824);
      const auto* OldRoot=OldNode?CycleWeb->Node(OldNode->Parent):nullptr;
      auto* OldStrip=OldNode?Cast<UStaticMeshComponent>(OldNode->Comp.Get()):nullptr;
      if(!CycleWorld||CycleWeb->Area()!=TEXT("road")||M->World->Area!=TEXT("road")||M->World->bDriving
         ||!OldRoot||OldRoot->Name!=TEXT("oldroad")||!OldStrip||OldStrip->GetOwner()!=CycleWeb
         ||!OldStrip->GetStaticMesh()||OldStrip->GetStaticMesh()->GetPathName()!=TEXT("/Game/Web/Geo/geo_010/StaticMeshes/g1240.g1240"))
      {Finish(false,TEXT("missing original N1824 road fixture"));return;}
      const FVector AtStrip(800221.4000136,38224.,-207.240592),UpStrip(0,0,5);
      const TCHAR* Phases[]={TEXT("road"),TEXT("diner"),TEXT("roswell"),TEXT("road")};
      bool CycleOk=true;
      for(int32 Phase=0;Phase<4;++Phase)
      {
       if(Phase)CycleWeb->Enter(Phases[Phase]); // always restore before reporting any failure
       const bool InOld=Phase==2;
       const bool CycleState=CycleWeb->Area()==Phases[Phase]&&M->World->Area==TEXT("road")&&!M->World->bDriving
         &&IsValid(OldStrip)&&OldStrip->IsRegistered()&&CycleWeb->NodeOf(OldStrip)==1824
         &&OldStrip->IsVisible()==InOld&&!OldStrip->bHiddenInGame&&!CycleWeb->IsHidden()
         &&CycleWeb->OutOfArea(OldStrip)!=InOld&&OldStrip->GetCollisionEnabled()==ECollisionEnabled::QueryOnly
         &&OldStrip->GetCollisionResponseToChannel(ECC_Visibility)==(InOld?ECR_Block:ECR_Ignore);
       for(bool Precise:{false,true})
       {
        FCollisionQueryParams CycleQ(SCENE_QUERY_STAT(S47Area168),Precise);
        FHitResult Surface,Extra;
        const bool HasSurface=CycleWorld->LineTraceSingleByChannel(Surface,AtStrip+UpStrip,AtStrip-UpStrip,ECC_Visibility,CycleQ);
        auto* Strip=Surface.GetComponent();
        const auto* StripOwner=Surface.GetActor();
        if(Strip)CycleQ.AddIgnoredComponent(Strip);
        const bool More=CycleWorld->LineTraceSingleByChannel(Extra,AtStrip+UpStrip,AtStrip-UpStrip,ECC_Visibility,CycleQ);
        const bool PhaseOk=CycleState&&HasSurface&&Strip&&StripOwner&&!More&&!Surface.bStartPenetrating
          &&Surface.ImpactNormal.Z>.95&&Surface.ImpactPoint.Equals(FVector(AtStrip.X,AtStrip.Y,!InOld&&RoadEdit?-207.2913707:AtStrip.Z),.012)
          &&Strip->IsRegistered()&&Strip->IsVisible()&&!Strip->bHiddenInGame&&!StripOwner->IsHidden()
          &&(InOld?Strip==OldStrip:Strip!=OldStrip&&StripOwner->ActorHasTag(TEXT("S47Scope.RoadOnly"))
             &&StripOwner->GetRootComponent()==Strip&&StripOwner->GetLevel()->bIsVisible);
        CycleOk&=PhaseOk;
        UE_LOG(LogTemp,Display,TEXT("S47 area168 webOnly=1 phase=%d web=%s playerArea=%s complex=%d node=1824 state=%d oldHit=%d extra=%d z=%.6f ok=%d part=%s"),
          Phase,*CycleWeb->Area(),*M->World->Area,int32(Precise),int32(CycleState),int32(Strip==OldStrip),int32(More),
          Surface.ImpactPoint.Z,int32(PhaseOk),*GetPathNameSafe(Strip));
       }
      }
      if(!CycleOk){Finish(false,TEXT("N1824 visibility or collision across Web areas"));return;}
     }
    }
    Go(2);return;
   }
   if(!Check(F.Seed()==1&&S47NightTally::Seed(0)==1&&S47NightTally::OneTallyOn()&&S47NightShape::On()
      &&FS47HiveFieldManifest::Consequences().IsEmpty()&&F.TestAdvance(19.35*3600.-F.Clock()),
      TEXT("seed one and empty history, live shape and tally at dusk")))return;
   Go(2);return;
  }
  // Explicit pilot seeds and clock jumps only. The production roll, warning and gaze own the encounter.
  if(!PointCase.IsEmpty())
  {
   const bool Gate=PointCase==TEXT("gate_west"),Orb=Edge||PointCase==TEXT("windmill_pad");
   const FName AreaKey=Apron?FName(TEXT("saro")):ArroyoPoint?FName(TEXT("land")):TownPoint?FName(TEXT("town")):RoadPoint?FName(TEXT("road")):Gate||North?FName(TEXT("saro")):FName(TEXT("farm"));
   const FName KindKey=OncePoint?FName(TEXT("lure")):Pole?FName(TEXT("stage")):RoadPoint||Gate||Orb?FName(TEXT("lure")):FName(TEXT("stage"));
   const FName PointKey(*PointCase);
   const FString Incident=Apron?TEXT("ft_yard_cable_snap"):ArroyoPoint?TEXT("ft_deep_arroyo_signal"):Pole?TEXT("ft_dusk_relay_light"):Edge?TEXT("ft_town_beacon"):Bearing?TEXT("ft_road_df_bearing"):Arc?TEXT("ft_substation_arc"):Culvert?TEXT("ft_road_coyote"):North?TEXT("ft_brush_wind"):Orb?TEXT("ft_farm_df_hum"):Gate?TEXT("ft_saro_fence_watcher"):TEXT("ft_farm_crawler");
   const FString ExpectedSource=(Apron||Triangle||Orb?TEXT("ufo:"):TEXT("body:"))+Incident;
   const auto Channel=Apron?S47LoudSlots::ESys::Light:ArroyoPoint?S47LoudSlots::ESys::Trope:Triangle?S47LoudSlots::ESys::Hook:North?S47LoudSlots::ESys::Trope:Orb||Arc?S47LoudSlots::ESys::Light:S47LoudSlots::ESys::Dread;
   const int32 N=AirPoint?9:Arc||Orb||North?1:Culvert?2:6;
   const double Hour=ArroyoPoint?24.1:Apron||AirPoint?21.1:Arc?19.65:Culvert?20.6:Orb||North?20.1:22.1;
   const auto* Entry=FS47FieldTicker::FindDef(FName(*Incident));
   const FVector TownEye=Pole?FVector(800650.,218127.460096,1028.262386):FVector(800000.,225500.,1278.957489);
   const FVector OnceEye=Apron?FVector(-400,-1550,100):FVector(731323.044738,161323.044738,81.587329);
   const FVector Raw=Apron?FVector(1040,-1160,0):ArroyoPoint?FVector(728000,162000,-176.568420):Pole?FVector(801500.,219627.460096,2045.550424):Edge?(EdgeShift?FVector(800870.,231500.,1274.590387):FVector(800860.,231500.,1274.720848)):Bearing?FVector(800000.,52000.,-237.55594009467043):Arc?FVector(788000.,52900.,10.):Culvert?FVector(788200.,52780.,-65.):North?FVector(400.,-1960.,-62.):Gate?FVector(-900.,-1750.,-62.):Orb?FVector(814708.739408,21109.504053,-73.4104):FVector(812800.,16000.,-40.2397);
   const FVector AtSaro=Apron||Gate||North?Raw:Raw+FVector(-802400.,30000.,0.);
   const FVector WarningUE=RoadPoint?Raw:AtSaro;
   const FString AlarmLeg=ArroyoPoint||RoadPoint?TEXT("road"):TEXT("saro");
   if(Stage==2)
   {
    if(Age-At<.4)return;
    UWorld* W=M->Web->GetWorld();
    auto& Reg=FS47AnchorRegistry::Get();Reg.RefreshIfNeeded(W);
    const auto* A=Reg.Find(AreaKey,KindKey,PointKey);
    const bool bCounty=S47CountyMap::IsCountyE(W);
    const bool bExpectedPointLayer=bCounty
       &&(((Apron||Gate||North)&&A&&A->Actor.IsValid()&&A->Actor->GetLevel()==S47CountyMap::FindLayer(W,S47CountyMap::Saro))
         ||(TownPoint&&A&&A->Actor.IsValid()&&(A->Actor->GetLevel()==S47CountyMap::FindLayer(W,S47CountyMap::Fuel)||A->Actor->GetLevel()==S47CountyMap::FindLayer(W,S47CountyMap::Radio))));
    if(!Check(W&&bCounty
       &&M->Web->Area()==AlarmLeg&&A&&A->Source==S47AnchorRegistry::ESource::LiveActor
       &&A->Actor.IsValid()&&A->Actor->GetWorld()==W&&A->Actor->IsA<ATargetPoint>()
       &&bExpectedPointLayer
       &&A->Actor->ActorHasTag(FName(*(TEXT("S47Anchor.")+AreaKey.ToString()+TEXT(".")+KindKey.ToString()+TEXT(".")+PointCase)))
       &&A->Actor->GetActorLocation().Equals(Raw,.1)&&A->bHasWorldUE&&A->WorldUE.Equals(Raw,.1)&&A->bHasAreaPosThree
       &&S47Three::ToUE(S47FieldFrame::Scene(*A,TEXT("saro"))).Equals(AtSaro,.1),
       TEXT("authored main-world actor and SARO projection: ")+PointCase))return;
    if(T02)
    {
     TWeakObjectPtr<UStaticMeshComponent> OriginalWeb965;
     int32 Node965=INDEX_NONE;
     for(int32 Pass965=0;Pass965<(FenceCycle965?2:1);++Pass965)
     {
     const FName Tag(*(TEXT("S47Anchor.road.lure.")+PointCase));
     // The road actor is the authority. A matching root alone cannot exclude
     // a live Web child or a second projection blocking the original spot.
     int32 Tagged=0,Fences=0,VisibleFences=0,TraceFences=0,WebFences=0;
     UStaticMeshComponent *MapFence=nullptr,*WebFence=nullptr;
     for(ULevel* L:W->GetLevels())if(IsValid(L)&&L->bIsVisible)for(AActor* P:L->Actors)if(IsValid(P))
     {
      if(P->ActorHasTag(Tag))++Tagged;
      TInlineComponentArray<UStaticMeshComponent*> Candidates(P);
      for(auto* C:Candidates)
      {
       if(!IsValid(C)||!C->IsRegistered()||!C->GetStaticMesh()
          ||C->GetStaticMesh()->GetPathName()!=TEXT("/Game/Substation/SM_Substation_Fence.SM_Substation_Fence"))continue;
       const bool Drawn=!P->IsHidden()&&C->IsVisible()&&!C->bHiddenInGame;
       const bool Blocks=P->GetActorEnableCollision()&&C->IsQueryCollisionEnabled()
          &&C->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block;
       if(Drawn)++VisibleFences;
       if(Blocks)++TraceFences;
       if(Drawn&&Blocks&&L==A->Actor->GetLevel()&&C==P->GetRootComponent()
          &&C->GetComponentTransform().TransformPosition(FVector(1000,720,120)).Equals(FVector(788000,52900,10),.1)){++Fences;MapFence=C;}
       if(P==M->Web.Get()){++WebFences;WebFence=C;}
       UE_LOG(LogTemp,Display,TEXT("S47 substation fence %s drawn=%d trace=%d at=%s"),
          *C->GetPathName(),int32(Drawn),int32(Blocks),*C->GetComponentLocation().ToString());
      }
     }
     if(VisibleFences!=1||TraceFences!=1||Fences!=1)
     {Finish(false,FString::Printf(TEXT("substation fence owners=%d drawn=%d trace=%d"),Fences,VisibleFences,TraceFences));return;}
     // Side post at local (9.2,0). No gate upright shares this ray.
     const FVector PostFrom(788050,53621,10),PostTo(788110,53621,10);
     FHitResult RoadHit,CameraHit;
     const FCollisionQueryParams PostQuery(SCENE_QUERY_STAT(S47T02Post),true);
     const auto* FenceNode=WebFence?M->Web->Node(M->Web->NodeOf(WebFence)):nullptr;
     if(!MapFence||WebFences!=1||!FenceNode||FenceNode->Name!=TEXT("prop:substationFence")
        ||FenceNode->Parent!=M->Web->Handle(TEXT("world.legs.road.area.group"))
        ||!WebFence->ComponentHasTag(TEXT("S47.JunctionFenceMasked"))||!WebFence->bHiddenInGame||WebFence->CastShadow
        ||WebFence->GetCollisionEnabled()!=ECollisionEnabled::QueryOnly
        ||WebFence->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Ignore
        ||WebFence->GetCollisionResponseToChannel(ECC_GameTraceChannel1)!=ECR_Ignore
        ||!W->LineTraceSingleByChannel(RoadHit,PostFrom,PostTo,ECC_Visibility,PostQuery)||RoadHit.GetComponent()!=MapFence
        ||!WebFence->LineTraceComponent(CameraHit,PostFrom,PostTo,PostQuery)||CameraHit.GetComponent()!=WebFence
        ||!RoadHit.ImpactPoint.Equals(CameraHit.ImpactPoint,.1)||FMath::Abs(RoadHit.ImpactPoint.X-788080)>5.)
     {Finish(false,TEXT("T02 road fence visibility or Web camera occluder"));return;}
     UE_LOG(LogTemp,Display,TEXT("S47 T02 fence post map=%s camera=%s impact=%s shadow=0"),
        *MapFence->GetPathName(),*WebFence->GetPathName(),*RoadHit.ImpactPoint.ToString());
     if(FenceCycle965)
     {
      FCollisionQueryParams OtherQuery965=PostQuery;
      OtherQuery965.AddIgnoredComponent(MapFence);
      FHitResult OtherHit965;
      if(W->LineTraceSingleByChannel(OtherHit965,PostFrom,PostTo,ECC_Visibility,OtherQuery965))
      {Finish(false,TEXT("T02 secondary road blocker: ")+GetPathNameSafe(OtherHit965.GetComponent()));return;}
      const int32 Index965=M->Web->NodeOf(WebFence);
      if(Index965==INDEX_NONE||FenceNode->Comp.Get()!=WebFence||!WebFence->IsVisible()||M->Web->OutOfArea(WebFence)
         ||(Pass965&&(Index965!=Node965||OriginalWeb965.Get()!=WebFence)))
      {Finish(false,TEXT("T02 changed road Web node"));return;}
      UE_LOG(LogTemp,Display,TEXT("S47 T02 cycle road pass=%d node=%d masked=1"),Pass965,Index965);
     }
     TInlineComponentArray<UStaticMeshComponent*> Parts(M->Web.Get());
     // The field kit replaces the four visible cubes. Only their collision and use traces stay live.
     int32 Kits=0,Blockers=0;
     for(const FS47Rect& B:M->Web->Colliders())if(B.bEnabled&&B.Id==TEXT("substation:t02:culvert"))
     {
      if(B.MinX!=7881.15||B.MaxX!=7882.85||B.MinZ!=527.4||B.MaxZ!=528.4)
      {Finish(false,TEXT("unexpected T02 culvert collision extent"));return;}
      ++Blockers;
     }
     const FTransform FieldPose(FRotator(0,180,0),FVector(789000,53620,-110));
     for(auto* C:Parts)if(IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&C->GetStaticMesh()
        &&C->GetStaticMesh()->GetPathName()==TEXT("/Game/SubstationField/SM_SubstationField_Culvert.SM_SubstationField_Culvert"))
      if(const auto* Node=M->Web->Node(M->Web->NodeOf(C));Node&&Node->Name==TEXT("substationField:SM_SubstationField_Culvert")
         &&!M->Web->OutOfArea(C)&&C->GetComponentTransform().Equals(FieldPose,.001)&&C->GetCollisionEnabled()==ECollisionEnabled::NoCollision)++Kits;
     auto Part=[&](const TCHAR* PartName,FVector ExpectedLocation,FVector ExpectedScale)
     {
      int32 Matches=0;
      for(auto* C:Parts)if(IsValid(C)&&C->IsRegistered()&&!C->IsVisible()&&C->bHiddenInGame&&!C->CastShadow&&C->GetStaticMesh())
       if(const auto* Node=M->Web->Node(M->Web->NodeOf(C));Node&&Node->Name==PartName&&!M->Web->OutOfArea(C)
          &&C->GetComponentLocation().Equals(ExpectedLocation,.1)&&C->GetCollisionEnabled()==ECollisionEnabled::QueryOnly
          &&C->GetCollisionResponseToChannel(ECC_GameTraceChannel1)==ECR_Block
          &&M->Web->ObjAt(M->Web->NodeOf(C)).Shown()&&C->GetStaticMesh()->GetPathName()==TEXT("/Engine/BasicShapes/Cube.Cube")
          &&C->GetComponentTransform().Equals(FTransform(FQuat::Identity,ExpectedLocation,ExpectedScale),.001))
       {
        // Probe the front face from 5 cm outside. A different component must not mask the hit.
        const FVector Face=ExpectedLocation-FVector(0,50.*ExpectedScale.Y,0);
        for(bool Complex:{false,true})
        {
         FHitResult Hit;
         const FCollisionQueryParams Query(SCENE_QUERY_STAT(S47T02Face),Complex);
         if(!W->LineTraceSingleByChannel(Hit,Face-FVector(0,5,0),ExpectedLocation,ECC_GameTraceChannel1,Query)
            ||Hit.bStartPenetrating||Hit.GetComponent()!=C||!Hit.ImpactPoint.Equals(Face,.2))
         {
          UE_LOG(LogTemp,Warning,TEXT("S47 T02 trace %s hit %s at %s expected %s"),PartName,*GetNameSafe(Hit.GetComponent()),*Hit.ImpactPoint.ToString(),*Face.ToString());
          return false;
         }
        }
        ++Matches;
       }
      return Matches==1;
     };
     if(!Check(Tagged==1&&A->Actor->GetLevel()->bIsVisible&&M->World->Area==AlarmLeg&&!M->World->bDriving
        &&A->AreaPosThree.Equals(Arc?FVector(-120,.1,529):FVector(-118,-.65,527.8),.001)
        &&S47Three::ToUE(S47FieldFrame::Scene(*A,AlarmLeg)).Equals(Raw,.1)
        &&FMath::Abs(M->Player->Pos.X-7879.)<.05&&FMath::Abs(M->Player->Pos.Z-520.5)<.05
        &&Fences==1&&Kits==1&&Part(TEXT("T02CulvertTop"),FVector(788200,52790,-28),FVector(1.7,1.,.18))&&Part(TEXT("T02CulvertLeft"),FVector(788125,52790,-70),FVector(.2,1.,.72))
        &&Part(TEXT("T02CulvertRight"),FVector(788275,52790,-70),FVector(.2,1.,.72))&&Part(TEXT("T02CulvertInterior"),FVector(788200,52835,-67),FVector(1.3,.04,.64))
        &&Blockers==1,
        TEXT("T02 road walker, unique live marker, fence corner, four culvert parts and blocker")))return;
     if(FenceCycle965&&!Pass965)
     {
      // World-area changes only, no player trip. Never use the old registry entry after Enter.
      OriginalWeb965=WebFence;
      Node965=M->Web->NodeOf(WebFence);
      const auto Anchor965=A->Actor;
      TWeakObjectPtr<ULevel> Road965=A->Actor->GetLevel();
      M->World->Enter(TEXT("saro"));
      auto* Away965=OriginalWeb965.Get();
      FHitResult AwayRay965,AwayCamera965;
      const bool WorldHit965=W->LineTraceSingleByChannel(AwayRay965,PostFrom,PostTo,ECC_Visibility,PostQuery);
      const bool Camera965=Away965&&Away965->LineTraceComponent(AwayCamera965,PostFrom,PostTo,PostQuery)
         &&AwayCamera965.GetComponent()==Away965&&AwayCamera965.ImpactPoint.Equals(CameraHit.ImpactPoint,.1);
      const bool Restored965=Away965&&WorldHit965&&AwayRay965.GetComponent()==Away965
         &&AwayRay965.ImpactPoint.Equals(CameraHit.ImpactPoint,.1)&&Away965->IsRegistered()&&M->World->Area==TEXT("saro")&&M->Web->Area()==TEXT("saro")
         &&!M->World->bDriving&&Road965.IsValid()&&!Road965->bIsVisible
         &&M->Web->NodeOf(Away965)==Node965&&M->Web->Node(Node965)&&M->Web->Node(Node965)->Comp.Get()==Away965
         &&!Away965->ComponentHasTag(TEXT("S47.JunctionFenceMasked"))&&!Away965->bHiddenInGame&&Away965->CastShadow
         &&!Away965->IsVisible()&&M->Web->OutOfArea(Away965)
         &&Away965->GetCollisionEnabled()==ECollisionEnabled::QueryOnly
         &&Away965->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block
         &&Away965->GetCollisionResponseToChannel(ECC_GameTraceChannel1)==ECR_Ignore;
      UE_LOG(LogTemp,Display,TEXT("S47 T02 cycle away node=%d restored=%d camera=%d oldWorldHit=%d hit=%s"),
         Node965,int32(Restored965),int32(Camera965),int32(WorldHit965),*GetPathNameSafe(AwayRay965.GetComponent()));
      M->World->Enter(TEXT("road"));
      Reg.RefreshIfNeeded(W);
      A=Reg.Find(AreaKey,KindKey,PointKey);
      if(!Restored965||!Camera965||!A||A->Source!=S47AnchorRegistry::ESource::LiveActor||!Anchor965.IsValid()
         ||A->Actor!=Anchor965||A->Actor->GetWorld()!=W||A->Actor->GetLevel()!=Road965.Get()
         ||!A->Actor->GetActorLocation().Equals(Raw,.1)||!A->bHasWorldUE||!A->WorldUE.Equals(Raw,.1)||!A->bHasAreaPosThree
         ||M->Web->GetWorld()!=W||M->Web->Area()!=AlarmLeg||!A->Actor->ActorHasTag(Tag)
         ||!S47Three::ToUE(S47FieldFrame::Scene(*A,TEXT("saro"))).Equals(AtSaro,.1))
      {Finish(false,TEXT("T02 departure or returned anchor"));return;}
     }
     }
    }
    // Match ResolveGroundUE's eight-query limit. Verify the only excluded layer is
    // the old Roswell road hidden by Enter. Never discard a blocker in this area.
    auto RoadTrace=[&](bool Complex,FHitResult& Hit,bool& Blocked)
    {
     FCollisionQueryParams Query(SCENE_QUERY_STAT(S47PointRoad),Complex);
     for(int32 Attempt=0;Attempt<8;++Attempt)
     {
      Blocked=W->LineTraceSingleByChannel(Hit,Raw+FVector(0,0,500),Raw-FVector(0,0,900),ECC_Visibility,Query);
      if(!Blocked)return true;
      const auto* C=Hit.GetComponent();
      if(!C||!IsValid(Hit.GetActor()))return false;
      const int32 Index=M->Web->NodeOf(C);
      const auto* Node=Index>=0?M->Web->Node(Index):nullptr;
      const auto* Parent=Node&&Node->Parent>=0?M->Web->Node(Node->Parent):nullptr;
      const bool Inactive=Hit.GetActor()==M->Web.Get()&&!C->IsVisible()&&M->Web->OutOfArea(C)
       &&Parent&&Parent->Name==TEXT("oldroad");
      UE_LOG(LogTemp,Display,TEXT("S47 road trace %s complex=%d hit=%s at=%s hiddenOldRoad=%d"),
       *PointCase,int32(Complex),*GetPathNameSafe(C),*Hit.ImpactPoint.ToString(),int32(Inactive));
      if(!Inactive)return C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&!Hit.GetActor()->IsHidden();
      Query.AddIgnoredComponent(C);
     }
     return false;
    };
    if(Bearing)
    {
     const auto* Bend=Reg.Find(TEXT("road"),TEXT("stage"),TEXT("county_bend"));
     int32 Markers=0,Bends=0;
     for(ULevel* L:W->GetLevels())if(IsValid(L)&&L->bIsVisible)for(AActor* P:L->Actors)if(IsValid(P))
     {
      if(P->ActorHasTag(TEXT("S47Anchor.road.lure.mile_post_7")))++Markers;
      if(P->ActorHasTag(TEXT("S47Anchor.road.stage.county_bend")))++Bends;
     }
     if(!Check(Markers==1&&Bends==1&&A->Actor->GetLevel()->bIsVisible&&M->World->Area==AlarmLeg&&!M->World->bDriving
        &&Bend&&Bend->Source==S47AnchorRegistry::ESource::LiveActor&&Bend->Actor.IsValid()&&Bend->Actor!=A->Actor
        &&Bend->Actor->GetLevel()==A->Actor->GetLevel()&&Bend->Actor->GetActorLocation().Equals(Raw,.1)
        &&A->AreaPosThree.Equals(FVector(0,-2.3755594,520),.001)&&S47Three::ToUE(S47FieldFrame::Scene(*A,AlarmLeg)).Equals(Raw,.1)
        &&M->Player->EyeUE().Equals(FVector(800000.,58000.,-66.706024),5.)&&M->Omen&&M->Audio
        &&Entry&&Entry->AudioLeadS==5.5&&Entry->HoldS==160.&&!F.HasFinding(TEXT("field_manifest_d9_mile_post_7")),
        TEXT("separate live bearing and county bend, road eye 60 m south")))return;
     const TCHAR* RoadOriginal=TEXT("/Game/Signal47/Baked/Caliche_TerrainRoads/SM_Baked_Caliche_TerrainRoads_b47b9676.SM_Baked_Caliche_TerrainRoads_b47b9676");
     const TCHAR* RoadCopy=TEXT("/Game/Signal47/Maps/SM_ED128_N1243.SM_ED128_N1243");
     const TCHAR* RoadProfileMesh=TEXT("/Game/Signal47/WorldEdits/Roads/SM_N1243_Profile.SM_N1243_Profile");
     const TCHAR* RoadMesh=RoadEdit?RoadCopy:RoadWider?RoadProfileMesh:RoadOriginal;
     if(RoadEdit||RoadWider||RoadStock)
     {
      int32 CountStrips=0;
      for(AActor* RoadActor:A->Actor->GetLevel()->Actors)if(IsValid(RoadActor))
      {
       const auto* RoadRoot=Cast<UStaticMeshComponent>(RoadActor->GetRootComponent());
       if(!RoadRoot||!RoadRoot->GetStaticMesh())continue;
       const FString StripPath=RoadRoot->GetStaticMesh()->GetPathName();
       if(StripPath==RoadCopy||StripPath==RoadOriginal||StripPath==RoadProfileMesh)++CountStrips;
      }
      if(CountStrips!=1){Finish(false,TEXT("N1243 requires one road strip"));return;}
     }
     int32 RoadErrors=0;
     for(bool Complex:{false,true})
     {
      FHitResult Hit;
      bool Blocked=false;
      if(!RoadTrace(Complex,Hit,Blocked)||!Blocked){Finish(false,TEXT("missing active road crown"));return;}
      auto* Crown=Cast<UStaticMeshComponent>(Hit.GetComponent());
      if(Hit.bStartPenetrating||Hit.ImpactNormal.Z<.8||!Hit.ImpactPoint.Equals(Raw,.1)
         ||!Hit.GetActor()||Hit.GetActor()->GetLevel()!=A->Actor->GetLevel()||Hit.GetActor()->IsHidden()
         ||!Crown||!Crown->IsRegistered()||!Crown->IsVisible()||Crown->bHiddenInGame||!Crown->GetStaticMesh()
         ||Crown->GetStaticMesh()->GetPathName()!=RoadMesh)
      {Finish(false,TEXT("bearing road crown changed or obstructed by ")+GetPathNameSafe(Hit.GetComponent())+TEXT(" at ")+Hit.ImpactPoint.ToString());return;}
      if(RoadEdit||RoadWider||RoadStock)
      {
       if(!S47FreeformTerrain::IsOn(M->Web.Get())||!S47RoadTerrain::LivingRoadsEnabled()
          ||!M->Web->IsDetachedBakedTerrainNode(1243)||!Hit.GetActor()->ActorHasTag(TEXT("S47Scope.RoadOnly"))
          ||Hit.GetActor()->GetRootComponent()!=Crown||!Crown->GetComponentTransform().Equals(FTransform(FVector(800000,0,0)),.0001))
       {Finish(false,TEXT("N1243 requires live road and detached original"));return;}
       // ED128: interior samples on each of the six changed faces. Both references use the same XY.
       struct FRoadSample {double X,Y,Stock,Edit;};
       static constexpr FRoadSample Samples[]={
        {800274.2000169,38312.0,-207.9980920,-207.9513707},
        {800300.6000186,38488.0,-208.4930920,-208.4463707},
        {800221.4000136,38224.0,-207.2405920,-207.2913707},
        {800274.2000169,38576.0,-207.9980920,-207.9513707},
        {800221.4000136,38488.0,-207.2405920,-207.2913707},
        {800195.0000119,38312.0,-207.0755920,-207.1263707},
       };
       // ED163 wider: LOD0 vertex 1192, local X 480.00003 -> 482.00003 cm at Y 38400.
       // Interior weights 0.78 / 0.11 / 0.11. Stock Z is interpolated at those same shifted XYs.
       static constexpr FRoadSample WiderSamples[]={
        {800494.7600272,38312.0,-212.5948421,-212.5168420},
        {800507.9600238,38488.0,-213.2548421,-213.1768420},
        {800455.1600288,38224.0,-211.3910920,-211.3618420},
        {800428.7600272,38312.0,-210.8960920,-210.8668420},
        {800494.7600272,38576.0,-212.5948421,-212.5168420},
        {800455.1600288,38488.0,-211.3910920,-211.3618420},
       };
       const auto& Probes=RoadWider?WiderSamples:Samples;
       int32 RoadIndex=-1;
       for(const FRoadSample& Pt:Probes)
       {
        const FVector Target(Pt.X,Pt.Y,(RoadEdit||RoadWider)?Pt.Edit:Pt.Stock),Dz(0,0,5);
        const double FloorCm=S47FarmWorld::FloorRoad(Pt.X*.01-8000.,Pt.Y*.01)*100.;
        ++RoadIndex;
        // Keep the unfiltered first hit as the verdict. Extra queries only explain overlapping owners.
        FCollisionQueryParams RoadQ(SCENE_QUERY_STAT(S47RoadEdit),Complex);
        FHitResult Contact,DirectRoad;
        const bool FirstRoad=W->LineTraceSingleByChannel(Contact,Target+Dz,Target-Dz,ECC_Visibility,RoadQ);
        const bool DirectOk=Crown->LineTraceComponent(DirectRoad,Target+Dz,Target-Dz,RoadQ);
        auto ReportRoad=[&](int32 Rank,bool Found,const FHitResult& SampleHit)
        {
         const auto* Part=Found?SampleHit.GetComponent():nullptr;
         const auto* MeshPart=Cast<UStaticMeshComponent>(Part);
         const auto* OwnerRoad=Part?Part->GetOwner():nullptr;
         const int32 WebId=Part&&OwnerRoad==M->Web.Get()?M->Web->NodeOf(Part):INDEX_NONE;
         const auto* NodeRoad=WebId>=0?M->Web->Node(WebId):nullptr;
         const auto* RoadParent=NodeRoad&&NodeRoad->Parent>=0?M->Web->Node(NodeRoad->Parent):nullptr;
         UE_LOG(LogTemp,Display,TEXT("S47 contact159 edit=%d complex=%d i=%d rank=%d hit=%d z=%.6f nz=%.6f crown=%d out=%d visible=%d hidden=%d ownerHidden=%d node=%d parent=%s part=%s mesh=%s"),
          int32(RoadEdit||RoadWider),int32(Complex),RoadIndex,Rank,int32(Found),SampleHit.ImpactPoint.Z,SampleHit.ImpactNormal.Z,
          int32(Part==Crown),int32(Part&&M->Web->OutOfArea(Part)),int32(Part&&Part->IsVisible()),int32(Part&&Part->bHiddenInGame),
          int32(OwnerRoad&&OwnerRoad->IsHidden()),WebId,RoadParent?*RoadParent->Name:TEXT("-"),*GetPathNameSafe(Part),
          MeshPart?*GetPathNameSafe(MeshPart->GetStaticMesh()):TEXT("-"));
        };
        ReportRoad(-1,DirectOk,DirectRoad);
        FHitResult LayerRoad=Contact;
        bool HasLayer=FirstRoad;
        for(int32 Rank=0;;++Rank)
        {
         ReportRoad(Rank,HasLayer,LayerRoad);
         if(RoadCycle&&HasLayer&&Rank>0)++RoadErrors; // also reject a hidden second hit after settling
         if(!HasLayer)break;
         if(Rank>=15||!LayerRoad.GetComponent()){++RoadErrors;break;}
         RoadQ.AddIgnoredComponent(LayerRoad.GetComponent());
         LayerRoad=FHitResult();
         HasLayer=W->LineTraceSingleByChannel(LayerRoad,Target+Dz,Target-Dz,ECC_Visibility,RoadQ);
        }
        if(!FirstRoad||Contact.bStartPenetrating||Contact.GetComponent()!=Crown||Contact.ImpactNormal.Z<.95
           ||!Contact.ImpactPoint.Equals(Target,.012)||!FMath::IsFinite(FloorCm)||FMath::Abs(FloorCm-Contact.ImpactPoint.Z)>.42
           ||!DirectOk||DirectRoad.bStartPenetrating||DirectRoad.GetComponent()!=Crown||DirectRoad.ImpactNormal.Z<.95
           ||!DirectRoad.ImpactPoint.Equals(Target,.012)||FMath::Abs(FloorCm-DirectRoad.ImpactPoint.Z)>.42)
        {
         ++RoadErrors;
         UE_LOG(LogTemp,Display,TEXT("S47 drift159 complex=%d i=%d expected=%.6f observed=%.6f direct=%.6f floor=%.6f"),
          int32(Complex),RoadIndex,Target.Z,Contact.ImpactPoint.Z,DirectRoad.ImpactPoint.Z,FloorCm);
         continue;
        }
        UE_LOG(LogTemp,Display,TEXT("S47 N1243 edit=%d complex=%d x=%.5f y=%.5f z=%.6f floor=%.6f mesh=%s"),
          int32(RoadEdit||RoadWider),int32(Complex),Pt.X,Pt.Y,Contact.ImpactPoint.Z,FloorCm,RoadMesh);
       }
      }
      UE_LOG(LogTemp,Display,TEXT("S47 bearing active crown complex=%d at %s"),int32(Complex),*Hit.ImpactPoint.ToString());
     }
     if(RoadErrors){Finish(false,FString::Printf(TEXT("N1243 collision or floor drift errors=%d"),RoadErrors));return;}
     Snapshot=S47J::New();
    }
    if(TownPoint)
    {
     const FName Tag(*(TEXT("S47Anchor.town.")+KindKey.ToString()+TEXT(".")+PointCase));
     int32 Count=0,References=0;
     const AActor* Sign=nullptr;
     for(ULevel* L:W->GetLevels())if(IsValid(L)&&L->bIsVisible)
     {
      const bool Roads=L==S47CountyMap::FindLayer(W,S47CountyMap::Art);
      for(AActor* P:L->Actors)if(IsValid(P))
      {
       if(P->ActorHasTag(Tag))++Count;
       if(P->IsHidden())continue;
       if(Pole&&Roads&&P->ActorHasTag(TEXT("S47Scope.SharedLandscape")))
       {
        TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Groups(P);
        for(auto* C:Groups)if(IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&C->GetStaticMesh()
           &&C->GetStaticMesh()->GetPathName()==TEXT("/Game/Free/Roadside/telephone_poles/StaticMeshes/telephone_poles_Small_Pole1.telephone_poles_Small_Pole1")
           &&C->GetInstanceCount()==58)
        {
         FTransform Pose;
         if(C->GetInstanceTransform(31,Pose,true)&&Pose.GetTranslation().Equals(FVector(801500,219627.460096,751.211946),.1)
            &&Pose.GetScale3D().Equals(FVector(1.,1.,1.10837438),.001)&&Pose.GetRotation().Equals(FQuat::Identity,.0001)
            &&(Pose.TransformPosition(FVector(0,0,C->GetStaticMesh()->GetBoundingBox().Max.Z))+FVector(0,0,100)).Equals(Raw,.1))
            ++References;
        }
       }
       if(Edge&&L==A->Actor->GetLevel()&&P->ActorHasTag(TEXT("S47TownPart.homes.SM_Homes_SignSouth")))
       {
        const auto* C=Cast<UStaticMeshComponent>(P->GetRootComponent());
        if(C&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&C->GetStaticMesh()
           &&C->GetStaticMesh()->GetPathName()==TEXT("/Game/CalicheHomes/SM_Homes_SignSouth.SM_Homes_SignSouth")
           &&C->GetComponentLocation().Equals(Raw,.1)&&C->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block)
        {Sign=P;++References;}
       }
      }
     }
     const FVector Local=Pole?FVector(15,20.455504,2196.274601):EdgeShift?FVector(8.7,12.74590387,2315):FVector(8.6,12.747208,2315);
     UE_LOG(LogTemp,Display,TEXT("S47: town point %s markers=%d references=%d eye=%s"),*PointCase,Count,References,*M->Player->EyeUE().ToString());
     if(!Check(Count==1&&References==1&&A->Actor->GetLevel()->bIsVisible&&M->World->Area==AlarmLeg&&!M->World->bDriving
        &&A->AreaPosThree.Equals(Local,.001)&&S47Three::ToUE(S47FieldFrame::Scene(*A,AlarmLeg)).Equals(Raw,.1)
        &&M->Player->EyeUE().Equals(TownEye,5.)&&M->Omen&&M->Audio&&Entry&&Entry->AudioLeadS==(Pole?3.5:5.)
        &&Entry->HoldS==(Pole?135.:140.)&&!F.HasFinding(TEXT("field_manifest_d9_")+PointCase),
        TEXT("live town point, reference and road eye: ")+PointCase))return;
     for(bool Complex:{false,true})
     {
      FHitResult Hit;
      bool Blocked=false;
      if(!RoadTrace(Complex,Hit,Blocked)){Finish(false,TEXT("invalid road trace at ")+PointCase);return;}
      if(Pole?Blocked:(!Blocked||Hit.bStartPenetrating||Hit.GetActor()!=Sign||!Hit.ImpactPoint.Equals(Raw+FVector(0,0,310),.1)))
      {Finish(false,TEXT("unexpected town aerial trace: ")+GetNameSafe(Hit.GetActor()));return;}
     }
     if(EdgeShift)
     {
      // Both simple and complex traces above already required the unique visible sign.
      // Read the active collections consumed by the walker and truck, not the export.
      const auto* EdgeLeg=M->World->LegArea(TEXT("road"));
      if(!EdgeLeg||!Sign||!A->Actor->GetActorLocation().Equals(Raw,.001)||!A->WorldUE.Equals(Raw,.001)
         ||!Sign->GetActorLocation().Equals(Raw,.001)||!A->Actor->ActorHasTag(TEXT("S47Anchor.Group.roadside")))
      {Finish(false,TEXT("missing shifted caliche_edge pairing or drive leg"));return;}
      const auto& EdgeWalk=M->Web->Colliders();
      auto EdgePost=[&](double PostX,double PostZ,int32 Expected)
      {
       auto Matches=[&](const auto& Rect)
       {
        return FMath::Abs(Rect.MinX-(PostX-.15))<1.e-6&&FMath::Abs(Rect.MaxX-(PostX+.15))<1.e-6
          &&FMath::Abs(Rect.MinZ-(PostZ-.15))<1.e-6&&FMath::Abs(Rect.MaxZ-(PostZ+.15))<1.e-6;
       };
       int32 FootCount=0,VehicleCount=0;
       for(const auto& Rect:EdgeWalk)if(Matches(Rect))
       {
        if(!Rect.bEnabled)return false;
        ++FootCount;
       }
       for(const auto& Box:EdgeLeg->Obstacles)if(!Box.bCircle&&Matches(Box))++VehicleCount;
       UE_LOG(LogTemp,Display,TEXT("S47 edge post x=%.2f z=%.2f walk=%d drive=%d"),PostX,PostZ,FootCount,VehicleCount);
       return FootCount==Expected&&VehicleCount==Expected;
      };
      if(!Check(EdgePost(8007.30,2315.,1)&&EdgePost(8010.10,2315.,1)
         &&EdgePost(8007.20,2315.,0)&&EdgePost(8010.,2315.,0)
         &&EdgePost(8007.20,2335.,0)&&EdgePost(8010.,2335.,0),
         TEXT("caliche_edge shifted 10 cm, two sign hits and both live road walk and drive pairs only")))return;
     }
     Snapshot=S47J::New();
    }
    if(OncePoint)
    {
     const FName Tag(*(TEXT("S47Anchor.")+AreaKey.ToString()+TEXT(".lure.")+PointCase));
     int32 Tagged=0;
     for(ULevel* L:W->GetLevels())if(IsValid(L)&&L->bIsVisible)
      for(AActor* P:L->Actors)if(IsValid(P)&&P->ActorHasTag(Tag))++Tagged;
     const FVector Local=Apron?FVector(10.4,0,-11.6):FVector(-720.,-1.7656842,1620.);
     UE_LOG(LogTemp,Display,TEXT("S47 once %s raw=%s local=%s eye=%s"),*PointCase,*A->WorldUE.ToString(),*A->AreaPosThree.ToString(),*M->Player->EyeUE().ToString());
     if(!Check(Tagged==1&&A->Actor->GetLevel()->bIsVisible&&(!ArroyoPoint||A->Actor->GetLevel()==M->Web->BakedOutpostsMainLevel())
        &&M->World->Area==AlarmLeg&&!M->World->bDriving&&M->Omen&&M->Audio&&M->Player->EyeUE().Equals(OnceEye,5.)
        &&A->AreaPosThree.Equals(Local,.001)&&S47Three::ToUE(S47FieldFrame::Scene(*A,AlarmLeg)).Equals(Raw,.1)
        &&Entry&&Entry->bOnce&&Entry->AudioLeadS==(Apron?4.:6.)&&Entry->HoldS==(Apron?130.:180.)
        &&!FS47FieldTicker::HasDone(Entry->Id)&&!F.HasFinding(TEXT("field_manifest_d6_")+PointCase),
        TEXT("unique original one-shot marker, fresh history and measured eye: ")+PointCase))return;
     Snapshot=S47J::New();
     if(Apron)
     {
      const auto* N385=M->Web->Node(385);
      auto* Slab=N385?Cast<UStaticMeshComponent>(N385->Comp.Get()):nullptr;
      if(!IsValid(Slab)||!Slab->GetStaticMesh()){Finish(false,TEXT("missing east walk"));return;}
      const FBox Walk=Slab->GetStaticMesh()->GetBoundingBox().TransformBy(Slab->GetComponentTransform());
      // N385 is a batch. At these XY, LOD0 face 17 is at Z=0 and face 19 at -66 cm.
      // The highest vertex of the whole batch is 3.55 cm above this part of the walk.
      const FVector OnWalk=Slab->GetComponentTransform().TransformPosition(FVector(1040.,-1160.,0.));
      if(!Walk.IsValid||!Walk.IsInsideOrOn(Raw)||!OnWalk.Equals(Raw,.1)
         ||!Walk.Min.Equals(FVector(630.,-1960.,-87.55),.1)||!Walk.Max.Equals(FVector(1300.,1659.941,3.55),.1))
      {Finish(false,TEXT("array apron anchor outside east walk: ")+Walk.ToString());return;}
      int32 Dish=INDEX_NONE;
      for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishId(I)==TEXT("S-03"))Dish=I;
      if(!Check(IsValid(Slab)&&Slab->IsRegistered()&&Slab->IsVisible()&&!Slab->bHiddenInGame&&!M->Web->OutOfArea(Slab)
         &&Slab->GetStaticMesh()&&Slab->GetStaticMesh()->GetPathName()==TEXT("/Game/Web/Geo/geo_001/StaticMeshes/g233.g233")
         &&Dish!=INDEX_NONE&&FMath::Abs(M->Web->DishX(Dish)-9.5)<.01&&FMath::Abs(M->Web->DishZ(Dish)+42.)<.01,
         TEXT("visible service walk and true S-03 axis")))return;
      UE_LOG(LogTemp,Display,TEXT("S47 apron S-03 az=%.3f el=%.3f moving=%d"),M->Web->DishAz(Dish),M->Web->DishEl(Dish),int32(M->Web->DishMoving(Dish)));
     }
     // Accept only the first visible in-area obstruction, as in ResolveGroundUE. A miss
     // is legal for a flying craft at the slab elevation, never for a ground actor.
     const double CentreZ=Apron?Raw.Z:S47RoadTerrain::SurfaceY(Local.X,Local.Z)*100.;
     const FVector From(Raw.X,Raw.Y,CentreZ+(Apron?500.:300.)),To(Raw.X,Raw.Y,CentreZ-(Apron?900.:600.));
     FCollisionQueryParams Query(SCENE_QUERY_STAT(S47OnceGround),ArroyoPoint);
     bool Resolved=false;
     double FloorCm=Raw.Z;
     for(int32 I=0;I<8;++I)
     {
      FHitResult Hit;
      if(!W->LineTraceSingleByChannel(Hit,From,To,ECC_Visibility,Query)){Resolved=Apron;break;}
      auto* C=Hit.GetComponent();
      if(!IsValid(C)||!IsValid(C->GetOwner()))break;
      if(M->Web->OutOfArea(C)||!C->IsRegistered()||!C->IsVisible()||C->bHiddenInGame||C->GetOwner()->IsHidden())
      {Query.AddIgnoredComponent(C);continue;}
      const auto* SM=Cast<UStaticMeshComponent>(C);
      const UStaticMesh* Asset=SM?SM->GetStaticMesh():nullptr;
      FloorCm=Hit.ImpactPoint.Z;
      UE_LOG(LogTemp,Display,TEXT("S47 once %s hit=%s mesh=%s at=%s normal=%s"),*PointCase,*GetPathNameSafe(C),*GetPathNameSafe(Asset),*Hit.ImpactPoint.ToString(),*Hit.ImpactNormal.ToString());
      if(!Asset||Hit.bStartPenetrating||Hit.ImpactNormal.Z<.8)break;
      if(ArroyoPoint)Resolved=Asset->GetPathName()==S47FreeformTerrain::RoadMeshPath()&&Hit.ImpactPoint.Equals(Raw,.1);
      else Resolved=(C==M->Web->Node(385)->Comp.Get()&&FMath::Abs(FloorCm)<.1)
         ||(S47FreeformTerrain::IsRelief(M->Web.Get(),Asset)&&FMath::Abs(FloorCm+62.)<.1);
      break;
     }
     if(!Check(Resolved,TEXT("verified one-shot ground or aerial clearance: ")+PointCase))return;
     S47J::Set(Snapshot,TEXT("pivot"),FloorCm+(Apron?750.:0.));
    }
    const FS47AnchorEntry Original=*A;
    const auto Exact=FS47HiveFieldManifest::ResolveAnchorFor(M,AreaKey,KindKey,PointKey,false);
    if(!Check(Entry&&Entry->bFalseAlarm==Alarm&&Entry->Sys==Channel&&Entry->Area==AreaKey&&Entry->Kind==KindKey&&Entry->AnchorId==PointKey
       &&Exact.Actor==Original.Actor&&Exact.Source==S47AnchorRegistry::ESource::LiveActor&&Exact.Id==PointKey
       &&FS47FreeformSession::NightOf(F.Clock())==N&&!F.QuietNight(N)&&!FS47HiveFieldManifest::ShouldPrioritizeSaro(N)
       &&FS47FieldTicker::PreRollAllows(M,F,N,Hour),TEXT("exact unblocked point before roll: ")+Incident))return;
    if(OncePoint)
    {
     // Exercise the resolver without modifying ignored-night history or live selection.
     const auto Shift=FS47HiveFieldManifest::ResolveAnchorFor(M,TEXT("land"),TEXT("lure"),TEXT("arroyo_bend"),true);
     const auto* West=Reg.Find(TEXT("saro"),TEXT("lure"),TEXT("gate_west"));
     if(!Check(West&&West->Actor.IsValid()&&Shift.Source==S47AnchorRegistry::ESource::LiveActor&&Shift.Actor==West->Actor
        &&Shift.Area==TEXT("saro")&&Shift.Id==TEXT("gate_west")&&!FS47HiveFieldManifest::ShouldPrioritizeSaro(N),
        TEXT("resolver-only SARO redirect keeps gate_west for a ground encounter")))return;
    }
    const auto* Roll=FS47FieldTicker::PickForRoll(F.Seed(),N,Hour,TSet<FName>(),false);
    if(!Check(Roll==Entry,TEXT("live forecast: ")+(Roll?Roll->Id.ToString():FString(TEXT("none")))))return;
    if(Alarm)
    {
     const auto& Before=S47LoudSlots::Tonight();
     if(!Check(Before.Night==N&&!Before.Had(Channel,Incident)&&Before.PendingSight.IsEmpty()
        &&M->Omen&&M->Audio&&Entry->AudioLeadS==(Arc?3.5:Culvert?4.5:4.)&&!Entry->NoticeText.IsEmpty(),T02?TEXT("no previous T02 claim, warning systems ready"):TEXT("no previous brush claim, warning systems ready")))return;
     Snapshot=S47J::New();S47J::Set(Snapshot,TEXT("used"),Before.Used);S47J::Set(Snapshot,TEXT("spent"),Before.Spent);
     if(!T02)M->Player->Place(-4.,-15.5,0.);
     const FVector Aim=S47Three::ToThree(WarningUE-M->Player->EyeUE());
     if(T02)M->Player->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
     M->Player->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);
    }
    if(!Check(F.TestAdvance((N-1)*86400.+Hour*3600.-F.Clock()),TEXT("entered target half hour")))return;
    Go(61);return;
   }
   const auto Rows=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E)
    {return E.Night==N&&E.Sys==Channel&&E.What==Incident;});
   const bool Open=Rows.Num()==1&&Rows[0].End<0&&S47NightTally::Owns(Channel,Incident)&&S47NightTally::Busy()
      &&S47LoudSlots::Tonight().Had(Channel,Incident);
   if(Alarm)
   {
    const auto& Book=S47LoudSlots::Tonight();
    const FString Key=FString::Printf(TEXT("%s:%s"),S47LoudSlots::SysName(Channel),*Incident);
    if(!Entry||!M->Omen||Book.Night!=N||Up||S47NightShape::Live().bPeakSpent||!FS47HiveFieldManifest::Consequences().IsEmpty()
       ||F.HasFinding(FString::Printf(TEXT("field_manifest_d%d_%s"),N,*PointCase))||S47FieldFrame::ActiveLeg(M)!=AlarmLeg||M->World->bDriving)
    {Finish(false,TEXT("invalid false alarm state"));return;}
    const auto Signs=M->Omen->Sources().FilterByPredicate([&](const FS47OmenSource& O){return O.Id==TEXT("ticker:")+Incident;});
    if(Stage==61)
    {
     if(!Check(Open&&Lead&&Book.PendingSight.Contains(Key)&&Book.SpentKeys.Contains(Key)
        &&Book.Used==S47J::Num(Snapshot,TEXT("used"))+1&&Book.Spent==S47J::Num(Snapshot,TEXT("spent"))+1,
        T02?TEXT("one live pending T02 claim and one point spent"):TEXT("one live pending brush claim and one point spent")))return;
     S47J::Set(Snapshot,TEXT("start"),Rows[0].Start);Go(62);return;
    }
    if(Stage==62&&Lead)
    {
     if(!Open||Rows[0].Start!=S47J::Num(Snapshot,TEXT("start"))||!Book.PendingSight.Contains(Key))
     {Finish(false,TEXT("lost false alarm warning"));return;}
     if(Age-At>.35&&(Signs.Num()!=1||!Signs[0].bComing||Signs[0].bResidual||Signs[0].Severity!=.22||Signs[0].Reach!=90.
        ||!S47Three::ToUE(Signs[0].At).Equals(WarningUE,.1)||FVector::Dist(M->Player->EyeUE(),WarningUE)>1200.))
     {Finish(false,TEXT("wrong or missing false alarm omen"));return;}
     if(Age-At>.35)S47J::Set(Snapshot,TEXT("sign"),1.);
     return;
    }
    if(Lead||Rows.Num()!=1||Rows[0].Start!=S47J::Num(Snapshot,TEXT("start"))||Rows[0].End<=Rows[0].Start
       ||Rows[0].Why!=TEXT("false_alarm")||S47NightTally::Busy()||Book.Had(Channel,Incident)||Book.PendingSight.Contains(Key)
       ||Book.SpentKeys.Contains(Key)||Book.Used!=S47J::Num(Snapshot,TEXT("used"))||Book.Spent!=S47J::Num(Snapshot,TEXT("spent")))
    {Finish(false,TEXT("false alarm tally or refund failed"));return;}
    if(Stage==62)
    {
     if(!Check(Age-At>=Entry->AudioLeadS-.4&&S47J::Num(Snapshot,TEXT("sign"))==1.,
       T02?TEXT("T02 omen ended as false_alarm and refunded claim and point"):TEXT("north fence omen ended as false_alarm and refunded claim and point")))return;
     Go(65);return;
    }
    if(Age-At<.45)return;
    if(!Signs.IsEmpty()){Finish(false,TEXT("false alarm omen remained"));return;}
    if(Stage==65)
    {
     // A play-log toast may still be behind other messages. Wait for this line on the actual HUD.
     auto* Hud=M->Hud?M->Hud->HudWidget():nullptr;
     int32 LineCount=0;
     if(!Hud||!VisibleNotice(Hud->AsShared(),Entry->NoticeText,LineCount))
     {
      S47J::Set(Snapshot,TEXT("noticeAt"),0.);
      if(Age-At>20.)Finish(false,TEXT("false alarm warning never reached the visible HUD"));
      return;
     }
     if(S47J::Num(Snapshot,TEXT("noticeAt"))<=0.){S47J::Set(Snapshot,TEXT("noticeAt"),Age);return;}
     if(Age-S47J::Num(Snapshot,TEXT("noticeAt"))<.3)return;
     if(!Check(!FScreenshotRequest::IsScreenshotRequested(),T02?TEXT("T02 warning withdrawn before notice capture"):TEXT("brush warning withdrawn before notice capture")))return;
     UE_LOG(LogTemp,Display,TEXT("S47: %s HUD exact line in %d lines: %s"),T02?*PointCase:TEXT("north fence"),LineCount,*Entry->NoticeText);
     Shot(PointCase);Go(66);return;
    }
    if(FScreenshotRequest::IsScreenshotRequested())return;
    const auto Page=S47NightPage::Collect();
    const auto Lines=S47NightPage::Build(Page).FilterByPredicate([&](const S47NightPage::FRow& R){return R.Id==Incident;});
    if(!Check(Stage==66&&Page.Night==N&&!Page.Granted.Contains(Key)&&Lines.Num()==1&&Lines[0].bStarted&&Lines[0].bEnded
       &&Lines[0].Claim==S47NightPage::EClaim::None&&!Lines[0].bGaze&&!Lines[0].bPhoto&&IFileManager::Get().FileSize(*(Root/(PointCase+TEXT(".png"))))>0,
       T02?TEXT("one closed T02 record without gaze or photo, capture saved"):TEXT("one closed brush record without gaze or photo, capture saved")))return;
    Finish(true,TEXT("PARTIAL: live false alarm ")+PointCase);return;
   }
   if(Stage==61)
   {
    if(!Check(Open&&Lead&&!Up&&!S47NightShape::Live().bPeakSpent,TEXT("one real warning before presentation")))return;
    if(OncePoint)
    {
     const auto& Book=S47LoudSlots::Tonight();
     const FString Key=FString::Printf(TEXT("%s:%s"),S47LoudSlots::SysName(Channel),*Incident);
     if(!Check(Entry&&!FS47FieldTicker::HasDone(Entry->Id)&&Book.Night==N&&Book.bPoints&&Book.PendingSight.Contains(Key)
        &&Book.SpentKeys.Contains(Key)&&Book.Used==1&&Book.Spent==1&&Book.Budget==2,
        TEXT("one point reserved while once credit remains unused")))return;
    }
    if(AirPoint)
    {
     const auto& Book=S47LoudSlots::Tonight();
     const FString Key=FString::Printf(TEXT("%s:%s"),S47LoudSlots::SysName(Channel),*Incident);
     if(!Check(Book.Night==N&&Book.bPoints&&Book.PendingSight.Contains(Key)&&Book.SpentKeys.Contains(Key)
        &&Book.Used==1&&Book.Spent==(Edge?1:3)&&Book.Budget==3,
        TownPoint?TEXT("pending town warning with exact cost"):TEXT("one pending bearing and three points spent before the triangle")))return;
    }
    // Exact authored anchors only. These are test viewpoints, never replacements for an absent actor.
    if(!AirPoint&&!OncePoint)M->Player->Place(AtSaro.X*.01+(Gate?5.:0.),AtSaro.Y*.01+(Gate?2.:Orb?-13.:-6.),0.);
    Go(62);return;
   }
   if(Stage==62&&Lead)
   {
    if(!Open||Up){Finish(false,TEXT("lost or overlapping warning"));return;}
    if(OncePoint&&(!Entry||FS47FieldTicker::HasDone(Entry->Id)))
    {Finish(false,TEXT("premature once credit during warning"));return;}
    if((AirPoint||OncePoint)&&Age-At>.35)
    {
     const auto Omen=M->Omen->Sources().FilterByPredicate([&](const FS47OmenSource& O){return O.Id==TEXT("ticker:")+Incident;});
     if(Omen.Num()!=1||!Omen[0].bComing||Omen[0].bResidual||Omen[0].Reach!=180.
        ||!S47Three::ToUE(Omen[0].At).Equals(Raw,.1)||S47FieldFrame::ActiveLeg(M)!=AlarmLeg)
     {Finish(false,TEXT("missing approach at field anchor"));return;}
     S47J::Set(Snapshot,TEXT("warning"),1.);
    }
    return;
   }
   if(Stage==62||Stage==63)
   {
    bool IsOrb=false;
    const UPrimitiveComponent* Body=FS47HiveFieldManifest::PhotoBody(M,IsOrb);
    const auto* Mesh=Cast<UStaticMeshComponent>(Body);
    const auto* Fx=Cast<UNiagaraComponent>(Body);
    const FString Model=Apron?TEXT("SM_TripoFleet_Saucer"):ArroyoPoint?TEXT("SM_Tripo_Cosmic"):Triangle?TEXT("SM_TripoFleet_Triangle"):Gate?TEXT("SM_Tripo_shadow_man_v2"):TEXT("SM_Tripo_crawler");
    if(!Entry||!Open||!Up||Lead||!S47NightShape::Live().bPeakSpent||F.Held()||M->World->bDriving
       ||S47FieldFrame::ActiveLeg(M)!=AlarmLeg||FS47HiveFieldManifest::ActiveSourceId()!=ExpectedSource
       ||FS47HiveFieldManifest::ActiveAnchorId()!=PointKey||!Body||Body->GetOwner()!=M->Web.Get()||IsOrb!=Orb
       ||(!OncePoint&&!AirPoint&&!Body->GetComponentLocation().Equals(AtSaro+FVector(0,0,Orb?750.:0.),5.))
       ||(Orb?(!Fx||!Fx->IsActive()||Fx->IsComplete()):(!Mesh||!Mesh->GetStaticMesh()||Mesh->GetStaticMesh()->GetName()!=Model)))
    {Finish(false,TEXT("invalid active body or frame: ")+PointCase+(Body?Body->GetComponentLocation().ToString():FString(TEXT(" absent"))));return;}
    if(OncePoint)
    {
     const FVector Pivot(Raw.X,Raw.Y,S47J::Num(Snapshot,TEXT("pivot")));
     const FVector Delta=Mesh->GetComponentLocation()-Pivot;
     const FString AssetPath=Apron?TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer"):TEXT("/Game/Licensed/TripoNew/SM_Tripo_Cosmic.SM_Tripo_Cosmic");
     const auto& Book=S47LoudSlots::Tonight();
     if(!FS47FieldTicker::HasDone(Entry->Id)||S47J::Num(Snapshot,TEXT("warning"))!=1.
        ||!Book.PendingSight.IsEmpty()||Book.Spent!=1||Book.Used!=1||!Mesh->IsRegistered()||!Mesh->IsVisible()||Mesh->bHiddenInGame
        ||Mesh->GetOwner()->IsHidden()||Mesh->GetStaticMesh()->GetPathName()!=AssetPath||Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision
        ||!Mesh->GetComponentScale().Equals(FVector::OneVector,.0001)||Delta.ContainsNaN()||Delta.Size2D()>.1
        ||FMath::Abs(Delta.Z)>(Apron?32.1:.1)||!M->Player->EyeUE().Equals(OnceEye,5.))
     {Finish(false,TEXT("incorrect once credit, visibility, model or placement"));return;}
     const FBox Bounds=Mesh->GetStaticMesh()->GetBoundingBox();
     if(ArroyoPoint&&FMath::Abs(Bounds.Min.Z)>5.)
     {UE_LOG(LogTemp,Display,TEXT("S47 Cosmic bottom %.3f cm from ground"),Bounds.Min.Z);Finish(false,TEXT("verify Cosmic foot contact"));return;}
     if(Apron&&Stage==62)
     {
      const FVector E=Bounds.GetExtent(),Offset=Bounds.GetCenter();
      if(!Bounds.Min.Equals(FVector(-600.12634,-599.20801,-220.86301),.1)||!Bounds.Max.Equals(FVector(600.10822,599.22192,220.82147),.1))
      {Finish(false,TEXT("remeasure saucer bounds"));return;}
      const double R=FVector2D(E.X+FMath::Abs(Offset.X),E.Y+FMath::Abs(Offset.Y)).Size();
      const FVector Mid=Pivot+FVector(0,0,Offset.Z);
      const FCollisionShape Box=FCollisionShape::MakeBox(FVector(R,R,E.Z+32.));
      for(bool Complex:{false,true})
      {
       FHitResult Hit;
       const FCollisionQueryParams Query(SCENE_QUERY_STAT(S47ApronMotion),Complex);
       if(M->Web->GetWorld()->SweepSingleByChannel(Hit,Mid,Mid+FVector(0,0,.01),FQuat::Identity,ECC_Visibility,Box,Query))
       {Finish(false,TEXT("apron motion envelope intersects ")+GetPathNameSafe(Hit.GetComponent()));return;}
      }
     }
     if(Stage==63&&Age-At>=.45)
     {
      const auto Omen=M->Omen->Sources().FilterByPredicate([&](const FS47OmenSource& O){return O.Id==ExpectedSource;});
      if(!Check(Omen.Num()==1&&!Omen[0].bComing&&Omen[0].Reach==(Apron?220.:150.)&&S47Three::ToUE(Omen[0].At).Equals(Pivot,.1),
         TEXT("active one-shot omen at verified pivot")))return;
      // The Cosmic reference pivot is at the feet. Do not aim a visibility test underground.
      if(!S47Gaze::ClearTo(M->Web.Get(),M->Player->EyeUE(),Mesh->GetComponentLocation()+FVector(0,0,75),TArrayView<UPrimitiveComponent* const>(),5.))
      {Finish(false,TEXT("blocked upper gaze sample"));return;}
     }
    }
    else if(Triangle)
    {
     const FVector Pivot=Raw+FVector(0,0,750),Delta=Body->GetComponentLocation()-Pivot;
     if(S47J::Num(Snapshot,TEXT("warning"))!=1.||!Mesh->GetComponentScale().Equals(FVector::OneVector,.0001)
        ||Mesh->GetStaticMesh()->GetPathName()!=TEXT("/Game/Licensed/TripoFleet/ufo_triangle/SM_TripoFleet_Triangle.SM_TripoFleet_Triangle")
        ||Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Delta.ContainsNaN()||Delta.Size2D()>.1||FMath::Abs(Delta.Z)>32.1
        ||!M->Player->EyeUE().Equals(Pole?TownEye:FVector(800000.,58000.,-66.706024),5.))
     {Finish(false,TEXT("wrong bearing model, eye, or motion envelope"));return;}
     if(Stage==62)
     {
      const FBox Local=Mesh->GetStaticMesh()->GetBoundingBox();
      const FVector E=Local.GetExtent(),Offset=Local.GetCenter();
      if(!E.Equals(FVector(599.9591,603.7219,447.9901),.1)||!Offset.Equals(FVector(-.3384,.0829,.0044),.1))
      {Finish(false,TEXT("remeasure triangle bounds"));return;}
      // Enclose all yaw angles and the full +/-32 cm vertical motion, not just this frame.
      const double R=FVector2D(E.X+FMath::Abs(Offset.X),E.Y+FMath::Abs(Offset.Y)).Size();
      const FVector Mid=Pivot+FVector(0,0,Offset.Z);
      const FCollisionShape Box=FCollisionShape::MakeBox(FVector(R,R,E.Z+32.));
      for(bool Complex:{false,true})
      {
       FHitResult Hit;
       const FCollisionQueryParams Query(SCENE_QUERY_STAT(S47BearingMotion),Complex);
       if(M->Web->GetWorld()->SweepSingleByChannel(Hit,Mid,Mid+FVector(0,0,.01),FQuat::Identity,ECC_Visibility,Box,Query))
       {Finish(false,TEXT("bearing motion volume obstructed by ")+GetNameSafe(Hit.GetActor()));return;}
      }
     }
     if(Stage==63&&Age-At>=.45)
     {
      const auto Omen=M->Omen->Sources().FilterByPredicate([&](const FS47OmenSource& O){return O.Id==ExpectedSource;});
      if(!Check(Omen.Num()==1&&!Omen[0].bComing&&Omen[0].Reach==220.&&S47Three::ToUE(Omen[0].At).Equals(Pivot,.1),
         TEXT("triangle motion envelope clear and active omen at road pivot")))return;
      for(double DZ:{-50.,0.,75.})
       if(!S47Gaze::ClearTo(M->Web.Get(),M->Player->EyeUE(),Mesh->GetComponentLocation()+FVector(0,0,DZ),TArrayView<UPrimitiveComponent* const>(),5.))
       {Finish(false,TEXT("obstructed bearing gaze sample"));return;}
     }
    }
    else if(Edge)
    {
     const FVector Pivot=Raw+FVector(0,0,1060);
     if(S47J::Num(Snapshot,TEXT("warning"))!=1.||!Body->GetComponentLocation().Equals(Pivot,.1)
        ||!M->Player->EyeUE().Equals(TownEye,5.))
     {Finish(false,TEXT("wrong south sign orb pose or eye"));return;}
     if(Stage==63&&Age-At>=.45)
     {
      const auto Omen=M->Omen->Sources().FilterByPredicate([&](const FS47OmenSource& O){return O.Id==ExpectedSource;});
      if(!Check(Omen.Num()==1&&!Omen[0].bComing&&Omen[0].Reach==220.&&S47Three::ToUE(Omen[0].At).Equals(Pivot,.1),
         TEXT("active orb and omen above south sign")))return;
      for(double DZ:{-50.,0.,75.})
       if(!S47Gaze::ClearTo(M->Web.Get(),M->Player->EyeUE(),Pivot+FVector(0,0,DZ),TArrayView<UPrimitiveComponent* const>(),5.))
       {Finish(false,TEXT("obstructed orb gaze sample"));return;}
     }
    }
    else if(!Gate)
    {
     // Compare the walker's independent land callback and the visible yard to the real actor, not the ring below.
     const auto Yard=S47FarmWorld::VisibleYardZ(M->Web.Get(),AtSaro);
     if(!Yard.IsSet()||!M->Player->LandFloor){Finish(false,TEXT("missing visible farm yard or walker floor"));return;}
     const double FloorCm=100.*M->Player->LandFloor(AtSaro.X*.01,AtSaro.Y*.01);
     const double BaseCm=Body->GetComponentLocation().Z-(Orb?750.:0.);
     if(!FMath::IsFinite(FloorCm)||!FMath::IsFinite(Yard.GetValue())||FMath::Abs(FloorCm-AtSaro.Z)>5.
        ||FMath::Abs(BaseCm-FloorCm)>5.||FMath::Abs(BaseCm-Yard.GetValue())>5.||FMath::Abs(Yard.GetValue()-FloorCm)>5.)
     {Finish(false,TEXT("farm actor, yard and walker floor disagree"));return;}
     if(Stage==62)UE_LOG(LogTemp,Display,TEXT("S47: farm ground %s anchor=%.3f yard=%.3f walker=%.3f base=%.3f cm"),*PointCase,AtSaro.Z,Yard.GetValue(),FloorCm,BaseCm);
    }
    const FVector Centre=Orb?Body->GetComponentLocation():Body->Bounds.Origin;
    const FVector Eye=M->Player->EyeUE();
    if(Stage==62)
    {
     if(!Check(Age-At>=Entry->AudioLeadS-.4&&FS47HiveFieldManifest::Consequences().IsEmpty(),
       TEXT("active native subject at authored point after lead: ")+Body->GetComponentLocation().ToString()))return;
     const FVector Aim=S47Three::ToThree(Centre-Eye);
     M->Player->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);
     M->Player->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
     Go(63);return;
    }
    if(Age-At<.45)return;
    if(!Check(FVector::DotProduct(M->Player->ForwardUE(),(Centre-Eye).GetSafeNormal())>.99
       &&S47Gaze::ClearTo(M->Web.Get(),Eye,Centre,TArrayView<UPrimitiveComponent* const>(),5.)
       &&!FScreenshotRequest::IsScreenshotRequested(),TEXT("near clear on-foot sightline: ")+PointCase))return;
    Shot(PointCase);Go(64);return;
   }
   if(Stage==64)
   {
    if(Up&&Age-At<6.)return;
    const auto& History=FS47HiveFieldManifest::Consequences();
    if(!Check(!Up&&!Lead&&!Open&&!S47NightTally::Owns(Channel,Incident)&&Rows.Num()==1&&Rows[0].Why==TEXT("seen")
       &&JoinedFieldRow(Incident,ExpectedSource,Channel,N,false)&&Rows[0].End>Rows[0].Start
       &&History.Num()==1&&History[0].SourceId==ExpectedSource&&History[0].Night==N&&History[0].bFollowed
       &&History[0].AnchorId==PointKey&&!History[0].bNextNightAtSaro
       &&F.HasFinding(FString::Printf(TEXT("field_manifest_d%d_%s"),N,*PointCase))
       &&!S47Gaze::PhotoSeenDuring(ExpectedSource,N,0.,1e300)&&IFileManager::Get().FileSize(*(Root/(PointCase+TEXT(".png"))))>0,
       TEXT("one seen row and finding without shutter: ")+PointCase))return;
    if(OncePoint)
    {
     const auto Saved=FS47FieldTicker::Save();
     const auto Done=S47J::Strs(Saved,TEXT("doneOnce"));
     if(!Check(Entry&&FS47FieldTicker::HasDone(Entry->Id)&&Done.Num()==1&&Done[0]==Incident
        &&S47J::Int(Saved,TEXT("rollNight"))==N&&S47J::Int(Saved,TEXT("rollBucket"))==(ArroyoPoint?48:42),
        TEXT("one serialized once credit for the original roll")))return;
    }
    Finish(true,TEXT("PARTIAL: live field sight ")+PointCase);return;
   }
   Finish(false,TEXT("unexpected point stage"));return;
  }
  if(Stage==2)
  {
   if(Age-At<.35)return;
   UWorld* W=M->Web->GetWorld();
   if(!Check(IsValid(W)&&S47CountyMap::IsCountyE(W)
      &&M->World->Area==TEXT("saro")&&M->Web->Area()==TEXT("saro"),
      TEXT("ticker test runs on Caliche_E at SARO")))return;

   const auto Target=FS47HiveFieldManifest::ResolveAnchorFor(M,TEXT("land"),TEXT("stage"),TEXT("east_ridge"),false);
   if(!Check(Target.Source==S47AnchorRegistry::ESource::LiveActor&&Target.Actor.IsValid()
      &&Target.bHasWorldUE&&!Target.AreaPosThree.ContainsNaN()&&Target.Actor->GetWorld()==W
      &&Target.bHasPosThree&&Target.bHasAreaPosThree,
      TEXT("ticker resolves east_ridge fallback to a registered live actor on Caliche_E")))return;
   const FVector AtSaro=S47Three::ToUE(S47FieldFrame::Scene(Target,TEXT("saro")));
   Snapshot=S47J::New();S47J::Set(Snapshot,TEXT("x"),AtSaro.X);S47J::Set(Snapshot,TEXT("y"),AtSaro.Y);
   S47J::Set(Snapshot,TEXT("anchorId"),Target.Id.ToString());S47J::Set(Snapshot,TEXT("anchorArea"),Target.Area.ToString());
   if(ActivePhoto){S47J::Set(Snapshot,TEXT("roadX"),AtSaro.X);S47J::Set(Snapshot,TEXT("roadY"),AtSaro.Y);}
   // N1 bucket 39, two Light candidates, pick .87560 and gate .22165. No forced trigger.
   constexpr double Hour=19.85;
   const auto* Def=FS47FieldTicker::FindDef(FName(*Id));
   const bool Ready=FS47FieldTicker::PreRollAllows(M,F,1,Hour);
   const auto* Forecast=Ready?FS47FieldTicker::PickForRoll(F.Seed(),1,Hour,TSet<FName>(),false):nullptr;
   UE_LOG(LogTemp,Display,TEXT("S47 ticker test forecast: seed=%d day=%d clock=%.3f def=%d ready=%d pick=%s live=%d tutorial=%d held=%d hush=%d world=%d modal=%d leg=%s tally=%d one=%d week=%d weekNight=%d quiet=%d story=%d big=%d lead=%d up=%d"),
    F.Seed(),F.Day(),F.Clock()/3600.,int32(Def&&!Def->bFalseAlarm&&Def->Sys==Sys&&Def->AnchorId==TEXT("east_ridge")),int32(Ready),Forecast?*Forecast->Id.ToString():TEXT("none"),
    int32(F.RulesLive()),int32(F.InTutorial()),int32(F.Held()),int32(F.Director&&F.Director->IsHushed()),int32(M->World->bBusy),int32(M->ModalOpen()),
    *S47FieldFrame::ActiveLeg(M),int32(S47NightTally::Busy()),int32(M->OneAtATime()),int32(FS47WeekCase::Holds(M)),int32(FS47WeekCase::WeekCaseNightHolds(M)),
    int32(S47Cryptid::Quiet()),int32(S47LoudSlots::StoryNight(1)),int32(F.Happenings&&(F.Happenings->BigOwns(1)||F.Happenings->BigLive())),int32(Lead),int32(Up));
   if(!Check(Def&&!Def->bFalseAlarm&&Def->Sys==Sys&&Def->AnchorId==TEXT("east_ridge")
      &&Ready&&Forecast==Def
      &&F.TestAdvance(Hour*3600.-F.Clock()),TEXT("live gates and deterministic bucket predict the horizon light")))return;
   Go(3);return;
  }
  if(BlockTest&&(Stage==82||Stage==83))
  {
   if(FScreenshotRequest::IsScreenshotRequested())return;
   if(Stage==82)
   {
    if(Age-At<.45)return;
    Shot(TEXT("block-viewfinder"));Go(83);return;
   }
   if(Age-At<.1)return;
   const FString Subject=TEXT("lure:barn_yard"),Claim=TEXT("lure_carrier_n23");
   bool Orb=false;
   const auto* Body=Cast<UStaticMeshComponent>(FS47HiveFieldManifest::PhotoBody(M,Orb));
   auto* Cam=M->FieldCamera.Get();
   if(!Check(Up&&!Lead&&!F.Held()&&!M->World->bDriving&&Cam&&Cam->bRaised&&M->PhotoLab&&M->Night&&M->Night->Album
     &&M->Night->Album->Shots().IsEmpty()&&M->Night->Album->Left()==CameraFilm&&S47NightTally::Owns(S47LoudSlots::ESys::Hook,Claim)
     &&FS47HiveFieldManifest::ActiveSourceId()==Subject&&!Orb&&IsValid(Body)&&Body->GetStaticMesh()
     &&Body->GetStaticMesh()->GetPathName()==TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer")
     &&Body->GetComponentScale().Equals(FVector::OneVector)&&Body->GetUpVector().Equals(FVector::UpVector)
     &&IFileManager::Get().FileSize(*(Root/TEXT("block-viewfinder.png")))>0,TEXT("uncredited live Carrier over the farm before obstruction")))return;
   Cam->Sync();
   const FVector Lens=Cam->PhotoLoc,Pivot=Body->GetComponentLocation(),Center=Body->Bounds.Origin;
   const FBox Local=Body->GetStaticMesh()->GetBoundingBox();
   const double R=FMath::Min(FMath::Min(-Local.Min.X,Local.Max.X),FMath::Min(-Local.Min.Y,Local.Max.Y))/FMath::Sqrt(2.);
   const FVector Lower=Pivot+FVector(0.,0.,Local.Min.Z*.5);
   // Mirror BoxSight's corner projection for an independent read of the denied frame.
   FBox2D Region(ForceInit);bool InView=true;
   for(int32 K=0;K<8;++K)
   {
    const auto Q=Cam->Project(S47Three::ToThree(Pivot+FVector(K&1?R:-R,K&2?R:-R,K&4?0.:Local.Min.Z)));
    InView&=Q.bFront&&Q.U>.06&&Q.U<.94&&Q.V>.04&&Q.V<.96;Region+=FVector2D(Q.U,Q.V);
   }
   UWorld* World=M->Web->GetWorld();
   auto Trace=[&](const FVector& To,const UBoxComponent* Expected=nullptr)
   {
    FCollisionQueryParams Query(SCENE_QUERY_STAT(S47BlockProbe),true);Query.AddIgnoredActor(M->Player);
    FHitResult Hit;const bool HitAny=World->LineTraceSingleByChannel(Hit,Lens,To,ECC_Visibility,Query);
    return Expected?HitAny&&Hit.GetComponent()==Expected&&!Hit.bStartPenetrating&&Hit.Time>.45f&&Hit.Time<.55f:
      !HitAny||Hit.GetComponent()==Body;
   };
   auto Clear=[&]{return S47PhotoGaze::InSight(M->Web.Get(),*Cam,Subject)&&Trace(Center)
     &&!S47Cryptid::PhotoHides(*Cam,World,S47Three::ToThree(Center));};
   if(!Check(Local.IsValid&&R>0&&Local.Min.Z<-70.&&Local.Max.Z>0&&Lens.Z<Pivot.Z+Local.Min.Z
     &&FVector::Dist2D(Lens,FVector(7174.,49506.,0.))<20.&&FVector::Dist2D(Pivot,FVector(10400.,46000.,0.))<.1
     &&InView&&Region.GetSize().GetMax()>=.025&&Clear()&&Trace(Lower),TEXT("both photographic rays initially clear at the measured lens")))return;
   auto* Box=NewObject<UBoxComponent>(M->Web.Get(),NAME_None,RF_Transient);
   Box->InitBoxExtent(FVector(4.));Box->SetCanEverAffectNavigation(false);Box->SetGenerateOverlapEvents(false);
   Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Box->SetCollisionResponseToAllChannels(ECR_Ignore);
   Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);Box->SetHiddenInGame(true);
   Box->SetWorldLocation((Lens+Lower)*.5);Box->RegisterComponent();
   // Synchronous. No early return or engine tick between registration and destruction.
   const uint64 Frame=GFrameCounter;
   const bool Before=Box->IsRegistered()&&Clear()&&Trace(Lower,Box);
   if(Before)M->PhotoLab->Shutter();
   const bool During=Before&&Cam->PhotoLoc.Equals(Lens,.01)&&Clear()&&Trace(Lower,Box);
   Box->DestroyComponent();
   const bool Removed=(!IsValid(Box)||!Box->IsRegistered())&&Clear()&&Trace(Lower)&&GFrameCounter==Frame;
   const bool Same=FS47HiveFieldManifest::ActiveSourceId()==Subject;
   if(Same)FS47HiveFieldManifest::CancelForTest();
   if(!Check(During&&Removed&&Same,TEXT("only the lower ray hit our box immediately before and after Shutter, both clear after removal")))return;
   const auto& Album=*M->Night->Album;
   if(!Check(Album.Left()==CameraFilm-1&&Album.Shots().Num()==1,TEXT("one physical exposure on loaded film")))return;
   const auto& Photo=Album.Shots()[0];
   TArray<FColor> Pixels;TArray<uint8> Bytes;int32 W=0,H=0,Comma=INDEX_NONE;
   if(!Check(!Photo.bUnavailable&&!Photo.IsDeveloped()&&Photo.Pose.IsSet()&&Photo.Pose->Valid()&&Photo.Pose->Scene==TEXT("saro")
     &&Photo.Pose->Eye.Equals(S47Three::ToThree(Lens),.02)&&Photo.Url.FindChar(TCHAR(','),Comma)
     &&FBase64::Decode(Photo.Url.Mid(Comma+1),Bytes)&&Bytes.Num()>2&&Bytes[0]==0xff&&Bytes[1]==0xd8
     &&FFileHelper::SaveArrayToFile(Bytes,*(Root/TEXT("block-original.jpg")))&&S47Image::DecodePixels(Photo.Url,Pixels,W,H)
     &&((W==640&&H==400)||(W==320&&H==200))&&Pixels.Num()==W*H,TEXT("retained JPEG from the blocked shutter")))return;
   const FVector2D Margin=Region.GetSize()*.25,A=Region.Min+Margin,B=Region.Max-Margin;
   const int32 X0=FMath::CeilToInt(A.X*W),X1=FMath::FloorToInt(B.X*W),Y0=FMath::CeilToInt(A.Y*H),Y1=FMath::FloorToInt(B.Y*H);
   if(X1-X0<2||Y1-Y0<2){Finish(false,TEXT("undersized lower-hull sample"));return;}
   double Sum=0;
   for(int32 Y=Y0;Y<Y1;++Y)for(int32 X=X0;X<X1;++X){const FColor& C=Pixels[Y*W+X];Sum+=.3*C.R+.59*C.G+.11*C.B;}
   const double Mean=Sum/((X1-X0)*(Y1-Y0)),Limit=S47CameraKit::DarkThreshold(F.HasKit(TEXT("film")),Cam->bLastFlash);
   Snapshot=S47J::New();S47J::Set(Snapshot,TEXT("mean"),Mean);S47J::Set(Snapshot,TEXT("limit"),Limit);
   S47J::Set(Snapshot,TEXT("crop"),TArray<double>{double(X0),double(Y0),double(X1),double(Y1)});
   S47J::Set(Snapshot,TEXT("photo"),Photo.Id);S47J::Set(Snapshot,TEXT("lens"),Lens.ToString());
   UE_LOG(LogTemp,Display,TEXT("S47 block photo %s lower mean %.3f threshold %.3f lens %s upper %s lower %s current frame %d"),
    *Photo.Id,Mean,Limit,*Lens.ToString(),*Center.ToString(),*Lower.ToString(),int32(GFrameCounter==Frame));
   const auto Rows=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E){return E.Night==23&&E.What==Claim;});
   const auto Slots=S47Hive::TonightEmissions().FilterByPredicate([](const FS47HiveEmission& E){return E.bLure;});
   const auto Watches=S47Gaze::Records().FilterByPredicate([&](const S47Gaze::FRecord& G){return G.Night==23&&G.Id==Subject;});
   if(!Check(Mean>=Limit&&Photo.Grade==S47PhotoLoop::GradeNone&&Photo.GazeSeen.IsEmpty()
     &&Photo.Targets.ContainsByPredicate([](const auto& T){return T.Key==FS47FreeformSession::NightReadTarget;})
     &&!Photo.Targets.ContainsByPredicate([](const auto& T){return T.Key.StartsWith(TEXT("field-manifest:"));})
     &&Watches.Num()==1&&Watches[0].Verdict!=S47Gaze::EVerdict::Seen&&!S47Gaze::PhotoSeenDuring(Subject,23,0.,1e300),TEXT("lit lower hull with no credited photo, field target or photo gaze")))return;
   if(!Check(!FS47HiveFieldManifest::Active()&&!S47NightTally::Busy()&&Rows.Num()==1&&Rows[0].Why==TEXT("cancelled")
     &&Rows[0].GazeId==Subject&&Rows[0].End>Rows[0].Start&&Slots.Num()==1&&Slots[0].Night==23&&Slots[0].Slot==S47HiveCore::MaxPlan
     &&Slots[0].Heard==ES47HiveHeard::None&&FS47HiveFieldManifest::Consequences().IsEmpty()
     &&FS47HiveFieldManifest::IgnoredCount()==0&&FS47HiveFieldManifest::FollowedCount()==0
     &&!FS47HiveFieldManifest::ShouldPrioritizeSaro(24)&&!F.HasFinding(TEXT("field_manifest_d23_barn_yard")),
     TEXT("single cancelled Hook, no Followed, Ignored or evidence consequence")))return;
   Finish(true,TEXT("PARTIAL: Carrier lower-hull obstruction, one denied exposure and controlled cancellation"));return;
  }
  if(DrivePhoto&&Stage>=88)
  {
   constexpr int32 N=23;
   const FString Subject=TEXT("lure:barn_yard"),Claim=TEXT("lure_carrier_n23"),Finding=TEXT("field_manifest_d23_barn_yard");
   const auto Hook=S47LoudSlots::ESys::Hook;
   if(!M->Night||!M->Night->Album||!M->FieldCamera||!M->PhotoLab||!M->FieldCamera->bHave||F.Seed()!=PointSeed)
   {Finish(false,TEXT("lost original photo equipment or Carrier seed"));return;}
   auto& Album=*M->Night->Album;
   const auto Rows=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E)
    {return E.Night==N&&E.Sys==Hook&&E.What==Claim;});
   const auto Lures=S47Hive::TonightEmissions().FilterByPredicate([](const FS47HiveEmission& E){return E.bLure;});
   const bool SameSlot=Lures.Num()==1&&Lures[0].Night==N&&Lures[0].Slot==S47HiveCore::MaxPlan;
   const bool SameHook=Rows.Num()==1&&Rows[0].Start==S47J::Num(Snapshot,TEXT("hookStart"),-2.)
     &&Rows[0].GazeId==Subject;
   const auto Matched=[&](const FS47AlbumShot& Exposure)
   {
    int32 Matches=0;
    for(const auto& Pair:Exposure.Targets)if(Pair.Key==S47PhotoGaze::FieldKey(Subject))++Matches;
    return Matches==1&&Exposure.GazeSeen==Subject&&Exposure.Grade>=S47PhotoLoop::GradeFaint
       &&Exposure.Grade<=S47PhotoLoop::GradeClose&&!Exposure.bUnavailable&&!Exposure.IsDeveloped()
       &&Exposure.Pose.IsSet()&&Exposure.Pose->Valid()&&Exposure.Pose->Scene==TEXT("saro");
   };
   if(Stage==88)
   {
    if(Age-At<.1||FScreenshotRequest::IsScreenshotRequested())return;
    bool Orb=false;
    const auto* Body=Cast<UStaticMeshComponent>(FS47HiveFieldManifest::PhotoBody(M,Orb));
    if(!Check(Up&&!Lead&&SameSlot&&Lures[0].StartClock<=F.Clock()&&F.Clock()<Lures[0].EndClock&&Lures[0].Heard==ES47HiveHeard::None&&SameHook
      &&Rows[0].End<0&&S47NightTally::Owns(Hook,Claim)&&FS47HiveFieldManifest::ActiveSourceId()==Subject
      &&FS47HiveFieldManifest::ActiveAnchorId()==TEXT("barn_yard")&&!Orb&&IsValid(Body)&&Body->IsRegistered()
      &&Body->IsVisible()&&!Body->bHiddenInGame&&Body->GetOwner()==M->Web.Get()&&Body->GetStaticMesh()
      &&Body->GetStaticMesh()->GetPathName()==TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer")
      &&!F.HasFinding(Finding)&&FS47HiveFieldManifest::Consequences().IsEmpty()&&!S47Gaze::PhotoSeenDuring(Subject,N,0.,1e300)
      &&M->World->Area==TEXT("saro")&&M->Web->Area()==TEXT("saro")&&!M->Web->IsHidden()&&!F.Held()
      &&!M->World->bDriving&&!M->World->bBusy&&!M->ModalOpen()&&M->FieldCamera->bRaised
      &&Album.Left()==CameraFilm&&Album.Shots().Num()==CameraShots
      &&IFileManager::Get().FileSize(*(Root/TEXT("carrier-viewfinder.png")))>0,
      TEXT("same open Hook, uncredited slot and registered saucer in original SARO scene at shutter")))return;
    M->FieldCamera->Sync();
    const FVector Lens=M->FieldCamera->PhotoLoc,Center=Body->GetComponentLocation();
    const FRotator Look=M->FieldCamera->PhotoRot;
    if(!Check(FVector::Dist2D(Center,FVector(10400.,46000.,0.))<.1&&FMath::Abs(Center.Z-709.7603)<=32.2
      &&FVector::Dist(Lens,M->Player->EyeUE())<100.&&FVector::Dist2D(Lens,Center)<5500.
      &&FVector::DotProduct(Look.Vector(),(Center-Lens).GetSafeNormal())>.996
      &&S47PhotoGaze::InFrame(Lens,Look,M->FieldCamera->LensFov(),double(US47FieldCamera::PHOTO_W)/US47FieldCamera::PHOTO_H,Center)
      &&S47PhotoGaze::InSight(M->Web.Get(),*M->FieldCamera,Subject),TEXT("production sight check on live Carrier, in frame from the driver's exit")))return;
    S47J::Set(Snapshot,TEXT("shutter"),F.Clock());
    M->PhotoLab->Shutter();
    if(!Check(Album.Shots().Num()==CameraShots+1&&Album.Left()==CameraFilm-1,TEXT("one native exposure consumed exactly one film frame")))return;
    const auto& Original=Album.Shots().Last();
    RetainedPhotoId=Original.Id;RetainedPhotoUrl=Original.Url;
    S47J::Set(Snapshot,TEXT("id"),Original.Id);S47J::Set(Snapshot,TEXT("grade"),Original.Grade);
    S47J::Set(Snapshot,TEXT("gaze"),Original.GazeSeen);S47J::Set(Snapshot,TEXT("filmLeft"),Album.Left());
    TArray<uint8> Bytes;int32 Comma=INDEX_NONE;TArray<FColor> Pixels;int32 Width=0,Height=0;
    if(!Check(Original.Url.FindChar(TCHAR(','),Comma)&&FBase64::Decode(Original.Url.Mid(Comma+1),Bytes)
       &&Bytes.Num()>2&&Bytes[0]==0xff&&Bytes[1]==0xd8&&FFileHelper::SaveArrayToFile(Bytes,*(Root/TEXT("carrier-original.jpg")))
       &&S47Image::DecodePixels(Original.Url,Pixels,Width,Height)&&((Width==640&&Height==400)||(Width==320&&Height==200))
       &&Pixels.Num()==Width*Height&&!Original.Id.IsEmpty()&&Matched(Original)
       &&Original.Pose->Eye.Equals(S47Three::ToThree(Lens),.02)
       &&FVector::DotProduct(Original.Pose->Forward,(S47Three::ToThree(Center)-Original.Pose->Eye).GetSafeNormal())>.996
       &&S47Gaze::PhotoSeenDuring(Subject,N,0.,1e300),TEXT("actual graded carrier JPEG, pose, exact target and new photo credit")))return;
    M->PhotoLab->Toggle();Go(89);return;
   }
   if((Stage==89&&Up&&Age-At<.5)||(Stage==90&&Age-At<.5))return;
   const auto& History=FS47HiveFieldManifest::Consequences();
   if(!Check(!Up&&!Lead&&!S47NightTally::Owns(Hook,Claim)&&SameSlot&&Lures[0].Heard==ES47HiveHeard::Followed
      &&F.HasFinding(Finding)&&History.Num()==1&&History[0].Night==N&&History[0].SourceId==Subject
      &&History[0].Area==TEXT("farm")&&History[0].AnchorId==TEXT("barn_yard")&&History[0].bFollowed&&!History[0].bNextNightAtSaro
      &&FS47HiveFieldManifest::FollowedCount()==1&&FS47HiveFieldManifest::IgnoredCount()==0
      &&!FS47HiveFieldManifest::ShouldPrioritizeSaro(N+1)&&Album.Left()==CameraFilm-1&&Album.Shots().Num()==CameraShots+1
      &&Album.Shots().Last().Id==RetainedPhotoId&&Album.Shots().Last().Url==RetainedPhotoUrl&&Matched(Album.Shots().Last())
      &&Album.Shots().Last().Grade==S47J::Int(Snapshot,TEXT("grade"),-1),
      TEXT("exact album exposure, one followed lure, finding and slot six result, no ignored consequence")))return;
   if(!F.EventPlaces||F.EventPlaces->TimesUsed(TEXT("barn"))!=1||F.EventPlaces->LastNight(TEXT("barn"))!=N
      ||F.EventPlaces->LastKind(TEXT("barn"))!=TEXT("lights"))
   {Finish(false,TEXT("Carrier did not leave one barn light report across Continue"));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Carrier town report stage%d: lights at barn once on night %d"),Stage,N);
   if(Stage==89)
   {
    // This watcher may already have looked toward the barn during the drive. Require
    // the actual photograph as the reason the Hook ended, irrespective of prior gaze time.
    const auto Page=S47NightPage::Collect();
    const auto Lines=S47NightPage::Build(Page).FilterByPredicate([&](const S47NightPage::FRow& R)
     {return R.Id==Claim||R.Id==Subject;});
    const auto Gaze=Page.Gaze.FilterByPredicate([&](const S47Gaze::FRecord& R){return R.Night==N&&R.Id==Subject;});
    if(!Check(SameHook&&Rows[0].End>Rows[0].Start&&Rows[0].End>=S47J::Num(Snapshot,TEXT("shutter"))
       &&Rows[0].Why==TEXT("photographed")&&Page.Night==N&&Page.Granted.Contains(TEXT("hook:")+Claim)
       &&Page.Photo.Contains(Subject)&&Gaze.Num()==1&&Gaze[0].Verdict==S47Gaze::EVerdict::Seen
       &&Lines.Num()==1&&Lines[0].Id==Claim&&Lines[0].bStarted&&Lines[0].bEnded&&Lines[0].bGaze&&Lines[0].bPhoto
       &&Lines[0].Claim==S47NightPage::EClaim::Claimed&&Lines[0].Verdict==S47Gaze::EVerdict::Seen&&Lines[0].Secs==Gaze[0].Secs,
       TEXT("F10 joined one photographed Hook to its exact Carrier gaze and photo")))return;
    S47J::Set(Snapshot,TEXT("f10Reason"),Rows[0].Why);S47J::Set(Snapshot,TEXT("hookEnd"),Rows[0].End);
    S47J::Set(Snapshot,TEXT("gazeSeconds"),Lines[0].Secs);
    if(!Restore(TEXT("carrier-photo")))return;
    Go(90);return;
   }
   FString Text;
   if(!Check(Stage==90&&Restores==2&&FFileHelper::LoadFileToString(Text,*(Root/TEXT("carrier-photo.json"))),
     TEXT("reopened original disk state after Continue")))return;
   const auto Disk=S47J::Read(Text),Session=S47J::Obj(Disk,TEXT("freeform"));
   const auto Manifest=S47J::Obj(Session,TEXT("hiveManifest")),Plan=S47J::Obj(S47J::Obj(Session,TEXT("hive")),TEXT("plan"));
   const auto Heard=S47J::Nums(Plan,TEXT("heard"));
   const auto Photos=S47J::Arr(S47J::Obj(Disk,TEXT("album")),TEXT("shots")),EventsOnDisk=S47J::Arr(Manifest,TEXT("consequences"));
   if(!Check(Photos.Num()==1&&EventsOnDisk.Num()==1&&Photos[0].IsValid()&&EventsOnDisk[0].IsValid(),
     TEXT("one stored exposure and one stored outcome")))return;
   const auto Frame=Photos[0]->AsObject(),Outcome=EventsOnDisk[0]->AsObject();
   if(!Check(S47J::Int(Manifest,TEXT("lastLureNight"))==N&&S47J::Int(Manifest,TEXT("followed"))==1
     &&S47J::Int(Manifest,TEXT("ignored"),-1)==0&&S47J::Int(Outcome,TEXT("night"))==N&&S47J::Bool(Outcome,TEXT("followed"))
     &&S47J::Str(Outcome,TEXT("source"))==Subject&&S47J::Str(Outcome,TEXT("anchor"))==TEXT("barn_yard")
     &&S47J::Int(Plan,TEXT("night"))==N&&S47J::Bool(Plan,TEXT("lure"))&&Heard.IsValidIndex(S47HiveCore::MaxPlan)
     &&Heard[S47HiveCore::MaxPlan]==int32(ES47HiveHeard::Followed)&&S47J::Str(Frame,TEXT("id"))==RetainedPhotoId
     &&S47J::Str(Frame,TEXT("url"))==RetainedPhotoUrl&&S47J::Str(Frame,TEXT("gz"))==Subject,
     TEXT("disk carries exact exposure, followed slot, history and spent lure guard")))return;
   Finish(true,TEXT("PARTIAL: Carrier drive photo, F10 and disk Continue. Inspect the original frame separately."));return;
  }
  if(DriveProbe&&Stage>=82)
  {
   // One isolated process. Travel starts with the real garage controls and boarding callback,
   // excludes walking to the garage. No clock jumps or player/truck placements on this leg.
   struct FRun
   {
    TArray<FVector2D> Route;
    FVector2D Last=FVector2D::ZeroVector;
    FVector Park=FVector::ZeroVector;
    int32 Index=0;
    double Clock=0,Metres=0,Active=0,Wall=0;
    bool bEnded=false;
    double LastReport=-1.;
    int32 LastStage=0;
   };
   static FRun Run;
   auto* W=M->World.Get();auto* Walker=M->Player.Get();
   const bool Live=Up&&FS47HiveFieldManifest::ActiveSourceId()==TEXT("lure:barn_yard")
     &&FS47HiveFieldManifest::ActiveAnchorId()==TEXT("barn_yard");
   if(!M->EastWing){Finish(false,TEXT("missing garage"));return;}
   if(Stage!=Run.LastStage||Age-Run.LastReport>=1.)
   {
    const auto* Cab=W->CabDrive();
    UE_LOG(LogTemp,Display,TEXT("S47 drive stage=%d age=%.2f clock=%.2f door=%.2f busy=%d driving=%d held=%d handling=%d live=%d step=%d metres=%.2f cab=%s speed=%.2f player=%s"),
     Stage,Age,F.Clock(),S47J::Num(M->EastWing->Save(),TEXT("garage"),-1.),int32(W->bBusy),int32(W->bDriving),int32(F.Held()),
     int32(Cab&&Cab->bHandling),int32(Live),Run.Index,Run.Metres,Cab?*Cab->Pos.ToString():TEXT("none"),Cab?Cab->Speed:0.,*Walker->Pos.ToString());
    Run.LastStage=Stage;Run.LastReport=Age;
   }
   if(!Run.bEnded&&!Live)
   {
    Run.bEnded=true;
    UE_LOG(LogTemp,Display,TEXT("S47 drive carrier ended stage=%d drive_m=%.2f elapsed_clock=%.3f"),Stage,Run.Metres,F.Clock()-S47J::Num(Snapshot,TEXT("start")));
    S47J::Set(Snapshot,TEXT("lostAtWorldS"),F.Clock()-S47J::Num(Snapshot,TEXT("start")));
    S47J::Set(Snapshot,TEXT("lostAtM"),Run.Metres);
   }
   if(!M->EastWing||!M->Night||!M->Night->Album||!M->PhotoLab||!M->FieldCamera||!M->FieldCamera->bHave
     ||W->Autopilot||W->TestInput||W->bCommuteVehicle||W->Area!=TEXT("saro")||M->Web->Area()!=TEXT("saro"))
   {Finish(false,TEXT("lost SARO, camera or exclusive hand controls"));return;}
   if(Stage==82)
   {
    if(!Check(Live&&Walker->OnUse&&!Walker->TestMove&&!W->bBusy&&!W->bDriving&&!F.Held()
      &&FVector2D(Walker->Pos.X-38.,Walker->Pos.Z-5.215).Size()<2.2
      &&S47J::Num(M->EastWing->Save(),TEXT("garage"),1.)==0.,TEXT("Carrier active before the garage control")))return;
    Walker->OnUse(TEXT("eastwing:garage-door-in"));Go(83);return;
   }
   if(Stage==83)
   {
    if(S47J::Num(M->EastWing->Save(),TEXT("garage"),0.)<.95)return;
    W->Roam(TEXT("saro"));Go(84);return;
   }
   if(Stage==84||Stage==85)
   {
    auto* D=W->CabDrive();
    // The cab takes over the view before the boarding fade gives input back.
    if(Stage==84&&(W->bBusy||!W->bDriving||!Walker->bCameraHeld||!D||!D->bHandling
      ||!Walker->IsActive()||F.Held()||!M->Story||M->Story->IsCinematic()||M->UI->Faded()))return;
    if(!D||!W->bDriving||!Walker->bCameraHeld||!Walker->IsActive()||!Walker->GetController()
      ||!D->bHandling||!D->bSlopeFeel||W->bBusy||F.Held()||!D->LastStop.IsEmpty())
    {Finish(false,FString::Printf(TEXT("unexpected halt or controller change active=%d pc=%d driving=%d camera=%d handling=%d slope=%d busy=%d held=%d: %s"),
       int32(Walker->IsActive()),int32(Walker->GetController()!=nullptr),int32(W->bDriving),int32(Walker->bCameraHeld),
       int32(D&&D->bHandling),int32(D&&D->bSlopeFeel),int32(W->bBusy),int32(F.Held()),D?*D->LastStop:TEXT("no cab")));return;}
    const FVector2D P(D->Pos.X,D->Pos.Z);
    if(Stage==84)
    {
     if(!Check(W->CabTruck()&&W->CabTruck()->TripoJeep()&&P.Equals(FVector2D(35.4,-.4),.25)
       &&FMath::Cos(D->Heading)<-.995&&FMath::Abs(D->Speed)<.1,TEXT("stationary service Jeep at its original garage pose")))return;
     Run.Last=P;Run.Clock=F.Clock();Run.Wall=FPlatformTime::Seconds();
     auto& R=Run.Route;
     // East wing exit and S47Legs junction. Blend westbound apron into the southbound lane.
     R={{35.4,5.5},{35.4,14.5}};
     auto AppendTurn=[&](double X,double Z,double Radius,double Begin,double End)
     {
      for(int32 K=1;K<=9;++K){const double A=FMath::DegreesToRadians(Begin+(End-Begin)*K/9.);
       R.Add(FVector2D(X+Radius*FMath::Cos(A),Z+Radius*FMath::Sin(A)));}
     };
     AppendTurn(29.4,14.5,6.,0.,90.);
     R.Append({{20.,20.5},{15.,20.5},{11.,21.1},{5.,23.9},{1.,24.5},{-19.8,24.5}});
     AppendTurn(-19.8,30.5,6.,-90.,-180.);
     R.Append({{-25.8,46.},{-25.8,488.}});
     // Approach from SARO (+Z), then follow FarmWorldTest through the gate to its proven stop.
     AppendTurn(-17.8,488.,8.,180.,90.);
     for(const FVector& Q:{FVector(12,0,196),FVector(28,0,196.7),FVector(55,0,197.6),FVector(80,0,198),FVector(96,0,196.8)})
     {const FVector Here=S47FarmWorld::RoadToArea(W->Area,Q);R.Add(FVector2D(Here.X,Here.Z));}
     Go(85);
    }
    else
    {
     const double StepM=(P-Run.Last).Size();
     if(!FMath::IsFinite(StepM)||StepM>5.){Finish(false,TEXT("discontinuous drive"));return;}
     Run.Metres+=StepM;Run.Last=P;Run.Active+=FMath::Min(Dt,.1);
    }
    const auto& R=Run.Route;
    while(R.IsValidIndex(Run.Index+1))
    {
     const FVector2D To=R[Run.Index]-P;
     if(To.Size()>.85&&(To|(R[Run.Index+1]-R[Run.Index]))>=0.)break;
     ++Run.Index;
    }
    const FVector2D Prev=Run.Index?R[Run.Index-1]:FVector2D(35.4,-.4);
    const FVector2D Span=R[Run.Index]-Prev;
    if((P-Prev-Span*FMath::Clamp(((P-Prev)|Span)/Span.SizeSquared(),0.,1.)).Size()>2.){Finish(false,FString::Printf(TEXT("lost vehicle path at %s, heading %.3f, next waypoint %d (%s)"),*P.ToString(),D->Heading,Run.Index,*R[Run.Index].ToString()));return;}
    const double Final=(R.Last()-P).Size();
    if(Final<.45)
    {
     Walker->TestMove=FVector2D(0.,D->Speed>.025?1.:D->Speed<-.025?-1.:0.);
     if(FMath::Abs(D->Speed)>.07)return;
     Walker->TestMove.Reset();
     if(!W->CabTruck()){Finish(false,TEXT("lost Jeep"));return;}
     Run.Park=W->CabTruck()->Position;
     const double GameS=F.Clock()-Run.Clock;
     UE_LOG(LogTemp,Display,TEXT("S47 drive arrival m=%.3f active_s=%.3f world_s=%.3f wall_s=%.3f live=%d"),
       Run.Metres,Run.Active,GameS,FPlatformTime::Seconds()-Run.Wall,int32(Live));
     S47J::Set(Snapshot,TEXT("metres"),Run.Metres);S47J::Set(Snapshot,TEXT("activeS"),Run.Active);
     S47J::Set(Snapshot,TEXT("driveWorldS"),GameS);S47J::Set(Snapshot,TEXT("liveAtStop"),Live);
     if(!Check(Run.Index==R.Num()-1&&Run.Metres>600.&&Run.Active>0&&GameS>0.
       &&FMath::Abs(FS47FreeformSession::AdvanceClock(Run.Clock,Run.Active)-F.Clock())<3.
       &&W->GetOutHere(),TEXT("continuous player drive and normal stationary egress at Alderete")))return;
     Go(86);return;
    }
    const bool Highway=P.Y>40.&&P.Y<488.&&P.X<-23.;
    const double Cap=Highway?FMath::Min(21.,FMath::Sqrt(9.+7.*FMath::Max(0.,481.-P.Y))):
     P.Y>490.&&P.X>5.?6.:3.5;
    FVector2D From=P,Aim=R.Last();double Look=FMath::Max(2.5,D->Speed*.65);
    for(int32 K=Run.Index;K<R.Num();++K)
    {
     const FVector2D V=R[K]-From;const double Len=V.Size();
     if(Len>=Look){Aim=From+V*(Look/Len);break;}
     Look-=Len;From=R[K];
    }
    const FVector2D V=Aim-P;
    const double Right=V.X*FMath::Cos(D->Heading)-V.Y*FMath::Sin(D->Heading);
    const double Steer=D->SteerFor(2.*Right/FMath::Max(.1,V.SizeSquared()));
    const double Throttle=FMath::Clamp((FMath::Min(Cap,FMath::Max(.18,Final*.8))-D->Speed)*.8,-1.,1.);
    Walker->TestMove=FVector2D(Steer,-Throttle);return;
   }
   if(W->bDriving||W->bBusy||Walker->bCameraHeld||F.Held()||!M->Story||M->Story->IsCinematic()||M->UI->Faded()||!Walker->IsActive()||Age-At<.5)return;
   const FVector Target=S47Three::ToUE(S47FarmWorld::RoadToArea(W->Area,FVector(128.,7.1,160.)));
   const FVector Eye=Walker->EyeUE();
   if(!Target.Equals(FVector(10400.,46000.,710.),.01)||FVector::Dist2D(Eye,Target)>5400.
     ||FVector::Dist(W->ServicePosition(),Run.Park)>.1||M->Web->IsHidden())
   {Finish(false,TEXT("wrong farm stop, projection or parked Jeep"));return;}
   if(Stage==86)
   {
    const FVector Aim=S47Three::ToThree(Target-Eye);
    Walker->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);Walker->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
    M->PhotoLab->Toggle();Go(87);return;
   }
   M->FieldCamera->Sync();
   const FVector Lens=M->FieldCamera->PhotoLoc;const FRotator View=M->FieldCamera->PhotoRot;
   S47Gaze::FBlock Block;
   const bool Clear=S47Gaze::ClearToWhy(M->Web.Get(),Lens,Target,{},1.,&Block);
   const double Elapsed=F.Clock()-S47J::Num(Snapshot,TEXT("start"));
   S47J::Set(Snapshot,TEXT("cameraWorldS"),Elapsed);S47J::Set(Snapshot,TEXT("liveAtLens"),Live);
   S47J::Set(Snapshot,TEXT("clear"),Clear);S47J::Set(Snapshot,TEXT("lens"),Lens.ToString());
   UE_LOG(LogTemp,Display,TEXT("S47 drive camera from %s to %s elapsed_clock=%.3f live=%d clear=%d %s %s %.2fm"),
    *Lens.ToString(),*Target.ToString(),Elapsed,int32(Live),int32(Clear),*Block.Pass,*Block.What,Block.FromEyeM);
   if(!Check(Stage==87&&M->FieldCamera->bRaised&&M->Night->Album->Left()>0&&FVector::Dist(Eye,Lens)<100.
     &&FVector::DotProduct(View.Vector(),(Target-Lens).GetSafeNormal())>.996
     &&S47PhotoGaze::InFrame(Lens,View,M->FieldCamera->LensFov(),double(US47FieldCamera::PHOTO_W)/US47FieldCamera::PHOTO_H,Target)
     &&Clear&&S47Gaze::ClearTo(M->Web.Get(),Eye,Target,{},1.),TEXT("camera ready with clear sight to barn_yard coordinates")))return;
   if(DrivePhoto)
   {
    if(!Check(!Run.bEnded&&Live&&S47J::Bool(Snapshot,TEXT("liveAtStop"))&&S47J::Bool(Snapshot,TEXT("liveAtLens"))
        &&!FScreenshotRequest::IsScreenshotRequested()&&S47PhotoGaze::On()&&S47Gaze::LogOn()&&S47PhotoLoop::Grade()
        &&M->Night->Album->Shots().Num()==CameraShots&&M->Night->Album->Left()==CameraFilm,
        TEXT("same live Carrier through stop and viewfinder, original loaded film untouched")))return;
    Shot(TEXT("carrier-viewfinder"));Go(88);return;
   }
   Finish(true,TEXT("PARTIAL: garage drive, clock and lens to target coordinates only. No live encounter or photo claim."));return;
  }
  if(CarrierTest)
  {
   constexpr int32 N=23;
   constexpr double Base=22.*86400.;
   const FString Claim=TEXT("lure_carrier_n23"),Key=TEXT("hook:")+Claim;
   const auto Hook=S47LoudSlots::ESys::Hook;
   const auto& Book=S47LoudSlots::Tonight();
   const auto* Mind=S47Hive::LiveMind();
   const auto Lures=S47Hive::TonightEmissions().FilterByPredicate([](const FS47HiveEmission& E){return E.bLure;});
   const double Hour=(F.Clock()-Base)/3600.;
   const auto LogCarrier=[&]()
   {
    UE_LOG(LogTemp,Display,TEXT("S47 carrier stage=%d seed=%d hour=%.6f plan=%d planned=%d quiet=%d count=%d face=%s shape=%s budget=%d spent=%d used=%d room=%d own=%d busy=%d one=%d week=%d cryptid=%d big=%d modal=%d active=%d"),
     Stage,F.Seed(),Hour,Mind?Mind->Plan.Night:-1,int32(Mind&&Mind->Plan.bLure),int32(F.QuietNight(N)),Lures.Num(),
     S47HiveLures::VariantName(S47HiveLures::Tonight(N)),S47NightShape::PhaseName(S47NightShape::Now()),Book.Budget,Book.Spent,Book.Used,
     int32(Book.May(Hook,Claim,23.05,false)),int32(Book.Had(Hook,Claim)),int32(S47NightTally::Busy()),int32(M->OneAtATime()),
     int32(FS47WeekCase::Holds(M)||FS47WeekCase::WeekCaseNightHolds(M)),int32(S47Cryptid::Quiet()),
     int32(F.Happenings&&(F.Happenings->BigOwns(N)||F.Happenings->BigLive())),int32(M->ModalOpen()),int32(Up));
    for(const auto& E:Lures)UE_LOG(LogTemp,Display,TEXT("S47 carrier night=%d slot=%d heard=%d start=%.6f end=%.6f"),
     E.Night,E.Slot,int32(E.Heard),(E.StartClock-Base)/3600.,(E.EndClock-Base)/3600.);
   };
   if(Stage==80&&Age-At<.4)return;
   if(Stage==80||Up||Age-At>5.)LogCarrier();
   if(!Mind||Mind->Seed!=PointSeed||Mind->Plan.Night!=N||!Mind->Plan.bLure||F.QuietNight(N)
      ||Lures.Num()!=1||Lures[0].Night!=N||Lures[0].Slot!=S47HiveCore::MaxPlan||Lures[0].Heard!=ES47HiveHeard::None
      ||S47HiveLures::Tonight(N)!=S47HiveLures::EVariant::Carrier||Book.Night!=N||!Book.bPoints
      ||M->World->Area!=TEXT("saro")||M->Web->Area()!=TEXT("saro")||F.Held()||Lead||!F.RulesLive())
   {Finish(false,TEXT("missing original night 23 carrier or conflicting act"));return;}
   if(Stage==80)
   {
    const double Target=Base+23.05*3600.;
    if(!Check(!Up&&!S47NightTally::Busy()&&!Book.Had(Hook,Claim)&&Book.May(Hook,Claim,23.05,false)
       &&Lures[0].StartClock>F.Clock()&&Lures[0].StartClock<Target&&Lures[0].EndClock>Target+180.
       &&FS47FieldTicker::PreRollAllows(M,F,N,Hour)&&!FS47HiveFieldManifest::ShouldPrioritizeSaro(N)
       &&F.TestAdvance(Target-F.Clock()),TEXT("untouched transmission and free Hook budget before Peak")))return;
    Go(81);return;
   }
   if(!Up&&Age-At<=5.)return;
   const auto HookRows=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E)
    {return E.Night==N&&E.Sys==Hook&&E.What==Claim;});
   const int32 CostIndex=Book.SpentKeys.IndexOfByKey(Key);
   if(!Check(Stage==81&&Up&&Lures[0].StartClock<=F.Clock()&&F.Clock()<Lures[0].EndClock
      &&S47NightShape::Now()==S47NightShape::EPhase::Peak&&S47NightShape::Live().bPeakSpent
      &&S47NightTally::Owns(Hook,Claim)&&HookRows.Num()==1&&HookRows[0].End<0&&HookRows[0].GazeId==TEXT("lure:barn_yard")&&Book.Had(Hook,Claim)
      &&Book.SpentPts.IsValidIndex(CostIndex)&&Book.SpentPts[CostIndex]==3&&!Book.PendingSight.Contains(Key)
      &&FS47HiveFieldManifest::ActiveSourceId()==TEXT("lure:barn_yard")&&FS47HiveFieldManifest::ActiveAnchorId()==TEXT("barn_yard"),
      TEXT("native Carrier Step claimed one three-point Hook while slot six was on air")))return;
   TInlineComponentArray<UStaticMeshComponent*> Components(M->Web.Get());
   int32 Count=0;
   for(auto* C:Components)if(IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&C->GetStaticMesh()
      &&C->GetStaticMesh()->GetPathName()==TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer"))
   {
    const FVector P=C->GetComponentLocation();
    if(FVector::Dist2D(P,FVector(10400.,46000.,0.))>.1||FMath::Abs(P.Z-709.7603)>32.2)
    {Finish(false,TEXT("unexpected physical Carrier placement"));return;}
    ++Count;
   }
   if(!Check(Count==1&&!M->Web->IsHidden(),TEXT("one physical saucer over the projected barn yard")))return;
   Go(82);
   if(BlockTest)
   {
    if(!Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("clear evidence channel for the unblocked viewfinder")))return;
    // Reuse the positive control's start. At the farm another event can own this slot first.
    // Only the obstruction probe places the observer after the live Carrier is confirmed.
    M->Player->Place(71.74,495.06,0.);
    const FVector Aim=S47Three::ToThree(FVector(10400.,46000.,710.)-FVector(7174.,49506.,106.7));
    M->Player->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);M->Player->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
    if(!M->PhotoLab){Finish(false,TEXT("missing photo lab"));return;}
    M->PhotoLab->Toggle();
    if(!Check(M->FieldCamera->bRaised&&M->Night->Album->Shots().IsEmpty()&&S47Gaze::LogOn()&&S47PhotoGaze::On()
      &&S47PhotoLoop::Grade()&&!M->World->bDriving,TEXT("fresh camera raised on foot after Carrier activation")))return;
    CameraFilm=M->Night->Album->Left();
    return;
   }
   if(DriveProbe)
   {
    Snapshot=S47J::New();S47J::Set(Snapshot,TEXT("start"),F.Clock());
    if(DrivePhoto)
    {
     if(!Check(M->Night&&M->Night->Album&&M->FieldCamera&&M->FieldCamera->bHave
        &&M->Night->Album->Left()>0&&M->Night->Album->Shots().IsEmpty()
        &&!F.HasFinding(TEXT("field_manifest_d23_barn_yard"))&&!S47Gaze::PhotoSeenDuring(TEXT("lure:barn_yard"),23,0.,1e300),
        TEXT("no previous exposure or barn yard finding at Carrier start")))return;
     CameraFilm=M->Night->Album->Left();CameraShots=M->Night->Album->Shots().Num();
     S47J::Set(Snapshot,TEXT("hookStart"),HookRows[0].Start);
     S47J::Set(Snapshot,TEXT("filmBefore"),CameraFilm);
    }
    return;
   }
   Finish(true,TEXT("PARTIAL: genuine night 23 Carrier and Hook, no arrival or resolution"));return;
  }
  const auto Events=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E)
   {return E.Night==1&&E.Sys==Sys&&E.What==Id;});
  const bool Tracked=Own&&S47NightTally::Busy()&&Events.Num()==1&&Events[0].End<0&&S47LoudSlots::Tonight().Had(Sys,Id);
  auto CheckPeak=[&](bool PresentedNow)
  {
   S47LoudSlots::FNight Reopened;
   Reopened.Load(S47LoudSlots::Tonight().Save());
   const auto& Shape=S47NightShape::Live();
   return Check(Shape.Night==1&&Shape.bPeakSpent==PresentedNow&&(Shape.LastLoud>=0.)==PresentedNow
      &&Reopened.Night==1&&Reopened.Had(Sys,Id)==PresentedNow,
      PresentedNow?TEXT("presented saucer committed the Peak and its saved slot"):TEXT("no Peak or saved slot for an unpresented warning"));
  };
  auto ProbeSkip=[&](bool Manifest)
  {
   const bool Next=SkipCase.EndsWith(TEXT("Next"));
   const double Before=F.Clock();
   if(!Check(!F.Held()&&Tracked&&Events[0].Start>=0.&&FS47HiveFieldManifest::Consequences().IsEmpty(),
      TEXT("skip starts unpaused with one open row and no history")))return;
   // Longer than the complete 4.5 s warning. A pause is not a clock skip.
   M->bPausedByMenu=true;
   const bool Held=F.Held();
   for(int32 I=0;I<60;++I)
   {
    FS47FieldTicker::Step(M,F,.1);
    FS47HiveFieldManifest::Step(M,F,.1);
   }
   M->bPausedByMenu=false;
   if(!Check(Held&&!F.Held()&&!F.WaitUntil(Before)&&F.Clock()==Before&&S47NightTally::Owns(Sys,Id)
      &&FS47FieldTicker::Busy()!=Manifest&&FS47HiveFieldManifest::Active()==Manifest
      &&FS47HiveFieldManifest::Consequences().IsEmpty(),TEXT("held and refused wait retain the same phase and tally")))return;
   // Night one's spine may forbid sleeping past its first turn. Never bypass that refusal.
   const double Delta=Next?86400.:240.;
   const bool Advanced=Next?F.TestAdvance(Delta):F.WaitUntil(Before+Delta);
   if(!Check(Advanced&&F.Clock()==Before+Delta&&FS47FreeformSession::NightOf(F.Clock())==(Next?2:1),
      TEXT("accepted skip reached the exact same-night or next-night target")))return;
   if(!Check(!FS47FieldTicker::Busy()&&!FS47HiveFieldManifest::Active()&&!S47NightTally::Owns(Sys,Id),
      TEXT("skip itself closed the act before another Step or cleanup")))return;
   FS47FieldTicker::CancelForTest();
   FS47HiveFieldManifest::CancelForTest();
   const auto Rows=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E)
    {return E.Night==1&&E.Sys==Sys&&E.What==Id;});
   const auto& Log=FS47HiveFieldManifest::Consequences();
   if(!Check(!FS47FieldTicker::Busy()&&!FS47HiveFieldManifest::Active()&&!S47NightTally::Owns(Sys,Id)
      &&Rows.Num()==1&&Rows[0].Start==Events[0].Start&&Rows[0].End>=Rows[0].Start&&Rows[0].End<=Before
      &&Rows[0].Why==(Manifest?TEXT("manifest timeout"):TEXT("cancelled"))
      &&S47LoudSlots::Had(Sys,1,Id)==Manifest&&Log.Num()==int32(Manifest)
      &&(!Manifest||(Log[0].Night==1&&!Log[0].bFollowed&&Log[0].SourceId==Source))
      &&FS47HiveFieldManifest::ShouldPrioritizeSaro(2)==Manifest&&FS47HiveFieldManifest::FollowedCount()==0
      &&FS47HiveFieldManifest::IgnoredCount()==int32(Manifest),
      TEXT("one sealed original row, lead refunded or manifest ignored once on its own night")))return;
   if(!Next&&!CheckPeak(Manifest))return;
   Finish(true,TEXT("PARTIAL: held, refused and accepted field skip ")+SkipCase);
  };
  if(Stage==3)
  {
   if(!Check(Lead&&!Up&&Tracked,TEXT("production Step began the expected lead with one active tally and slot")))return;
   if(!CheckPeak(false))return;
   if(SkipCase.StartsWith(TEXT("Lead"))){ProbeSkip(false);return;}
   S47J::Set(Snapshot,TEXT("lastLeadClock"),F.Clock());Go(4);return;
  }
  if(Stage==4&&Lead)
  {
   if(Up||!Tracked){Finish(false,TEXT("lead lost ownership or overlapped a manifestation"));return;}
   S47J::Set(Snapshot,TEXT("lastLeadClock"),F.Clock());
   return;
  }
  if(ActivePhoto&&Stage>=40&&Stage<=44)
  {
   if(!M->Night||!M->Night->Album||!M->FieldCamera||!M->PhotoLab||!M->FieldCamera->bHave)
   {Finish(false,TEXT("photo equipment or album lost"));return;}
   auto& Album=*M->Night->Album;
   const FString Subject=TEXT("field-manifest:")+Source;
   const auto HasSubject=[&](const FS47AlbumShot& Exposure)
   {
    int32 Matches=0;
    for(const auto& Pair:Exposure.Targets)if(Pair.Key==Subject)++Matches;
    return Matches==1;
   };
   const FName AnchorId(*S47J::Str(Snapshot,TEXT("anchorId")));
   const FName AnchorArea(*S47J::Str(Snapshot,TEXT("anchorArea")));
   const FString Finding=FString::Printf(TEXT("field_manifest_d1_%s"),*AnchorId.ToString());
   const FVector Road(S47J::Num(Snapshot,TEXT("roadX")),S47J::Num(Snapshot,TEXT("roadY")),0.);
   TInlineComponentArray<UStaticMeshComponent*> Meshes(M->Web.Get());
   UStaticMeshComponent* Body=nullptr;
   for(auto* C:Meshes)if(IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&C->GetStaticMesh()
      &&C->GetStaticMesh()->GetPathName()==TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer"))
   {
    if(Body){Finish(false,TEXT("duplicate saucer in photo scene"));return;}
    Body=C;
   }
   if(Stage<=42)
   {
    if(!Up||Lead||!Tracked||Events[0].Start!=S47J::Num(Snapshot,TEXT("row"))||FS47HiveFieldManifest::ActiveSourceId()!=Source
       ||FS47HiveFieldManifest::ActiveAnchorId()!=AnchorId||!FS47HiveFieldManifest::Consequences().IsEmpty()
       ||F.HasFinding(Finding)||S47Gaze::PhotoSeenDuring(Source,1,0.,1e300))
    {Finish(false,TEXT("subject ended or was credited before exposure"));return;}
    if(Stage==40&&(M->World->Area!=TEXT("saro")||M->Web->Area()!=TEXT("saro")||Age-At<.6))
    {
     if(Age-At>3.)Finish(false,TEXT("walker did not stay in the Caliche_E SARO scene"));
     return;
    }
    if(!Body||M->World->Area!=TEXT("saro")||M->Web->Area()!=TEXT("saro")||M->World->bDriving
       ||M->World->bBusy||F.Held()||M->ModalOpen()||M->Web->IsHidden()||FVector::Dist2D(Body->GetComponentLocation(),Road)>=1.)
    {Finish(false,TEXT("live saucer not presented on resolved scene XY in an unpaused on-foot scene"));return;}
    const FVector Center=Body->GetComponentLocation(),Eye=M->Player->EyeUE();
    const FVector Aim=S47Three::ToThree(Center-Eye);
    const double Flat=FVector::Dist2D(Center,Eye);
    if(Flat<2600.||Flat>3000.){Finish(false,TEXT("walker not at the expected field viewpoint"));return;}
    if(Stage==40)
    {
     M->Player->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);
     M->Player->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
     M->PhotoLab->Toggle();
     if(!Check(M->FieldCamera->bRaised,TEXT("camera controller raised the collected camera after a real area handoff")))return;
     Go(41);return;
    }
    if(Age-At<.2)return;
    M->FieldCamera->Sync();
    const FVector Lens=M->FieldCamera->PhotoLoc;
    const FRotator Look=M->FieldCamera->PhotoRot;
    UPrimitiveComponent* Ignore[]={Body};
    if(!Check(M->FieldCamera->bRaised&&FVector::DotProduct(Look.Vector(),(Center-Lens).GetSafeNormal())>.996
       &&S47PhotoGaze::InFrame(Lens,Look,M->FieldCamera->LensFov(),double(US47FieldCamera::PHOTO_W)/US47FieldCamera::PHOTO_H,Center)
       &&S47Gaze::ClearTo(M->Web.Get(),Lens,Center,TArrayView<UPrimitiveComponent* const>(Ignore,1),90.),
       TEXT("actual lens sees the active saucer unobstructed near the frame centre")))return;
    if(Stage==41)
    {
     if(!Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("viewfinder evidence channel free")))return;
     Shot(TEXT("ticker-viewfinder"));Go(42);return;
    }
    if(!Check(IFileManager::Get().FileSize(*(Root/TEXT("ticker-viewfinder.png")))>0
       &&Album.Shots().Num()==CameraShots&&Album.Left()==CameraFilm,TEXT("viewfinder captured without consuming a film frame")))return;
    S47J::Set(Snapshot,TEXT("shutter"),F.Clock());
    M->PhotoLab->Shutter();
    if(!Check(Album.Shots().Num()==CameraShots+1&&Album.Left()==CameraFilm-1,TEXT("production shutter consumed exactly one frame")))return;
    const auto& Original=Album.Shots().Last();
    RetainedPhotoId=Original.Id;RetainedPhotoUrl=Original.Url;
    TArray<uint8> Bytes;int32 Comma=INDEX_NONE;
    TArray<FColor> Pixels;int32 Width=0,Height=0;
    auto Report=S47J::New();
    S47J::Set(Report,TEXT("tickerPhoto"),Original.Id);S47J::Set(Report,TEXT("gaze"),Original.GazeSeen);
    S47J::Set(Report,TEXT("matchedSubject"),HasSubject(Original));
    S47J::Set(Report,TEXT("grade"),Original.Grade);S47J::Set(Report,TEXT("source"),Source);
    S47J::Set(Report,TEXT("body"),Center.ToString());S47J::Set(Report,TEXT("eye"),Eye.ToString());
    S47J::Set(Report,TEXT("filmLeft"),Album.Left());S47J::Set(Report,TEXT("targets"),Original.Targets.Num());
    Evidence.Add(MakeShared<FJsonValueObject>(Report));
    if(!Check(!Original.bUnavailable&&!Original.IsDeveloped()&&!Original.Id.IsEmpty()
       &&Original.Url.FindChar(TCHAR(','),Comma)&&FBase64::Decode(Original.Url.Mid(Comma+1),Bytes)
       &&Bytes.Num()>2&&Bytes[0]==0xff&&Bytes[1]==0xd8&&FFileHelper::SaveArrayToFile(Bytes,*(Root/TEXT("ticker-original.jpg")))
       &&S47Image::DecodePixels(Original.Url,Pixels,Width,Height)&&((Width==640&&Height==400)||(Width==320&&Height==200))
       &&Pixels.Num()==Width*Height&&Original.Pose.IsSet()&&Original.Pose->Valid()&&Original.Pose->Scene==TEXT("saro")
       &&Original.Pose->Eye.Equals(S47Three::ToThree(Lens),.02)
       &&FVector::DotProduct(Original.Pose->Forward,(S47Three::ToThree(Center)-Original.Pose->Eye).GetSafeNormal())>.996,
       TEXT("actual rendered album JPEG and exposure pose retained for review")))return;
    if(!Check(HasSubject(Original)&&Original.Grade>=S47PhotoLoop::GradeFaint&&Original.GazeSeen==Source
       &&S47Gaze::PhotoSeenDuring(Source,1,0.,1e300),TEXT("the native album graded the field subject and recorded this gaze proof")))return;
    M->PhotoLab->Toggle();
    Go(43);return;
   }
   if(Stage==43&&Up&&Age-At<.5)return;
   if(Stage==44&&Age-At<.5)return;
   const auto& Log=FS47HiveFieldManifest::Consequences();
   if(!Check(!Up&&!Lead&&!Own&&!Body&&F.HasFinding(Finding)&&Log.Num()==1&&Log[0].Night==1&&Log[0].SourceId==Source
      &&Log[0].Area==AnchorArea&&Log[0].AnchorId==AnchorId&&Log[0].bFollowed&&!Log[0].bNextNightAtSaro
      &&FS47HiveFieldManifest::FollowedCount()==1&&FS47HiveFieldManifest::IgnoredCount()==0
      &&!FS47HiveFieldManifest::ShouldPrioritizeSaro(2),TEXT("one followed resolved incident and one field finding, no ignored-night priority")))return;
   if(Stage==43)
   {
    const auto Watches=S47Gaze::Records().FilterByPredicate([&](const S47Gaze::FRecord& R){return R.Id==Source&&R.Night==1;});
    if(!Check(!S47NightTally::Busy()&&Events.Num()==1&&Events[0].Start==S47J::Num(Snapshot,TEXT("row"))
       &&Events[0].End>Events[0].Start&&Events[0].End>=S47J::Num(Snapshot,TEXT("shutter"))
       &&Events[0].End<S47J::Num(Snapshot,TEXT("deadline"))&&Events[0].Why==TEXT("photographed")
       &&Watches.Num()==1&&Watches[0].Verdict==S47Gaze::EVerdict::Seen&&Watches[0].Secs<S47Gaze::SeenSecs
       &&JoinedFieldRow(Id,Source,Sys,1,true),
       TEXT("F10 closed the same row as photographed before an unaided Seen verdict or timeout")))return;
    if(!CheckPeak(true))return;
    auto Row=S47J::New();S47J::Set(Row,TEXT("f10Reason"),Events[0].Why);S47J::Set(Row,TEXT("end"),Events[0].End);
    S47J::Set(Row,TEXT("start"),Events[0].Start);S47J::Set(Row,TEXT("sightSeconds"),Watches[0].Secs);
    Evidence.Add(MakeShared<FJsonValueObject>(Row));
    if(!Restore(TEXT("ticker-photo")))return;
    Go(44);return;
   }
   if(!Check(Restores==2&&Album.Shots().Num()==CameraShots+1&&Album.Left()==CameraFilm-1
      &&Album.Shots().Last().Id==RetainedPhotoId&&Album.Shots().Last().Url==RetainedPhotoUrl
      &&HasSubject(Album.Shots().Last())&&Album.Shots().Last().GazeSeen==Source&&Album.Shots().Last().Grade>=S47PhotoLoop::GradeFaint,
      TEXT("disk Continue preserved the exact graded exposure, gaze ID and film count")))return;
   Finish(true,TEXT("PARTIAL: ActivePhoto on one live horizon light, physical shutter and disk Continue"));return;
  }
  if(Stage==4||Stage==5)
  {
   const FName AnchorId(*S47J::Str(Snapshot,TEXT("anchorId")));
   const FName AnchorArea(*S47J::Str(Snapshot,TEXT("anchorArea")));
   if(!Check(M->World->Area==TEXT("saro")&&M->Web->Area()==TEXT("saro"),TEXT("manifest observed at SARO")))return;
   const FVector Target(S47J::Num(Snapshot,TEXT("x")),S47J::Num(Snapshot,TEXT("y")),0.);
   TInlineComponentArray<UStaticMeshComponent*> Meshes(M->Web.Get());
   int32 Bodies=0,AtPoint=0;
   for(auto* C:Meshes)if(IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&C->GetStaticMesh()
     &&C->GetStaticMesh()->GetPathName()==TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer"))
   {
    ++Bodies;
    if(FVector::Dist2D(C->GetComponentLocation(),Target)<1.)++AtPoint;
   }
   if(Up)
   {
    if(Lead||!Tracked||Bodies!=1||AtPoint!=1||FS47HiveFieldManifest::ActiveSourceId()!=Source
       ||FS47HiveFieldManifest::ActiveAnchorId()!=AnchorId)
    {Finish(false,TEXT("missing, duplicate or unexpected saucer, source, anchor or tally"));return;}
    if(Stage==4)
    {
     // Both production Steps see the previous clock. Freeform advances it before this observer.
     const double StartClock=S47J::Num(Snapshot,TEXT("lastLeadClock"),-1.);
     const auto* Def=FS47FieldTicker::FindDef(FName(*Id));
     if(!Check(Age-At>=4.&&Def&&Def->HoldS==150.&&StartClock>0.&&S47NightTally::Now()==StartClock
        &&F.Clock()>=StartClock&&F.Clock()<=FS47FreeformSession::AdvanceClock(StartClock,.1)+1.e-6,
        TEXT("lead handed off to one saucer on the exact live stage at the pre-step clock")))return;
     if(!CheckPeak(true))return;
     if(ActivePhoto)
     {
      S47J::Set(Snapshot,TEXT("row"),Events[0].Start);S47J::Set(Snapshot,TEXT("deadline"),StartClock+Def->HoldS);
      // Use the projected location in the current SARO scene. WalkOver resolves the road scene.
      M->Player->Place(Target.X*.01,Target.Y*.01+28.,UE_DOUBLE_PI);
      Go(40);return;
     }
     if(SkipCase.StartsWith(TEXT("Active"))){ProbeSkip(true);return;}
     S47J::Set(Snapshot,TEXT("deadline"),StartClock+Def->HoldS);Go(5);
    }
    return;
   }
   const double Deadline=S47J::Num(Snapshot,TEXT("deadline"),-1.);
   if(!Check(Stage==5&&!Lead&&!Own&&!S47NightTally::Busy()&&!Bodies&&Events.Num()==1
      &&Events[0].End>Events[0].Start&&Events[0].Why==TEXT("manifest timeout")
      &&Deadline>0.&&Events[0].End>=Deadline&&Events[0].End<=FS47FreeformSession::AdvanceClock(Deadline,.1)+1.e-6,
      TEXT("unobserved saucer timed out after its hold, removed its body and ended the same F10 row")))return;
   if(!Restore(TEXT("ticker-ignored")))return;
   Go(6);return;
  }
  const auto& History=FS47HiveFieldManifest::Consequences();
  if(Stage==6)
  {
   if(Age-At<.5)return;
   F.TestLiveRules();
   const FName AnchorId(*S47J::Str(Snapshot,TEXT("anchorId")));
   const FName AnchorArea(*S47J::Str(Snapshot,TEXT("anchorArea")));
   if(!Check(Restores==2&&!Lead&&!Up&&!Own&&History.Num()==1&&History[0].Night==1&&!History[0].bFollowed
      &&History[0].SourceId==Source&&History[0].Area==AnchorArea&&History[0].AnchorId==AnchorId
      &&History[0].bNextNightAtSaro&&FS47HiveFieldManifest::IgnoredCount()==1&&FS47HiveFieldManifest::FollowedCount()==0,
      TEXT("unmodified Continue retained exactly one ignored incident")))return;
   if(!Check(F.TestAdvance(86400.+19.35*3600.-F.Clock()),TEXT("advance the actual session to the second dusk")))return;
   Go(7);return;
  }
  if(FollowTest&&Stage>=8)
  {
   const FName AnchorId(*S47J::Str(Snapshot,TEXT("anchorId")));
   const FString Rule=TEXT("ft_farm_df_hum"),Subject=TEXT("ufo:")+Rule;
   const FString Claim=TEXT("light:")+Rule;
   const auto& Budget=S47LoudSlots::Tonight();
   const auto Rows=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E)
    {return E.Night==2&&E.Sys==Sys&&E.What==Rule;});
   const bool Open=Rows.Num()==1&&Rows[0].End<0&&S47NightTally::Owns(Sys,Rule)&&S47NightTally::Busy();
   const FVector West(-900.,-1750.,-62.),Pivot=West+FVector(0.,0.,750.);
   if(F.Seed()!=1||FS47FreeformSession::NightOf(F.Clock())!=2||Restores!=2||M->World->bDriving||F.Held()
      ||S47FieldFrame::ActiveLeg(M)!=TEXT("saro")||!M->Omen||History.IsEmpty()||History[0].Night!=1
      ||History[0].SourceId!=Source||History[0].bFollowed||!History[0].bNextNightAtSaro||History[0].AnchorId!=AnchorId
      ||Budget.Night!=2||Budget.Used!=1||Budget.Spent!=1||!Budget.Had(Sys,Rule)||!Budget.SpentKeys.Contains(Claim))
   {Finish(false,TEXT("lost prior consequence or wrong night two owner"));return;}
   if(Stage==8)
   {
    const auto Saved=FS47FieldTicker::Save();
    if(!Check(Open&&Lead&&!Up&&History.Num()==1&&!S47NightShape::Live().bPeakSpent&&Budget.PendingSight.Contains(Claim)
       &&S47J::Int(Saved,TEXT("rollNight"))==2&&S47J::Int(Saved,TEXT("rollBucket"))==44,
       TEXT("ordinary second-night Step reserved the farm light in bucket 44")))return;
    Snapshot=S47J::New();S47J::Set(Snapshot,TEXT("secondStart"),Rows[0].Start);
    M->Player->Place(-4.,-15.5,0.);
    Go(9);return;
   }
   if(Rows.Num()!=1||Rows[0].Start!=S47J::Num(Snapshot,TEXT("secondStart")))
   {Finish(false,TEXT("wrong second-night row identity"));return;}
   if(Stage==9&&Lead)
   {
    if(!Open||Up||History.Num()!=1){Finish(false,TEXT("interrupted second lead"));return;}
    if(Age-At>.35)
    {
     const auto Signals=M->Omen->Sources().FilterByPredicate([&](const FS47OmenSource& O){return O.Id==TEXT("ticker:")+Rule;});
     if(Signals.Num()!=1||!Signals[0].bComing||Signals[0].bResidual||Signals[0].Reach!=180.
        ||!S47Three::ToUE(Signals[0].At).Equals(West,.1))
     {Finish(false,TEXT("farm warning did not move to west gate"));return;}
     S47J::Set(Snapshot,TEXT("westLead"),1.);
    }
    return;
   }
   bool IsOrb=false;
   const auto* Fx=Cast<UNiagaraComponent>(FS47HiveFieldManifest::PhotoBody(M,IsOrb));
   if(Stage==9||Stage==10)
   {
    if(!Open||Lead||!Up||History.Num()!=1||Budget.PendingSight.Contains(Claim)||!S47NightShape::Live().bPeakSpent
       ||FS47HiveFieldManifest::ActiveAnchorId()!=TEXT("gate_west")||FS47HiveFieldManifest::ActiveSourceId()!=Subject
       ||!IsOrb||!IsValid(Fx)||!Fx->GetAsset()||!Fx->IsActive()||Fx->IsComplete()||!Fx->IsRegistered()
       ||Fx->GetOwner()!=M->Web.Get()||!Fx->IsVisible()||Fx->bHiddenInGame||M->Web->IsHidden()
       ||!Fx->GetComponentLocation().Equals(Pivot,5.))
    {Finish(false,TEXT("west gate lacks the live redirected Niagara orb"));return;}
    const FVector Eye=M->Player->EyeUE(),Aim=S47Three::ToThree(Pivot-Eye);
    if(Stage==9)
    {
     if(!Check(Age-At>=4.6&&S47J::Num(Snapshot,TEXT("westLead"))==1.,
        TEXT("warning and orb redirected to SARO gate_west: ")+Fx->GetComponentLocation().ToString()))return;
     M->Player->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);
     M->Player->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
     Go(10);return;
    }
    if(Age-At<.45)return;
    if(!Check(FVector::Dist2D(Eye,West)<600.&&FVector::DotProduct(M->Player->ForwardUE(),(Pivot-Eye).GetSafeNormal())>.99
       &&S47Gaze::ClearTo(M->Web.Get(),Eye,Pivot,TArrayView<UPrimitiveComponent* const>(),5.)
       &&!FScreenshotRequest::IsScreenshotRequested(),TEXT("clear second-night sightline from the west gate approach")))return;
    Shot(TEXT("follow-west"));Go(11);return;
   }
   if(Stage==11&&Up&&Age-At<6.)return;
   if(!Check(Stage==11&&!Up&&!Lead&&!S47NightTally::Owns(Sys,Rule)&&!Fx&&Rows[0].Why==TEXT("seen")
      &&Rows[0].End>Rows[0].Start&&JoinedFieldRow(Rule,Subject,Sys,2,false)
      &&History.Num()==2&&History[1].Night==2&&History[1].Area==TEXT("saro")&&History[1].AnchorId==TEXT("gate_west")
      &&History[1].SourceId==Subject&&History[1].bFollowed&&!History[1].bNextNightAtSaro
      &&FS47HiveFieldManifest::IgnoredCount()==1&&FS47HiveFieldManifest::FollowedCount()==1
      &&F.HasFinding(TEXT("field_manifest_d2_gate_west"))&&!F.HasFinding(TEXT("field_manifest_d2_windmill_pad"))
      &&IFileManager::Get().FileSize(*(Root/TEXT("follow-west.png")))>0,
      TEXT("one seen F10 row and west gate finding after one ignored ridge")))return;
   Finish(true,TEXT("PARTIAL: ignored ridge, Continue, redirected second-night farm light seen at west gate"));return;
  }
  if(Stage!=7){Finish(false,TEXT("unexpected ticker test stage"));return;}
  if(Age-At<.35)return;
  const int32 Night=FS47FreeformSession::NightOf(F.Clock());
  const bool Prefer=FS47HiveFieldManifest::ShouldPrioritizeSaro(Night);
  const auto Next=FS47HiveFieldManifest::ResolveAnchorFor(M,TEXT("land"),TEXT("stage"),TEXT("east_ridge"),Prefer);
  if(!Check(Night==2&&History.Num()==1&&Prefer&&!FS47HiveFieldManifest::ShouldPrioritizeSaro(1)
     &&FS47HiveFieldManifest::ShouldPrioritizeSaro(3)&&!FS47HiveFieldManifest::ShouldPrioritizeSaro(4)
     &&Next.Area==TEXT("saro")&&Next.Source==S47AnchorRegistry::ESource::LiveActor&&Next.Actor.IsValid(),
     TEXT("night two selects a live SARO point and the priority window ends after night three")))return;
  if(FollowTest)
  {
   // Probe the original seed at a selected half-hour. Earlier buckets, including a possible
   // false alarm, do not run during TestAdvance. Only production Step may start this act.
   constexpr double Hour=22.1;
   const auto* Def=FS47FieldTicker::FindDef(TEXT("ft_farm_df_hum"));
   const auto* Roll=FS47FieldTicker::PickForRoll(F.Seed(),2,Hour,TSet<FName>(),false);
   const auto Normal=FS47HiveFieldManifest::ResolveAnchorFor(M,TEXT("farm"),TEXT("lure"),TEXT("windmill_pad"),false);
   const auto Shift=FS47HiveFieldManifest::ResolveAnchorFor(M,TEXT("farm"),TEXT("lure"),TEXT("windmill_pad"),Prefer);
   const FVector West(-900.,-1750.,-62.);
   UE_LOG(LogTemp,Display,TEXT("S47 follow night=%d seed=%d pick=%s normal=%s shifted=%s"),Night,F.Seed(),
    Roll?*Roll->Id.ToString():TEXT("none"),*Normal.Id.ToString(),*Shift.Id.ToString());
   if(!Check(F.Seed()==1&&S47NightTally::Seed(0)==1&&Def&&Roll==Def&&!Def->bFalseAlarm&&!Def->bOnce
      &&Def->Sys==Sys&&Def->Area==TEXT("farm")&&Def->Kind==TEXT("lure")&&Def->AnchorId==TEXT("windmill_pad")
      &&Def->AudioLeadS==5.&&FS47FieldTicker::PreRollAllows(M,F,2,Hour)
      &&Normal.Actor.IsValid()&&Normal.Source==S47AnchorRegistry::ESource::LiveActor&&Normal.Actor!=Shift.Actor
      &&Normal.Area==TEXT("farm")&&Normal.Id==Def->AnchorId&&Shift.Area==TEXT("saro")&&Shift.Kind==TEXT("lure")
      &&Shift.Id==TEXT("gate_west")&&Shift.Actor==Next.Actor&&Shift.Actor.IsValid()&&Shift.Actor->IsA<ATargetPoint>()
      &&Shift.Actor->ActorHasTag(FName(TEXT("S47Anchor.saro.lure.gate_west")))&&Shift.Actor->GetLevel()->bIsVisible
      &&Shift.Actor->GetLevel()==S47CountyMap::FindLayer(Shift.Actor->GetWorld(),S47CountyMap::Saro)
      &&Shift.Actor->GetActorLocation().Equals(West,.1)&&S47Three::ToUE(S47FieldFrame::Scene(Shift,TEXT("saro"))).Equals(West,.1)
      &&M->Audio&&M->Omen&&!F.HasFinding(TEXT("field_manifest_d2_gate_west"))&&!F.HasFinding(TEXT("field_manifest_d2_windmill_pad"))
      &&S47LoudSlots::Tonight().Night==2&&S47LoudSlots::Tonight().Used==0&&S47LoudSlots::Tonight().Spent==0,
      TEXT("live second-night forecast changes the farm lure to the original SARO gate actor")))return;
   if(!Check(F.TestAdvance(86400.+Hour*3600.-F.Clock()),TEXT("advance to the selected second-night bucket")))return;
   Go(8);return;
  }
  Finish(true,TEXT("PARTIAL: seeded lead, saucer, timeout, tally end, Continue and next-night anchor priority"));return;
 }
}
#endif
