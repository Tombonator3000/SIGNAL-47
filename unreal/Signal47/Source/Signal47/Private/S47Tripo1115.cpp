// TRIPO-1115: Tom's Tripo export of 15 November 2026: three dead cows and the shared single-wide (S47Tripo1115.h).
#include "S47Tripo1115.h"
#include "S47Three.h"
#include "S47TownSites.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Tripo1115, Log, All);

namespace S47Tripo1115Local
{
 // As Tools/tripo20261115/prepare.py names them (manifest.json) and import_assets.py puts them.
 const TCHAR* const Hereford=TEXT("/Game/Licensed/Tripo20261115/SM_Tripo1115_Cow_Hereford.SM_Tripo1115_Cow_Hereford");
 const TCHAR* const Angus=TEXT("/Game/Licensed/Tripo20261115/SM_Tripo1115_Cow_Angus.SM_Tripo1115_Cow_Angus");
 const TCHAR* const Charolais=TEXT("/Game/Licensed/Tripo20261115/SM_Tripo1115_Cow_Charolais.SM_Tripo1115_Cow_Charolais");
 const TCHAR* const Shells[]={
  TEXT("/Game/Licensed/Tripo20261115/SM_Tripo1115_SingleWide_165.SM_Tripo1115_SingleWide_165"),
  TEXT("/Game/Licensed/Tripo20261115/SM_Tripo1115_SingleWide_183.SM_Tripo1115_SingleWide_183"),
  TEXT("/Game/Licensed/Tripo20261115/SM_Tripo1115_SingleWide_192.SM_Tripo1115_SingleWide_192"),
  TEXT("/Game/Licensed/Tripo20261115/SM_Tripo1115_SingleWide_201.SM_Tripo1115_SingleWide_201")};
 const FName PanelSlot(TEXT("M_Tripo1115_Trailer_Panel"));
 constexpr uint32 LotGreyLight=0xc9c5bb; // S47TownSites' GreyLight: the panel as Tripo painted it
 // What has been asked for: the mesh when it was whole, null when it was not (missing, incomplete, or switched off).
 TMap<FString,TWeakObjectPtr<UStaticMesh>>& Asked(){static TMap<FString,TWeakObjectPtr<UStaticMesh>> M;return M;}
 bool Whole(const UStaticMesh* Mesh)
 {
  if(!Mesh||Mesh->GetNumLODs()<1||Mesh->GetNumTriangles(0)<=0||Mesh->GetStaticMaterials().Num()<1)return false;
  for(int32 Slot=0;Slot<Mesh->GetStaticMaterials().Num();++Slot)if(!Mesh->GetMaterial(Slot))return false;
  return true;
 }
}

const TCHAR* S47Tripo1115::CowPath(ECow Cow)
{
 using namespace S47Tripo1115Local;
 return Cow==ECow::Hereford?Hereford:Cow==ECow::Angus?Angus:Charolais;
}

const TCHAR* S47Tripo1115::DeadCowKind(ECow Cow)
{
 return Cow==ECow::Charolais?TEXT("deadcow_charolais"):Cow==ECow::Angus?TEXT("deadcow_angus"):TEXT("deadcow");
}

S47Tripo1115::ECow S47Tripo1115::CowForSite(const FString& Place,int32 Serial,int32 Night)
{
 uint32 H=FCrc::StrCrc32(*Place)^(uint32(Serial)*2654435761u)^(uint32(Night)*40503u);
 H^=H>>15;H*=0x2c1b3c6du;H^=H>>12;
 return (H>>7)&1u?ECow::Charolais:ECow::Angus;
}

const TArray<double>& S47Tripo1115::SingleWideLengths()
{
 static const TArray<double> L={16.5,18.3,19.2,20.1};
 return L;
}

const TCHAR* S47Tripo1115::SingleWidePath(double LengthM)
{
 const TArray<double>& L=SingleWideLengths();
 for(int32 I=0;I<L.Num();++I)if(FMath::Abs(L[I]-LengthM)<.05)return S47Tripo1115Local::Shells[I];
 return nullptr;
}

UStaticMesh* S47Tripo1115::Load(const TCHAR* Path)
{
 using namespace S47Tripo1115Local;
 if(!Path||!*Path)return nullptr;
 static const bool bOff=FParse::Param(FCommandLine::Get(),TEXT("S47Tripo1115Off"));
 if(bOff)return nullptr;
 const FString Key(Path);
 if(const TWeakObjectPtr<UStaticMesh>* Had=Asked().Find(Key))
 {
  if(Had->IsValid())return Had->Get();
  if(!Had->IsExplicitlyNull())Asked().Remove(Key); // (it was there and has gone away: ask again)
  else return nullptr;
 }
 UStaticMesh* Mesh=FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Key))?LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
 if(Mesh&&!Whole(Mesh))
 {
  UE_LOG(LogS47Tripo1115,Warning,TEXT("S47: Tripo 15 Nov: %s is incomplete (LODs %d, slots %d); what stood there before stays"),Path,Mesh->GetNumLODs(),Mesh->GetStaticMaterials().Num());
  Mesh=nullptr;
 }
 else if(Mesh)UE_LOG(LogS47Tripo1115,Display,TEXT("S47: Tripo 15 Nov: %s LODs=%d triangles=%d slots=%d"),Path,Mesh->GetNumLODs(),Mesh->GetNumTriangles(0),Mesh->GetStaticMaterials().Num());
 Asked().Add(Key,Mesh);
 return Mesh;
}

FLinearColor S47Tripo1115::PanelTint(uint32 LotColour)
{
 const FLinearColor C=S47Three::Hex(LotColour),Ref=S47Three::Hex(S47Tripo1115Local::LotGreyLight);
 return FLinearColor(FMath::Clamp(C.R/FMath::Max(Ref.R,1e-4f),0.f,1.2f),FMath::Clamp(C.G/FMath::Max(Ref.G,1e-4f),0.f,1.2f),FMath::Clamp(C.B/FMath::Max(Ref.B,1e-4f),0.f,1.2f),1.f);
}

bool S47Tripo1115::TintPanel(UStaticMeshComponent* Shell,uint32 LotColour,UObject* Outer)
{
 UStaticMesh* Mesh=Shell?Shell->GetStaticMesh():nullptr;
 if(!Mesh)return false;
 const int32 Slot=Mesh->GetMaterialIndex(S47Tripo1115Local::PanelSlot);
 UMaterialInterface* Base=Slot>=0?Shell->GetMaterial(Slot):nullptr;
 if(!Base)return false;
 UMaterialInstanceDynamic* Paint=UMaterialInstanceDynamic::Create(Base,Outer?Outer:Shell);
 Paint->SetVectorParameterValue(TEXT("TextureTint"),PanelTint(LotColour));
 Shell->SetMaterial(Slot,Paint);
 return true;
}

bool S47Tripo1115::SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool bOk,const FString& What){Lines.Add(FString::Printf(TEXT("%s Tripo 15 Nov: %s"),bOk?TEXT("PASS"):TEXT("FAIL"),*What));bAll&=bOk;};
 // The catalogue: every path private, under the one folder, its object named as its package.
 bool bPaths=true;int32 Here=0;
 TArray<const TCHAR*> All={CowPath(ECow::Hereford),CowPath(ECow::Angus),CowPath(ECow::Charolais)};
 for(const double L:SingleWideLengths())All.Add(SingleWidePath(L));
 for(const TCHAR* P:All)
 {
  const FString S(P?P:TEXT(""));FString Package,Object;
  bPaths&=S.StartsWith(TEXT("/Game/Licensed/Tripo20261115/SM_Tripo1115_"))&&S.Split(TEXT("."),&Package,&Object)&&Package.EndsWith(TEXT("/")+Object);
  Here+=Load(P)?1:0;
 }
 Check(bPaths&&All.Num()==7&&!SingleWidePath(17.)&&SingleWidePath(18.31)==SingleWidePath(18.3),
  FString::Printf(TEXT("seven private models under /Game/Licensed/Tripo20261115 (three cows, four single-wide lengths); %d of them in this build, the rest stand as before"),Here));
 // Without the assets: nothing breaks, nothing is drawn in their place but what stood there.
 Check(!Load(TEXT("/Game/Licensed/Tripo20261115/SM_Tripo1115_NotThere.SM_Tripo1115_NotThere"))&&!Load(nullptr)&&!TintPanel(nullptr,0xb4b0a6,nullptr),
  TEXT("a model not here gives nothing (the old cow, the lot's box), asked again it costs nothing"));
 // The other finds: Angus or Charolais by the site's seed, the same each time, both in use.
 int32 Charolais=0;bool bSame=true;
 for(int32 Serial=1;Serial<=200;++Serial){const ECow C=CowForSite(TEXT("farm_east"),Serial,3);Charolais+=C==ECow::Charolais?1:0;bSame&=C==CowForSite(TEXT("farm_east"),Serial,3)&&C!=ECow::Hereford;}
 Check(bSame&&Charolais>60&&Charolais<140&&FString(DeadCowKind(ECow::Angus))==TEXT("deadcow_angus")&&FString(DeadCowKind(ECow::Charolais))==TEXT("deadcow_charolais"),
  FString::Printf(TEXT("the other finds' cow from the site's seed: %d Charolais and %d Angus in 200 sites, the same cow each time; the Hereford stays the Alderete find's"),Charolais,200-Charolais));
 // The lot colours: the light grey gives the panel as painted, the darker grey a little darker, nothing brighter.
 const FLinearColor Light=PanelTint(0xc9c5bb),Dark=PanelTint(0xb4b0a6);
 Check(Light.Equals(FLinearColor::White,.001f)&&Dark.R<.95f&&Dark.R>.7f&&Dark.B<.95f,FString::Printf(TEXT("panel tint per lot: light grey %.2f, grey %.2f"),Light.R,Dark.R));
 // The eight single-wides: each lot's box where the one table (S47TownSites::TrailerLots) has it (x, z, 4.3 by its length by 3.3, its own small
 // turn), the shell of its length on it, the lane end toward the lane (north row 0 degrees, south row 180). With s47.town.TrailerSpread 0 the
 // table is the old straight rows; with it on, the lots are spread: unequal spacing, setbacks 5.5 to 8.5 m, turns within 6 degrees, no two neighbours alike.
 const S47TownSites::FSite* T=S47TownSites::Find(TEXT("trailers"));
 const TArray<S47TownSites::FTrailerLot>& Table=S47TownSites::TrailerLots();
 int32 Lots=0;bool bLots=T!=nullptr&&Table.Num()==8;
 bool bSpread=false;for(const S47TownSites::FTrailerLot& Q:Table)bSpread|=!FMath::IsNearlyZero(Q.Yaw);
 if(T)
 {
  const double Lengths[]={18.3,20.1,16.5,19.2};
  for(int32 I=0;I<Table.Num();++I)
  {
   const S47TownSites::FTrailerLot& Lot=Table[I];
   const int32 Slot=I%4,Row=I/4;
   const double L=Row?Lengths[(Slot+1)%4]:Lengths[Slot];
   const S47TownSites::FPart* P=T->Parts.FindByPredicate([&](const S47TownSites::FPart& Q){return FMath::IsNearlyEqual(Q.X,Lot.X)&&FMath::IsNearlyEqual(Q.Z,Lot.Z)&&!Q.Shell.IsEmpty()&&Q.bSolid;});
   bool bOk=P&&Lot.bSouth==(Row==1)&&FMath::IsNearlyEqual(Lot.L,L)&&FMath::IsNearlyEqual(P->W,4.3)&&FMath::IsNearlyEqual(P->D,L)&&FMath::IsNearlyEqual(P->H,3.3)&&P->bSolid&&P->Shell==SingleWidePath(L)
    &&FMath::IsNearlyEqual(P->ShellYaw,Row?180.:0.)&&FMath::IsNearlyEqual(P->Yaw,Lot.Yaw)&&FMath::IsNearlyEqual(FMath::Abs(Lot.Z),Lot.Setback+L*.5)&&(Row?Lot.Z>0:Lot.Z<0);
   if(bSpread)
   {
    bOk&=FMath::Abs(Lot.Yaw)<=6.&&Lot.Setback>=5.5&&Lot.Setback<=8.5;
    if(Slot>0)bOk&=!FMath::IsNearlyEqual(Lot.Yaw,Table[I-1].Yaw)&&Lot.X<Table[I-1].X;   // neighbours turned differently, the row running away from the highway
   }
   bLots&=bOk;Lots+=bOk?1:0;
  }
  // (TRAILERS-LIVED-20261122: only the single-wides count; the court's props and roof coolers carry shells too)
  int32 Shells=0;for(const S47TownSites::FPart& P:T->Parts){bool bWide=false;for(const double Len:SingleWideLengths())bWide|=P.Shell==SingleWidePath(Len);Shells+=bWide?1:0;}
  bLots&=Shells==8;
 }
 Check(bLots,FString::Printf(TEXT("the trailer park's eight lots as the table has them (%s), each with the shell of its length and its lane end to the lane: %d of 8"),bSpread?TEXT("spread"):TEXT("straight rows"),Lots));
 return bAll;
}
