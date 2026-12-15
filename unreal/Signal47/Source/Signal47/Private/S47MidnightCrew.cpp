#include "S47MidnightCrew.h"

void FS47MidnightCrew::Begin(int32 HostHealth)
{
	*this=FS47MidnightCrew(); Active=true; Clerk[0].Health=HostHealth;
	SlipId=FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(12);
}

int32 FS47MidnightCrew::Downed() const
{
	for(int32 I=0;I<2;++I) if(Clerk[I].Condition==ES47ClerkCondition::Down) return I;
	return INDEX_NONE;
}

bool FS47MidnightCrew::BothUnable() const
{
	return Clerk[0].Condition!=ES47ClerkCondition::Working && Clerk[1].Condition!=ES47ClerkCondition::Working;
}

void FS47MidnightCrew::CancelHelp()
{
	if(Helping!=INDEX_NONE && HelpTime>0.) ++Interrupted;
	Helping=INDEX_NONE; HelpTime=0.;
}

void FS47MidnightCrew::Hit(int32 Who,int32 Damage)
{
	auto& C=Clerk[Who];
	if(!Active || C.Condition!=ES47ClerkCondition::Working) return;
	CancelHelp();
	++C.Hits; C.Health=FMath::Max(0,C.Health-Damage); C.Recovery=5.;
	if(!C.Health) { ++C.Falls; C.Condition=ES47ClerkCondition::Down; C.TimeLeft=RescueWindow; }
}

void FS47MidnightCrew::Disconnect()
{
	if(!Active) return;
	CancelHelp(); Clerk[1].Condition=ES47ClerkCondition::Disconnected;
}

void FS47MidnightCrew::Step(double Dt,bool CanHelp)
{
	if(!Active) return;
	const int32 Down=Downed();
	if(Down!=INDEX_NONE)
	{
		auto& C=Clerk[Down];
		if(CanHelp && Clerk[1-Down].Condition==ES47ClerkCondition::Working)
		{
			Helping=Down; HelpTime+=Dt;
			if(HelpTime>=AidSeconds)
			{
				C.Condition=ES47ClerkCondition::Working; C.Health=10; C.Recovery=5.; C.TimeLeft=0.;
				++C.Revivals; Helping=INDEX_NONE; HelpTime=0.;
			}
		}
		else
		{
			CancelHelp(); C.TimeLeft=FMath::Max(0.,C.TimeLeft-Dt);
			if(C.TimeLeft<=0.) C.Condition=ES47ClerkCondition::Lost;
		}
	}
	for(auto& C:Clerk)
	{
		if(C.Condition!=ES47ClerkCondition::Working || C.Health>=100) continue;
		C.Recovery-=Dt;
		if(C.Recovery<=0.)
		{
			const int32 Points=1+FMath::FloorToInt(-C.Recovery);
			C.Health=FMath::Min(100,C.Health+Points); C.Recovery+=Points;
		}
	}
}

void FS47MidnightCrew::Close(const FString& Reason)
{
	if(!Active || Closed) return;
	CancelHelp(); Active=false; Closed=true; ++Reports;
	Outcome=FString::Printf(TEXT("County hunt slip %s   /   %s   /   station %d down, %d assisted   /   relief %d down, %d assisted."),
		*SlipId,*Reason,Clerk[0].Falls,Clerk[0].Revivals,Clerk[1].Falls,Clerk[1].Revivals);
}

FString FS47MidnightCrew::Readout(int32 Who) const
{
	if(Closed) return Outcome;
	if(!Active) return {};
	const auto& Self=Clerk[Who];
	const auto& Other=Clerk[1-Who];
	if(Self.Condition==ES47ClerkCondition::Lost) return TEXT("Your rescue window has closed. Your colleague is still on shift.");
	if(Self.Condition==ES47ClerkCondition::Down)
	{
		if(Helping==Who) return FString::Printf(TEXT("Being helped up   %d%%"),FMath::RoundToInt32(100.*HelpTime/AidSeconds));
		return FString::Printf(TEXT("Down   /   %.0f s for your colleague to reach you"),FMath::CeilToDouble(Self.TimeLeft));
	}
	const FString Vital=FString::Printf(TEXT("Health %d/100"),Self.Health);
	if(Helping==1-Who) return Vital+FString::Printf(TEXT("   /   Helping colleague   %d%%"),FMath::RoundToInt32(100.*HelpTime/AidSeconds));
	if(Other.Condition==ES47ClerkCondition::Down) return Vital+FString::Printf(TEXT("   /   Colleague down. Hold use beside them   %.0f s"),FMath::CeilToDouble(Other.TimeLeft));
	if(Other.Condition==ES47ClerkCondition::Lost) return Vital+TEXT("   /   colleague missing.");
	if(Other.Condition==ES47ClerkCondition::Disconnected) return Vital+TEXT("   /   Relief clerk left the line.");
	return Vital+FString::Printf(TEXT("   /   partner %d/100"),Other.Health);
}
