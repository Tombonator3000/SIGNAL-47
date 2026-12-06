#include "S47MidnightSpeech.h"

#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	constexpr float Beat=.095f;
	const FName Mouth(TEXT("ClerkSpeechOpen"));
}

void FS47MidnightSpeech::Begin(UPoseableMeshComponent* Shopper,const FString& Words)
{
	if (!Shopper || Words.IsEmpty() || !Shopper->GetSkinnedAsset()) return;
	Stop();
	FString Role=Shopper->GetSkinnedAsset()->GetName();
	if (!Role.RemoveFromStart(TEXT("SK_Tripo_"))) return;
	const FString Name=TEXT("M_CalicheSpeaking_")+Role;
	const FString Asset=TEXT("/Game/CalicheStreet/NightShift/")+Name+TEXT(".")+Name;
	auto* Material=LoadObject<UMaterialInterface>(nullptr,*Asset,nullptr,LOAD_NoWarn|LOAD_Quiet);
	if (!Material) return;
	Rest=Shopper->GetMaterial(0); Skin=Shopper;
	Face=Shopper->CreateDynamicMaterialInstance(0,Material);
	if (!Face.IsValid()) return;

	// A short sequence follows the actual reply. Closed consonants and spaces interrupt open vowels.
	for (const TCHAR C:Words.ToLower())
	{
		if (FChar::IsWhitespace(C)) { Articulation.Add(.04f); continue; }
		if (FCString::Strchr(TEXT(".,!?"),C)) { Articulation.Add(0.f); Articulation.Add(0.f); continue; }
		const float Open=FCString::Strchr(TEXT("aou"),C)?1.f:FCString::Strchr(TEXT("ei"),C)?.55f:
			FCString::Strchr(TEXT("bmp"),C)?.025f:.22f;
		Articulation.Add(Open);
	}
	Articulation.Add(0.f);
	Remaining=FMath::Clamp(Articulation.Num()*double(Beat),.55,5.2);
	Elapsed=0.; Step(0.);
}

void FS47MidnightSpeech::Step(double Dt)
{
	if (Remaining<=0.) return;
	Elapsed+=Dt;
	if (Elapsed>=Remaining || !Skin.IsValid() || !Face.IsValid()) { Stop(); return; }
	const double Cursor=FMath::Clamp(Elapsed/Remaining,0.,1.)*(Articulation.Num()-1);
	const int32 I=FMath::FloorToInt(Cursor);
	Face->SetScalarParameterValue(Mouth,FMath::Lerp(Articulation[I],Articulation[FMath::Min(I+1,Articulation.Num()-1)],float(Cursor-I)));
}

float FS47MidnightSpeech::MouthOpen() const
{
	return Face.IsValid() ? Face->K2_GetScalarParameterValue(Mouth) : 0.f;
}
void FS47MidnightSpeech::Stop()
{
	if (Skin.IsValid() && Face.IsValid() && Skin->GetMaterial(0)==Face.Get()) Skin->SetMaterial(0,Rest.Get());
	Skin.Reset(); Face.Reset(); Rest.Reset(); Articulation.Reset(); Elapsed=Remaining=0.;
}
