#include "S47BroadcastErrand.h"
#include "S47CountyMap.h"
#include "S47MidnightBackrooms.h"
#include "S47MidnightPaper.h"
#include "S47OneStation.h"
#include "S47Main.h"
#include "S47CalicheAccess.h"
#include "S47Gamepad.h"
#include "S47GameStyle.h"
#include "S47Props.h"
#include "S47Three.h"
#include "S47ThreatNavigation.h"
#include "S47TownLevel.h"
#include "S47TownRemodel.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47TripoCreature.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	bool bErrand=false;
	constexpr double ShopFloor=5.446;
	const FVector2D GasDoor(7983.075,2067.20), Driver(7981.10,2068.88), ClerkTill(7981.10,2071.46);
	const FVector2D StockShelf(7976.95,2071.92), Fridge(7976.90,2076.40);
	const FVector OldCounter(7981.23,6.405,2069.93);
	// ONE-STATION-20261208 (F10): on the modelled counter's top (counter.json top_y 6.3955) wherever the look layer draws it; the old top as before
	FVector CounterAt(const US47Main* Game) { return S47OneStation::LookDrawn(Game) ? FVector(OldCounter.X,6.3955,OldCounter.Z) : OldCounter; }
	// the patron at the cooler faces it (west), not the SARO rack (north) a step behind him, wherever the rack stands there
	double PatronHeading() { return S47OneStation::ShelfShiftX() > 0. ? 180. : 90.; }
	const TCHAR* CassetteShell=TEXT("/Game/Free/Town/gas_station/Materials/M_Black");
	const TCHAR* CreamPaper=TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper");
	const TCHAR* CoffeeCup=TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_Cup");
	enum class EVisit : uint8 { Stocking, Coming, Ready, Paid, Carrying };

	template<class T>
	T* Asset(const FString& Path)
	{
		const FString Name=FPaths::GetCleanFilename(Path);
		return LoadObject<T>(nullptr,*(Path+TEXT(".")+Name),nullptr,LOAD_NoWarn|LOAD_Quiet);
	}

	class SBroadcastErrand : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SBroadcastErrand) {}
			SLATE_ARGUMENT(AS47Walker*, Walker)
			SLATE_ARGUMENT(ACameraActor*, Camera)
			SLATE_ARGUMENT(bool, Coffee)
			SLATE_ARGUMENT(bool, FromStudioWalk)
			SLATE_ARGUMENT(bool, BrowseOnly)
			SLATE_ARGUMENT(TFunction<void(bool)>, Return)
			SLATE_ARGUMENT(TFunction<void(int32)>, Zone)
			SLATE_ARGUMENT(TFunction<void()>, TickFloor)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			Walker=Args._Walker; Camera=Args._Camera; Return=Args._Return; AudioZone=Args._Zone; Coffee=Args._Coffee;
			TickFloor=Args._TickFloor;
			bFromStudioWalk=Args._FromStudioWalk; bBrowseOnly=Args._BrowseOnly;
			bErrand=true;
			if (Walker.IsValid() && Walker->Web.IsValid() && Camera.IsValid() && S47TownRemodel::Point(TEXT("radio"),TEXT("console"),Desk)
				&& S47TownRemodel::DoorMiddle(TEXT("radio"),TEXT("E1"),StudioDoor))
			{
				bCountyE=S47CountyMap::IsCountyE(Walker->GetWorld());
				RadioFrame=nullptr;
				bShopReady=false;
				bRebasedToFuel=false;
				bAtFuel=false;
				if(bCountyE && Walker->Web->CountyRadio.IsValid()) RadioFrame=Walker->Web->CountyRadio->RadioFrame();
				S47TownRemodel::DoorMiddle(TEXT("radio"),TEXT("D1"),BoothDoor);
				OldPos=Walker->Pos; OldMoveFrom=Walker->MoveFrom; OldFloor=Walker->FloorY; OldYaw=Walker->Yaw; OldPitch=Walker->Pitch;
				bFrontOpen=S47CalicheAccess::IsOpen(TEXT("Radio"));
				bShopOpen=AS47Props::IsDoorOpen(TEXT("gasDoor"));
				S47TownRemodel::DoorOpen(TEXT("radio"),TEXT("D1"),bBoothOpen);
				if(bFromStudioWalk)
				{
					Yaw=OldYaw; Pitch=OldPitch;
					StudioExits.Emplace(TEXT("E1"),StudioDoor);
					for(const TCHAR* Id:{TEXT("E2"),TEXT("E3")})
					{
						FVector At;
						if(S47TownRemodel::DoorMiddle(TEXT("radio"),Id,At)) StudioExits.Emplace(Id,At);
					}
					if(const FString* ExitId=FacingRadioExit()) { ChosenExitId=*ExitId; OpenRadioExit(ExitId); }
				}
				else if(!bCountyE)
				{
					Walker->FloorY=Desk.Y;
					Walker->Place(Desk.X,Desk.Z,0.);
					Yaw=FMath::Atan2(BoothDoor.X-Desk.X,Desk.Z-BoothDoor.Z);
				}
				Ready=true; Started=FPlatformTime::Seconds();
				Variant=FMath::RandRange(0,7);
#if !UE_BUILD_SHIPPING
				int32 Forced=0;
				if(FParse::Value(FCommandLine::Get(),TEXT("S47BroadcastErrandVariant="),Forced)) Variant=FMath::Clamp(Forced,0,7);
#endif
				if(bCountyE)
				{
					const bool bImmediateFuel=!bFromStudioWalk || FParse::Param(FCommandLine::Get(),TEXT("S47DeadAirShop"));
					if(bImmediateFuel && EnterFuel(FMath::Atan2(-1.,0.)))
					{
						ChangeZone(1);
					}
					else
					{
						if(bImmediateFuel && !bFromStudioWalk)
						{
							Walker->FloorY=Desk.Y;
							Walker->Place(Desk.X,Desk.Z,0.);
							Yaw=FMath::Atan2(BoothDoor.X-Desk.X,Desk.Z-BoothDoor.Z);
						}
						ChangeZone(0);
					}
				}
				else
				{
					ShopSetup();
					bShopReady=true;
					ChangeZone(0);
				}
				UpdateView();
				UE_LOG(LogTemp,Display,TEXT("DAC errand began item=%s variant=%d console=%.2f,%.2f"),Item(),Variant,Desk.X,Desk.Z);
				if(bFromStudioWalk) UE_LOG(LogTemp,Display,TEXT("DAC studio street handoff x=%.3f z=%.3f yaw=%.4f"),Walker->Pos.X,Walker->Pos.Z,Yaw);
			}
			ChildSlot[SNew(SOverlay)+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(24,0,24,24)
				[SNew(SBorder).Padding(FMargin(14,8)).BorderImage(S47Game::Box(S47Game::C(0x172624,.94f)))
					[SNew(STextBlock).WrapTextAt(740).Justification(ETextJustify::Center).Font(S47Game::Term(19))
					 .ColorAndOpacity(S47Game::C(0xffedca)).Text_Lambda([this]{return FText::FromString(Prompt());})]]];
		}
		~SBroadcastErrand() { Finish(); }
		bool SupportsKeyboardFocus() const override { return true; }
		void Tick(const FGeometry& Geometry,double Now,float Dt) override
		{
			SCompoundWidget::Tick(Geometry,Now,Dt);
			if(Done || !Ready || !Walker.IsValid() || !Camera.IsValid()) return;
			static const bool TestPad=FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) && FParse::Param(FCommandLine::Get(),TEXT("S47GamepadBackgroundTest"));
			if(!HasKeyboardFocus() || (!FSlateApplication::Get().IsActive() && !TestPad)) { Keys.Reset(); return; }
			if(TickFloor) TickFloor();
			const double Step=FMath::Min(double(Dt),.12);
			StoreRooms.StepFixtures(Step);
			if(bPortalPending)
			{
				PortalFadeLeft-=Step;
				if(PortalFadeLeft<=0.) CompletePortal();
				return;
			}
			if(PortalCooldown>0.) PortalCooldown-=Step;
			const auto Look=S47Gamepad::Look(Step,Walker->PadLookSpeed,Walker->bPadInvertY);
			Yaw+=Look.X+((Keys.Contains(EKeys::Right)?1.:0.)-(Keys.Contains(EKeys::Left)?1.:0.))*Step*1.8;
			Pitch=FMath::Clamp(Pitch-Look.Y,-1.25,1.15);
			FVector2D Axis=S47Gamepad::Move();
			Axis.X+=(Keys.Contains(EKeys::D)?1.:0.)-(Keys.Contains(EKeys::A)?1.:0.);
			Axis.Y+=((Keys.Contains(EKeys::S)||Keys.Contains(EKeys::Down))?1.:0.)-((Keys.Contains(EKeys::W)||Keys.Contains(EKeys::Up))?1.:0.);
			Axis=Axis.GetClampedToMaxSize(1.);
			const FVector2D From=Feet();
			if(!Axis.IsNearlyZero())
			{
				const double C=FMath::Cos(Yaw), S=FMath::Sin(Yaw);
				FVector2D Delta((Axis.X*C-Axis.Y*S)*Step*2.65,(Axis.X*S+Axis.Y*C)*Step*2.65);
				if(Visit==EVisit::Paid)
				{
					// The clerk calls the DJ back before the front threshold or the service passage.
					constexpr double FrontThreshold=7982.63, BackPassage=2077.15;
					const FVector2D Next=From+Delta;
					const bool AtFront=Next.X>From.X && Next.X>FrontThreshold && FMath::Abs(From.Y-GasDoor.Y)<.8;
					const bool AtBack=Next.Y>From.Y && Next.Y>BackPassage;
					if(AtFront || AtBack)
					{
						if(AtFront) Delta.X=FMath::Min(Next.X,FrontThreshold)-From.X;
						if(AtBack) Delta.Y=FMath::Min(Next.Y,BackPassage)-From.Y;
						Line=TEXT("Clerk: Hold up! Your purchase and the receipt are still on the counter."); LineLeft=3.;
					}
				}
				Walker->MoveBy(Delta.X,Delta.Y);
				Meters+=FVector2D::Distance(Feet(),From);
				Walker->SettleOnFloor();
			}
			OpenNearbyDoors();
			const FVector2D At=Feet();
			const bool InRadio=(!bCountyE || !bAtFuel) && InsideRadio(At);
			const bool InSales=(!bCountyE || bAtFuel) && At.X<=GasDoor.X-.08 && At.X>=7973. && At.Y>=2066. && At.Y<=2077.75;
			const bool InAnnex=(!bCountyE || bAtFuel) && At.X>=7966.73 && At.X<=7972.95 && At.Y>=2067.35 && At.Y<=2077.35;
			const bool InShop=InSales || InAnnex;
			if(bFromStudioWalk && (!bCountyE || !bAtFuel))
			{
				// Allow a little depth into the doorway before switching, so the player emerges on its inner side.
				const FVector2D RadioB=WorldToRadioB(At);
				const bool InThreshold=RadioB.X>0.33 && RadioB.X<11.60 && FMath::Abs(RadioB.Y)<6.63;
				if(!InRadio) bLeftStation=true;
				if(bLeftStation && InThreshold && Visit!=EVisit::Paid) { ChangeZone(0); Back(); return; }
			}
			if(bCountyE && PortalCooldown<=0.)
			{
				if(!bAtFuel && !InRadio)
				{
					FString BestExit=ChosenExitId; FVector BestDoorAt=StudioDoor; double BestDist=1e9;
					if(StudioExits.IsEmpty())
					{
						BestDist=FVector2D::Distance(At,FVector2D(StudioDoor.X,StudioDoor.Z));
					}
					else
					{
						for(const auto& Door:StudioExits)
						{
							const double D=FVector2D::Distance(At,FVector2D(Door.Value.X,Door.Value.Z));
							if(D<BestDist) { BestDist=D; BestExit=Door.Key; BestDoorAt=Door.Value; }
						}
					}
					if(BestDist>2.5)
					{
						ChosenExitId=BestExit;
						BeginPortalToFuel(BestDoorAt);
						return;
					}
				}
				else if(bAtFuel && !InShop && Visit!=EVisit::Paid && At.X>GasDoor.X+0.2 && FVector2D::Distance(At,GasDoor)>3.8)
				{
					BeginPortalToRadio();
					return;
				}
			}
			if(InShop) ChangeZone(2);
			else if(InRadio) ChangeZone(0);
			else ChangeZone(1);
			if(InSales && Variant==1 && !Heard && Range(Fridge)<4.)
			{
				Heard=true; Line=TEXT("The customer hums three notes from the 1420 station ID, a beat early."); LineLeft=4.;
				if(AudioZone) AudioZone(4);
				UE_LOG(LogTemp,Display,TEXT("DAC errand customer anticipates ID"));
			}
			if(LineLeft>0.) LineLeft-=Step;
			if(bShopReady && (Zone==2 || Visit==EVisit::Coming))
			{
				StepClerk(Step);
				DrawPerson(Clerk,ClerkAt,ClerkHeading,Visit==EVisit::Coming);
				if(Patron.Root.IsValid()) DrawPerson(Patron,Fridge,PatronHeading(),false);
			}
			UpdateView();
			if(FParse::Param(FCommandLine::Get(),TEXT("S47BroadcastErrandLog")) && Now>=NextLog)
			{
				UE_LOG(LogTemp,Display,TEXT("DAC errand x=%.3f z=%.3f yaw=%.4f zone=%d meters=%.2f step=%d"),At.X,At.Y,Yaw,Zone,Meters,int32(Visit));
				NextLog=Now+.1;
			}
		}
		FReply OnKeyDown(const FGeometry&,const FKeyEvent& E) override
		{
			const FKey K=E.GetKey(); Keys.Add(K);
			if(E.IsRepeat()) return FReply::Handled();
			if(K==EKeys::E || K==EKeys::Enter || K==EKeys::Gamepad_FaceButton_Bottom) Use();
			else if(K==EKeys::Escape || K==EKeys::Gamepad_FaceButton_Right)
			{
				if(CanCancelVisit()) Back();
				else { Line=TEXT("Back to 1420: cross the forecourt, follow Main to the studio's lit front steps, then take the door marked CONTROL."); LineLeft=6.; }
			}
			return FReply::Handled();
		}
		FReply OnKeyUp(const FGeometry&,const FKeyEvent& E) override {Keys.Remove(E.GetKey()); return FReply::Handled();}
		void OnFocusLost(const FFocusEvent& E) override {Keys.Reset(); SCompoundWidget::OnFocusLost(E);}
		FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& E) override
		{
			if(E.GetEffectingButton()==EKeys::RightMouseButton) return FReply::Handled().CaptureMouse(SharedThis(this));
			if(E.GetEffectingButton()==EKeys::LeftMouseButton) Use();
			return FReply::Handled();
		}
		FReply OnMouseMove(const FGeometry&,const FPointerEvent& E) override
		{
			if(HasMouseCapture()) {Yaw+=E.GetCursorDelta().X*.003; Pitch=FMath::Clamp(Pitch-E.GetCursorDelta().Y*.003,-1.25,1.15);}
			return FReply::Handled();
		}
		FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& E) override
		{
			return E.GetEffectingButton()==EKeys::RightMouseButton ? FReply::Handled().ReleaseMouseCapture() : FReply::Handled();
		}

	private:
		FS47MidnightBackrooms StoreRooms;
		FS47MidnightPaper WashroomRolls;
		TWeakObjectPtr<AS47Walker> Walker;
		TWeakObjectPtr<ACameraActor> Camera;
		TFunction<void(bool)> Return;
		TFunction<void(int32)> AudioZone;
		TFunction<void()> TickFloor;
		TSet<FKey> Keys;
		TArray<TWeakObjectPtr<USceneComponent>> Parts, Parcel;
		struct FShopPerson
		{
			TWeakObjectPtr<USceneComponent> Root;
			TWeakObjectPtr<UStaticMeshComponent> Bake;
			TUniquePtr<FS47TripoCreature> Rig;
			bool bUsingRig=false;
		};
		FShopPerson Clerk, Patron;
		TWeakObjectPtr<UStaticMeshComponent> Tin;
		TWeakObjectPtr<UStaticMeshComponent> RadioFrame;
		double ClerkHeading=90.;
		FVector Desk{},StudioDoor{},BoothDoor{},OldPos{},OldMoveFrom{};
		TArray<TPair<FString,FVector>> StudioExits;
		FString ChosenExitId=TEXT("E1");
		FVector2D ClerkAt=StockShelf;
		TArray<FVector2D> Route;
		EVisit Visit=EVisit::Stocking;
		bool Ready=false,Done=false,Coffee=false,Heard=false,bFrontOpen=false,bBoothOpen=false,bShopOpen=false;
		bool bFromStudioWalk=false,bBrowseOnly=false,bLeftStation=false;
		bool bCountyE=false,bShopReady=false,bRebasedToFuel=false,bAtFuel=false,bPortalPending=false,bPortalToFuel=false;
		double Yaw=0.,Pitch=-.07,OldFloor=0.,OldYaw=0.,OldPitch=0.,Meters=0.,StockTime=0.,LineLeft=0.,NextLog=0.,Started=0.;
		double PortalFadeLeft=0.,PortalCooldown=0.,PortalDestYaw=0.,PortalRelYaw=0.;
		int32 Variant=2,Zone=INDEX_NONE;
		FString Line;
		FVector2D Feet() const { return {Walker->Pos.X,Walker->Pos.Z}; }
		double Range(FVector2D Point) const { return FVector2D::Distance(Feet(),Point); }
		const TCHAR* Item() const { return bBrowseOnly ? TEXT("visit") : Coffee ? TEXT("coffee") : TEXT("C-60"); }
		bool AtDesk() const { return Ready && Zone==0 && Range({Desk.X,Desk.Z})<1.18; }
		bool CanCancelVisit() const { return !Ready || (Visit!=EVisit::Paid && (bFromStudioWalk ? !bLeftStation && Zone==0 : AtDesk())); }
		FVector LookDirection() const { return {FMath::Sin(Yaw)*FMath::Cos(Pitch),FMath::Sin(Pitch),-FMath::Cos(Yaw)*FMath::Cos(Pitch)}; }
		FVector EyePosition() const { return {Walker->Pos.X,Walker->FloorY+1.55,Walker->Pos.Z}; }
		bool AtTill() const
		{
			if(Zone!=2 || Feet().Y>=2069.75 || Range(Driver)>=1.35) return false;
			const FVector Target=Visit==EVisit::Paid ? CounterAt(US47Main::Get(Walker.Get())) : FVector(ClerkTill.X,ShopFloor+1.48,ClerkTill.Y);
			return FVector::DotProduct((Target-EyePosition()).GetSafeNormal(),LookDirection())>.62;
		}
		void ChangeZone(int32 Next)
		{
			if(Zone==Next) return;
			Zone=Next;
			if(AudioZone) AudioZone(Next);
			UE_LOG(LogTemp,Display,TEXT("DAC errand zone=%d meters=%.2f"),Zone,Meters);
		}
		void UpdateView()
		{
			if(bFromStudioWalk) { Walker->Yaw=Yaw; Walker->Pitch=Pitch; }
			if(Walker->Web.IsValid()) Walker->Web->SetPlayerEye(S47Three::ToUE(EyePosition()));
			Camera->SetActorLocationAndRotation(S47Three::ToUE(EyePosition()),S47Three::DirToUE(LookDirection()).Rotation());
		}
		FVector2D WorldToRadioB(FVector2D At) const
		{
			if(const UStaticMeshComponent* RF=RadioFrame.Get())
			{
				const FVector Local=RF->GetComponentTransform().InverseTransformPosition(S47Three::ToUE(At.X,Walker->FloorY,At.Y))/100.;
				return FVector2D(Local.X,-Local.Y);
			}
			return FVector2D(At.X-StudioDoor.X+0.15,StudioDoor.Z+5.-At.Y);
		}
		bool InsideRadio(FVector2D At) const
		{
			const FVector2D B=WorldToRadioB(At);
			return B.X>=0.09 && B.X<12.25 && FMath::Abs(B.Y)<7.;
		}
		FVector2D RadioOutwardB(FVector2D ExitB) const
		{
			const FVector2D Delta=ExitB-FVector2D(6.,0.);
			if(FMath::Abs(Delta.X)>=FMath::Abs(Delta.Y)) return FVector2D(Delta.X<0. ? -1. : 1.,0.);
			return FVector2D(0.,Delta.Y<0. ? -1. : 1.);
		}
		double RadioDirYaw(FVector2D DirB) const
		{
			if(const UStaticMeshComponent* RF=RadioFrame.Get())
			{
				const FVector DirUE=RF->GetComponentTransform().TransformVectorNoScale(FVector(DirB.X,-DirB.Y,0.));
				return FMath::Atan2(DirUE.X,-DirUE.Y);
			}
			return FMath::Atan2(DirB.X,DirB.Y);
		}
		APlayerCameraManager* CameraManager() const
		{
			UWorld* W=Walker.IsValid() ? Walker->GetWorld() : nullptr;
			APlayerController* PC=W ? W->GetFirstPlayerController() : nullptr;
			return PC ? PC->PlayerCameraManager.Get() : nullptr;
		}
		static bool InstantPortal()
		{
			return FApp::IsUnattended()
				|| FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))
				|| FParse::Param(FCommandLine::Get(),TEXT("S47DeadAirShop"))
				|| FParse::Param(FCommandLine::Get(),TEXT("S47BroadcastErrand"))
				|| FParse::Param(FCommandLine::Get(),TEXT("S47OneStationCheck"));
		}
		bool EnterFuel(double DestYaw)
		{
			if(!Walker.IsValid()) return false;
			if(bCountyE && !bRebasedToFuel)
			{
				if(!S47CountyMap::RebaseOrigin(Walker->GetWorld(),Walker->Web.Get(),S47CountyMap::Fuel,true))
				{
					UE_LOG(LogTemp,Error,TEXT("DAC errand: failed to rebase origin to Fuel"));
					return false;
				}
				bRebasedToFuel=true;
			}
			if(Walker->Web.IsValid() && Walker->Web->CountyFuel)
				Walker->Web->CountyFuel->SetArea(TEXT("diner"),true);
			const double ForecourtX=GasDoor.X+2.4;
			const double ForecourtZ=GasDoor.Y;
			const double ForecourtY=Walker->GroundAt(ForecourtX,ForecourtZ,5.3);
			Walker->FloorY=FMath::IsFinite(ForecourtY) ? ForecourtY : 4.69;
			if(Walker->Web.IsValid()) Walker->Web->SetPlayerEye(S47Three::ToUE(EyePosition()));
			if(!bShopReady)
			{
				ShopSetup();
				bShopReady=true;
			}
			const double SavedPitch=Pitch;
			Walker->Place(ForecourtX,ForecourtZ,DestYaw);
			if(FMath::IsFinite(ForecourtY)) Walker->FloorY=ForecourtY;
			Walker->Pitch=SavedPitch;
			Pitch=SavedPitch;
			Yaw=DestYaw;
			Walker->SettleOnFloor();
			bAtFuel=true;
			if(Walker->Web.IsValid()) Walker->Web->SetPlayerEye(S47Three::ToUE(EyePosition()));
			return true;
		}
		void StartPortal(bool bToFuel,double YawArg)
		{
			bPortalToFuel=bToFuel;
			if(bToFuel) PortalDestYaw=YawArg;
			else PortalRelYaw=YawArg;
			if(InstantPortal()) { CompletePortal(); return; }
			bPortalPending=true;
			PortalFadeLeft=0.30;
			Keys.Reset();
			if(APlayerCameraManager* CM=CameraManager())
				CM->StartCameraFade(0.f,1.f,0.30f,FLinearColor::Black,false,true);
		}
		void BeginPortalToFuel(const FVector& ExitWorldAt)
		{
			const FVector2D OutB=RadioOutwardB(WorldToRadioB(FVector2D(ExitWorldAt.X,ExitWorldAt.Z)));
			const double OutYaw=RadioDirYaw(OutB);
			const double RelYaw=FMath::UnwindRadians(Yaw-OutYaw);
			const double DestYaw=FMath::UnwindRadians(FMath::Atan2(-1.,0.)+RelYaw);
			StartPortal(true,DestYaw);
		}
		void BeginPortalToRadio()
		{
			const double RelYaw=FMath::UnwindRadians(Yaw-FMath::Atan2(1.,0.));
			StartPortal(false,RelYaw);
		}
		void CompletePortal()
		{
			bPortalPending=false;
			PortalCooldown=0.50;
			if(Walker.IsValid())
			{
				if(bPortalToFuel)
				{
					if(!EnterFuel(PortalDestYaw))
					{
						if(!InstantPortal())
						{
							if(APlayerCameraManager* CM=CameraManager()) CM->StartCameraFade(1.f,0.f,0.30f,FLinearColor::Black,false,false);
						}
						return;
					}
				}
				else
				{
					ShopTeardown();
					if(Walker->Web.IsValid() && Walker->Web->CountyRadio.IsValid())
						RadioFrame=Walker->Web->CountyRadio->RadioFrame();
					FVector ExitAt=StudioDoor;
					for(const auto& Door:StudioExits) if(Door.Key==ChosenExitId) { ExitAt=Door.Value; break; }
					S47TownRemodel::DoorMiddle(TEXT("radio"),*ChosenExitId,ExitAt);
					if(bFromStudioWalk) OpenRadioExit(&ChosenExitId);
					const FVector2D ExitB=WorldToRadioB(FVector2D(ExitAt.X,ExitAt.Z));
					const FVector2D OutB=RadioOutwardB(ExitB);
					const double InRadioYaw=RadioDirYaw(-OutB);
					const double DestYaw=FMath::UnwindRadians(InRadioYaw+PortalRelYaw);
					const FVector2D SidewalkB=ExitB+OutB*1.5;
					FVector Target(ExitAt.X+OutB.X*1.5,ExitAt.Y,ExitAt.Z-OutB.Y*1.5);
					if(const UStaticMeshComponent* RF=RadioFrame.Get())
					{
						Target=S47Three::ToThree(RF->GetComponentTransform().TransformPosition(FVector(SidewalkB.X*100.,-SidewalkB.Y*100.,0.)));
						Target.Y=ExitAt.Y;
					}
					bAtFuel=false;
					Walker->FloorY=Target.Y;
					const double ResolvedY=Walker->GroundAt(Target.X,Target.Z,Target.Y);
					if(FMath::IsFinite(ResolvedY)) Walker->FloorY=ResolvedY;
					const double SavedPitch=Pitch;
					Walker->Place(Target.X,Target.Z,DestYaw);
					if(FMath::IsFinite(ResolvedY)) Walker->FloorY=ResolvedY;
					Walker->Pitch=SavedPitch;
					Pitch=SavedPitch;
					Yaw=DestYaw;
					Walker->SettleOnFloor();
				}
			}
			ChangeZone(1);
			UpdateView();
			if(!InstantPortal())
			{
				if(APlayerCameraManager* CM=CameraManager()) CM->StartCameraFade(1.f,0.f,0.30f,FLinearColor::Black,false,false);
			}
			if(Walker.IsValid())
			{
				UE_LOG(LogTemp,Display,TEXT("DAC portal -> %s x=%.3f y=%.3f z=%.3f yaw=%.4f exit=%s"),
					bAtFuel?TEXT("Fuel"):TEXT("AM1420"),Walker->Pos.X,Walker->FloorY,Walker->Pos.Z,Yaw,*ChosenExitId);
			}
		}
		const FString* FacingRadioExit() const
		{
			const FVector2D Forward(FMath::Sin(Yaw),-FMath::Cos(Yaw));
			for(const auto& Door:StudioExits)
			{
				const FVector2D Delta=FVector2D(Door.Value.X,Door.Value.Z)-Feet();
				if(Delta.Size()>1.52 || (Delta.SizeSquared()>.09 && FVector2D::DotProduct(Delta.GetSafeNormal(),Forward)<.40)) continue;
				bool bOpen=false;
				if(Door.Key==TEXT("E1")) bOpen=S47CalicheAccess::IsOpen(TEXT("Radio"));
				else S47TownRemodel::DoorOpen(TEXT("radio"),Door.Key,bOpen);
				if(!bOpen) return &Door.Key;
			}
			return nullptr;
		}
		void OpenRadioExit(const FString* Door)
		{
			if(!Door) return;
			if(*Door==TEXT("E1"))
			{
				S47CalicheAccess::SetOpenQuietly(TEXT("Radio"),true);
				S47TownRemodel::PoseMainDoor(TEXT("Radio"),1.);
			}
			else S47TownRemodel::SetDoor(TEXT("radio"),*Door,true);
		}
		void OpenNearbyDoors()
		{
			if(!bCountyE || !bAtFuel)
			{
				if(!bFromStudioWalk)
				{
					if(InsideRadio(Feet()) && Range({BoothDoor.X,BoothDoor.Z})<2.) S47TownRemodel::SetDoor(TEXT("radio"),TEXT("D1"),true);
					const FString Front(TEXT("E1"));
					if(Range({StudioDoor.X,StudioDoor.Z})<2. && !S47CalicheAccess::IsOpen(TEXT("Radio"))) OpenRadioExit(&Front);
				}
			}
			if((!bCountyE || bAtFuel) && Range(GasDoor)<2.2 && !AS47Props::IsDoorOpen(TEXT("gasDoor"))) AS47Props::UseDoor(TEXT("gasDoor"));
		}
		template<class T> T* Part()
		{
			auto* WorldActor=Walker->Web.Get();
			auto* C=NewObject<T>(WorldActor);
			WorldActor->AddInstanceComponent(C);
			C->SetMobility(EComponentMobility::Movable);
			C->SetupAttachment(WorldActor->GetRootComponent());
			C->RegisterComponent(); Parts.Add(C); return C;
		}
		UStaticMeshComponent* Prop(const FString& Path,const FVector& At,const FVector& Size,const TCHAR* Finish=nullptr,double Angle=0.)
		{
			auto* Mesh=Asset<UStaticMesh>(Path); if(!Mesh) return nullptr;
			auto* C=Part<UStaticMeshComponent>(); C->SetStaticMesh(Mesh); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			const FBox Bounds=Mesh->GetBoundingBox();
			const FVector Scale=Size/Bounds.GetSize().ComponentMax(FVector(.01));
			const FRotator Rotation(0,Angle,0);
			const FVector Origin=FVector(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z)*Scale;
			const FTransform LocalT(Rotation,S47Three::ToUE(At)-Rotation.RotateVector(Origin),Scale);
			C->SetWorldTransform(LocalT);
			if(Finish) if(auto* Mat=Asset<UMaterialInterface>(Finish)) C->SetMaterial(0,Mat);
			return C;
		}
		UTextRenderComponent* Label(const FString& Text,const FVector& At,float Size,FRotator Rotation)
		{
			auto* C=Part<UTextRenderComponent>(); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetText(FText::FromString(Text)); C->SetHorizontalAlignment(EHTA_Center); C->SetWorldSize(Size);
			C->SetTextRenderColor(FColor(34,55,50));
			C->SetWorldLocationAndRotation(S47Three::ToUE(At),Rotation);
			return C;
		}
		void Person(FShopPerson& TargetPerson,const FString& Role,const FVector2D& At,double Heading)
		{
			TargetPerson.Root=Part<USceneComponent>();
			TargetPerson.Root->SetWorldLocationAndRotation(S47Three::ToUE(At.X,ShopFloor,At.Y),FRotator(0,Heading-90.,0));
			const FString BakedPath=TEXT("/Game/Licensed/TripoNPC/SM_Tripo_")+Role;
			if(auto* Skin=Asset<UStaticMesh>(BakedPath))
			{
				auto* C=Part<UStaticMeshComponent>();
				C->AttachToComponent(TargetPerson.Root.Get(),FAttachmentTransformRules::SnapToTargetNotIncludingScale);
				C->SetStaticMesh(Skin); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				const FBox Box=Skin->GetBoundingBox();
				const double Scale=175./FMath::Max(1.,Box.GetSize().Z);
				C->SetRelativeScale3D(FVector(Scale));
				C->SetRelativeLocation(-FVector(Box.GetCenter().X,Box.GetCenter().Y,Box.Min.Z)*Scale);
				TargetPerson.Bake=C;
			}
			const FString Folder=TEXT("/Game/Licensed/TripoNPC/Rigged/");
			const FString MeshName=TEXT("SK_Tripo_")+Role;
			const FString FullPath=Folder+MeshName+TEXT(".")+MeshName;
			auto* Mesh=Asset<USkeletalMesh>(Folder+MeshName);
			if(Mesh && !FParse::Param(FCommandLine::Get(),TEXT("S47RiggedNpcsOff")))
			{
				auto* W=Walker->Web.Get();
				TargetPerson.Rig=MakeUnique<FS47TripoCreature>();
				const FName Name=MakeUniqueObjectName(W,UPoseableMeshComponent::StaticClass(),TEXT("BroadcastClerkRig"));
				if(TargetPerson.Rig->Build(W,TargetPerson.Root.Get(),Name.ToString(),*FullPath))
				{
					auto* Body=TargetPerson.Rig->Mesh.Get();
					Parts.Add(Body);
					for(auto G:TargetPerson.Rig->Glints) if(G.IsValid()) Parts.Add(G.Get());
					Body->SetRelativeRotation(FRotator::ZeroRotator);
					TargetPerson.Rig->Clips=FS47ClipBank::For(Mesh,*TargetPerson.Rig,*(Folder+TEXT("A_Tripo_")+Role+TEXT("_")));
				}
			}
			DrawPerson(TargetPerson,At,Heading,false);
		}
		void DrawPerson(FShopPerson& TargetPerson,const FVector2D& At,double Heading,bool Moving)
		{
			if(!TargetPerson.Root.IsValid()) return;
			const FVector FeetUE=S47Three::ToUE(At.X,ShopFloor,At.Y);
			TargetPerson.Root->SetWorldLocationAndRotation(FeetUE,FRotator(0,Heading-90.,0));
			auto* Rig=TargetPerson.Rig.Get();
			auto* Skin=Rig?Rig->Mesh.Get():nullptr;
			TargetPerson.bUsingRig=false;
			if(Skin && Rig->Clips)
			{
				FS47ClipPose Pose;
				Pose.Clock=Walker->GetWorld()->GetTimeSeconds();
				Pose.Stand=ES47Clip::Idle; Pose.Move=Moving?ES47Clip::Walk:ES47Clip::Idle;
				Rig->PlayClips(Pose);
				const FVector Head=Skin->GetSocketLocation(TEXT("head"));
				const FVector Ankle=Skin->GetSocketLocation(TEXT("foot_l"));
				TargetPerson.bUsingRig=Head.Z-FeetUE.Z>120. && Head.Z-FeetUE.Z<225. && FMath::Abs(Ankle.Z-FeetUE.Z)<45.
					&& FVector::Dist2D(Head,FeetUE)<55. && FVector::Dist2D(Ankle,FeetUE)<80.;
				if(!TargetPerson.bUsingRig) Skin->SetVisibility(false,true);
			}
			if(TargetPerson.Bake.IsValid()) TargetPerson.Bake->SetVisibility(!TargetPerson.bUsingRig);
		}
		void LogClerk(const TCHAR* Phase) const
		{
			auto* Skin=Clerk.Rig?Clerk.Rig->Mesh.Get():nullptr;
			const UPrimitiveComponent* Body=Clerk.bUsingRig ? static_cast<UPrimitiveComponent*>(Skin):Clerk.Bake.Get();
			const FVector Floor=S47Three::ToUE(ClerkAt.X,ShopFloor,ClerkAt.Y);
			const FVector Ankle=Skin?Skin->GetSocketLocation(TEXT("foot_l"))-Floor:FVector::ZeroVector;
			const FVector Head=Skin?Skin->GetSocketLocation(TEXT("head"))-Floor:FVector::ZeroVector;
			UE_LOG(LogTemp,Display,TEXT("DAC errand clerk phase=%s pose=%s owner=%s hidden=%d body=%s registered=%d visible=%d rig=%d floor=%s center=%s half=%s foot_cm=%s head_cm=%s"),
				Phase,Visit==EVisit::Coming?TEXT("walk"):TEXT("idle"),*GetNameSafe(Body?Body->GetOwner():nullptr),Body&&Body->GetOwner()?Body->GetOwner()->IsHidden():1,
				*GetNameSafe(Body),Body&&Body->IsRegistered(),Body&&Body->IsVisible()&&!Body->bHiddenInGame,Clerk.bUsingRig,*Floor.ToCompactString(),
				Body?*Body->Bounds.Origin.ToCompactString():TEXT("-"),Body?*Body->Bounds.BoxExtent.ToCompactString():TEXT("-"),*Ankle.ToCompactString(),*Head.ToCompactString());
		}
		void ShopSetup()
		{
			if(auto* Game=US47Main::Get(Walker.Get()))
			{
				S47OneStation::BeforeRooms(Game,false); // ONE-STATION-20261208: the REGULAR pump's choice before the rooms take the station
				StoreRooms.Start(Game); WashroomRolls.Start(Game);
				// BACKROOMS-3A: Dead Air's store rooms are dressed as the Night Shift's (Tom 8 Dec: one look in every mode), walk points clear
				TArray<FString> Lines;
				StoreRooms.DressCheck(TEXT("Dead Air"),Lines);
				for(const FString& L:Lines) UE_LOG(LogTemp,Display,TEXT("S47: %s"),*L);
			}
			Person(Clerk,TEXT("attendant"),ClerkAt,ClerkHeading);
			LogClerk(TEXT("shelf"));
			Tin=Prop(TEXT("/Game/Licensed/CosmosShop/CoffeeShop/Meshes/SM_Cans_Lattina"),{ClerkAt.X+.14,ShopFloor+.92,ClerkAt.Y+.17},{8,8,13});
			const FVector2D Pump(7986.95,2074.9);
			const double PumpY=Walker->GroundAt(Pump.X,Pump.Y,5.3);
			Prop(TEXT("/Game/EastWing/Props/Extras/SM_EW_AirCompressor"),{Pump.X,PumpY,Pump.Y},{50,76,72});
			if(Variant==0)
			{
				const FVector2D Air(7988.7,2075.5);
				const double Y=Walker->GroundAt(Air.X,Air.Y,5.3);
				if(Prop(TEXT("/Game/Licensed/TripoFleet/classic_jeep/SM_TripoFleet_ClassicJeep"),{Air.X,Y,Air.Y},{173,369,173}))
				{
					// The passenger door faces Main. Mount the survey plate to its side, above the sill.
					const FVector Sign(Air.X+.869,Y+.82,Air.Y-.03);
					Prop(TEXT("/Engine/BasicShapes/Cube"),Sign,{1.,52.,17.},CreamPaper);
					Label(TEXT("SARO"),Sign+FVector(.006,.13,0),5.9f,FRotator::ZeroRotator);
					Label(TEXT("FIELD UNIT 07"),Sign+FVector(.006,.055,0),3.0f,FRotator::ZeroRotator);
					if(Walker.IsValid() && Walker->Web.IsValid())
						Walker->Web->CollidersMutable(TEXT("road")).Add({Air.X-.82,Air.X+.82,Air.Y-1.76,Air.Y+1.76,TEXT("broadcast:parked-jeep")});
				}
			}
			else if(Variant==1) Person(Patron,TEXT("patron"),Fridge,PatronHeading());
			auto* Lamp=Part<UPointLightComponent>();
			Lamp->SetWorldLocation(S47Three::ToUE(7981.1,ShopFloor+2.52,2069.85));
			Lamp->SetIntensityUnits(ELightUnits::Lumens); Lamp->SetIntensity(210.f); Lamp->SetAttenuationRadius(420.f);
			Lamp->SetLightColor(FLinearColor(.88f,.94f,.77f)); Lamp->SetCastShadows(false);
		}
		void ShopTeardown()
		{
			if(bShopReady)
			{
				WashroomRolls.Stop();
				StoreRooms.Stop();
				for(int32 I=Parts.Num()-1;I>=0;--I) if(Parts[I].IsValid()) Parts[I]->DestroyComponent();
				Parts.Reset();
				Parcel.Reset();
				Tin.Reset();
				Clerk=FShopPerson{};
				Patron=FShopPerson{};
				if(Walker.IsValid() && Walker->Web.IsValid())
					Walker->Web->CollidersMutable(TEXT("road")).RemoveAll([](const FS47Rect& R){ return R.Id==TEXT("broadcast:parked-jeep"); });
				if(AS47Props::IsDoorOpen(TEXT("gasDoor"))!=bShopOpen) AS47Props::UseDoor(TEXT("gasDoor"));
				bShopReady=false;
			}
			if(bRebasedToFuel)
			{
				if(Walker.IsValid() && Walker->GetWorld())
					S47CountyMap::RebaseOrigin(Walker->GetWorld(),Walker->Web.Get(),S47CountyMap::Saro);
				bRebasedToFuel=false;
			}
			bAtFuel=false;
		}
		void StepClerk(double Dt)
		{
			if(Visit==EVisit::Stocking)
			{
				StockTime+=Dt;
				if(Tin.IsValid())
				{
					const double K=FMath::Clamp(StockTime/2.3,0.,1.);
					Tin->SetWorldLocation(S47Three::ToUE(ClerkAt.X+.14,ShopFloor+.92+.19*K,ClerkAt.Y+.17+.49*K));
				}
				if(StockTime<2.4) return;
				TArray<FS47Rect> Blocks;
				for(const FS47Rect& R:Walker->Web->Colliders())
					if(R.bEnabled && R.MinY<=ShopFloor && R.MaxY>=ShopFloor && R.MinX<7984 && R.MaxX>7973 && R.MinZ<2078 && R.MaxZ>2066) Blocks.Add(R);
				Route=FS47ThreatNavigation::FindPath(ClerkAt,ClerkTill,{{7978.6,2071.5},{7978.6,2074.5},{7981.,2074.5}},Blocks,.16,
					[](const FVector2D&,const FVector2D&){return true;});
				if(Route.IsEmpty()) return;
				Visit=EVisit::Coming;
				UE_LOG(LogTemp,Display,TEXT("DAC errand stocked"));
			}
			if(Visit!=EVisit::Coming) return;
			const FVector2D D=Route[0]-ClerkAt;
			const double Angle=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
			ClerkAt+=D.GetClampedToMaxSize(Dt*1.22);
			if(FVector2D::Distance(ClerkAt,Route[0])<.015) Route.RemoveAt(0);
			ClerkHeading=Route.IsEmpty()?-90.:Angle;
			if(!Route.IsEmpty()) return;
			Visit=EVisit::Ready;
			DrawPerson(Clerk,ClerkAt,ClerkHeading,false);
			LogClerk(TEXT("register"));
			UE_LOG(LogTemp,Display,TEXT("DAC errand register ready"));
		}
		void PutGoodsOnCounter()
		{
			const FVector Counter=CounterAt(US47Main::Get(Walker.Get()));
			auto Pack=[&](const FString& Path,const FVector& At,const FVector& Size,const TCHAR* Finish=nullptr)
			{
				if(auto* Piece=Prop(Path,At,Size,Finish)) Parcel.Add(Piece);
			};
			if(Coffee) Pack(CoffeeCup,Counter,{9,9,12});
			else
			{
				const TCHAR* Cube=TEXT("/Engine/BasicShapes/Cube");
				Pack(Cube,Counter,{10.2,6.4,1.1},CassetteShell);
				Pack(Cube,Counter+FVector(0,.0115,.009),{8.7,3.9,.07},CreamPaper);
				for(double X : {-.022,.022})
					Pack(TEXT("/Engine/BasicShapes/Cylinder"),Counter+FVector(X,.0125,.003),{1.6,1.6,.15},CassetteShell);
				Parcel.Add(Label(TEXT("C-60"),Counter+FVector(0,.0127,.017),.65f,FRotator(90,-90,0)));
			}
			const FVector Paper=Counter+FVector(-.14,0.,0.);
			auto* Slip=Prop(TEXT("/Engine/BasicShapes/Cube"),Paper,{9,12,.4},TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper"));
			if(Slip) Parcel.Add(Slip);
			Parcel.Add(Label(Coffee?TEXT("COFFEE  .40"):TEXT("C-60  2.49"),Paper+FVector(0,.006,0),.9f,FRotator(90,-90,0)));
		}
		FString Prompt() const
		{
			const FString Key=S47Gamepad::UsingGamepad()?TEXT("A"):TEXT("E");
			if(!Ready) return Key+TEXT("   Return to the mixing desk");
			if(!bFromStudioWalk && AtDesk() && Visit!=EVisit::Paid && (Meters>.60 || Visit==EVisit::Carrying)) return Key+TEXT("   Sit down at the mixing desk");
			if(FacingRadioExit()) return Key+TEXT("   Open the station door");
			const FString Light=StoreRooms.LightPrompt(Camera->GetActorLocation(),Camera->GetActorForwardVector());
			if(!Light.IsEmpty()) return Key+TEXT("   ")+Light;
			const int32 Door=StoreRooms.FacingDoor(Camera->GetActorLocation(),Camera->GetActorForwardVector());
			if(Door!=INDEX_NONE) return Key+TEXT("   ")+FS47MidnightBackrooms::DoorAction(Door,(StoreRooms.DoorBits()&(1<<Door))!=0);
			const int32 Fixture=StoreRooms.FixtureAtView(Camera->GetActorLocation(),Camera->GetActorForwardVector());
			if(Fixture!=INDEX_NONE) return Key+TEXT("   ")+StoreRooms.FixturePrompt(Fixture);
			if(LineLeft>0.) return Line;
			if(bBrowseOnly)
			{
				if(Zone==2) return TEXT("CALICHE MOTOR SERVICE  /  Return across Main to the 1420 studio.");
				return TEXT("MAIN STREET  /  Caliche Motor Service across the road. Walk back inside 1420 to return.");
			}
			if(AtTill())
			{
				if(Visit==EVisit::Ready) return Key+(Coffee?TEXT("   Buy coffee  $0.40   /   station petty cash"):TEXT("   Buy a blank C-60  $2.49   /   station petty cash"));
				if(Visit==EVisit::Paid) return Key+TEXT("   Pick up your ")+Item()+TEXT(" and till receipt");
				if(Visit!=EVisit::Carrying) return TEXT("The clerk is finishing the shelf. Wait on this side of the counter.");
			}
			if(Zone==2 && Range(Driver)<1.35 && (Visit==EVisit::Ready || Visit==EVisit::Paid))
				return Visit==EVisit::Paid ? TEXT("Look at your purchase and the receipt on the counter.") : TEXT("Face the clerk across the counter.");
			if(Visit==EVisit::Paid) return TEXT("Paid. Pick up the purchase and receipt on the counter.");
			if(Visit==EVisit::Carrying) return bFromStudioWalk ? TEXT("Receipt in pocket. Cross Main and walk back inside 1420.") :
				TEXT("Receipt in pocket. Cross Main and return to the 1420 mixing desk.");
			if(Zone==0) return TEXT("CALICHE MOTOR SERVICE   /   Through reception, out the front door and across Main.");
			if(Zone==1) return TEXT("CALICHE MOTOR SERVICE   /   Walk past the pumps to the glass shop door.");
			return TEXT("Join the clerk at the register.");
		}
		void Use()
		{
			if(Done) return;
			if(!Ready || (!bFromStudioWalk && CanCancelVisit())) { Back(); return; }
			if(const auto* Exit=FacingRadioExit()) { OpenRadioExit(Exit); return; }
			if(StoreRooms.UseLightSwitch(Camera->GetActorLocation(),Camera->GetActorForwardVector())) return;
			const int32 Door=StoreRooms.FacingDoor(Camera->GetActorLocation(),Camera->GetActorForwardVector());
			if(Door!=INDEX_NONE) { StoreRooms.SetDoor(Door,(StoreRooms.DoorBits()&(1<<Door))==0,Feet(),{}); return; }
			const int32 Fixture=StoreRooms.FixtureAtView(Camera->GetActorLocation(),Camera->GetActorForwardVector());
			if(Fixture!=INDEX_NONE) { StoreRooms.RunFixture(Fixture); return; }
			if(bBrowseOnly || !AtTill()) return;
			if(Visit==EVisit::Ready)
			{
				Visit=EVisit::Paid; PutGoodsOnCounter();
				Line=Coffee ? TEXT("Clerk: Here's your coffee. You've got the receipt by the register.")
					: TEXT("Clerk: When you get back, play the local B-side for me? Your receipt's by the register.");
				LineLeft=3.4;
				if(AudioZone) AudioZone(3);
				UE_LOG(LogTemp,Display,TEXT("DAC errand paid item=%s cents=%d meters=%.2f"),Item(),Coffee?40:249,Meters);
			}
			else if(Visit==EVisit::Paid)
			{
				Visit=EVisit::Carrying; LineLeft=0.;
				for(auto& P:Parcel) if(P.IsValid()) P->SetVisibility(false);
				UE_LOG(LogTemp,Display,TEXT("DAC errand collected item=%s"),Item());
			}
		}
		void Back()
		{
			const auto Hold=SharedThis(this);
			const bool Bought=Visit==EVisit::Carrying;
			if(bFromStudioWalk && Ready && Camera.IsValid() && Walker.IsValid())
			{
				UpdateView();
				UE_LOG(LogTemp,Display,TEXT("DAC studio street return x=%.3f z=%.3f yaw=%.4f"),Walker->Pos.X,Walker->Pos.Z,Yaw);
			}
			UE_LOG(LogTemp,Display,TEXT("DAC errand return paid=%d meters=%.2f wall=%.2f"),Bought,Meters,FPlatformTime::Seconds()-Started);
			Finish(); if(Return) Return(Bought);
		}
		void Finish()
		{
			if(Done) return;
			Done=true; bErrand=false; bPortalPending=false;
			const bool bWasAtFuel=bAtFuel;
			if(bCountyE) { if(APlayerCameraManager* CM=CameraManager()) CM->StopCameraFade(); }
			ShopTeardown();
			if(!Ready) return;
			if(bFromStudioWalk)
			{
				if(bWasAtFuel && Walker.IsValid())
				{
					Walker->Pos=OldPos; Walker->MoveFrom=OldMoveFrom; Walker->FloorY=OldFloor; Walker->Yaw=OldYaw; Walker->Pitch=OldPitch;
				}
				if(Walker.IsValid() && Walker->Web.IsValid()) Walker->Web->SetPlayerEye(S47Three::ToUE(EyePosition()));
				return;
			}
			S47TownRemodel::SetDoor(TEXT("radio"),TEXT("D1"),bBoothOpen);
			if(S47CalicheAccess::IsOpen(TEXT("Radio"))!=bFrontOpen)
			{
				S47CalicheAccess::SetOpenQuietly(TEXT("Radio"),bFrontOpen);
				S47TownRemodel::PoseMainDoor(TEXT("Radio"),bFrontOpen?1.:0.);
			}
			if(Walker.IsValid())
			{
				Walker->Pos=OldPos; Walker->MoveFrom=OldMoveFrom; Walker->FloorY=OldFloor; Walker->Yaw=OldYaw; Walker->Pitch=OldPitch;
				if(Walker->Web.IsValid()) Walker->Web->SetPlayerEye(S47Three::ToUE(EyePosition()));
			}
		}
	};
}

bool S47BroadcastErrand::Active() {return bErrand;}
TSharedRef<SWidget> S47BroadcastErrand::Make(AS47Walker* W,ACameraActor* C,bool bCoffee,TFunction<void(bool)> Return,TFunction<void(int32)> Zone,
	bool bFromStudioWalk,bool bBrowseOnly,TFunction<void()> TickFloor)
{
	return SNew(SBroadcastErrand).Walker(W).Camera(C).Coffee(bCoffee).FromStudioWalk(bFromStudioWalk).BrowseOnly(bBrowseOnly)
		.Return(MoveTemp(Return)).Zone(MoveTemp(Zone)).TickFloor(MoveTemp(TickFloor));
}
