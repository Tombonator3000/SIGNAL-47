// TRIPO5-20261121: Tom's five figures from the AlienEncounterConcepts sheets (S47Tripo5.h).
#include "S47Tripo5.h"
#include "S47Dossier.h"

const TArray<S47Tripo5::FModel>& S47Tripo5::Models()
{
 // Heights as Tools/tripo5/prepare.py makes them. SCEN-DOSSIER-JN-20261122: each figure's photograph is its own dossier kind's group
 // (S47Dossier::KindId: the scenario's words for it, never the account's); Before, the groups by look they had until then (the small
 // ones a "small figure", the tall one that floats a "tall figure"), for s47.dossier.Later 0.
 static const TArray<FModel> All={
  {TEXT("pascagoula"),TEXT("Pascagoula (1973): compact, wrinkled, grasping claws"),TEXT("/Game/Licensed/Tripo5/SM_Tripo5_Pascagoula.SM_Tripo5_Pascagoula"),1.50,TEXT("claws"),TEXT("roswell")},
  {TEXT("quarouble"),TEXT("Quarouble (1954): short, broad, big helmet, dark visor"),TEXT("/Game/Licensed/Tripo5/SM_Tripo5_Quarouble.SM_Tripo5_Quarouble"),1.00,TEXT("visor"),TEXT("roswell")},
  {TEXT("kelly"),TEXT("Kelly-Hopkinsville (1955): pointed ears, long arms, claws"),TEXT("/Game/Licensed/Tripo5/SM_Tripo5_Kelly.SM_Tripo5_Kelly"),1.00,TEXT("siege"),TEXT("roswell")},
  {TEXT("flatwoods"),TEXT("Flatwoods (1952): tall, hovering, rust-red face"),TEXT("/Game/Licensed/Tripo5/SM_Tripo5_Flatwoods.SM_Tripo5_Flatwoods"),3.00,TEXT("redmist"),TEXT("tallfigure")},
  {TEXT("petare"),TEXT("Petare (1954): low, bristly, flat face, heavy forearms"),TEXT("/Game/Licensed/Tripo5/SM_Tripo5_Petare.SM_Tripo5_Petare"),.90,TEXT("haul"),TEXT("roswell")},
 };
 return All;
}

const S47Tripo5::FModel* S47Tripo5::Find(const FString& Id)
{
 for(const FModel& M:Models())if(Id==M.Id)return &M;
 return nullptr;
}

bool S47Tripo5::SelfTest(TArray<FString>& Lines)
{
 bool bOk=Models().Num()==5;
 TSet<int32> Own;
 for(const FModel& M:Models())
 {
  const FString P(M.Path);
  bOk&=P.StartsWith(TEXT("/Game/Licensed/Tripo5/SM_Tripo5_"))&&M.HeightM>.5&&M.HeightM<3.5&&Find(M.Id)==&M&&FCString::Strlen(M.Group)>0;
  // SCEN-DOSSIER-JN-20261122: each its own creature's group (one of the five after the month, none twice), and before it the small
  // ones' or the tall figure's
  const S47Dossier::EKind Kind=S47Dossier::KindOfGroup(M.Group),Was=S47Dossier::KindOfGroup(M.Before);
  bOk&=S47Dossier::Later(Kind)&&(Was==S47Dossier::EKind::Small||Was==S47Dossier::EKind::Tall)&&S47Dossier::KindOfGroup(M.Id)==S47Dossier::EKind::None;
  Own.Add(int32(Kind));
 }
 bOk&=Find(TEXT("nordic"))==nullptr&&Own.Num()==5;
 bOk&=Find(TEXT("quarouble"))&&S47Dossier::KindOfGroup(Find(TEXT("quarouble"))->Group)==S47Dossier::EKind::Visor&&S47Dossier::KindOfGroup(Find(TEXT("flatwoods"))->Group)==S47Dossier::EKind::RedMist
  &&S47Dossier::KindOfGroup(Find(TEXT("petare"))->Group)==S47Dossier::EKind::Haul&&S47Dossier::KindOfGroup(Find(TEXT("kelly"))->Group)==S47Dossier::EKind::Siege&&S47Dossier::KindOfGroup(Find(TEXT("pascagoula"))->Group)==S47Dossier::EKind::Claws;
 Lines.Add(FString::Printf(TEXT("%s TRIPO5: five private figures, each with its path, height and photograph group, each its own creature in the dossier (SCEN-DOSSIER-JN)"),bOk?TEXT("PASS"):TEXT("FAIL")));
 return bOk;
}
