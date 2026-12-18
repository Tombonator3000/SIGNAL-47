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

 // COW-TRACKS-20261122 (PLASTER-CAST-20261114 «Mangler: kuspor å støpe i»). Three looks for the cards: Herd, the cattle ring's milling
 // prints (Layout); Claw, the d163 trail of clawed prints up out of the arroyo (ClawTrail); Trail, an ordinary cow's walking line
 // (HoofTrail: S47CowTracks lays them by the herd and at the two waters). Each layout's first print is the one a cast is poured in.
 // MISSED-PRINTS-20261205 (N-46, S47MissedPrints.h): Bare, long bare prints in a walking line (BareTrail), laid only from the list
 // the caller gives (FS47HoofPrintCards::SetPrints); the map is S47GreyErrand's bare print drawn long. Never the photographed sheets.
 enum class ELook : uint8 { Herd=0, Claw, Trail, Bare };
 SIGNAL47_API TArray<FHoof> ClawTrail();
 // A cow's walk toward -z ending at the origin (the front print, the clearest), the left and right feet a track's width apart, a step
 // about a third of a metre, the hind foot now and then set down on the front one's print. bBack: at the front she stopped, milled
 // and went back the way she came, a second line beside the first with the toes the other way. The same every time for a Seed.
 SIGNAL47_API TArray<FHoof> HoofTrail(int32 Seed,bool bBack);
 SIGNAL47_API TArray<FHoof> PrintsOf(ELook Look,int32 Seed,bool bBack=false);
 inline constexpr double TrailStepM=.34,TrailHalfWidthM=.15,TrailBackOffM=.7;
 // MISSED-PRINTS-20261205: Count bare prints walking toward -z, the front one (the clearest) at the origin, left and right feet
 // BareHalfWidthM off the line, a long stride; each about BareLongM long. The same every time for a Seed.
 inline constexpr double BareStepM=.92,BareHalfWidthM=.12,BareLongM=.34,BareFootOfCard=.82;
 SIGNAL47_API TArray<FHoof> BareTrail(int32 Count,int32 Seed);
 SIGNAL47_API FColor BareTexel(double U,double V); // S47GreyErrand::BarePrintTexel on the square card (the print's own shape, long)

 // CODEX-TRACKS-20261122: Codex' photographed tracks (Tools/codexart/import_rows.json: the hoof sheet and the claw sheet, three prints
 // each in pale caliche, seen from above), drawn one print to a card by cropping the sheet (the web material's MapU and MapV) with a
 // soft oval alpha so the photograph's ground fades into the land's. Loaded softly by path: until they are imported, or with
 // s47.cast.CodexTracks 0, the drawn maps stand as before. The Herd look keeps its drawn map (the sheets show a line, not milling).
 inline const TCHAR* const CodexHoof=TEXT("/Game/CodexArt/Tracks/T_TracksHoof");
 inline const TCHAR* const CodexClaw=TEXT("/Game/CodexArt/Tracks/T_TracksClaw");
 struct FCrop{double U=.5,V=.5,Size=.3;};
 // The Index'th print on a sheet (any index: taken round the three), its middle and the square round it in the sheet's 0..1; the
 // toe toward small v, as the drawn maps have it.
 SIGNAL47_API FCrop PhotoPrint(bool bClaw,int32 Index);
 // The card's side against the drawn one's for the same print (the crop holds the print and the ground round it).
 inline double PhotoCardK(bool bClaw){return bClaw?1.:1.25;}
 // The photograph's ground brought to the land's sand (the web material's Color multiplies the sheet).
 SIGNAL47_API FLinearColor PhotoTint(bool bClaw);
 // The soft oval a photograph's card is seen through, 0 to 1 (the web material's alpha map reads its green).
 SIGNAL47_API double PhotoMask(double U,double V);
 SIGNAL47_API bool CodexOn(); // s47.cast.CodexTracks (1)
 SIGNAL47_API bool CodexWanted(ELook Look); // CodexOn and not the Herd look
 // The sheet, when this build has it imported (nullptr until then; asked of the disk once, loaded again only after it was let go).
 SIGNAL47_API UTexture2D* CodexMap(bool bClaw);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

// The cards themselves, owned by the area's web actor (they go with it; laid again when it comes back).
class SIGNAL47_API FS47HoofPrintCards
{
public:
 explicit FS47HoofPrintCards(bool bInClawTrail=false):Look(bInClawTrail?S47HoofPrints::ELook::Claw:S47HoofPrints::ELook::Herd){}
 explicit FS47HoofPrintCards(S47HoofPrints::ELook InLook):Look(InLook){}
 // Laid round Center (three, world), turned by Yaw as the site is (S47Three::Euler(0,Yaw,0)), each on the ground Floor gives there
 // (not finite: Center's height). Key: the site; laid again only when it changes, a card has gone, or the ground is measured now
 // (bMeasured) and was not before.
 // (CODEX-TRACKS-20261122: laid again too when the photographed sheet comes or goes, or s47.cast.CodexTracks is changed.)
 // bBack: the Trail look's turn back (HoofTrail).
 void Show(AActor* Owner,const FString& Key,const FVector& Center,double Yaw,int32 Seed,const TFunction<double(double,double)>& Floor,bool bMeasured,bool bBack=false);
 void Hide();
 // N-59 DUSK-TRAIL-20261205: the laid cards seen at K (0 to 1) of their own opacity (1: as laid); laid again, they are whole.
 void SetFade(float K);
 int32 Shown() const{return bVisible?Used:0;}
 bool PhotoShown() const{return bVisible&&bLaidPhoto;}
 S47HoofPrints::ELook LookOf() const{return Look;}
 // MISSED-PRINTS-20261205: the Bare look's prints (its own layout; Show lays these, and skips a print where Floor finds no ground).
 // The caller makes Key change when the list does.
 void SetPrints(const TArray<S47HoofPrints::FHoof>& In){Own=In;}
private:
 TArray<S47HoofPrints::FHoof> Own;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Cards;
 TWeakObjectPtr<UTexture2D> Map,Mask;
 TWeakObjectPtr<AActor> For;
 FString LaidKey;
 TArray<float> LaidFade; // N-59: each card's own opacity as laid
 int32 Used=0;
 bool bLaidMeasured=false,bVisible=false,bLaidPhoto=false;
 S47HoofPrints::ELook Look;
 UTexture2D* MapFor();
 UTexture2D* MaskFor();
 UStaticMeshComponent* Card(AActor* Owner,int32 I);
};
