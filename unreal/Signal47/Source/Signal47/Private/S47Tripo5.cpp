// TRIPO5-20261121: Tom's five figures from the AlienEncounterConcepts sheets (S47Tripo5.h).
#include "S47Tripo5.h"

const TArray<S47Tripo5::FModel>& S47Tripo5::Models()
{
 // Heights as Tools/tripo5/prepare.py makes them. The groups are existing photograph groups by look: the small ones a "small
 // figure", the tall one that floats a "tall figure".
 static const TArray<FModel> All={
  {TEXT("pascagoula"),TEXT("Pascagoula (1973): compact, wrinkled, grasping claws"),TEXT("/Game/Licensed/Tripo5/SM_Tripo5_Pascagoula.SM_Tripo5_Pascagoula"),1.50,TEXT("roswell")},
  {TEXT("quarouble"),TEXT("Quarouble (1954): short, broad, big helmet, dark visor"),TEXT("/Game/Licensed/Tripo5/SM_Tripo5_Quarouble.SM_Tripo5_Quarouble"),1.00,TEXT("roswell")},
  {TEXT("kelly"),TEXT("Kelly-Hopkinsville (1955): pointed ears, long arms, claws"),TEXT("/Game/Licensed/Tripo5/SM_Tripo5_Kelly.SM_Tripo5_Kelly"),1.00,TEXT("roswell")},
  {TEXT("flatwoods"),TEXT("Flatwoods (1952): tall, hovering, rust-red face"),TEXT("/Game/Licensed/Tripo5/SM_Tripo5_Flatwoods.SM_Tripo5_Flatwoods"),3.00,TEXT("tallfigure")},
  {TEXT("petare"),TEXT("Petare (1954): low, bristly, flat face, heavy forearms"),TEXT("/Game/Licensed/Tripo5/SM_Tripo5_Petare.SM_Tripo5_Petare"),.90,TEXT("roswell")},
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
 for(const FModel& M:Models())
 {
  const FString P(M.Path);
  bOk&=P.StartsWith(TEXT("/Game/Licensed/Tripo5/SM_Tripo5_"))&&M.HeightM>.5&&M.HeightM<3.5&&Find(M.Id)==&M&&FCString::Strlen(M.Group)>0;
 }
 bOk&=Find(TEXT("nordic"))==nullptr;
 Lines.Add(FString::Printf(TEXT("%s TRIPO5: five private figures, each with its path, height and photograph group"),bOk?TEXT("PASS"):TEXT("FAIL")));
 return bOk;
}
