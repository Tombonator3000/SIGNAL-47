#include "S47MidnightTraffic.h"
#include "S47Audio.h"
#include "S47CalicheFx.h"
#include "S47FxPass.h"
#include "S47LampLift.h"
#include "NiagaraComponent.h"
#include "S47Main.h"
#include "S47MidnightCounter.h"
#include "S47MidnightLocals40.h" // LOCALS40
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WebAudio.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "Algo/Reverse.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MidnightTraffic, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarCalicheTraffic(TEXT("s47.caliche.Traffic"),1,
		TEXT("S4 (round 3): 1 Night Shift customers arrive by car from the road (headlights sweep the shop windows as it turns in), park at a pump or ")
		TEXT("nose-in at the windows, and the driver walks in; a local drives off afterwards, one or two cars pass on the highway, the county file ")
		TEXT("lists each account's car and plate, and a copy's car is a tell (no lights, no engine, the wrong way, the wrong car or plate) and is ")
		TEXT("left standing for the day driver to ask about. 0 as D318 (customers appear on the pavement, nothing drives)."));

	TAutoConsoleVariable<int32> CVarCalicheRealCarSounds(TEXT("s47.caliche.RealCarSounds"),1,
		TEXT("Night Shift, Tom 8 Dec: 1 the customers' cars use the game's recorded engine (engineIdle, engineStart, engineOff, engineDrive, the player's truck) and a door shutting (doorClose) as the driver gets out and back in; 0: d319, the made v8in/v8idle/v8out clips. The horns stay the made ones (no recorded horn exists). Read each time."));
	TAutoConsoleVariable<int32> CVarCalicheCleanFirstNight(TEXT("s47.caliche.CleanFirstNight"),1,
		TEXT("Night Shift, Tom 8 Dec: 1 night 1 is clean, no copy's car shows a tell (they start on night 2); 0: d319, the first copy's car shows one on night 1 too."));
	TAutoConsoleVariable<int32> CVarCalicheTowFee(TEXT("s47.caliche.TowFee"),1,
		TEXT("Night Shift, Tom 8 Dec: 1 every car left standing in the morning is towed and the fee (S47MidnightTraffic::TowFeeCents each) comes off the net till, with its own line on the closing sheet; 0: d319, an audit note only."));
	// ---- Where things are (web metres: x east, z along the highway, increasing to the south; the shop's front wall faces east) ----
	constexpr double RoadSouth=7998.2, RoadNorth=8001.8;   // the highway's lanes (S47DeputyRound: road x 8000 -/+ 1.8)
	constexpr double Lane1=7993.45, Lane2=7986.05;          // the fleet car's lanes (FState::CarX: island 7989.75 +/- 3.7)
	constexpr double ParkZ=2052.75;                          // the fleet car's park point (FState::ParkZ)
	const FVector2D WindowBay(7989.75,2071.5);               // nose-in at the shop windows, between the two pump lanes' exits
	constexpr double WindowBayMaxLength=5.35;                // longer cars do not fit between the lanes' exits
	constexpr double LongCar=6.;                             // longer cars use the road-side lane only
	constexpr double RoadStartZ=1945., RoadEndZ=2232.;       // where a car comes into being (about 110 m out) and where it is gone
	// The shop's front windows (town.json gasStation front wall blocks 10, 11: x 7982.75 to 7983.05, z 2066.0 to 2078.0, the door between).
	constexpr double WindowX=7983.05, WindowZ0=2066.0, WindowZ1=2078.0, SweepReach=38.;
	// The night's numbers.
	constexpr double RoadSpeed=14., Accel=3., Brake=3.5, HardBrake=6.;
	constexpr double ParkedIdle=2.0, DriverOutAfter=2.6, StartDelay=1.0, PullAway=2.0;
	constexpr float HeadIntensity=12000.f, HeadReach=5200.f, TailIntensity=30.f, TailReach=420.f;
	constexpr double ShadowNear=34.; // a car this near the windows throws the shelves' shadows with its beams
	constexpr int32 MaxMoving=2;
	constexpr double Creep=.3;      // the slowest a car rolls towards its stop (m/s)
	constexpr double Watchdog=75.;  // a customer's car not parked by then is put in its bay (nothing may hold the night up)
	const TCHAR* const GlowMaterial=TEXT("/Game/Web/Base/M_Web_Unlit_Opaque.M_Web_Unlit_Opaque");
	const TCHAR* const PlateMaterial=TEXT("/Game/Free/Town/gas_station/Materials/M_Brass.M_Brass");
	const TCHAR* const Sphere=TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* const Cube=TEXT("/Engine/BasicShapes/Cube.Cube");

	// ---- The cars (every path checked on disk under Content/, 8 Dec; each may be missing: the customer then walks up) ----
	struct FModel { const TCHAR* Path; const TCHAR* Label; double Length, Width; bool bTripo; double YawOverride=999.; };
	const FModel Models[]={
		{TEXT("/Game/Free/Vehicles/pickup_c10_1966/StaticMeshes/pickup_c10_1966.pickup_c10_1966"),TEXT("'66 pickup"),5.0,2.0,false},          // Aragon
		{TEXT("/Game/Free/Vehicles/fairheaven_lt80_cop/StaticMeshes/fairheaven_lt80_cop.fairheaven_lt80_cop"),TEXT("'80 Fairheaven, county tan and white"),5.3,1.95,false}, // Perea
		{TEXT("/Game/Free/Vehicles/negotiator_80/StaticMeshes/negotiator_80.negotiator_80"),TEXT("'80 Negotiator sedan"),4.9,1.9,false},     // Maddox
		{TEXT("/Game/Free/Vehicles/muteki_taiga/StaticMeshes/muteki_taiga.muteki_taiga"),TEXT("Muteki Taiga four-by-four"),4.2,1.8,false,90.},   // Velez (-Y nose in local mesh space)
		{TEXT("/Game/Licensed/TripoFleet/heavy_truck/SM_TripoFleet_HeavyTruck.SM_TripoFleet_HeavyTruck"),TEXT("heavy truck, no trailer"),7.0,2.5,true}, // Luna
		{TEXT("/Game/Free/Vehicles/fairheaven_sw84/StaticMeshes/fairheaven_sw84.fairheaven_sw84"),TEXT("'84 Fairheaven wagon"),5.2,1.9,false}, // Chavez
		{TEXT("/Game/Free/Vehicles/riverside/StaticMeshes/riverside.riverside"),TEXT("Riverside two-door"),5.0,1.9,false},                   // Bell
		{TEXT("/Game/Free/Vehicles/el_alamo_78/StaticMeshes/el_alamo_78.el_alamo_78"),TEXT("'78 El Alamo sedan"),5.126,1.909,false},         // Soto
		// Only passing by (and for S3 to borrow): the plain Fairheaven, the pink convertible, the motorhome for the contract's last nights.
		{TEXT("/Game/Free/Vehicles/fairheaven_lt80/StaticMeshes/fairheaven_lt80.fairheaven_lt80"),TEXT("'80 Fairheaven"),5.3,1.95,false},
		{TEXT("/Game/Licensed/TripoNew/SM_Tripo_PinkConvertible.SM_Tripo_PinkConvertible"),TEXT("pink convertible"),5.7,2.0,true},
		{TEXT("/Game/Licensed/TripoNew/SM_Tripo_Motorhome.SM_Tripo_Motorhome"),TEXT("motorhome"),7.3,2.4,true}
	};
	constexpr int32 MotorhomeModel=10;
	// Review 8 Dec: the county Fairheaven's body has no driver's door; its door is a mesh of its own on the same pivot (S47DeputyRound,
	// S47HighwayUfo put it on with the body's transform). Without it Perea's car drove in with a hole in its side.
	const TCHAR* DoorFor(int32 Model)
	{
		return Model==1 ? TEXT("/Game/Free/Vehicles/fairheaven_lt80_cop/StaticMeshes/fairheaven_lt80_cop_door_driver.fairheaven_lt80_cop_door_driver") : nullptr;
	}
	static_assert(UE_ARRAY_COUNT(Models)>=S47MidnightTraffic::AccountCount);
	// Plates in the county's letters-and-digits style (the fleet's are NMJ 403 and the like), none reading 47.
	const TCHAR* const Plates[S47MidnightTraffic::AccountCount]={TEXT("TRE 128"),TEXT("CTY 205"),TEXT("AMW 390"),TEXT("SUR 536"),TEXT("BCA 681"),TEXT("TEL 713"),TEXT("GEO 852"),TEXT("PIE 960")};

	// LOCALS40: three plate digits that never read 47 (the passing cars' and the new locals' plates).
	FString SafeDigits(uint32 Seed)
	{
		int32 N=100+int32(Seed%900u);
		while(FString::FromInt(N).Contains(TEXT("47"))) N=100+(N-100+1)%900;
		return FString::FromInt(N);
	}
	// LOCALS40: the regular cars a local can own (the first nine: the eight's and the plain Fairheaven; never the pink convertible or
	// the motorhome). A new local's is fixed per account; the eight keep their own.
	constexpr int32 OwnedModels=9;
	int32 ModelFor(int32 Account)
	{
		if(Account>=0 && Account<S47MidnightTraffic::AccountCount) return Account;
		return int32(HashCombineFast(GetTypeHash(Account),0x4C40CA25u)%uint32(OwnedModels));
	}
	// Every account's plate: the eight's table, then one per new local in the same style, all different, none reading 47.
	const TArray<FString>& AllPlates()
	{
		static const TArray<FString> List=[]
		{
			TArray<FString> Out;
			for(const TCHAR* Own:Plates) Out.Add(Own);
			const TCHAR* const Letters=TEXT("BCDGHJKLMNPRSTVWXYZ");
			const int32 NumLetters=FCString::Strlen(Letters);
			for(int32 Account=S47MidnightTraffic::AccountCount;Account<S47MidnightLocals40::Count;++Account)
				for(uint32 Salt=0;;++Salt)
				{
					const uint32 H=HashCombineFast(GetTypeHash(Account),GetTypeHash(0x9a7e0000u+Salt));
					const FString Text=FString::Printf(TEXT("%c%c%c %s"),Letters[H%NumLetters],Letters[(H/31)%NumLetters],Letters[(H/997)%NumLetters],*SafeDigits(H/7919));
					if(!Out.Contains(Text)) { Out.Add(Text); break; }
				}
			return Out;
		}();
		return List;
	}

	bool Exists(const TCHAR* Path) { return Path && *Path && FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path))); }
	template<class T> T* Load(const TCHAR* Path) { return Exists(Path) ? LoadObject<T>(nullptr,Path) : nullptr; }

	// ---- Paths: dense polylines with a speed limit per point; Rev marks a stretch driven backwards ----
	struct FPath
	{
		TArray<FVector2D> P;
		TArray<double> S, Lim, Allow;
		TArray<uint8> Rev;
		double Enter=-1., Exit=-1.; // the forecourt stretch (off the highway lanes)
		void Point(const FVector2D& X,double Limit,bool bRev)
		{
			if(!P.IsEmpty() && FVector2D::Distance(P.Last(),X)<.01)
			{
				if((Rev.Last()!=0)!=bRev && P.Num()>1) Lim.Last()=0.; // a change of direction stops the car
				Lim.Last()=FMath::Min(Lim.Last(),Limit);
				return;
			}
			if(!P.IsEmpty() && (Rev.Last()!=0)!=bRev) Lim.Last()=0.;
			S.Add(P.IsEmpty() ? 0. : S.Last()+FVector2D::Distance(P.Last(),X));
			P.Add(X); Lim.Add(Limit); Rev.Add(bRev ? 1 : 0);
		}
		void Line(const FVector2D& A,const FVector2D& B,double Limit,bool bRev=false)
		{
			Point(A,Limit,bRev);
			const int32 N=FMath::Max(1,FMath::CeilToInt32(FVector2D::Distance(A,B)/.5));
			for(int32 I=1;I<=N;++I) Point(FMath::Lerp(A,B,double(I)/N),Limit,bRev);
		}
		void Curve(const FVector2D& A,const FVector2D& B,const FVector2D& C,const FVector2D& D,double Limit,bool bRev=false)
		{
			Point(A,Limit,bRev);
			constexpr int32 N=24;
			for(int32 I=1;I<=N;++I)
			{
				const double T=double(I)/N, U=1.-T;
				Point(A*(U*U*U)+B*(3.*U*U*T)+C*(3.*U*T*T)+D*(T*T*T),Limit,bRev);
			}
		}
		double Length() const { return S.IsEmpty() ? 0. : S.Last(); }
		// bStop: the car comes to rest at the end; otherwise it may still be at speed there (it is gone at the end).
		void Finish(bool bStop)
		{
			Allow=Lim;
			if(Allow.IsEmpty()) return;
			if(bStop) Allow.Last()=0.;
			for(int32 I=Allow.Num()-2;I>=0;--I)
				Allow[I]=FMath::Min(Lim[I],FMath::Sqrt(FMath::Square(Allow[I+1])+2.*Brake*(S[I+1]-S[I])));
			for(int32 I=0;I<P.Num();++I)
			{
				const bool bOff=FMath::Abs(P[I].X-RoadSouth)>.3 && FMath::Abs(P[I].X-RoadNorth)>.3;
				if(bOff) { if(Enter<0.) Enter=S[I]; Exit=S[I]; }
			}
		}
		int32 Segment(double At) const
		{
			int32 I=0;
			while(I+2<S.Num() && S[I+1]<=At) ++I;
			return I;
		}
		// The car's middle, the way it faces (backwards on a reversed stretch) and the speed allowed there.
		FVector2D Pos(double At,FVector2D& Facing,bool& bBackwards,double& AllowHere) const
		{
			Facing=FVector2D(1,0); bBackwards=false; AllowHere=0.;
			if(P.Num()<2) return P.IsEmpty() ? FVector2D::ZeroVector : P[0];
			const int32 I=Segment(At);
			const double Span=FMath::Max(1e-6,S[I+1]-S[I]);
			const double T=FMath::Clamp((At-S[I])/Span,0.,1.);
			const FVector2D D=(P[I+1]-P[I]).GetSafeNormal();
			bBackwards=Rev[I+1]!=0;
			Facing=bBackwards ? -D : D;
			AllowHere=FMath::Lerp(Allow[I],Allow[I+1],T);
			return FMath::Lerp(P[I],P[I+1],T);
		}
	};
	enum class ERoute : uint8 { In1, In2, InWindows, In1Wrong, Out1, Out2, OutWindows, Pass };
	FPath Route(ERoute Which)
	{
		FPath R;
		switch(Which)
		{
		case ERoute::In1: // down the southbound lane, swing in behind the sign pole, straight up to pump 1
			R.Line({RoadSouth,RoadStartZ},{RoadSouth,2034.},RoadSpeed);
			R.Curve({RoadSouth,2034.},{RoadSouth,2045.},{Lane1,2044.},{Lane1,2052.},5.);
			R.Line({Lane1,2052.},{Lane1,ParkZ},2.5);
			R.Finish(true); break;
		case ERoute::In2: // across the apron south of the island, then up the shop-side lane
			R.Line({RoadSouth,RoadStartZ},{RoadSouth,2014.},RoadSpeed);
			R.Curve({RoadSouth,2014.},{RoadSouth,2028.},{7993.,2036.5},{7989.5,2037.},5.);
			R.Curve({7989.5,2037.},{Lane2,2037.5},{Lane2,2040.},{Lane2,2044.},4.);
			R.Line({Lane2,2044.},{Lane2,ParkZ},3.35);
			R.Finish(true); break;
		case ERoute::InWindows: // a right turn off the road straight at the windows: the beams cross the whole shop
			R.Line({RoadSouth,RoadStartZ},{RoadSouth,2058.},RoadSpeed);
			R.Curve({RoadSouth,2058.},{RoadSouth,2066.},{7996.,WindowBay.Y},{7993.5,WindowBay.Y},4.5);
			R.Line({7993.5,WindowBay.Y},WindowBay,2.8);
			R.Finish(true); break;
		case ERoute::In1Wrong: // from the north, across the highway and up to pump 1 nose-first the wrong way
			R.Line({RoadNorth,RoadEndZ},{RoadNorth,2084.},RoadSpeed);
			R.Curve({RoadNorth,2084.},{RoadNorth,2072.},{Lane1,2075.},{Lane1,2063.},4.5);
			R.Line({Lane1,2063.},{Lane1,ParkZ},3.);
			R.Finish(true); break;
		case ERoute::Out1:
			R.Line({Lane1,ParkZ},{Lane1,2058.},4.);
			R.Curve({Lane1,2058.},{Lane1,2064.},{RoadSouth,2062.},{RoadSouth,2072.},6.);
			R.Line({RoadSouth,2072.},{RoadSouth,RoadEndZ},RoadSpeed);
			R.Finish(false); break;
		case ERoute::Out2: // north past the island's end, east in front of it (clear of the window bay), out to the road
			R.Line({Lane2,ParkZ},{Lane2,2061.5},3.5);
			R.Curve({Lane2,2061.5},{Lane2,2066.6},{7989.5,2066.8},{7992.5,2066.8},4.);
			R.Curve({7992.5,2066.8},{7996.4,2066.8},{RoadSouth,2068.5},{RoadSouth,2076.},6.);
			R.Line({RoadSouth,2076.},{RoadSouth,RoadEndZ},RoadSpeed);
			R.Finish(false); break;
		case ERoute::OutWindows: // backs out towards the road, swings its tail south, pulls away
			R.Line(WindowBay,{7992.6,WindowBay.Y},1.6,true);
			R.Curve({7992.6,WindowBay.Y},{7995.2,WindowBay.Y},{7996.4,2070.2},{7996.4,2067.6},1.6,true);
			R.Curve({7996.4,2067.6},{7996.4,2071.},{RoadSouth,2072.5},{RoadSouth,2078.},5.);
			R.Line({RoadSouth,2078.},{RoadSouth,RoadEndZ},RoadSpeed);
			R.Finish(false); break;
		case ERoute::Pass: // the northbound lane only, so it never meets a car slowing to turn in
			R.Line({RoadNorth,RoadEndZ+12.},{RoadNorth,RoadStartZ-12.},15.);
			R.Finish(false); break;
		}
		return R;
	}
	FVector2D BaySpot(S47MidnightTraffic::EBay Bay)
	{
		using S47MidnightTraffic::EBay;
		return Bay==EBay::Pump1 ? FVector2D(Lane1,ParkZ) : Bay==EBay::Pump2 ? FVector2D(Lane2,ParkZ) : WindowBay;
	}
	// Oriented boxes for the route checks (separating axes).
	struct FBox2 { FVector2D C[4]; };
	FBox2 CarBox(const FVector2D& Mid,const FVector2D& Facing,double Length,double Width)
	{
		const FVector2D F=Facing.GetSafeNormal(), L(-F.Y,F.X);
		FBox2 B;
		int32 K=0;
		for(const FVector2D& Corner:{FVector2D(1,1),FVector2D(1,-1),FVector2D(-1,-1),FVector2D(-1,1)})
			B.C[K++]=Mid+F*(Corner.X*Length*.5)+L*(Corner.Y*Width*.5);
		return B;
	}
	FBox2 RectBox(double X0,double X1,double Z0,double Z1)
	{
		FBox2 B; B.C[0]={X0,Z0}; B.C[1]={X1,Z0}; B.C[2]={X1,Z1}; B.C[3]={X0,Z1}; return B;
	}
	bool Overlap(const FBox2& A,const FBox2& B)
	{
		for(const FBox2* Poly:{&A,&B})
			for(int32 I=0;I<4;++I)
			{
				const FVector2D E=Poly->C[(I+1)%4]-Poly->C[I], N(-E.Y,E.X);
				double A0=1e18,A1=-1e18,B0=1e18,B1=-1e18;
				for(int32 K=0;K<4;++K)
				{
					const double Pa=FVector2D::DotProduct(N,A.C[K]), Pb=FVector2D::DotProduct(N,B.C[K]);
					A0=FMath::Min(A0,Pa); A1=FMath::Max(A1,Pa); B0=FMath::Min(B0,Pb); B1=FMath::Max(B1,Pb);
				}
				if(A1<B0 || B1<A0) return false;
			}
		return true;
	}
	// The forecourt's fixed obstacles (town.json gasStation blocks 0, 6, 8 and the front wall's outer blocks).
	TArray<FBox2> FixedObstacles()
	{
		return {RectBox(7988.95,7990.55,2046.6,2063.4),RectBox(7989.42,7990.08,2045.67,2046.33),RectBox(7992.87,7993.43,2041.72,2042.28),
			RectBox(7900.,7984.5,2064.,2090.)};
	}
	// The first route point (with its car box) that touches an obstacle; INDEX_NONE when clear.
	int32 FirstClash(const FPath& R,double Length,double Width,const TArray<FBox2>& Obstacles)
	{
		for(int32 I=0;I+1<R.P.Num();++I)
		{
			const FVector2D D=R.P[I+1]-R.P[I];
			if(D.IsNearlyZero()) continue;
			const FBox2 Car=CarBox(R.P[I],R.Rev[I+1] ? -D : D,Length+.2,Width+.2);
			for(const FBox2& O:Obstacles) if(Overlap(Car,O)) return I;
		}
		return INDEX_NONE;
	}
	FBox2 ParkedBox(S47MidnightTraffic::EBay Bay,double Length,double Width)
	{
		return CarBox(BaySpot(Bay),Bay==S47MidnightTraffic::EBay::Windows ? FVector2D(-1,0) : FVector2D(0,1),Length,Width);
	}
	// The driver's door and the walk from it to the pavement (US cars: the driver's side is the left).
	// Review 8 Dec: web metres are right-handed with y up, so a car facing +z (south) has its left on +x (east); facing -x (west,
	// nose-in at the windows) its left is +z. The first version put every driver out of the passenger's door. The window bay's
	// driver comes round the nose (between it and the shop front) to the pavement, which lies north of the car.
	TArray<FVector2D> DoorWalk(S47MidnightTraffic::EBay Bay,bool bWrongWay,double Width,const FVector2D& Pavement)
	{
		using S47MidnightTraffic::EBay;
		const FVector2D Spot=BaySpot(Bay);
		const double Out=Width*.5+.45;
		if(Bay==EBay::Windows) return {{Spot.X-.55,Spot.Y+Out},{WindowBay.X-WindowBayMaxLength*.5-.55,Spot.Y+Out},{WindowBay.X-WindowBayMaxLength*.5-.55,Spot.Y-Out},Pavement};
		if(Bay==EBay::Pump1 && bWrongWay) return {{Spot.X-Out,Spot.Y-.45},{Spot.X-Out,2064.2},Pavement};
		if(Bay==EBay::Pump1) return {{Spot.X+Out,Spot.Y+.45},{Spot.X+Out,2064.2},Pavement};
		return {{Spot.X+Out,Spot.Y+.45},{Spot.X+Out,2062.5},Pavement};
	}
}

namespace S47MidnightTraffic
{
	bool On() { return CVarCalicheTraffic.GetValueOnGameThread()!=0; }
	const TCHAR* TellName(ETell Tell)
	{
		switch(Tell)
		{
		case ETell::None: return TEXT("none");
		case ETell::NoLights: return TEXT("no lights");
		case ETell::NoEngine: return TEXT("no engine");
		case ETell::WrongWay: return TEXT("wrong way");
		case ETell::WrongCar: return TEXT("wrong car");
		case ETell::WrongPlate: return TEXT("wrong plate");
		}
		return TEXT("none");
	}
	const TCHAR* BayName(EBay Bay)
	{
		switch(Bay)
		{
		case EBay::Pump1: return TEXT("pump 1");
		case EBay::Pump2: return TEXT("pump 2");
		case EBay::Windows: return TEXT("the shop windows");
		}
		return TEXT("the forecourt");
	}
	// LOCALS40: every one of the forty accounts has a car and a plate (the eight's as before).
	FString VehicleLabel(int32 Account) { return Account>=0 && Account<S47MidnightLocals40::Count ? FString(Models[ModelFor(Account)].Label) : FString(); }
	FString Plate(int32 Account) { return Account>=0 && Account<S47MidnightLocals40::Count ? AllPlates()[Account] : FString(); }
	FString FileLine(int32 Account)
	{
		if(!On() || Account<0 || Account>=S47MidnightLocals40::Count) return {};
		return FString::Printf(TEXT("\nVehicle: %s   /   plate NM %s"),*VehicleLabel(Account),*Plate(Account));
	}
	bool CleanFirstNightOn() { return CVarCalicheCleanFirstNight.GetValueOnGameThread()!=0; }
	bool CleanNight(int32 Night,bool bSwitch) { return bSwitch && Night<FirstTellNight; }
	bool TowFeeOn() { return CVarCalicheTowFee.GetValueOnGameThread()!=0; }
	int32 TowCents(int32 CarsLeft,bool bSwitch) { return bSwitch ? FMath::Max(0,CarsLeft)*TowFeeCents : 0; }
	ETell TellFor(int32 Seed,int32 Night,int32 CopyOrdinal)
	{
		if(Night<=0) return ETell::None;
		const uint32 H=HashCombineFast(GetTypeHash(Seed^0x7aff1c),GetTypeHash(Night*31+CopyOrdinal));
		if(CopyOrdinal>0 && (H&1u)) return ETell::None;
		if(Night<=4) return (H>>1)&1u ? ETell::NoLights : ETell::NoEngine;
		if(Night<=8) return (H>>1)&1u ? ETell::WrongWay : ETell::WrongCar;
		return ETell::WrongPlate;
	}
	FString WrongPlate(int32 Account)
	{
		const FString Own=Plate(Account);
		if(Own.IsEmpty()) return Own;
		for(int32 Step=1;Step<10;++Step)
		{
			FString Copy=Own;
			const TCHAR Last=Copy[Copy.Len()-1];
			Copy[Copy.Len()-1]=TCHAR('0'+((Last-'0')+Step)%10);
			if(!Copy.Contains(TEXT("47")) && Copy!=Own) return Copy;
		}
		return Own.Reverse();
	}
	int32 AxlesOverHose(double Along,double ParkAlong,double AxleHalf,double HoseBefore)
	{
		const double Hose=ParkAlong-HoseBefore;
		return (Along+AxleHalf>=Hose ? 1 : 0)+(Along-AxleHalf>=Hose ? 1 : 0);
	}
	int32 BlockedHorn(double Waited,int32 Sounded)
	{
		if(Sounded<=0) return Waited>=2. ? 1 : 0;
		return Waited>=6.+10.*(Sounded-1) ? 2 : 0;
	}
	void SelfTest(TFunctionRef<void(bool,const FString&)> Check)
	{
		bool PlatesOk=true;
		TSet<FString> Seen;
		for(int32 A=0;A<S47MidnightLocals40::Count;++A) // LOCALS40: all forty
		{
			const FString Own=Plate(A), Bad=WrongPlate(A);
			PlatesOk&=!Own.Contains(TEXT("47")) && !Bad.Contains(TEXT("47")) && Bad!=Own && Bad.Len()==Own.Len() && !Seen.Contains(Own);
			PlatesOk&=ModelFor(A)>=0 && ModelFor(A)<OwnedModels && !VehicleLabel(A).IsEmpty();
			Seen.Add(Own);
		}
		for(uint32 Seed=0;Seed<5000;++Seed) PlatesOk&=!SafeDigits(Seed).Contains(TEXT("47")) && SafeDigits(Seed).Len()==3;
		for(int32 A=0;A<AccountCount;++A) PlatesOk&=Plate(A)==Plates[A] && ModelFor(A)==A;
		Check(PlatesOk,TEXT("Caliche traffic: forty plates (the eight's unchanged), all different, none reads 47, nor any passing car's digits; a copy's wrong plate is one digit off"));
		bool Words=true;
		for(const FModel& Model:Models)
			for(const TCHAR* Word:{TEXT("dale"),TEXT("grey"),TEXT("jeep"),TEXT("ford"),TEXT("colour"),TEXT("silhouette"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("cable"),TEXT("thermos"),TEXT("47")})
				Words&=!FString(Model.Label).Contains(Word,ESearchCase::IgnoreCase);
		Check(Words,TEXT("Caliche traffic: no forbidden word in a car's name"));
		bool Ramp=true;
		for(int32 Seed:{46,47,54,61})
			for(int32 Night=1;Night<=15;++Night)
				for(int32 Ord=0;Ord<4;++Ord)
				{
					const ETell T=TellFor(Seed,Night,Ord);
					const bool bTier=Night<=4 ? (T==ETell::NoLights || T==ETell::NoEngine) : Night<=8 ? (T==ETell::WrongWay || T==ETell::WrongCar) : T==ETell::WrongPlate;
					if(Ord==0) Ramp&=bTier;
					else Ramp&=T==ETell::None || bTier;
					Ramp&=T==TellFor(Seed,Night,Ord); // the same for a seed and night
				}
		Check(Ramp,TEXT("Caliche traffic: a copy's car tell ramps like G-04 (no lights or no engine to night 4, the wrong way or car to 8, the plate after), the night's first copy always shows it"));
		// PLAY-1208
		Check(CleanNight(1,true) && !CleanNight(2,true) && !CleanNight(1,false) && FirstTellNight==2,TEXT("Caliche traffic: night 1 is clean of car tells with the switch on, they start on night 2; off, as before"));
		Check(TowCents(0,true)==0 && TowCents(2,true)==2*TowFeeCents && TowCents(3,false)==0 && !FString::FromInt(TowFeeCents).Contains(TEXT("47")),TEXT("Caliche traffic: the tow fee is per car left standing, none with the switch off"));
		// Every route keeps every car (with 10 cm to spare) off the island, the sign pole and the front wall, and off the cars parked in the
		// other bays; the long truck only uses the road-side lane, the window bay only short cars.
		bool Clear=true;
		FString Where;
		const TArray<FBox2> Fixed=FixedObstacles();
		auto Try=[&](ERoute R,const TCHAR* Name,TArray<EBay> Others,double Length,double Width)
		{
			TArray<FBox2> Obstacles=Fixed;
			for(EBay Other:Others) Obstacles.Add(ParkedBox(Other,Other==EBay::Windows ? WindowBayMaxLength : 7.,Other==EBay::Windows ? 2. : 2.5));
			const FPath P=Route(R);
			const int32 Clash=FirstClash(P,Length,Width,Obstacles);
			if(Clash!=INDEX_NONE) { Clear=false; Where+=FString::Printf(TEXT(" %s %.1f m at %.2f %.2f;"),Name,Length,P.P[Clash].X,P.P[Clash].Y); }
		};
		for(double Length:{4.2,5.35,7.0})
		{
			const double Width=Length>LongCar ? 2.5 : 2.0;
			Try(ERoute::In1,TEXT("in pump 1"),{EBay::Pump2,EBay::Windows},Length,Width);
			Try(ERoute::Out1,TEXT("out of pump 1"),{EBay::Pump2,EBay::Windows},Length,Width);
			Try(ERoute::In1Wrong,TEXT("wrong way into pump 1"),{EBay::Pump2,EBay::Windows},Length,Width);
			if(Length>LongCar) continue;
			Try(ERoute::In2,TEXT("in pump 2"),{EBay::Pump1,EBay::Windows},Length,Width);
			Try(ERoute::Out2,TEXT("out of pump 2"),{EBay::Pump1,EBay::Windows},Length,Width);
			Try(ERoute::InWindows,TEXT("in at the windows"),{EBay::Pump1,EBay::Pump2},Length,Width);
			Try(ERoute::OutWindows,TEXT("out from the windows"),{EBay::Pump1,EBay::Pump2},Length,Width);
		}
		Check(Clear,TEXT("Caliche traffic: every way in and out of the three bays clears the island, the sign pole, the front wall and the other bays' cars")+Where);
		// Review 8 Dec: the driver gets out on the car's left (web metres are right-handed, y up: facing +z the left is +x) and walks
		// to the pavement clear of the island, the sign pole, the front wall, their own car and the other bays' cars.
		bool Doors=true;
		FString DoorWhere;
		const FVector2D Pavement(7987.4,2063.65); // FS47MidnightStation's Pavement
		auto TryDoor=[&](EBay Bay,bool bWrongWay,double Length,double Width)
		{
			const FVector2D Face=Bay==EBay::Windows ? FVector2D(-1,0) : bWrongWay ? FVector2D(0,-1) : FVector2D(0,1);
			const FVector2D Left(Face.Y,-Face.X);
			const TArray<FVector2D> Walk=DoorWalk(Bay,bWrongWay,Width,Pavement);
			bool bOk=FVector2D::DotProduct(Walk[0]-BaySpot(Bay),Left)>Width*.5;
			TArray<FBox2> Obstacles=Fixed;
			Obstacles.Add(CarBox(BaySpot(Bay),Face,Length,Width));
			for(EBay Other:{EBay::Pump1,EBay::Pump2,EBay::Windows})
				if(Other!=Bay) Obstacles.Add(ParkedBox(Other,Other==EBay::Windows ? WindowBayMaxLength : 7.,Other==EBay::Windows ? 2. : 2.5));
			for(int32 I=0;I+1<Walk.Num();++I)
			{
				const FVector2D Leg=Walk[I+1]-Walk[I];
				const FBox2 Body=CarBox((Walk[I]+Walk[I+1])*.5,Leg,Leg.Size(),.5);
				for(const FBox2& O:Obstacles) bOk&=!Overlap(Body,O);
			}
			if(!bOk) { Doors=false; DoorWhere+=FString::Printf(TEXT(" %s%s;"),BayName(Bay),bWrongWay ? TEXT(" wrong way") : TEXT("")); }
		};
		TryDoor(EBay::Pump1,false,7.,2.5); TryDoor(EBay::Pump1,false,5.,2.); TryDoor(EBay::Pump1,true,5.3,2.);
		TryDoor(EBay::Pump2,false,5.3,2.); TryDoor(EBay::Windows,false,WindowBayMaxLength,2.); TryDoor(EBay::Windows,false,4.2,1.8);
		Check(Doors,TEXT("Caliche traffic: the driver gets out on the car's left and walks round to the pavement clear of the island, the front wall and the cars")+DoorWhere);
		// The window bay's car points its beams through the windows; a pump car's beams sweep across them on the way in.
		bool Sweep=false;
		{
			const FPath P=Route(ERoute::In2);
			for(int32 I=0;I+1<P.P.Num();++I)
			{
				const FVector2D D=(P.P[I+1]-P.P[I]).GetSafeNormal();
				if(D.X>=-.05) continue;
				const double T=(WindowX-P.P[I].X)/D.X, Z=P.P[I].Y+T*D.Y;
				Sweep|=T>0. && T<SweepReach && Z>=WindowZ0 && Z<=WindowZ1;
			}
		}
		const FVector2D Facing(-1,0);
		const double ToWall=(WindowX-WindowBay.X)/Facing.X;
		Check(Sweep && ToWall>0. && ToWall<SweepReach && WindowBay.Y>WindowZ0 && WindowBay.Y<WindowZ1,
			TEXT("Caliche traffic: the shop-side lane's turn sweeps its beams across the shop windows and the window bay points straight in"));
		// The driveway bell: a pump car's two axles cross the hose before it stops, on the way in; never on the way out.
		int32 Rung=0;
		{
			const FPath P=Route(ERoute::In1);
			double Before=0.;
			for(int32 I=0;I<P.P.Num();++I)
			{
				const int32 Now=FMath::Abs(P.P[I].X-Lane1)<.3 ? AxlesOverHose(P.P[I].Y,ParkZ,5.126*.28) : 0;
				if(I>0) Rung+=FMath::Max(0,Now-int32(Before));
				Before=Now;
			}
		}
		Check(Rung==2,FString::Printf(TEXT("Caliche traffic: a car into pump 1 rings the driveway bell once per axle (%d rings)"),Rung));
		Check(BlockedHorn(1.9,0)==0 && BlockedHorn(2.,0)==1 && BlockedHorn(5.9,1)==0 && BlockedHorn(6.,1)==2 && BlockedHorn(15.9,2)==0 && BlockedHorn(16.,2)==2,
			TEXT("Caliche traffic: a car the clerk stands in front of taps the horn after 2 s and leans on it at 6 s, again every 10 s"));
		bool Files=true;
		for(int32 A=0;A<AccountCount;++A) Files&=!VehicleLabel(A).IsEmpty() && !Plate(A).IsEmpty() && FString(Models[A].Path).StartsWith(TEXT("/Game/"));
		Check(Files && FileLine(-1).IsEmpty() && FileLine(S47MidnightLocals40::Count).IsEmpty(),TEXT("Caliche traffic: every account has a car and a plate for the county file"));
	}
}

// ---------------------------------------------------------------------------------------------------------------------------------
class FS47MidnightTrafficCar
{
public:
	using ETell=S47MidnightTraffic::ETell;
	using EBay=S47MidnightTraffic::EBay;
	enum class EState : uint8 { Queued, Arriving, Parked, DriverOut, Waiting, Starting, Leaving, Standing, Passing, Done };
	FS47MidnightTraffic& Owner;
	int32 Id=0, Account=INDEX_NONE, Model=0;
	bool bCopy=false, bPassing=false, bOnFoot=false;
	ETell Tell=ETell::None;
	EBay Bay=EBay::Windows;
	FString PlateText;
	EState State=EState::Queued;
	FPath Path;
	double Along=0., Speed=0., Clock=0., Y=4.7, Blocked=0., Length=5., Width=1.9;
	int32 Horns=0, AxlesRung=0;
	FVector2D At=FVector2D::ZeroVector, Facing=FVector2D(1,0);
	bool bLightsOn=false, bSwept=false, bDarkSaid=false, bShadows=false, bTold=false, bClerkBlocks=false;
	bool bBeamOffered=false; // D321: the beam on the road was offered to S6 once
	bool bNoDriver=false; // D320: the hunt began before its driver got out (HuntBegins): nobody gets out, the car stays
	bool bGuest=false; // S3 Odd: a guest's car (GuestArrive): parked until GuestLeave, its driver never handed to the station
	bool bGuestGo=false; // S3 Odd: GuestLeave came before it parked: it pulls away as soon as it stops
	TWeakObjectPtr<USceneComponent> Root;
	TArray<TWeakObjectPtr<USceneComponent>> Parts;
	TArray<TWeakObjectPtr<USpotLightComponent>> Heads;
	TArray<TWeakObjectPtr<UPointLightComponent>> Tails;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Lamps;
	TWeakObjectPtr<UNiagaraComponent> Exhaust;
	TSharedPtr<FS47AudioNode> Pan;
	FS47Play Road;
	FString LoopKey;
	bool bIdle=false;

	FS47MidnightTrafficCar(FS47MidnightTraffic& InOwner,int32 InId) : Owner(InOwner), Id(InId) { LoopKey=FString::Printf(TEXT("midnight:traffic-car-%d"),Id); }
	~FS47MidnightTrafficCar() { Remove(); }
	US47Main* M() const { return Owner.M; }
	bool Lit() const { return Tell!=ETell::NoLights; }
	bool Heard() const { return Tell!=ETell::NoEngine; }
	bool WrongWay() const { return Tell==ETell::WrongWay; }
	bool Moving() const { return State==EState::Arriving || State==EState::Leaving || State==EState::Passing; }
	bool InBay() const { return !bPassing && !bOnFoot && State!=EState::Queued && State!=EState::Done; }
	bool OnForecourt() const
	{
		if(State!=EState::Arriving && State!=EState::Leaving) return false;
		return Path.Enter>=0. && Along>=Path.Enter-.5 && Along<=Path.Exit+FMath::Max(Length,4.);
	}
	FString Name() const { return FString::Printf(TEXT("NM %s"),*PlateText); }

	bool Build()
	{
		if(!IsValid(M()) || !M()->Web) return false;
		const FModel& Spec=Models[Model];
		UStaticMesh* Mesh=Load<UStaticMesh>(Spec.Path);
		if(!Mesh) { UE_LOG(LogS47MidnightTraffic,Warning,TEXT("S47 Midnight: traffic: no mesh at %s"),Spec.Path); return false; }
		AS47Web* Web=M()->Web.Get();
		auto* R=NewObject<USceneComponent>(Web); R->SetupAttachment(Web->GetRootComponent()); R->SetMobility(EComponentMobility::Movable); R->RegisterComponent();
		Root=R; Parts.Add(R);
		Length=Spec.Length; Width=Spec.Width;
		// The body: one uniform scale to the car's length along its long side; Free cars have the nose on +X, Tripo ones on -Y.
		const FBox Box=Mesh->GetBoundingBox();
		const FVector Size=Box.GetSize();
		const bool bLongY=Size.Y>Size.X;
		const double Yaw=Spec.YawOverride<361. ? Spec.YawOverride : (bLongY ? (Spec.bTripo ? 90. : -90.) : (Spec.bTripo ? 180. : 0.));
		const double Scale=Length*100./FMath::Max(1.,bLongY ? Size.Y : Size.X);
		auto* Body=NewObject<UStaticMeshComponent>(Web); Body->SetupAttachment(R); Body->SetMobility(EComponentMobility::Movable);
		Body->SetStaticMesh(Mesh); Body->SetCollisionEnabled(ECollisionEnabled::NoCollision); Body->SetCastShadow(true);
		const FRotator Turn(0,Yaw,0);
		Body->SetRelativeScale3D(FVector(Scale));
		Body->SetRelativeRotation(Turn);
		Body->SetRelativeLocation(-Turn.RotateVector(FVector(Box.GetCenter().X,Box.GetCenter().Y,Box.Min.Z)*Scale));
		Body->RegisterComponent(); Parts.Add(Body);
		if(UStaticMesh* DoorMesh=Load<UStaticMesh>(DoorFor(Model))) // (missing: the body alone, as before)
		{
			auto* Door=NewObject<UStaticMeshComponent>(Web); Door->SetupAttachment(R); Door->SetMobility(EComponentMobility::Movable);
			Door->SetStaticMesh(DoorMesh); Door->SetCollisionEnabled(ECollisionEnabled::NoCollision); Door->SetCastShadow(true);
			Door->SetRelativeScale3D(Body->GetRelativeScale3D()); Door->SetRelativeRotation(Turn); Door->SetRelativeLocation(Body->GetRelativeLocation());
			Door->RegisterComponent(); Parts.Add(Door);
		}
		Width=FMath::Max(1.6,FMath::Min(2.6,(bLongY ? Size.X : Size.Y)*Scale/100.));
		const double HeadZ=FMath::Clamp(Size.Z*Scale*.36,55.,95.), HalfL=Length*50., HalfW=Width*50.;
		UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: traffic car %s, %s, %.2f x %.2f m, mesh long side %s"),*Name(),Spec.Label,Length,Width,bLongY ? TEXT("Y") : TEXT("X"));
		// The plate on the tail, readable from a step behind (the county file has the same letters).
		if(auto* PanelMesh=Load<UStaticMesh>(Cube))
		{
			auto* Panel=NewObject<UStaticMeshComponent>(Web); Panel->SetupAttachment(R); Panel->SetMobility(EComponentMobility::Movable);
			Panel->SetStaticMesh(PanelMesh); Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision); Panel->SetCastShadow(false);
			if(auto* Brass=Load<UMaterialInterface>(PlateMaterial)) Panel->SetMaterial(0,Brass);
			Panel->SetRelativeLocation(FVector(-HalfL-1.,0,48.)); Panel->SetRelativeScale3D(FVector(.012,.31,.155));
			Panel->RegisterComponent(); Parts.Add(Panel);
		}
		auto* Type=NewObject<UTextRenderComponent>(Web); Type->SetupAttachment(R); Type->SetMobility(EComponentMobility::Movable);
		Type->SetText(FText::FromString(PlateText)); Type->SetWorldSize(6.f); Type->SetTextRenderColor(FColor(26,22,18));
		Type->SetHorizontalAlignment(EHTA_Center); Type->SetVerticalAlignment(EVRTA_TextCenter);
		Type->SetCastShadow(false); Type->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Type->SetRelativeLocation(FVector(-HalfL-1.9,0,48.)); Type->SetRelativeRotation(FRotator(0,180,0));
		Type->RegisterComponent(); Parts.Add(Type);
		if(Heard())
		{
			Exhaust=FS47CalicheFx::EnsureCarExhaust(M(),R,FVector(-HalfL-4.,-HalfW*.48,22.));
			if(Exhaust.IsValid()) Parts.Add(Exhaust.Get());
		}
		if(!Lit()) return true; // the dark car: no lamps at all
		UMaterialInterface* Glow=Load<UMaterialInterface>(GlowMaterial);
		UStaticMesh* Ball=Load<UStaticMesh>(Sphere);
		auto Lamp=[&](const FVector& Where,double Diameter,const FLinearColor& Color)
		{
			if(!Glow || !Ball) return;
			auto* C=NewObject<UStaticMeshComponent>(Web); C->SetupAttachment(R); C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(Ball); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false);
			C->SetRelativeLocation(Where); C->SetRelativeScale3D(FVector(Diameter/100.));
			if(auto* Mid=UMaterialInstanceDynamic::Create(Glow,C))
			{
				Mid->SetVectorParameterValue(TEXT("Color"),Color); Mid->SetScalarParameterValue(TEXT("UseInstanceColor"),0.f);
				Mid->SetScalarParameterValue(TEXT("UseMap"),0.f); Mid->SetScalarParameterValue(TEXT("Untonemapped"),0.f);
				C->SetMaterial(0,Mid);
			}
			C->RegisterComponent(); Parts.Add(C); Lamps.Add(C);
		};
		for(const double Side:{-1.,1.})
		{
			// The deputy's headlamps (S47DeputyRound): warm, a little down, no volumetrics; shadows only near the windows.
			auto* Head=NewObject<USpotLightComponent>(Web); Head->SetupAttachment(R); Head->SetMobility(EComponentMobility::Movable);
			Head->SetRelativeLocation(FVector(HalfL+4.,Side*HalfW*.66,HeadZ)); Head->SetRelativeRotation(FRotator(-2.2,0,0));
			Head->SetLightColor(FLinearColor(1.f,.8f,.52f)); Head->SetInnerConeAngle(13.f); Head->SetOuterConeAngle(33.f);
			Head->SetAttenuationRadius(HeadReach); Head->SetIntensity(0.f); Head->SetCastShadows(false); Head->SetVolumetricScatteringIntensity(0.f);
			Head->ComponentTags.Add(S47LampLift::HeadTag);
			Head->RegisterComponent(); Parts.Add(Head); Heads.Add(Head);
			auto* Tail=NewObject<UPointLightComponent>(Web); Tail->SetupAttachment(R); Tail->SetMobility(EComponentMobility::Movable);
			Tail->SetRelativeLocation(FVector(-HalfL-12.,Side*HalfW*.7,HeadZ+4.)); Tail->SetLightColor(FLinearColor(1.f,.06f,.03f));
			Tail->SetAttenuationRadius(TailReach); Tail->SetIntensity(0.f); Tail->SetCastShadows(false); Tail->SetVolumetricScatteringIntensity(0.f);
			Tail->RegisterComponent(); Parts.Add(Tail); Tails.Add(Tail);
			Lamp(FVector(HalfL+1.,Side*HalfW*.66,HeadZ),15.,FLinearColor(9.f,7.4f,5.f));
			Lamp(FVector(-HalfL-1.,Side*HalfW*.7,HeadZ+4.),10.,FLinearColor(4.f,.15f,.08f));
		}
		Lights(false);
		// D320: every part carries the tag, so the station's marks (S2 GORE) never land on a car that may drive off with them.
		for(auto& P:Parts) if(USceneComponent* C=P.Get()) C->ComponentTags.AddUnique(S47MidnightTraffic::CarTag());
		return true;
	}
	void Lights(bool bOn)
	{
		bLightsOn=bOn && Lit();
		for(auto& H:Heads) if(auto* C=H.Get()) C->SetIntensity(bLightsOn ? HeadIntensity : 0.f);
		for(auto& T:Tails) if(auto* C=T.Get()) C->SetIntensity(bLightsOn ? TailIntensity : 0.f);
		for(auto& L:Lamps) if(auto* C=L.Get()) C->SetVisibility(bLightsOn);
		if(!bLightsOn) Shadows(false);
	}
	void Shadows(bool bOn)
	{
		if(bShadows==bOn) return;
		bShadows=bOn;
		for(auto& H:Heads) if(auto* C=H.Get()) C->SetCastShadows(bOn);
	}
	void Brakes(bool bOn)
	{
		if(!bLightsOn) return;
		for(auto& T:Tails) if(auto* C=T.Get()) C->SetIntensity(bOn ? TailIntensity*3.f : TailIntensity);
	}
	void Remove()
	{
		StopSound(.2f);
		Block(false);
		for(auto& P:Parts) if(P.IsValid()) P->DestroyComponent();
		Parts.Reset(); Heads.Reset(); Tails.Reset(); Lamps.Reset(); Exhaust.Reset(); Root.Reset();
	}
	void UpdateExhaust()
	{
		if(!Exhaust.IsValid() || !Root.IsValid()) return;
		const bool bRun=Heard() && (bIdle || Moving()) && !bPassing;
		const FVector BackDir=-Root->GetComponentRotation().Vector();
		const bool bLow=IsValid(M()) && S47FxPass::Tier(M())==S47FxPass::ETier::Low;
		FS47CalicheFx::DriveCarExhaust(Exhaust.Get(),bRun,BackDir,bLow);
	}
	// ---- sound: the fleet car's made sounds at the station, the deputy's engine on the road ----
	FVector SoundAt() const { return FVector(At.X,Y+.45,At.Y); }
	bool Sounds() const;
	void EnsurePan()
	{
		if(Pan.IsValid() || !Heard() || !IsValid(M()) || !M()->Audio || !M()->Audio->Ctx.IsValid()) return;
		Pan=M()->Audio->Spatial(SoundAt(),bPassing ? 9.f : 3.f);
	}
	void MovePan()
	{
		const TSharedPtr<FS47PannerNode> P=StaticCastSharedPtr<FS47PannerNode>(Pan);
		if(!P.IsValid() || !M()->Audio || !M()->Audio->Ctx.IsValid()) return;
		FS47AudioContext::FBatch Batch(*M()->Audio->Ctx);
		const FVector S=SoundAt();
		P->SetPosition(S.X,S.Y,S.Z);
	}
	void RoadEngine(bool bOn)
	{
		if(!bOn) { if(Road.Src) Road.Src->Stop(); Road=FS47Play(); return; }
		if(Road.IsValid() || !Heard()) return;
		EnsurePan();
		if(!Pan.IsValid()) return;
		FS47Sound S; S.Gain=.3f; S.Rate=.9f; S.bLoop=true; S.DestNode=Pan; S.Lp=1600.f;
		Road=M()->Audio->Sfx(TEXT("engineDrive"),S);
	}
	static bool Real(); // PLAY-1208 (s47.caliche.RealCarSounds)
	// PLAY-1208: one of the game's own recorded sounds (an Sfx key) from the car
	bool Key(const TCHAR* SfxKey,float Gain,float Rate=1.f)
	{
		if(!Sounds()) return false;
		EnsurePan();
		if(!Pan.IsValid()) return false;
		FS47Sound S; S.Gain=Gain; S.Rate=Rate; S.DestNode=Pan;
		return bool(M()->Audio->Sfx(SfxKey,S));
	}
	void Idle(bool bOn,float When=0.f)
	{
		if(!Sounds()) return;
		if(!bOn) { if(bIdle) M()->Audio->Stop(LoopKey,.45f); bIdle=false; UpdateExhaust(); return; }
		const FString Name=Real() ? FString(TEXT("engineIdle")) : M()->Audio->Recorded(TEXT("v8idle"));
		EnsurePan();
		if(Name.IsEmpty() || !Pan.IsValid() || bIdle) return;
		M()->Audio->LoopSfx(LoopKey,Name,FS47Sound{.Gain=.6f,.When=When,.DestNode=Pan});
		bIdle=true;
		UpdateExhaust();
	}
	bool Clip(const TCHAR* Prefix,float Gain)
	{
		if(!Sounds()) return false;
		const FString Name=M()->Audio->Recorded(Prefix);
		EnsurePan();
		if(Name.IsEmpty() || !Pan.IsValid()) return false;
		M()->Audio->Sfx(Name,FS47Sound{.Gain=Gain,.DestNode=Pan});
		return true;
	}
	void StopSound(float Fade)
	{
		RoadEngine(false);
		if(bIdle && IsValid(M()) && M()->Audio) M()->Audio->Stop(LoopKey,Fade);
		bIdle=false; Pan.Reset();
	}
	// ---- the walk block of a parked car ----
	void Block(bool bOn)
	{
		if(!IsValid(M()) || !M()->Web) return;
		auto& Walk=M()->Web->CollidersMutable(TEXT("road"));
		const FString Key=FString::Printf(TEXT("midnight:traffic-%d"),Id);
		Walk.RemoveAll([&](const FS47Rect& B){return B.Id==Key;});
		if(!bOn) return;
		const FVector2D Spot=BaySpot(Bay);
		const bool bAcross=Bay==EBay::Windows;
		// A hand's width inside the body, so the marks beside a pump lane (the oil spill, the pump handles) stay in reach.
		const double HalfLong=Length*.5-.1, HalfWide=Width*.5-.1;
		FS47Rect R; R.Id=Key;
		R.MinX=Spot.X-(bAcross ? HalfLong : HalfWide); R.MaxX=Spot.X+(bAcross ? HalfLong : HalfWide);
		R.MinZ=Spot.Y-(bAcross ? HalfWide : HalfLong); R.MaxZ=Spot.Y+(bAcross ? HalfWide : HalfLong);
		Walk.Add(R);
	}
	// ---- the car where it is ----
	void Place()
	{
		bool bBack=false; double AllowHere=0.;
		At=Path.Pos(Along,Facing,bBack,AllowHere);
		AS47Walker* Walker=M()->Player.Get();
		if(!Walker) return;
		Y=Walker->GroundAt(At.X,At.Y,Y+1.2);
		const double Reach=Length*.3;
		const double Front=Walker->GroundAt(At.X+Facing.X*Reach,At.Y+Facing.Y*Reach,Y+1.2), Back=Walker->GroundAt(At.X-Facing.X*Reach,At.Y-Facing.Y*Reach,Y+1.2);
		const double Pitch=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Front-Back,2.*Reach)),-8.,8.);
		const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Facing.Y,Facing.X));
		if(auto* R=Root.Get()) R->SetWorldLocationAndRotation(S47Three::ToUE(At.X,Y,At.Y),FRotator(Pitch,Yaw,0));
		MovePan();
		UpdateExhaust();
	}
	// Do the beams fall through the shop's windows from here?
	bool BeamsInShop() const
	{
		if(!Root.IsValid()) return false;
		const FVector2D Lens=At+Facing*(Length*.5);
		for(const double Spread:{-13.,0.,13.})
		{
			const FVector2D D=Facing.GetRotated(Spread);
			if(D.X>-.05) continue;
			const double T=(WindowX-Lens.X)/D.X, Z=Lens.Y+T*D.Y;
			if(T>0. && T<SweepReach && Z>=WindowZ0 && Z<=WindowZ1) return true;
		}
		return false;
	}
	// The clerk standing where the car is going: it stops, then honks.
	bool ClerkInTheWay(const FVector2D& Clerk) const
	{
		bool bBack=false; double AllowHere=0.; FVector2D Face;
		Path.Pos(Along,Face,bBack,AllowHere);
		const FVector2D Way=bBack ? -Face : Face;
		const FVector2D R=Clerk-At;
		const double Ahead=FVector2D::DotProduct(R,Way), Side=FMath::Abs(FVector2D::CrossProduct(Way,R));
		// Review 8 Dec: never further than the car still has to go (plus a step), so someone standing in front of a bay (a copy
		// watcher by the till window, the clerk by the shop front) does not keep a car from pulling into it.
		const double Reach=Length*.5+FMath::Min(2.2,FMath::Max(0.,Path.Length()-Along)+.6);
		return Ahead>0. && Ahead<Reach && Side<Width*.5+.35;
	}
	// Review 8 Dec: someone is inside this car's parked footprint (with a step round it).
	bool InFootprint(const FVector2D& P) const
	{
		const FVector2D Spot=BaySpot(Bay), Face=Bay==EBay::Windows ? FVector2D(-1,0) : FVector2D(0,1);
		const FVector2D R=P-Spot;
		return FMath::Abs(FVector2D::DotProduct(R,Face))<Length*.5+.5 && FMath::Abs(FVector2D::CrossProduct(Face,R))<Width*.5+.5;
	}
	void Horn()
	{
		if(Speed>.05 || !Heard()) return;
		const int32 Due=S47MidnightTraffic::BlockedHorn(Blocked,Horns);
		if(Due==0) return;
		++Horns;
		Clip(Due==2 ? TEXT("carhornlong") : TEXT("carhorntap"),Due==2 ? .95f : .8f);
		UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: traffic car %s honks (%s), the clerk is in its way"),*Name(),Due==2 ? TEXT("long") : TEXT("tap"));
		if(Due==2 && Owner.Say) Owner.Say(TEXT("A driver on the forecourt leans on the horn. Someone is standing in the way."));
	}
	// Drives along its path; true when it has come to the end.
	bool Drive(double Dt,const FS47MidnightTraffic::FFrame& Frame,bool bForecourtTaken)
	{
		bool bBack=false; double AllowHere=0.; FVector2D Face;
		Path.Pos(Along,Face,bBack,AllowHere);
		double Target=FMath::Max(AllowHere,Creep); // never stall short of a stop point or a change of direction
		// Wait off the forecourt while another car (or the fleet car) moves on it.
		if(bForecourtTaken && Path.Enter>=0. && Along<Path.Enter) Target=FMath::Min(Target,FMath::Sqrt(FMath::Max(0.,2.*Brake*(Path.Enter-.6-Along))));
		if(Frame.bFleetMoving && Path.Enter>=0. && Along<Path.Enter) Target=FMath::Min(Target,FMath::Sqrt(FMath::Max(0.,2.*Brake*(Path.Enter-.6-Along))));
		bClerkBlocks=!bPassing && ClerkInTheWay(Frame.Clerk);
		bool bBlocked=bClerkBlocks || (!bPassing && Frame.bWalker && ClerkInTheWay(Frame.Walker));
		for(const FVector2D& Other:Frame.Others) bBlocked|=!bPassing && ClerkInTheWay(Other);
		if(bBlocked) { Target=0.; Blocked+=Dt; Horn(); } else { Blocked=0.; Horns=0; }
		const double Was=Speed;
		Speed=Speed<Target ? FMath::Min(Target,Speed+Accel*Dt) : FMath::Max(Target,Speed-(bBlocked ? 12. : HardBrake)*Dt);
		Brakes(Speed<Was-.01 || (Speed<.05 && !bPassing));
		Along=FMath::Min(Path.Length(),Along+Speed*Dt);
		Place();
		// The driveway bell: each axle over the hose in a pump lane, on the way in.
		if(State==EState::Arriving && Bay!=EBay::Windows && !WrongWay() && FMath::Abs(At.X-BaySpot(Bay).X)<.3)
		{
			const int32 Now=S47MidnightTraffic::AxlesOverHose(At.Y,ParkZ,Length*.28);
			for(;AxlesRung<Now;++AxlesRung) Owner.HoseBell(*this);
		}
		if(Along<Path.Length()-.005) return false;
		Speed=0.;
		return true;
	}
};

// FS47MidnightTraffic needs the station's "sounds on" switch without the station's header: read the cvar by name, as the tests do.
static bool CalicheSoundsOn()
{
	static IConsoleVariable* const Sounds=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.caliche.Sounds"));
	return !Sounds || Sounds->GetInt()!=0;
}
bool FS47MidnightTrafficCar::Real() { return CVarCalicheRealCarSounds.GetValueOnGameThread()!=0; }
bool FS47MidnightTrafficCar::Sounds() const { return Heard() && CalicheSoundsOn() && IsValid(M()) && M()->Audio && M()->Audio->Ctx.IsValid(); }

// ---------------------------------------------------------------------------------------------------------------------------------
namespace
{
	using S47MidnightTraffic::EBay;
	using S47MidnightTraffic::ETell;
	using ECarState=FS47MidnightTrafficCar::EState;
	const TCHAR* const SweepLines[]={
		TEXT("Headlights swing across the shelves. A car is turning in."),
		TEXT("Beams slide over the aisles and off the back wall. Someone pulls in."),
		TEXT("Light washes through the windows, then the tires on the apron.")
	};
	ERoute InRoute(EBay Bay,bool bWrongWay)
	{
		if(Bay==EBay::Pump1) return bWrongWay ? ERoute::In1Wrong : ERoute::In1;
		return Bay==EBay::Pump2 ? ERoute::In2 : ERoute::InWindows;
	}
	ERoute OutRoute(EBay Bay) { return Bay==EBay::Pump1 ? ERoute::Out1 : Bay==EBay::Pump2 ? ERoute::Out2 : ERoute::OutWindows; }
	double Roll(int32 Seed,int32 Night,uint32 Salt) { return double(HashCombineFast(GetTypeHash(Seed^int32(Salt)),GetTypeHash(Night))%10007u)/10007.; }
}

FS47MidnightTraffic::FS47MidnightTraffic(US47Main* Main,const FPlaces& InPlaces,TFunction<void(const FString&)> InSay)
	: M(Main), Places(InPlaces), Say(MoveTemp(InSay)) {}
FS47MidnightTraffic::~FS47MidnightTraffic() { Stop(); }

void FS47MidnightTraffic::Stop()
{
	for(auto& Car:Cars) if(Car) Car->Remove();
	Cars.Reset();
	Next.Reset();
	Current=Handed=INDEX_NONE;
	PendingSay.Reset();
}

FS47MidnightTrafficCar* FS47MidnightTraffic::Find(int32 Id) const
{
	for(const auto& Car:Cars) if(Car && Car->Id==Id) return Car.Get();
	return nullptr;
}
int32 FS47MidnightTraffic::Moving() const
{
	int32 N=0;
	for(const auto& Car:Cars) N+=Car && Car->Moving();
	return N;
}
bool FS47MidnightTraffic::ForecourtTaken(int32 Except) const
{
	if(Last.bFleetMoving) return true;
	for(const auto& Car:Cars) if(Car && Car->Id!=Except && Car->OnForecourt()) return true;
	return false;
}
bool FS47MidnightTraffic::BayFree(EBay Bay,int32 Except) const
{
	for(const auto& Car:Cars)
	{
		if(!Car || Car->Id==Except || !Car->InBay() || Car->Bay!=Bay) continue;
		// A car pulling away frees its bay once it is a length and a bit out.
		if(Car->State==ECarState::Leaving && Car->Along>Car->Length+3.) continue;
		return false;
	}
	return true;
}
bool FS47MidnightTraffic::BayAllowed(EBay Bay,int32 FleetPump) const
{
	// Tonight's fleet visit keeps its own lane until it is over (it is scripted and never waits for anyone).
	const int32 Lane=Bay==EBay::Pump1 ? 1 : Bay==EBay::Pump2 ? 2 : 0;
	if(Lane==0) return true;
	if(Last.FleetPump==Lane) return false;
	return !(FleetPump==Lane && !Last.bFleetGone);
}

void FS47MidnightTraffic::Expect(int32 Account,bool bCopy,int32 Seed,int32 Night,int32 Slot,int32 FleetPump)
{
	FExpected E; E.Account=Account; E.bCopy=bCopy; E.Seed=Seed; E.Night=Night; E.Slot=Slot; E.FleetPump=FleetPump;
	Next=E;
	GuestFleetPump=FleetPump; // S3 Odd
	if(PassAt[0]<0. && Passes==0 && S47MidnightTraffic::On())
	{
		// One or two cars only pass by tonight.
		PassSeed=Seed; PassNight=Night;
		PassAt[0]=Clock+25.+30.*Roll(Seed,Night,0x9a55u);
		PassAt[1]=Roll(Seed,Night,0x9a56u)>.35 ? PassAt[0]+70.+50.*Roll(Seed,Night,0x9a57u) : -1.;
	}
}

bool FS47MidnightTraffic::Hold()
{
	if(!Next.IsSet()) return false;
	const FExpected E=*Next;
	Next.Reset();
	if(!S47MidnightTraffic::On() || !IsValid(M) || !M->Web || !M->Player || Last.bHunt || E.Account<0 || E.Account>=S47MidnightLocals40::Count) return false; // LOCALS40: all forty drive
	ETell Tell=E.bCopy ? S47MidnightTraffic::TellFor(E.Seed,E.Night,CopiesTonight++) : ETell::None;
	if(Tell!=ETell::None && S47MidnightTraffic::CleanNight(E.Night,S47MidnightTraffic::CleanFirstNightOn())) // PLAY-1208: night 1 is clean
	{
		UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: traffic: night %d is clean, the copy's car shows no tell (would be %s)"),E.Night,S47MidnightTraffic::TellName(Tell));
		Tell=ETell::None;
	}
	const int32 Own=ModelFor(E.Account); // LOCALS40: a new local's car from the same set
	int32 Model=Own;
	FString PlateText=S47MidnightTraffic::Plate(E.Account);
	if(Tell==ETell::WrongCar)
	{
		// Another account's car that fits anywhere (never the truck), and not one that looks like the file's.
		for(int32 Step=1;Step<S47MidnightTraffic::AccountCount;++Step)
		{
			const int32 Other=(Own+Step+int32(Roll(E.Seed,E.Night*7+E.Slot,0x3ca7u)*5.))%S47MidnightTraffic::AccountCount;
			if(Other!=Own && Models[Other].Length<=WindowBayMaxLength && FCString::Strcmp(Models[Other].Label,Models[Own].Label)!=0) { Model=Other; break; }
		}
	}
	if(Tell==ETell::WrongPlate) PlateText=S47MidnightTraffic::WrongPlate(E.Account);
	if(!Exists(Models[Model].Path))
	{
		++Count.OnFoot;
		UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: traffic: no car mesh for account %d, the customer walks up from the road"),E.Account);
		return false;
	}
	const double CarLength=Models[Model].Length;
	auto Choose=[&](bool bWrongWay)->TOptional<EBay>
	{
		TArray<EBay> Order;
		if(bWrongWay) Order={EBay::Pump1};
		else
		{
			const double R=Roll(E.Seed,E.Night*16+E.Slot,0x6a7au);
			Order=R<.45 ? TArray<EBay>{EBay::Windows,EBay::Pump2,EBay::Pump1} : R<.75 ? TArray<EBay>{EBay::Pump2,EBay::Windows,EBay::Pump1} : TArray<EBay>{EBay::Pump1,EBay::Windows,EBay::Pump2};
		}
		for(const EBay Bay:Order)
		{
			// Review 8 Dec: the day driver's sedan appears in the road-side lane at closing (CallMorningRide) while the night's last
			// customer may still be walking back to their car: that car never parks at pump 1 (the truck, which fits nowhere else,
			// then comes up from the road on foot).
			if(Bay==EBay::Pump1 && E.Slot>=FS47MidnightCounter::CustomersPerShift-1) continue;
			if(CarLength>LongCar && Bay!=EBay::Pump1) continue;
			if(Bay==EBay::Windows && CarLength>WindowBayMaxLength) continue;
			if(BayAllowed(Bay,E.FleetPump) && BayFree(Bay)) return Bay;
		}
		return {};
	};
	TOptional<EBay> Bay=Choose(Tell==ETell::WrongWay);
	if(!Bay && Tell==ETell::WrongWay) { Tell=ETell::NoLights; Bay=Choose(false); }
	if(!Bay)
	{
		++Count.OnFoot; ++Count.LotFull;
		UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: traffic: no free bay for account %d, the customer walks up from the road"),E.Account);
		return false;
	}
	auto Car=MakeUnique<FS47MidnightTrafficCar>(*this,++Serial);
	Car->Account=E.Account; Car->bCopy=E.bCopy; Car->Tell=Tell; Car->Model=Model; Car->PlateText=PlateText; Car->Bay=*Bay;
	Car->Length=CarLength; Car->Width=Models[Model].Width;
	Car->Path=Route(InRoute(*Bay,Tell==ETell::WrongWay));
	UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: traffic: account %d comes by car, %s NM %s to %s, %s, tell %s"),
		E.Account,Models[Model].Label,*PlateText,S47MidnightTraffic::BayName(*Bay),E.bCopy ? TEXT("copy") : TEXT("local"),S47MidnightTraffic::TellName(Tell));
	Cars.Add(MoveTemp(Car));
	return true;
}

bool FS47MidnightTraffic::TakeDriver(FVector2D& Door)
{
	for(const auto& Car:Cars)
	{
		if(!Car || Car->State!=ECarState::Parked || Car->bNoDriver || Car->bGuest || Car->Clock<DriverOutAfter) continue; // S3 Odd: not a guest's
		Car->State=ECarState::DriverOut;
		Handed=Car->Id;
		Door=Car->bOnFoot ? Places.Pavement : DoorWalk(Car->Bay,Car->WrongWay(),Car->Width,Places.Pavement)[0];
		if(!Car->bOnFoot && FS47MidnightTrafficCar::Real()) Car->Key(TEXT("doorClose"),.7f,.82f); // PLAY-1208: the driver's door shuts
		UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: the driver gets out of %s at %s"),*Car->Name(),S47MidnightTraffic::BayName(Car->Bay));
		return true;
	}
	return false;
}
TArray<FVector2D> FS47MidnightTraffic::WalkIn() const
{
	const FS47MidnightTrafficCar* Car=Find(Handed);
	if(!Car || Car->bOnFoot) return {};
	TArray<FVector2D> Way=DoorWalk(Car->Bay,Car->WrongWay(),Car->Width,Places.Pavement);
	Way.RemoveAt(0);
	return Way;
}
void FS47MidnightTraffic::DriverPlaced()
{
	if(FS47MidnightTrafficCar* Car=Find(Handed))
	{
		if(Car->bOnFoot) { Car->State=ECarState::Done; Current=INDEX_NONE; }
		else { Car->State=ECarState::Waiting; Current=Car->Id; }
	}
	Handed=INDEX_NONE;
}
TArray<FVector2D> FS47MidnightTraffic::WalkBack() const
{
	const FS47MidnightTrafficCar* Car=Find(Current);
	if(!Car || Car->bCopy || Car->State!=ECarState::Waiting) return {};
	TArray<FVector2D> Way=DoorWalk(Car->Bay,Car->WrongWay(),Car->Width,Places.Pavement);
	Way.Pop(); // the pavement: the station's own way out ends there
	Algo::Reverse(Way);
	return Way;
}
void FS47MidnightTraffic::DriverLeft()
{
	FS47MidnightTrafficCar* Car=Find(Current);
	Current=INDEX_NONE;
	if(!Car || Car->State!=ECarState::Waiting) return;
	if(!Car->bCopy)
	{
		Car->State=ECarState::Starting; Car->Clock=0.; Car->bTold=false;
		if(FS47MidnightTrafficCar::Real()) Car->Key(TEXT("doorClose"),.7f,.82f); // PLAY-1208
		UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: the driver is back in %s"),*Car->Name());
		return;
	}
	Car->State=ECarState::Standing; ++Count.LeftStanding;
	UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: car %s left standing at %s, its driver walked off without it"),*Car->Name(),S47MidnightTraffic::BayName(Car->Bay));
}
void FS47MidnightTraffic::DriverGone()
{
	FS47MidnightTrafficCar* Car=Find(Current);
	Current=INDEX_NONE;
	if(!Car || Car->State!=ECarState::Waiting) return;
	Car->State=ECarState::Standing; ++Count.LeftStanding;
	UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: car %s left standing at %s, its driver will not be back"),*Car->Name(),S47MidnightTraffic::BayName(Car->Bay));
}

void FS47MidnightTraffic::HuntBegins()
{
	// D320: a customer still on the road when the hunt starts never reaches the shop (the hunt's own figures come in, S1's door
	// entry on foot as written). A car not yet out on the road is gone; one driving in parks and stays dark with nobody getting out.
	Next.Reset();
	for(const auto& Car:Cars)
	{
		if(!Car || Car->bPassing || Car->bGuest || Car->Id==Current || Car->Id==Handed) continue; // S3 Odd: a guest's car is the guest's
		if(Car->State==ECarState::Queued) { Car->Remove(); Car->State=ECarState::Done; continue; }
		if(Car->State!=ECarState::Arriving && Car->State!=ECarState::Parked) continue;
		if(!Car->bNoDriver)
			UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: traffic: the hunt begins, nobody gets out of %s"),*Car->Name());
		Car->bNoDriver=true;
	}
	Prune();
}

void FS47MidnightTraffic::HoseBell(const FS47MidnightTrafficCar& Car) const
{
	if(!CalicheSoundsOn() || !IsValid(M) || !M->Audio) return;
	const FString Name=M->Audio->Recorded(TEXT("hosebell"));
	if(Name.IsEmpty()) return;
	M->Audio->Sfx(Name,FS47Sound{.Gain=.6f,.Rate=FMath::FRandRange(.99f,1.01f),.At=Places.HoseBell});
	UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: driveway bell, traffic car %s, %s"),*Car.Name(),S47MidnightTraffic::BayName(Car.Bay));
}

void FS47MidnightTraffic::StartPass()
{
	const int32 Pick=PassNight>=13 && Passes==0 ? MotorhomeModel : int32(Roll(PassSeed,PassNight*5+Passes,0x7a55u)*UE_ARRAY_COUNT(Models))%UE_ARRAY_COUNT(Models);
	if(!Exists(Models[Pick].Path)) return;
	auto Car=MakeUnique<FS47MidnightTrafficCar>(*this,++Serial);
	Car->bPassing=true; Car->Model=Pick; Car->Account=INDEX_NONE; Car->Length=Models[Pick].Length; Car->Width=Models[Pick].Width;
	// LOCALS40 review: digits that never read 47 (the old swap of 47 for 74 could leave 447 as 474).
	Car->PlateText=FString::Printf(TEXT("%c%c%c %s"),TCHAR('A'+Serial%26),TCHAR('K'+Serial%13),TCHAR('B'+Serial%19),*SafeDigits(uint32(Serial)*137u));
	Car->Path=Route(ERoute::Pass);
	if(!Car->Build()) return;
	Car->State=ECarState::Passing; Car->Speed=15.;
	Car->Place(); Car->Lights(true); Car->RoadEngine(true);
	++Passes;
	UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: a car passes on the highway without slowing, %s"),Models[Pick].Label);
	Cars.Add(MoveTemp(Car));
}

void FS47MidnightTraffic::Step(double Dt,const FFrame& Frame)
{
	Last=Frame;
	Clock+=Dt;
	if(!PendingSay.IsEmpty() && (SayIn-=Dt)<=0.) { if(Say) Say(PendingSay); PendingSay.Reset(); }
	if(Cars.IsEmpty() && PassAt[0]<0. && PassAt[1]<0.) return;
	if(!IsValid(M) || !M->Web || !M->Player) return;
	int32 InMotion=Moving();
	for(int32 K=0;K<2;++K)
		if(PassAt[K]>=0. && Clock>=PassAt[K] && InMotion==0 && !Cars.ContainsByPredicate([](const TUniquePtr<FS47MidnightTrafficCar>& C){return C && C->State==ECarState::Queued;}))
		{
			PassAt[K]=-1.;
			StartPass(); InMotion=Moving();
		}
	int32 Shadowing=0;
	for(const auto& Each:Cars) if(Each && Each->bShadows && Each->State!=ECarState::Arriving) Each->Shadows(false);
	for(int32 I=0;I<Cars.Num();++I)
	{
		FS47MidnightTrafficCar& Car=*Cars[I];
		switch(Car.State)
		{
		case ECarState::Queued:
		{
			if((Car.Clock+=Dt)>Watchdog && Car.bGuest) { Car.State=ECarState::Done; break; } // S3 Odd: a guest never walks up
			if(Car.Clock>Watchdog)
			{
				Car.State=ECarState::Parked; Car.Clock=DriverOutAfter; Car.bOnFoot=true; ++Count.OnFoot;
				UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: traffic: %s never got on the road, the customer walks up"),*Car.Name());
				break;
			}
			const bool bPassing=Cars.ContainsByPredicate([](const TUniquePtr<FS47MidnightTrafficCar>& C){return C && C->bPassing && C->State==ECarState::Passing;});
			if(InMotion>=MaxMoving || (Car.WrongWay() && bPassing)) break;
			if(!Car.Build())
			{
				// No body after all: the driver comes up from the road on foot, as before (S3 Odd: a guest does not come at all).
				if(Car.bGuest) { Car.Remove(); Car.State=ECarState::Done; break; }
				Car.Remove(); Car.State=ECarState::Parked; Car.Clock=DriverOutAfter; Car.bOnFoot=true; ++Count.OnFoot;
				break;
			}
			Car.State=ECarState::Arriving; Car.Speed=RoadSpeed*.85; Car.Along=0.; Car.Y=4.7; Car.Clock=0.;
			Car.Place(); Car.Lights(true); Car.RoadEngine(true);
			++InMotion;
			UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: %s on the road, %s"),Car.Lit() ? TEXT("headlights far down") : TEXT("a dark shape far down"),*Car.Name());
			break;
		}
		case ECarState::Arriving:
		{
			bool bDone=Car.Drive(Dt,Frame,ForecourtTaken(Car.Id));
			// Review 8 Dec: the clerk standing in the car's way (or in its bay) holds it, horn and all, as the fleet car is held; the car
			// is never put down on top of them. Anyone else in the way, or a car that cannot get on, is put in its bay after the watchdog.
			const bool bClerkInBay=Car.InFootprint(Frame.Clerk) || (Frame.bWalker && Car.InFootprint(Frame.Walker));
			if((Car.Clock+=Dt)>Watchdog && !bDone && !Car.bClerkBlocks && !bClerkInBay)
			{
				Car.Along=Car.Path.Length(); Car.Speed=0.; Car.Place(); bDone=true;
				UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: traffic: %s held up too long, put in its bay"),*Car.Name());
			}
			const double Left=Car.Path.Length()-Car.Along;
			if(!Car.bTold && Left<15.)
			{
				// Off the road and onto the forecourt: the fleet car's in-take, then its idle (the road engine if they are not staged).
				Car.bTold=true;
				if(!FS47MidnightTrafficCar::Real() && Car.Clip(TEXT("v8in"),.8f)) { Car.RoadEngine(false); Car.Idle(true,4.3f); }
			}
			// PLAY-1208 (s47.caliche.RealCarSounds): the recorded engine drives in and drops to its idle as the car slows to its bay
			if(FS47MidnightTrafficCar::Real() && Car.bTold && Left<5. && Car.Road.IsValid()) { Car.RoadEngine(false); Car.Idle(true); }
			// The moment the clerk learns to read: the beams cross the shop. A dark car crosses the same spot with nothing.
			const bool bAcross=Car.BeamsInShop();
			if(bAcross && !Car.bSwept && Car.Lit())
			{
				Car.bSwept=true; ++Count.Sweeps;
				UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: headlights sweep the shop windows, car %s turning in to %s"),*Car.Name(),S47MidnightTraffic::BayName(Car.Bay));
				if(Say) Say(SweepLines[(SweepSays++)%UE_ARRAY_COUNT(SweepLines)]);
			}
			if(bAcross && !Car.bDarkSaid && !Car.Lit())
			{
				Car.bDarkSaid=true; ++Count.DarkArrivals;
				UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: dark car rolls in, no headlights, car %s to %s"),*Car.Name(),S47MidnightTraffic::BayName(Car.Bay));
				if(Say) Say(TEXT("Tires crunch on the apron. No headlights came with them."));
			}
			// Review 8 Dec: one car's pair of beams throws shadows at a time (two cars may move at once: four shadowed spots was the most).
			const bool bWantShadows=Car.bLightsOn && bAcross && FVector2D::Distance(Car.At,FVector2D(WindowX,(WindowZ0+WindowZ1)*.5))<ShadowNear;
			Car.Shadows(bWantShadows && Shadowing==0);
			Shadowing+=Car.bShadows ? 1 : 0;
			if(!bDone) break;
			Car.State=ECarState::Parked; Car.Clock=0.; Car.Speed=0.; Car.Shadows(false);
			Car.Block(true); ++Count.Parked;
			if(Car.bGuest && Car.bGuestGo) { Car.State=ECarState::Starting; Car.bTold=false; } // S3 Odd: sent off while still driving in
			UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: car %s parked %s (account %d, %s, tell %s)"),*Car.Name(),S47MidnightTraffic::BayName(Car.Bay),Car.Account,
				Car.bCopy ? TEXT("copy") : TEXT("local"),S47MidnightTraffic::TellName(Car.Tell));
			if(!Car.Heard() && Say) Say(FString::Printf(TEXT("A car stands at %s. You never heard it come in."),S47MidnightTraffic::BayName(Car.Bay)));
			if(Car.WrongWay() && Say) Say(TEXT("A car noses up to pump 1 from the wrong end of the lane and stops there."));
			break;
		}
		case ECarState::Parked:
			Car.Clock+=Dt;
			if(Car.Clock>=ParkedIdle && (Car.bIdle || Car.Road.IsValid() || Car.bLightsOn))
			{
				if(FS47MidnightTrafficCar::Real() && (Car.bIdle || Car.Road.IsValid())) Car.Key(TEXT("engineOff"),.55f); // PLAY-1208
				Car.Idle(false); Car.RoadEngine(false); Car.Lights(false); Car.Brakes(false);
				UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: engine off, lights off, %s"),*Car.Name());
			}
			break;
		case ECarState::Starting:
			Car.Clock+=Dt;
			if(Car.Clock>=StartDelay && !Car.bTold && FS47MidnightTrafficCar::Real()) // PLAY-1208: the recorded start, then its idle
			{
				Car.bTold=true; Car.Lights(true);
				if(Car.Key(TEXT("engineStart"),.6f)) Car.Idle(true,1.1f); else Car.RoadEngine(true);
			}
			if(Car.Clock>=StartDelay && !Car.bTold) { Car.bTold=true; Car.Lights(true); Car.Idle(true); if(!Car.bIdle) Car.RoadEngine(true); }
			if(Car.Clock<StartDelay+PullAway || ForecourtTaken(Car.Id) || InMotion>=MaxMoving) break;
			Car.Path=Route(OutRoute(Car.Bay)); Car.Along=0.; Car.Speed=0.; Car.State=ECarState::Leaving; Car.bTold=false;
			Car.Block(false); Car.Lights(true);
			if(FS47MidnightTrafficCar::Real()) { Car.Idle(false); Car.RoadEngine(true); } // PLAY-1208: straight onto the recorded drive
			else if(!Car.Clip(TEXT("v8out"),.85f)) Car.RoadEngine(true);
			++InMotion;
			UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: %s pulls away from %s"),*Car.Name(),S47MidnightTraffic::BayName(Car.Bay));
			break;
		case ECarState::Leaving:
		{
			const bool bDone=Car.Drive(Dt,Frame,false);
			if(!Car.bTold && Car.Along>12.) { Car.bTold=true; Car.Idle(false); Car.RoadEngine(true); }
			if(bDone || Car.Along>=Car.Path.Length()-.01)
			{
				Car.State=ECarState::Done; ++Count.DroveOff;
				UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: tail lights gone down the road, %s"),*Car.Name());
			}
			break;
		}
		case ECarState::Passing:
			Car.Drive(Dt,Frame,false);
			if(Car.Along>=Car.Path.Length()-.01) { Car.State=ECarState::Done; ++Count.Passed; }
			break;
		case ECarState::DriverOut:
		case ECarState::Waiting:
		case ECarState::Standing:
		case ECarState::Done:
			break;
		}
		// D321 (S6 Glimpses): a lit car out on the road, well before the forecourt, lights the road ahead once.
		if(OnHeadlights && !Car.bBeamOffered && Car.bLightsOn && (Car.State==ECarState::Arriving || Car.State==ECarState::Passing)
			&& Car.Along>10. && (Car.Path.Enter<0. || Car.Along<Car.Path.Enter-40.))
		{
			Car.bBeamOffered=true;
			OnHeadlights(Car.At,Car.Facing);
		}
	}
	Prune();
}

void FS47MidnightTraffic::Prune()
{
	for(int32 I=Cars.Num()-1;I>=0;--I)
		if(Cars[I] && Cars[I]->State==ECarState::Done && Cars[I]->Id!=Current && Cars[I]->Id!=Handed) { Cars[I]->Remove(); Cars.RemoveAt(I); }
}

void FS47MidnightTraffic::Morning()
{
	// Review 8 Dec: the day driver's sedan is put in the road-side lane at once (z 2052 to 2057). A local's car still there (held by
	// the clerk standing in its way, or waiting for the forecourt) or still pulling out of it is gone down the road by then; the
	// last customer never parks there (Hold), so no driver is still walking back to it.
	for(const auto& Car:Cars)
	{
		// S3 Odd (review 8 Dec): a guest's car (the pink convertible) is gone by morning wherever it stands: never under the day
		// driver's sedan, never asked about.
		if(Car && Car->bGuest && Car->State!=ECarState::Done)
		{
			Car->Remove(); Car->State=ECarState::Done;
			UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: morning, the guest's %s already gone"),*Car->Name());
			continue;
		}
		if(!Car || Car->bPassing || Car->bCopy || Car->Bay!=EBay::Pump1 || Car->Id==Current || Car->Id==Handed) continue;
		const bool bInLane=Car->State==ECarState::Starting || (Car->State==ECarState::Leaving && Car->Along<20.);
		if(!bInLane) continue;
		Car->Remove(); Car->State=ECarState::Done; ++Count.DroveOff;
		UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: morning, %s already gone from pump 1 for the day driver"),*Car->Name());
	}
	TArray<FS47MidnightTrafficCar*> Left;
	for(const auto& Car:Cars)
		if(Car && !Car->bPassing && Car->Root.IsValid() && (Car->State==ECarState::Standing || (Car->State==ECarState::Parked && Car->bNoDriver) // D320
			|| ((Car->State==ECarState::Waiting || Car->State==ECarState::DriverOut) && (Car->bCopy || Car->Id!=Current)))) // a local still walking back is not left
			Left.Add(Car.Get());
	if(Left.IsEmpty()) return;
	// PLAY-1208 (s47.caliche.TowFee, review): the fee is for a copy's car left standing at close, not a local's still about
	Towed=0;
	for(const FS47MidnightTrafficCar* Car:Left) Towed+=Car->bCopy ? 1 : 0;
	bool bTow=false;
	for(FS47MidnightTrafficCar* Car:Left)
	{
		const TCHAR* Label=Models[Car->Model].Label;
		Notes.Add(FString::Printf(TEXT("Audit note: an empty %s, NM %s, stood at %s all night. No driver came back for it."),Label,*Car->PlateText,S47MidnightTraffic::BayName(Car->Bay)));
		UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: morning, car %s left standing at %s, the day driver asks (audit note)"),*Car->Name(),S47MidnightTraffic::BayName(Car->Bay));
		if(Car->Bay==EBay::Pump1)
		{
			// The day driver parks in the road-side lane (CallMorningRide): this one goes on the wrecker's hook.
			bTow=true; Car->Remove(); Car->State=ECarState::Done;
			UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: morning, car %s towed off pump 1"),*Car->Name());
		}
	}
	const FS47MidnightTrafficCar& First=*Left[0];
	PendingSay=FString::Printf(TEXT("The day driver nods at the forecourt: \"Whose %s is that at %s? Hood's stone cold and the keys are in it.\""),
		Models[First.Model].Label,S47MidnightTraffic::BayName(First.Bay));
	if(Left.Num()>1) PendingSay+=FString::Printf(TEXT(" \"And %s more nobody came back for.\""),Left.Num()==2 ? TEXT("one") : TEXT("a couple"));
	if(bTow) PendingSay+=TEXT(" \"I'll have the wrecker pull it off the road-side pump.\"");
	if(TowCents()>0) // PLAY-1208
	{
		PendingSay+=FString::Printf(TEXT(" \"The wrecker hauls %s. The county takes $%d.%02d from your till.\""),Towed==1 ? TEXT("it") : TEXT("them"),TowCents()/100,TowCents()%100);
		// the amount is on the closing sheet's own row (S47MidnightShift.cpp); the note names the cars only
		Notes.Add(FString::Printf(TEXT("Towed: %d abandoned %s, wrecker called by the day driver."),Towed,Towed==1 ? TEXT("car") : TEXT("cars")));
		UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: morning, tow fee %d cents for %d cars left standing"),TowCents(),Towed);
	}
	SayIn=4.;
	Prune();
}
bool FS47MidnightTraffic::InLane(double LaneX,double Z0,double Z1) const
{
	// The fleet car (about 1.9 m wide) in its lane from Z0 to Z1 against each moving traffic car's body where it is now. Parked cars
	// are left out: every bay clears both lanes by design (the window bay's tail by a few centimetres), and a parked car never moves
	// out of the fleet's way, so counting one would hold the fleet car for good.
	const FBox2 Lane=RectBox(LaneX-1.,LaneX+1.,FMath::Min(Z0,Z1),FMath::Max(Z0,Z1));
	for(const auto& Car:Cars)
	{
		if(!Car || Car->bPassing || !Car->Root.IsValid() || (Car->State!=ECarState::Arriving && Car->State!=ECarState::Leaving)) continue;
		if(Overlap(CarBox(Car->At,Car->Facing,Car->Length,Car->Width),Lane)) return true;
	}
	return false;
}
FString FS47MidnightTraffic::AuditNote() const { return FString::Join(Notes,TEXT("\n")); }
int32 FS47MidnightTraffic::TowCents() const { return S47MidnightTraffic::TowCents(Towed,S47MidnightTraffic::TowFeeOn()); }
int32 FS47MidnightTraffic::CarsLeftStanding() const
{
	int32 N=0;
	for(const auto& Car:Cars) N+=Car && Car->State==ECarState::Standing;
	return N;
}
FS47MidnightTraffic::FTally FS47MidnightTraffic::Tally() const
{
	FTally T=Count;
	T.Moving=Moving();
	return T;
}
bool FS47MidnightTraffic::ClerkHoldsCar() const
{
	for(const auto& Car:Cars) if(Car && !Car->bPassing && Car->bClerkBlocks && Car->Moving()) return true;
	return false;
}
bool FS47MidnightTraffic::DriverOnTheWay() const
{
	if(Next.IsSet() || Handed!=INDEX_NONE) return true;
	for(const auto& Car:Cars)
		if(Car && !Car->bPassing && !Car->bNoDriver && !Car->bGuest && (Car->State==ECarState::Queued || Car->State==ECarState::Arriving || Car->State==ECarState::Parked)) return true; // S3 Odd: not a guest's
	return false;
}
bool FS47MidnightTraffic::ParkedAtPump(FVector2D& OutMiddle,int32& OutPump) const
{
	const FS47MidnightTrafficCar* Pick=nullptr;
	for(const auto& Car:Cars)
	{
		if(!Car || Car->bPassing || Car->bGuest || Car->bOnFoot || !Car->Root.IsValid() || Car->Bay==EBay::Windows) continue; // S3 Odd: not a guest's
		// Never one about to drive off: a local's car waits for its driver only while the driver is in the shop (Starting is gone).
		const bool bStanding=Car->State==ECarState::Standing || (Car->State==ECarState::Parked && Car->bNoDriver);
		const bool bWaiting=Car->State==ECarState::Waiting && (Car->bCopy || Car->Id==Current);
		if(bStanding) { Pick=Car.Get(); break; }
		if(bWaiting && !Pick) Pick=Car.Get();
	}
	if(!Pick) return false;
	OutMiddle=BaySpot(Pick->Bay); OutPump=Pick->Bay==EBay::Pump1 ? 1 : 2;
	return true;
}
bool FS47MidnightTraffic::ForecourtMoving() const
{
	for(const auto& Car:Cars) if(Car && !Car->bPassing && Car->OnForecourt()) return true;
	return false;
}
bool FS47MidnightTraffic::Quiet() const
{
	for(const auto& Car:Cars)
		if(Car && (Car->Moving() || Car->State==ECarState::Queued || (Car->State==ECarState::Parked && !Car->bGuest) || Car->State==ECarState::DriverOut || Car->State==ECarState::Starting)) return false; // S3 Odd: a parked guest holds nobody
	return !Next.IsSet();
}

// ---- S3 Odd (S47MidnightOdd): a guest's car, the pink convertible ----
int32 FS47MidnightTraffic::GuestArrive(int32 Model)
{
	if(!S47MidnightTraffic::On() || !IsValid(M) || !M->Web || !M->Player || Last.bHunt || Model<0 || Model>=int32(UE_ARRAY_COUNT(Models)) || !Exists(Models[Model].Path)) return INDEX_NONE;
	TOptional<EBay> Bay;
	// Review 8 Dec: never in tonight's fleet lane before the fleet car has been and gone (it is scripted and parks without looking).
	for(const EBay Each:{EBay::Pump2,EBay::Pump1}) if(BayAllowed(Each,GuestFleetPump) && BayFree(Each)) { Bay=Each; break; }
	if(!Bay) return INDEX_NONE;
	auto Car=MakeUnique<FS47MidnightTrafficCar>(*this,++Serial);
	Car->bGuest=true; Car->Account=INDEX_NONE; Car->Model=Model; Car->Bay=*Bay; Car->PlateText=TEXT("GLD 935");
	Car->Length=Models[Model].Length; Car->Width=Models[Model].Width;
	Car->Path=Route(InRoute(*Bay,false));
	const int32 Id=Car->Id;
	UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: traffic: a guest's %s comes in to %s"),Models[Model].Label,S47MidnightTraffic::BayName(*Bay));
	Cars.Add(MoveTemp(Car));
	return Id;
}
bool FS47MidnightTraffic::GuestParked(int32 Id,int32& OutPump) const
{
	const FS47MidnightTrafficCar* Car=Find(Id);
	if(!Car || Car->State!=ECarState::Parked) return false;
	OutPump=Car->Bay==EBay::Pump1 ? 1 : 2;
	return true;
}
void FS47MidnightTraffic::GuestLeave(int32 Id)
{
	FS47MidnightTrafficCar* Car=Find(Id);
	if(!Car || !Car->bGuest) return;
	if(Car->State==ECarState::Queued) { Car->Remove(); Car->State=ECarState::Done; Prune(); return; }
	if(Car->State==ECarState::Arriving) { Car->bGuestGo=true; return; } // review 8 Dec: never left parked for the rest of the night
	if(Car->State!=ECarState::Parked) return;
	Car->State=ECarState::Starting; Car->Clock=0.; Car->bTold=false;
	UE_LOG(LogS47MidnightTraffic,Display,TEXT("S47 Midnight: the guest is back in %s"),*Car->Name());
}
bool FS47MidnightTraffic::GuestGone(int32 Id) const
{
	const FS47MidnightTrafficCar* Car=Find(Id);
	return !Car || Car->State==ECarState::Done;
}
