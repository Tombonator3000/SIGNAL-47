#include "S47MidnightWatch.h"
#include "S47MidnightShift.h"
#include "S47MidnightStation.h"
#include "S47Main.h"
#include "S47Web.h"
#include "S47Three.h"
#include "S47GameStyle.h"
#include "S47FreeformTerminal.h"
#include "SS47ScreenView.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/StrongObjectPtr.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarS47RearCamOutside(TEXT("s47.caliche.RearCamOutside"),1,
	TEXT("D319: CAM 02 (rear door) outside on the rear wall looking at the receiving door, its landing and the yard light (1), or inside the stockroom on the shut door as before (0)."));
bool S47MidnightWatch::RearCamOutside() { return CVarS47RearCamOutside.GetValueOnGameThread()!=0; }

namespace
{
	using S47MidnightWatch::Cameras;

	class SStationWatch final : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SStationWatch) {}
			SLATE_ARGUMENT(US47Main*, Game)
			SLATE_ARGUMENT(TFunction<void()>, OnReturn)
			SLATE_ARGUMENT(TFunction<void(int32)>, OnFrame)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			auto* World=Args._Game->Web.Get();
			FrameSeen=Args._OnFrame;
			auto* Target=NewObject<UTextureRenderTarget2D>(World);
			Target->ClearColor=FLinearColor::Black;
			Target->InitCustomFormat(512,384,PF_B8G8R8A8,true);
			Target->UpdateResourceImmediate(true);
			auto* Sensor=NewObject<USceneCaptureComponent2D>(World);
			World->AddInstanceComponent(Sensor);
			Sensor->TextureTarget=Target;
			Sensor->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
			Sensor->bCaptureEveryFrame=false;
			Sensor->bCaptureOnMovement=false;
			Sensor->bAlwaysPersistRenderingState=true;
			Sensor->FOVAngle=78;
			Sensor->MaxViewDistanceOverride=11000;
			Sensor->ShowFlags.SetMotionBlur(false);
			Sensor->ShowFlags.SetTemporalAA(false);
			auto& Image=Sensor->PostProcessSettings;
			Image.bOverride_ColorSaturation=true;
			Image.ColorSaturation=FVector4(0,0,0,0);
			Image.bOverride_AutoExposureMethod=true;
			Image.AutoExposureMethod=AEM_Manual;
			Image.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
			Image.AutoExposureApplyPhysicalCameraExposure=false;
			Image.bOverride_AutoExposureBias=true;
			Image.AutoExposureBias=World->ExposureOffset;
			Sensor->RegisterComponent();
			Capture=Sensor;
			auto* Phosphor=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Signal47/FX/M_CalicheWatchPicture.M_CalicheWatchPicture"));
			if(Phosphor)
			{
				Display.Reset(UMaterialInstanceDynamic::Create(Phosphor,World));
				Display->SetTextureParameterValue(TEXT("Video"),Target);
			}
			Picture.SetResourceObject(Display.IsValid()?static_cast<UObject*>(Display.Get()):Target);
			Picture.ImageSize=FVector2D(512,384);
			namespace CRT=S47FreeformTerminal;
			const auto Controls=SNew(SVerticalBox);
			Controls->AddSlot().AutoHeight().Padding(4,8)[CRT::Text(TEXT("STATION WATCH"))];
			for(int32 I=0;I<UE_ARRAY_COUNT(Cameras);++I)
				Controls->AddSlot().AutoHeight().Padding(4)[CRT::Button(Cameras[I].Name,[this,I]{Select(I);})];
			Controls->AddSlot().AutoHeight().Padding(4,14)[CRT::Button(TEXT("Return to county terminal"),Args._OnReturn)];
			ChildSlot.Padding(FMargin(65,53,70,50))[SNew(SHorizontalBox)
				+SHorizontalBox::Slot().FillWidth(.66f).Padding(8)[SNew(SVerticalBox)
					+SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(S47Game::Term(21))
						.Text_Lambda([this]{return FText::FromString(FString::Printf(TEXT("CAM %02d   %s"),Channel+1,Cameras[Channel].Name).ToUpper());})]
					+SVerticalBox::Slot().FillHeight(1.f)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SBox).WidthOverride(512).HeightOverride(384)[SNew(SImage).Image(&Picture)]]]]
				+SHorizontalBox::Slot().FillWidth(.34f)[Controls]];
			Select(0);
			RegisterActiveTimer(.125f,FWidgetActiveTimerDelegate::CreateSP(this,&SStationWatch::Refresh));
		}
		virtual ~SStationWatch() override
		{
			if(auto* Sensor=Capture.Get()) Sensor->DestroyComponent();
		}
	private:
		void Select(int32 Index)
		{
			if(auto* Sensor=Capture.Get())
			{
				Channel=Index;
				const auto& Camera=S47MidnightWatch::Camera(Index);
				Sensor->SetWorldLocationAndRotation(S47Three::ToUE(Camera.Mount),S47Three::DirToUE(Camera.Aim-Camera.Mount).Rotation());
				Sensor->bCameraCutThisFrame=true;
				Sensor->CaptureScene();
				UE_LOG(LogTemp,Display,TEXT("S47 Caliche station watch: CAM %02d %s"),Index+1,Camera.Name);
			}
		}
		EActiveTimerReturnType Refresh(double,float)
		{
			if(!Capture.IsValid()) return EActiveTimerReturnType::Stop;
			Capture->CaptureScene();
			// G-05: whatever this picture shows has been seen by the clerk.
			if(FrameSeen) FrameSeen(Channel);
			return EActiveTimerReturnType::Continue;
		}
		FSlateBrush Picture;
		TStrongObjectPtr<UMaterialInstanceDynamic> Display;
		TWeakObjectPtr<USceneCaptureComponent2D> Capture;
		int32 Channel=0;
		TFunction<void(int32)> FrameSeen;
	};
}

void FS47MidnightShift::OpenStationWatch()
{
	auto Screen=CountyScreen.Pin();
	if(!Screen || Station->ShopPowerOut()) return;
	const TWeakPtr<FS47MidnightShift> Weak=AsShared();
	const auto Return=[Weak]{
		if(auto Shift=Weak.Pin())
		{
			Shift->OpenTerminal();
			UE_LOG(LogTemp,Display,TEXT("S47 Caliche station watch: returned to county index"));
		}
	};
	// G-05 (s47.caliche.WatcherNights): from night 7 the eyes by the road exist only in these pictures.
	const auto Seen=[Weak](int32 Channel)
	{
		if(auto Shift=Weak.Pin(); Shift && Channel>=0 && Channel<UE_ARRAY_COUNT(Cameras))
			Shift->Station->WatchCameraFrame(S47MidnightWatch::Camera(Channel).Mount,S47MidnightWatch::Camera(Channel).Aim,78.);
	};
	const auto Page=SNew(SStationWatch).Game(M).OnReturn(Return).OnFrame(Seen);
	Screen->SetScreen(Page,Page,true,Return);
}
