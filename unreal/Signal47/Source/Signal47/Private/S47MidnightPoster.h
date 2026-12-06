#pragma once

#include "CoreMinimal.h"
#include "S47Json.h"

class US47Main;
class UWidgetComponent;
class UStaticMeshComponent;

struct FS47PosterPrint
{
	int32 Board = INDEX_NONE;
	int32 Style = 0;
	double Offset = 0.;
	FString Message;
	void Read(const S47J::FObj& Card);
	void Write(const S47J::FObj& Card) const;
};

// Two physical signboards. Their printable areas can be aimed at continuously.
class FS47MidnightPoster : public TSharedFromThis<FS47MidnightPoster>
{
public:
	explicit FS47MidnightPoster(US47Main* Main) : M(Main) {}
	FS47PosterPrint Signed;
	void Start(const FS47PosterPrint& Saved);
	void Stop();
	void OpenPress();
	void Step(bool bShowPreview);
	FString Prompt() const;
	bool Use();
	FString Survey() const;
	bool HoldingPrint() const { return bCarrying; }
	const FS47PosterPrint& Mounted() const { return Printed; }
	static bool Anchor(FName Key, FVector& Stand, FVector& Aim);
private:
	US47Main* M;
	FS47PosterPrint Printed, Draft;
	bool bCarrying = false;
	TWeakObjectPtr<UWidgetComponent> Rails[2], Sign;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Stands;
	bool Target(int32& Board, double& Offset) const;
	void Paint(const FS47PosterPrint& Print);
	void Mount(int32 Board, double Offset);
};
