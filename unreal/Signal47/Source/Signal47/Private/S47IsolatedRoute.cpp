// Opt-in private-display QA. Commands exercise the same Slate pad and walker as play.
#if !UE_BUILD_SHIPPING
#include "S47Walker.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
	const TMap<FString,FKey> Buttons = {
		{TEXT("A"), EKeys::Gamepad_FaceButton_Bottom}, {TEXT("B"), EKeys::Gamepad_FaceButton_Right},
		{TEXT("X"), EKeys::Gamepad_FaceButton_Left}, {TEXT("Y"), EKeys::Gamepad_FaceButton_Top},
		{TEXT("up"), EKeys::Gamepad_DPad_Up}, {TEXT("down"), EKeys::Gamepad_DPad_Down},
		{TEXT("left"), EKeys::Gamepad_DPad_Left}, {TEXT("right"), EKeys::Gamepad_DPad_Right},
		{TEXT("start"), EKeys::Gamepad_Special_Right}
	};
	const TMap<FString,FKey> Axes = {
		{TEXT("lx"), EKeys::Gamepad_LeftX}, {TEXT("ly"), EKeys::Gamepad_LeftY},
		{TEXT("rx"), EKeys::Gamepad_RightX}, {TEXT("ry"), EKeys::Gamepad_RightY}
	};

	void StartRoute()
	{
		static bool bStarted = false;
		FString Profile;
		const TCHAR* Args = FCommandLine::Get();
		if (bStarted || !FParse::Param(Args, TEXT("RenderOffscreen")) ||
			!FParse::Param(Args, TEXT("S47GamepadBackgroundTest")) ||
			!FParse::Value(Args, TEXT("UserDir="), Profile) || FPaths::IsRelative(Profile)) return;
		const FString Directory = Profile / TEXT("route-input");
		if (!IFileManager::Get().DirectoryExists(*Directory)) return;
		bStarted = true;
		UE_LOG(LogTemp, Display, TEXT("S47 isolated pad ready: %s"), *Directory);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
			[Directory, Next=1](float) mutable
			{
				if (!GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized()) return true;
				const FString Number = FString::Printf(TEXT("%05d"), Next);
				const FString Base = Directory / Number;
				FString Instruction;
				const FString Input = Base + TEXT(".input");
				if (!IFileManager::Get().FileExists(*Input) || !FFileHelper::LoadFileToString(Instruction, *Input)) return true;
				TArray<FString> Words;
				Instruction.ParseIntoArrayWS(Words);
				FSlateApplication& App = FSlateApplication::Get();
				const uint32 User = App.GetUserIndexForKeyboard();
				bool bValid = false;
				if (Words.Num() == 2 && (Words[0] == TEXT("down") || Words[0] == TEXT("up")))
				{
					if (const FKey* Key = Buttons.Find(Words[1]))
					{
						const FKeyEvent Event(*Key, FModifierKeysState(), User, false, 0, 0);
						if (Words[0] == TEXT("down")) App.ProcessKeyDownEvent(Event);
						else App.ProcessKeyUpEvent(Event);
						bValid = true;
					}
				}
				else if (Words.Num() == 3 && Words[0] == TEXT("axis"))
				{
					const FKey* Key = Axes.Find(Words[1]);
					float Value = 0;
					if (Key && LexTryParseString(Value, *Words[2]) && FMath::IsFinite(Value) && FMath::Abs(Value) <= 1.f)
					{
						App.ProcessAnalogInputEvent(FAnalogInputEvent(*Key, FModifierKeysState(), User, false, 0, 0, Value));
						bValid = true;
					}
				}
				else if (Words.Num() == 1 && Words[0] == TEXT("shot"))
				{
					FScreenshotRequest::RequestScreenshot(Base + TEXT(".png"), true, false);
					bValid = true;
				}
				else if (Words.Num() == 1 && Words[0] == TEXT("pose")) bValid = true;
				else if (Words.Num() == 1 && Words[0] == TEXT("quit"))
				{
					FPlatformMisc::RequestExitWithStatus(false, 0);
					bValid = true;
				}
				FString Receipt = FString::Printf(TEXT("%s frame=%llu"), bValid ? TEXT("OK") : TEXT("INVALID"), GFrameCounter);
				if (const TSharedPtr<SWidget> Focus = App.GetUserFocusedWidget(User))
					Receipt += TEXT(" focus=") + Focus->GetTypeAsString();
				if (UWorld* World = GEngine->GameViewport->GetWorld())
				{
					TActorIterator<AS47Walker> Walker(World);
					if (Walker) Receipt += FString::Printf(TEXT(" x=%.4f z=%.4f yaw=%.5f pitch=%.5f"), Walker->Pos.X, Walker->Pos.Z, Walker->Yaw, Walker->Pitch);
				}
				const FString Pending = Base + TEXT(".pending");
				if (!FFileHelper::SaveStringToFile(Receipt, *Pending) || !IFileManager::Get().Move(*(Base + TEXT(".ack")), *Pending))
				{
					UE_LOG(LogTemp, Error, TEXT("S47 isolated pad lost its output directory"));
					return false;
				}
				++Next;
				return true;
			}));
	}

	FAutoConsoleCommand RouteCommand(TEXT("s47.qa.StartIsolatedRoute"),
		TEXT("Start the controller in a dedicated offscreen QA profile."), FConsoleCommandDelegate::CreateStatic(&StartRoute));
}
#endif
