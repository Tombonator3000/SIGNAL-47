#pragma once
#include "CoreMinimal.h"

class AActor;
class UStaticMeshComponent;
class UTexture2D;

// HOOF-PRINTS-20261115 (TODO PLASTER-CAST/GREY-ERRAND rester, 15 Nov): the cattle ring's hoof prints, where the plaster cast's hook
// (FS47Happenings::CastGround, "cattle_ring") points: shallow cloven prints in the sand just outside the ring of cows, so that there is
// something to pour plaster into. Drawn as S47GreyErrand draws its prints: flat cards in the lit translucent web material with a map
// drawn here once, the hollow a shade darker than the ground, a soft ragged edge and the soil pushed up a little round it. The two claws
// of a hoof with the cleft between, about 8 to 10 cm long, trodden every which way where the herd stood and milled (no walking line).
// Only while the hook is live (the site not done and not past its clock) and never on concrete, asphalt or SARO's slab.
namespace S47HoofPrints
{
 // The map: CardM square, the hoof's toe toward -y (v small), as S47GreyErrand's prints. Rgb a shade (1 the ground), alpha the print.
 inline constexpr int32 MapW=64,MapH=64;
 inline constexpr double CardM=.12,HoofLongM=.09;
 SIGNAL47_API FColor Texel(double U,double V);
 // One print round the hook's point, in the site's own frame (three x/z, before its yaw): At, Heading (radians, the way the toe
 // points, 0 toward -z), Scale (of the card; the hoof HoofLongM*Scale long) and Fade (its strength). The first is the clearest, at
 // the point itself. The same every time for a Seed.
 struct FHoof{FVector2D At=FVector2D::ZeroVector;double Heading=0,Scale=1,Fade=1;};
 SIGNAL47_API TArray<FHoof> Layout(int32 Seed);
 // Hard ground at a road-local point: the highway and its shoulders, or SARO's own ground.
 SIGNAL47_API bool OnHard(double RoadX,double RoadZ);
 // The hook is live: the site not done and not past its own clock (Until 0: no clock).
 inline bool Live(bool bDone,double Until,double Clock){return !bDone&&!(Until>0&&Clock>=Until);}
 // Drawn: a live cattle ring's, not on hard ground.
 inline bool Drawn(const FString& Kind,bool bDone,double Until,double Clock,bool bHard){return Kind==TEXT("cattle")&&Live(bDone,Until,Clock)&&!bHard;}
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

// The cards themselves, owned by the area's web actor (they go with it; laid again when it comes back).
class SIGNAL47_API FS47HoofPrintCards
{
public:
 explicit FS47HoofPrintCards(bool bInClawTrail=false):bClawTrail(bInClawTrail){}
 // Laid round Center (three, world), turned by Yaw as the site is (S47Three::Euler(0,Yaw,0)), each on the ground Floor gives there
 // (not finite: Center's height). Key: the site; laid again only when it changes, a card has gone, or the ground is measured now
 // (bMeasured) and was not before.
 void Show(AActor* Owner,const FString& Key,const FVector& Center,double Yaw,int32 Seed,const TFunction<double(double,double)>& Floor,bool bMeasured);
 void Hide();
 int32 Shown() const{return bVisible?Used:0;}
private:
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Cards;
 TWeakObjectPtr<UTexture2D> Map;
 TWeakObjectPtr<AActor> For;
 FString LaidKey;
 int32 Used=0;
 bool bLaidMeasured=false,bVisible=false;
 bool bClawTrail;
 UTexture2D* MapFor();
 UStaticMeshComponent* Card(AActor* Owner,int32 I);
};
