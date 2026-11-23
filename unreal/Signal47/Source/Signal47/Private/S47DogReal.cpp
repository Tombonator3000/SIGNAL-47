#include "S47DogReal.h"
#include "HAL/IConsoleManager.h"

namespace S47DogRealLocal
{
 TAutoConsoleVariable<int32> CvReal(TEXT("s47.audio.DogReal"),1,TEXT("DOG-REAL-20261123: 1 every dog in the game is a real CC0 recording (barks, whines and whimpers, cut from archive.org and Wikimedia Commons); 0 the old synthesised dog0 and dog1."),ECVF_Default);

 // Which cut answers dog0 and dog1: mostly the barks and the whine, now and then a whimper; the far barks sit well back in the night.
 const TCHAR* const Bark0[]={TEXT("dogRealBarkFar1"),TEXT("dogRealBarkWhineShort"),TEXT("dogRealBarkFar2"),TEXT("dogRealWhimperA1"),TEXT("dogRealBarkWhine"),TEXT("dogRealWhimperB1")};
 const TCHAR* const Bark1[]={TEXT("dogRealBarkWhine"),TEXT("dogRealBarkFar2"),TEXT("dogRealBarkWhineShort"),TEXT("dogRealBarkFar1"),TEXT("dogRealWhimperA2")};
 const TCHAR* const Whimpers[]={TEXT("dogRealWhimperA1"),TEXT("dogRealWhimperB1"),TEXT("dogRealWhimperA2"),TEXT("dogRealWhimperB2"),TEXT("dogRealWhimperA3"),TEXT("dogRealWhimperB3")};

 template<int32 N> TSharedPtr<FS47AudioBuffer> Next(const TMap<FString,TSharedPtr<FS47AudioBuffer>>& Buf,const TCHAR* const (&Pool)[N],int32& Cursor)
 {
  for(int32 K=0;K<N;++K)
  {
   Cursor=(Cursor+1)%N;
   if(const TSharedPtr<FS47AudioBuffer>* B=Buf.Find(FString(Pool[Cursor])))if(B->IsValid())return *B;
  }
  return nullptr;
 }
}

bool S47DogReal::Enabled(){return S47DogRealLocal::CvReal.GetValueOnGameThread()!=0;}

TSharedPtr<FS47AudioBuffer> S47DogReal::For(const TMap<FString,TSharedPtr<FS47AudioBuffer>>& Buf,const FString& Name)
{
 using namespace S47DogRealLocal;
 const bool b0=Name==TEXT("dog0"),b1=!b0&&Name==TEXT("dog1");
 if(!b0&&!b1)return nullptr;
 if(!Enabled())return nullptr;
 // Not the same cut twice running, and not the same order every night: the cursor starts at a random cut and walks the pool.
 static int32 C0=INDEX_NONE,C1=INDEX_NONE;
 if(C0==INDEX_NONE)C0=FMath::RandRange(0,int32(UE_ARRAY_COUNT(Bark0))-1);
 if(C1==INDEX_NONE)C1=FMath::RandRange(0,int32(UE_ARRAY_COUNT(Bark1))-1);
 return b0?Next(Buf,Bark0,C0):Next(Buf,Bark1,C1);
}

FString S47DogReal::Whimper(const TMap<FString,TSharedPtr<FS47AudioBuffer>>& Buf,const TCHAR* Old)
{
 using namespace S47DogRealLocal;
 if(!Enabled())return FString(Old);
 static int32 C=INDEX_NONE;
 if(C==INDEX_NONE)C=FMath::RandRange(0,int32(UE_ARRAY_COUNT(Whimpers))-1);
 for(int32 K=0;K<int32(UE_ARRAY_COUNT(Whimpers));++K)
 {
  C=(C+1)%int32(UE_ARRAY_COUNT(Whimpers));
  const FString Key(Whimpers[C]);
  if(Buf.Contains(Key))return Key;
 }
 return FString(Old);
}

FString S47DogReal::Pant(const TMap<FString,TSharedPtr<FS47AudioBuffer>>& Buf)
{
 const FString Key(TEXT("dogRealPantC"));
 return Enabled()&&Buf.Contains(Key)?Key:FString();
}
