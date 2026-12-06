#pragma once

#include "CoreMinimal.h"

enum class ES47ClerkCondition : uint8 { Working, Down, Lost, Disconnected };

struct FS47CrewClerk
{
	ES47ClerkCondition Condition=ES47ClerkCondition::Working;
	int32 Health=100, Hits=0, Falls=0, Revivals=0;
	double TimeLeft=0., Recovery=0.;
};

struct FS47MidnightCrew
{
	static constexpr double AidSeconds=3., RescueWindow=30.;
	bool Active=false, Closed=false;
	FS47CrewClerk Clerk[2];
	int32 Helping=INDEX_NONE, Interrupted=0, Reports=0;
	double HelpTime=0.;
	FString SlipId, Outcome;
	void Begin(int32 HostHealth);
	void Hit(int32 Who,int32 Damage);
	void Disconnect();
	void Step(double Dt,bool CanHelp);
	void Close(const FString& Reason);
	void CancelHelp();
	int32 Downed() const;
	bool BothUnable() const;
	FString Readout(int32 Who) const;
};

struct FS47MidnightCrewView
{
	FS47MidnightCrew Status;
	FVector2D Tracker=FVector2D::ZeroVector;
	double Heading=0.;
	bool TargetGuest=false, TrackerVisible=false;
};
