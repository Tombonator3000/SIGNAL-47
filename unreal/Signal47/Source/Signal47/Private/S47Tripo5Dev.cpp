#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Sky.h"
#include "S47Three.h"
#include "S47Tripo5.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WorldLife.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Tripo5Dev, Log, All);

// F10 "Tripo 5" (TRIPO5-20261121, Tom's five figures of the encounter sheets, S47Tripo5.h): in SARO's yard, each by itself facing you
// at 11:00 and at 23:00 with the flashlight on, then all five in a row by day and by night. Without the private models (a build from
// Git alone) a line says so and passes: nothing here may fail for want of a licensed file. Nothing is saved.
// -S47DevSweep=/tmp/dir "-S47DevSweepGroup=Tripo 5" runs the group (also -S47Tripo5Lineup=/tmp/dir); pictures are tripo5-<id>-<when>.png.
namespace S47Tripo5DevLocal
{
 using S47Tripo5::FModel;
 struct FFixture
 {
  TArray<TWeakObjectPtr<UStaticMeshComponent>> Now;
  void Clear(){for(const auto& C:Now)if(UStaticMeshComponent* Cc=C.Get())Cc->DestroyComponent();Now.Reset();}
 };
 bool Have(const TCHAR* Path){return FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path)));}
 // Its width across, metres, as built (for the row).
 double WideOf(const UStaticMeshComponent* C){const UStaticMesh* Me=C?C->GetStaticMesh():nullptr;return Me?Me->GetBoundingBox().GetSize().X/100.:1.;}
 double TallOf(const UStaticMeshComponent* C){const UStaticMesh* Me=C?C->GetStaticMesh():nullptr;return Me?Me->GetBoundingBox().Max.Z/100.:0.;}
 // SARO's yard in SARO's terms (S47HapDev::Yard).
 const FVector2D Yard(7,19);
}

void FS47DevFreeform::AddTripo5(FS47DevEvents& E)
{
 using namespace S47Tripo5DevLocal;
 static const TCHAR* const Group=TEXT("Tripo 5");
 TSharedRef<FFixture> Fx=MakeShared<FFixture>();
 Tripo5Clear=[Fx]{Fx->Clear();};
 const auto Daylight=[this]{return M&&M->Life&&M->Life->Sky.IsValid()?M->Life->Sky->Daylight():-1.;};
 const auto Shot=[this](const FString& Name){if(!SweepDir.IsEmpty())FScreenshotRequest::RequestScreenshot(SweepDir/Name+TEXT(".png"),false,false);};
 // One figure with its pivot at Foot (Three metres), turned Yaw (its face, +Z, toward the player at Face).
 const auto Draw=[this,Fx](const FModel& Mo,const FVector& Foot,double Yaw)->UStaticMeshComponent*
 {
  if(!M->Web||!Have(Mo.Path))return nullptr;
  AS47Web* W=M->Web.Get();
  UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,Mo.Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
  if(!Mesh)return nullptr;
  auto* C=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(*FString::Printf(TEXT("S47Tripo5Dev_%s"),Mo.Id))));
  C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(W->GetRootComponent());C->SetStaticMesh(Mesh);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);C->SetCastShadow(true);
  C->RegisterComponent();
  double Ex[16];S47Three::Compose(Foot,S47Three::Euler(0,Yaw,0),FVector(1),Ex);
  C->SetWorldTransform(S47Three::MatToUE(Ex));
  Fx->Now.Add(C);
  return C;
 };
 const auto Ground=[this,Fx](double X,double Z,double Y0)
 {
  FCollisionQueryParams Under(SCENE_QUERY_STAT(S47Tripo5Ground),true);
  for(const auto& C:Fx->Now)if(const auto* Cc=C.Get())Under.AddIgnoredComponent(Cc);
  FHitResult Hit;
  if(M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(X,Y0+6.,Z),S47Three::ToUE(X,Y0-10.,Z),ECC_Visibility,Under))return S47Three::ToThree(Hit.ImpactPoint).Y;
  return Y0;
 };
 // A point Metres ahead of the player (Side to the right), on the ground, and the yaw that turns a figure's face to the player.
 const auto Ahead=[this,Ground](double Metres,double Side,FVector& Foot,double& Face)
 {
  const FVector P(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
  const double Yaw=M->Player->Yaw;
  const double X=P.X-FMath::Sin(Yaw)*Metres+FMath::Cos(Yaw)*Side,Z=P.Z-FMath::Cos(Yaw)*Metres-FMath::Sin(Yaw)*Side;
  Foot=FVector(X,Ground(X,Z,P.Y),Z);
  Face=FMath::Atan2(P.X-X,P.Z-Z);
 };
 // In the yard at an hour, looking out (as the Happenings lines stand there), the flashlight on at night; then.
 const auto Out=[this,Fx](double Hour,TFunction<void()> Then)
 {
  FStage S;S.From=Hour;S.To=Hour+.4;S.Area=TEXT("saro");S.Where=[]{return Yard;};S.Yaw=UE_DOUBLE_PI;
  Go(S,[this,Fx,Hour,Then]
  {
   if(!M->Web||!M->Player){Tell(false,TEXT("no player"));return;}
   Fx->Clear();
   if(M->Night&&M->Night->Flashlight){const bool bNight=Hour>=20.||Hour<5.;if(bNight)M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=bNight;}
   Then();
  });
 };
 const auto Report=[this,Fx,Daylight](const FString& What)
 {
  FString Sizes;bool bSized=true;
  for(const auto& C:Fx->Now)if(const UStaticMeshComponent* Cc=C.Get())
  {
   FString Id=Cc->GetStaticMesh()->GetName();Id.RemoveFromStart(TEXT("SM_Tripo5_"));
   const double H=TallOf(Cc);Sizes+=FString::Printf(TEXT(" %s %.2fm"),*Id,H);
   for(const FModel& Mo:S47Tripo5::Models())if(FString(Mo.Path).Contains(Cc->GetStaticMesh()->GetName()))
    bSized&=FMath::Abs(H-Mo.HeightM-(FCString::Strcmp(Mo.Id,TEXT("flatwoods"))==0?S47Tripo5::HoverM:0.))<.05;
  }
  const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
  const FString Line=FString::Printf(TEXT("%s, daylight %.3f, flashlight %s: %d drawn;%s%s"),*What,Daylight(),bLamp?TEXT("on"):TEXT("off"),Fx->Now.Num(),*Sizes,bSized?TEXT(""):TEXT("; a figure is not its prepared height"));
  UE_LOG(LogS47Tripo5Dev,Display,TEXT("S47: tripo5 %s"),*Line);
  Tell(bSized,Line,8);
 };
 const auto Missing=[this](const FString& What){const FString L=What+TEXT(": Tom's Tripo5 figures are not in this build (Content/Licensed/Tripo5)");UE_LOG(LogS47Tripo5Dev,Display,TEXT("S47: tripo5 %s"),*L);Tell(true,L,8);};

 // ---- each by itself, 11:00 and 23:00 ----
 for(int32 K=0;K<S47Tripo5::Models().Num();++K)
  for(const bool bNight:{false,true})
  {
   const FModel& Mo=S47Tripo5::Models()[K];
   E.AddFreeform(Group,FString::Printf(TEXT("%s, %s"),Mo.Label,bNight?TEXT("23:00, flashlight"):TEXT("11:00")),
    TEXT("SARO's yard, facing you a few metres off; a still figure, no rig yet"),
    [this,Out,Ahead,Draw,Report,Shot,Missing,K,bNight]
   {
    Out(bNight?23.:11.,[this,Ahead,Draw,Report,Shot,Missing,K,bNight]
    {
     const FModel& One=S47Tripo5::Models()[K];
     const FString When=bNight?TEXT("night"):TEXT("day");
     FVector Foot;double Face=0;
     Ahead(FMath::Max(3.2,One.HeightM*2.3),0,Foot,Face);
     if(!Draw(One,Foot,Face)){Missing(FString(One.Id)+TEXT(", ")+When);return;}
     AimAt(Foot+FVector(0,One.HeightM*.55,0));
     After(1.5,[this,Report,Shot,K,When]
     {
      Shot(FString::Printf(TEXT("tripo5-%s-%s"),S47Tripo5::Models()[K].Id,*When));
      After(.3,[Report,K,When]{Report(FString::Printf(TEXT("%s, %s"),S47Tripo5::Models()[K].Id,*When));});
     });
    });
   });
  }
 // ---- all five in a row, 11:00 and 23:00 ----
 for(const bool bNight:{false,true})
  E.AddFreeform(Group,FString::Printf(TEXT("All five in a row, %s"),bNight?TEXT("23:00, flashlight"):TEXT("11:00")),
   TEXT("SARO's yard, the five side by side 7 m ahead, shortest to tallest: their sizes against each other and the yard"),
   [this,Out,Ahead,Draw,Report,Shot,Missing,bNight]
  {
   Out(bNight?23.:11.,[this,Ahead,Draw,Report,Shot,Missing,bNight]
   {
    const FString When=bNight?TEXT("night"):TEXT("day");
    // Shortest to tallest from the left; each a little apart.
    TArray<const FModel*> Order;for(const FModel& Mo:S47Tripo5::Models())Order.Add(&Mo);
    Order.Sort([](const FModel& A,const FModel& B){return A.HeightM<B.HeightM;});
    double Side=-3.4;FVector Mid=FVector::ZeroVector;int32 N=0;
    for(const FModel* Mo:Order)
    {
     FVector Foot;double Face=0;
     const double Wide=Mo->HeightM>2?1.8:1.;
     Ahead(7.,Side+Wide/2,Foot,Face);
     if(Draw(*Mo,Foot,Face)){Mid+=Foot;++N;}
     Side+=Wide+.45;
    }
    if(N==0){Missing(TEXT("all five, ")+When);return;}
    Mid/=N;
    AimAt(Mid+FVector(0,1.1,0));
    After(1.8,[this,Report,Shot,When]
    {
     Shot(TEXT("tripo5-all-")+When);
     After(.3,[Report,When]{Report(TEXT("all five, ")+When);});
    });
   });
  });
}
