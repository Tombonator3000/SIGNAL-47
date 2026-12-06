#include "S47MidnightSpeech.h"
#include "S47MidnightSyllable.h"
#include "S47Audio.h"
#include "S47Main.h"
#include "S47Three.h"
#include "Misc/CommandLine.h"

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
	if(auto* Main=US47Main::Get(Shopper)) Audio=Main->Audio;
	// Appearance sets the register for genuine and copied customers alike.
	const uint32 Timbre=GetTypeHash(Role);
	Register=.87f+(Timbre%37)*.01f;
	Inflection.Initialize(int32(Timbre^GetTypeHash(Words)));
	Elapsed=NextSyllable=0.; Step(0.);
}

void FS47MidnightSpeech::VoiceBeat(float Open)
{
	auto* Sound=Audio.Get();
	if(Open<.18f || Elapsed<NextSyllable || !Sound || !Sound->Ctx.IsValid() || !Sound->bCharacterVoices) return;
	const int32 Vowel=Open>.72f ? 0 : Open>.40f ? 1 : 2;
	const FString Key=FString::Printf(TEXT("calicheCustomerVowel%d"),Vowel);
	if(!Sound->Buf.Contains(Key))
	{
		auto Clip=Sound->Ctx->CreateBuffer(1,S47MidnightSyllable::Frames,S47MidnightSyllable::Rate);
		S47MidnightSyllable::Render(Clip->GetChannelData(0),Vowel);
		Sound->Buf.Add(Key,Clip);
	}
	const FVector Head=S47Three::ToThree(Skin->GetSocketLocation(TEXT("head")));
	if(Syllable.IsValid()) Syllable->Stop();
	const FS47Play Played=Sound->Sfx(Key,FS47Sound{.Gain=.25f,.Rate=Register*Inflection.FRandRange(.93f,1.07f),.At=Head});
#if !UE_BUILD_SHIPPING
	if(!Syllable.IsValid() && Played && FParse::Param(FCommandLine::Get(),TEXT("S47MidnightVoiceTest")))
		UE_LOG(LogTemp,Display,TEXT("Caliche customer voice started line %08x at %s"),uint32(Inflection.GetInitialSeed()),*Head.ToCompactString());
#endif
	Syllable=Played.Src;
	NextSyllable=Elapsed+.117;
}

void FS47MidnightSpeech::Step(double Dt)
{
	if (Remaining<=0.) return;
	Elapsed+=Dt;
	if (Elapsed>=Remaining || !Skin.IsValid() || !Face.IsValid()) { Stop(); return; }
	const double Cursor=FMath::Clamp(Elapsed/Remaining,0.,1.)*(Articulation.Num()-1);
	const int32 I=FMath::FloorToInt(Cursor);
	const float Open=FMath::Lerp(Articulation[I],Articulation[FMath::Min(I+1,Articulation.Num()-1)],float(Cursor-I));
	Face->SetScalarParameterValue(Mouth,Open);
	if(Dt>0.) VoiceBeat(Open);
}

float FS47MidnightSpeech::MouthOpen() const
{
	return Face.IsValid() ? Face->K2_GetScalarParameterValue(Mouth) : 0.f;
}
void FS47MidnightSpeech::Stop()
{
	if (Skin.IsValid() && Face.IsValid() && Skin->GetMaterial(0)==Face.Get()) Skin->SetMaterial(0,Rest.Get());
	if(Syllable.IsValid()) Syllable->Stop();
	Syllable.Reset(); Audio.Reset();
	Skin.Reset(); Face.Reset(); Rest.Reset(); Articulation.Reset(); Elapsed=Remaining=0.;
}
