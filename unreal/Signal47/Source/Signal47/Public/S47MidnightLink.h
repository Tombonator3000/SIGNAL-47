#pragma once

#include "CoreMinimal.h"

class US47Main;
class FS47MidnightLink : public TSharedFromThis<FS47MidnightLink>
{
public:
	explicit FS47MidnightLink(US47Main* Main);
	~FS47MidnightLink();
	static void OpenHost(US47Main* Main);
	static void OpenJoin(US47Main* Main);
	void Tick();
	void BeginShift();
	void ShareCheckedDocument();
	bool InterviewBusy() const;
	bool SharesShopFloor() const;
	bool IsCurrentAnswer(const FString& Id, int32 Number) const;
	void PublishAnswer(const FString& Line, bool CountyAsked);
	FString FloorPrompt(class UPrimitiveComponent** Target=nullptr) const;
	void FloorUse();
	void Stop();
	FString HostNote() const;
	void CloseTicket(int32 Completed, const FString& Result, int32 SalesCents);
	static void TestTick(US47Main* Main);
	static void ResetLegacySwitchesForTest();
private:
	struct FDesk;
	TUniquePtr<FDesk> Desk;
	FString Ticket() const;
	FString Snapshot() const;
	void ProcessCommand(const FString& Line);
	void ShowHost();
	void ShowGuest(bool Index = false);
	void GuestClosed();
	bool InGuestShop() const;
	void EnterFloor();
	void SendPose();
	void ApplyFloorSnapshot();
	bool ProcessFloor(const TArray<FString>& Fields);
	bool SendRequest(const FString& Command, const FString& Argument = {});
};
