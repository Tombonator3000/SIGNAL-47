#pragma once
#include "CoreMinimal.h"
#include "S47FxPass.h"

class AS47Web;
class FS47Flora;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UNiagaraComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UTexture2D;

// IMPACT-SITE-20261117 (Tom, 17 November: «The impact site after Marked Ground must be fancier, something epic: smoking, sparking,
// smouldering, Niagara effects»; his picture: a flat black disc, two smooth tan capsules and a creosote growing up through the middle).
// What the big night leaves (FS47Happenings' "bigmark" site), dressed on top of its prop so that it tells what happened and cools
// over the days:
//   fresh   (the night it came down, to FreshH hours): a scorched hollow inside a raised, cracked rim of thrown caliche, fused glass
//           that glints in a lamp, coals that pulse, a dull orange glow, a smoke column leaning with the wind, and now and then a
//           blue-white arc and a crackle from something under the ground;
//   cooling (to CoolH hours, the next day and evening): thin wisps only, the coals out, the glass still bright;
//   cold    (after): the scar, the rim and the marks, the glass dusted over.
// "fall" is the whole of it (the hollow, and the gouge the thing slid in along); "column" has no hollow of its own and gets the heat
// on its glassed ground; "rise" burnt nothing and is left as it was.
// All of it from engine shapes, two maps drawn here and systems the project already has (NS_S47_Smoke, NS_S47_ArcSparks, Tom's
// Cosmos chimney smoke when this build has it): no new asset. The lights are small, local and cast no shadow; nothing touches the sky.
// The effects run only within NearM of the player (FarM to stop: no flutter at the edge); the scar itself is drawn as far as the prop.
namespace S47ImpactSite
{
 enum class EPhase:uint8{Fresh,Cooling,Cold};
 inline constexpr double FreshH=8.,CoolH=30.;
 // How long a mark lies (S47BigNight's BigSite: Until = the clock it came down at + this).
 inline constexpr double MarkLastS=7*86400.;
 inline constexpr double NearM=300.,FarM=340.;
 // The gouge's length and the hollow's radius to the crest of its rim, in metres (the prop's own: BigMarkFall).
 inline constexpr double FurrowM=18.,PitM=2.6;
 // Never more than this at once: pieces laid, sparks in a burst, and smoke puffs alive from this file's own emitters.
 inline constexpr int32 MaxPieces=480,MaxSparks=24,MaxPuffs=160;

 /** Seconds since it came down (never negative), from the site's own clock. */
 SIGNAL47_API double AgeOf(double Clock,double Until);
 SIGNAL47_API EPhase PhaseOf(double AgeS);
 SIGNAL47_API const TCHAR* PhaseName(EPhase P);
 /** Each 0..1 at an age. Heat: the coals and their glow. Smoke: 1 a column, .3 and under wisps. Sparks: how often it arcs.
  *  Glass: how clean the fused patches are. Scar: the scorch's strength (it greys a little over the week). */
 struct FLevels{double Heat=0,Smoke=0,Sparks=0,Glass=0,Scar=1;};
 SIGNAL47_API FLevels LevelsOf(double AgeS);
 /** The effects run: within NearM, and until FarM once they do. */
 SIGNAL47_API bool FxOn(bool bWas,double AwayM);

 struct FShape{bool bCrater=false,bFurrow=false,bHeat=false;};
 SIGNAL47_API FShape ShapeOf(const FString& Variant);

 // One piece laid on the ground, in the site's own frame (three's metres from the foot, before its yaw; the furrow runs out along +z
 // and the thing stopped at the foot). Size: metres. Pitch: about the piece's own x after its yaw (its far end down, its near end up).
 enum class ETone:uint8{Pale,Dark,Glass,EmberDull,EmberWarm,EmberBright,Count};
 struct FPiece{FVector At=FVector::ZeroVector,Size=FVector::OneVector;double Yaw=0,Pitch=0;ETone Tone=ETone::Pale;bool bCube=false;};
 /** The same every time for a seed. */
 SIGNAL47_API TArray<FPiece> Layout(int32 Seed,const FShape& S);
 /** Burnt bare: nothing grows at this point of the site's frame. */
 SIGNAL47_API bool Burnt(const FShape& S,double X,double Z);
 /** The same ground as squares (centre x, z and half side), for the ground cover's own blocks; turned any way they still cover it. */
 SIGNAL47_API TArray<FVector> BurnSquares(const FShape& S);

 /** The smoke out of the hollow and the thin one off the gouge (NS_S47_Smoke's parameters; WindUE in cm/s). Rate 0: none. */
 SIGNAL47_API S47FxPass::FSmoke Column(const FLevels& L,const FVector& WindUE,S47FxPass::ETier T);
 SIGNAL47_API S47FxPass::FSmoke Trail(const FLevels& L,const FVector& WindUE,S47FxPass::ETier T);
 /** Seconds to the next burst at a level (U a uniform draw): 2 to 7 s at full heat, slower as it dies; negative: none. */
 SIGNAL47_API double SparkGap(double Level,double U);
 /** Sparks in a burst: an arc from what is buried, or a coal that pops. */
 SIGNAL47_API int32 SparkCount(S47FxPass::ETier T,bool bArc,bool bCalm);
 /** The glow over the hollow, in lumens, at a heat and a time (it breathes). */
 SIGNAL47_API float GlowLumens(double Heat,double T);

 // The maps: rgb a shade of the card's colour, alpha the mark. The hollow's scorch (round, ragged, rayed, an ash ring in it) and the
 // gouge's (a band along v that joins itself end to end).
 inline constexpr int32 MapW=128,MapH=128;
 SIGNAL47_API FColor ScorchTexel(double U,double V);
 SIGNAL47_API FColor FurrowTexel(double U,double V);

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

// What is drawn, owned by the area's web actor (it goes with it, and is laid again when it comes back).
class SIGNAL47_API FS47ImpactSiteFx
{
public:
 struct FIn
 {
  AS47Web* W=nullptr;
  FString Key,Variant;                      // the site (laid again only when it changes), and its shape
  FVector Center=FVector::ZeroVector;       // its foot, three's world
  double Yaw=0;FQuat Tilt=FQuat::Identity;  // as the prop is posed
  int32 Seed=1;
  TFunction<double(double,double)> Floor;   // the ground's height (not finite: the foot's)
  bool bMeasured=false;                     // the ground is read now (near enough)
  double AgeS=0,AwayM=0,T=0;                // since it came down; to the player; real seconds
  S47FxPass::ETier Tier=S47FxPass::ETier::High;
  bool bCalm=false;                         // no flashes
  FVector WindUE=FVector::ZeroVector;       // cm/s
  const TArray<TSharedPtr<FS47Flora>>* Flora=nullptr;
 };
 // A burst this frame, for its sound: where (three's world) and which kind.
 struct FOut{bool bSpark=false,bArc=false;FVector At=FVector::ZeroVector;};
 void Show(const FIn& In,FOut& Out);
 void Hide();
 /** For F10 and the tests: what is on now. */
 FString Report() const;
 int32 Pieces() const{return bVisible?Laid:0;}
private:
 struct FHidden{TWeakObjectPtr<UInstancedStaticMeshComponent> C;int32 Index=0;FTransform Was;};
 TWeakObjectPtr<AS47Web> For;
 TWeakObjectPtr<UInstancedStaticMeshComponent> Ism[int32(S47ImpactSite::ETone::Count)][2];
 TWeakObjectPtr<UMaterialInstanceDynamic> Mat[int32(S47ImpactSite::ETone::Count)];
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Cards;
 TWeakObjectPtr<UTexture2D> ScorchMap,FurrowMap;
 TWeakObjectPtr<UPointLightComponent> GlowLamp,TrailLamp,FlashLamp;
 TWeakObjectPtr<UNiagaraComponent> ColumnFx,TrailFx,RootFx,SparkFx;
 TArray<FHidden> Hidden;
 TArray<TWeakPtr<FS47Flora>> BurntFlora;
 TArray<FVector> Coals;                     // where a coal may pop (three's world)
 FVector ArcAt=FVector::ZeroVector;         // where it arcs
 FString LaidKey,BurntKey;
 S47ImpactSite::FShape Shape;
 S47ImpactSite::FLevels Last;
 // The plant batches as they were when they were last gone through (each one's count): gone through again only when one has changed.
 TMap<TWeakObjectPtr<UInstancedStaticMeshComponent>,int32> Scanned;
 // What was last written, so that a value is written only when it has changed: the glass and the scorch, and each smoke's parameters.
 S47FxPass::FSmoke SmokeWas[2];
 double NextSpark=-1,FlashAt=-1e9,PlantIn=0,LastAge=0,GlassWas=-1,ScarWas=-1,SlowAt=-1e9;
 int32 Laid=0,CardsUsed=0,Fired=0;
 bool bLaidMeasured=false,bVisible=false,bFx=false,bMade=false,bShrunk=false,bFlashOn=false,bSmokeSet[2]={false,false};
 void Make(AS47Web* W);
 void Lay(const FIn& In);
 void Plants(const FIn& In);
 void RestorePlants();
 bool ShrinkPlants();
 void StopFx();
 UStaticMeshComponent* Card(AS47Web* W,int32 I,bool bFurrow);
 UTexture2D* MapFor(bool bFurrow);
};
