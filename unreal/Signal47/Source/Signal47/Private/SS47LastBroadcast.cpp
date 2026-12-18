#include "SS47LastBroadcast.h"
#include "S47BroadcastFaceplate.h"
#include "S47GameStyle.h"
#include "S47Image.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Widgets/Images/SImage.h"
#include "S47Gamepad.h"
#include "S47LastBroadcastAudio.h"
#include "S47Freeform.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SSlider.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	using namespace S47Game;
	using FWidget = TSharedRef<SWidget>;

	struct FCall
	{
		const TCHAR* Name;
		const TCHAR* Role;
		const TCHAR* Time;
		const TCHAR* Questions[4];
		const TCHAR* Lines[5];
		const TCHAR* Document;
		const TCHAR* FiledText;
		const TCHAR* Routes[2];
		int32 SafeRoute;
		int32 People;
	};

	const FCall Calls[] = {
		{TEXT("Pilar Ortiz"), TEXT("Irrigation crew"), TEXT("23:42"),
			{TEXT("Who is in the second truck?"), TEXT("What can you see in the mirrors?"), TEXT("Read the nearest gatepost."), TEXT("Cover one mirror. What changes?")},
			{TEXT("There's somebody waving us down at the canal intake. I can see him in both mirrors, but there's nobody in the road."),
			 TEXT("Two trucks, one behind the other. My brother lost his handset. He's got your station on in the cab."),
			 TEXT("The man at the water is wearing my brother's coat. My brother is right behind me. I can see him banging on the glass."),
			 TEXT("We're beside a cattle grid. I can read the white letter N on the gatepost from here."),
			 TEXT("When I cover the left mirror he waves in the right one instead. The water under him hasn't moved.")},
			TEXT("Acequia gate roster / 4 May"), TEXT("White N marks the north cattle grid. Lift the latch for the service road. South intake gate demolished in March. Public works trucks monitor 1420 when field handsets fail.\n\nP. Ortiz, gate book: White relay van parked by the north grid. Rear doors open."), {TEXT("North cattle grid"), TEXT("South intake gate")}, 0, 2},
		{TEXT("Ben Montoya"), TEXT("Night custodian"), TEXT("23:49"),
			{TEXT("Who can hear this phone?"), TEXT("What are you carrying?"), TEXT("Turn down the porch radio."), TEXT("Which door takes that key?")},
			{TEXT("I'm calling from a wall phone behind the laundry. I heard my own voice on the radio asking them to open up."),
			 TEXT("I've got the listening end of the county wire patched into this phone. The porch loudspeaker carries 1420 all night."),
			 TEXT("There's a square brass key on my ring. Somebody outside keeps offering me another one through the letter slot."),
			 TEXT("I just turned the porch radio down. The voice outside turned down with it. You can still hear me on the wire, can't you?"),
			 TEXT("The square key turns the pump-room lock. I can reach it through the linen passage without stepping outdoors.")},
			TEXT("Laundry key register / maintenance"), TEXT("Presidio Laundry. Square brass key opens the pump room off the linen passage. Porch PA receives local AM. County wire has its own copper pair to the back wall phone.\n\n23:37. Vela missed the scheduled line test. His initials stop here."), {TEXT("Porch speaker"), TEXT("Pump room")}, 1, 1},
		{TEXT("Etta Luna"), TEXT("School bus driver"), TEXT("23:56"),
			{TEXT("Are all the children with you?"), TEXT("Describe the yard."), TEXT("Can you signal the missing child?"), TEXT("Check the bell across the yard.")},
			{TEXT("I'm walking the last children off the bus. Something with my face is sitting in the driver's seat. Its hands are on the horn."),
			 TEXT("Three kids are holding my belt. The last one ran toward the yard lamp with a little radio pressed to his ear."),
			 TEXT("I can see a brick wall and a steel hatch. A bell keeps ringing in the glass waiting room across the yard."),
			 TEXT("I'll stand at the mouth of the brick passage. If you get on the air, the boy can follow my whistle from the lamp."),
			 TEXT("The bell in the waiting room is swinging, but its clapper is on the pavement out here beside me.")},
			TEXT("Caliche school transfer slip / bay 3"), TEXT("Shelter drill. Use the brick passage to the county basement. Glass waiting room condemned, bell disconnected. School radio club issued pocket sets on 1420 for the walk home.\n\nBus radio log: two carriers beating against each other. Both gone one notch off 1420."), {TEXT("Brick passage"), TEXT("Glass waiting room")}, 0, 5},
	};

	enum class EJack { Cue, County, Air };
	enum class EPage { Desk, Files, Mixer, Board, Route, Receipt, Twins, Compare, Photo, Decision, Close, Exit, Supply, Programme, Hold, Zoom, Quiet, Advance };
	enum class EVerdict { None, Witness, OpenFile, BorrowedVoice, CutPair };
	struct FFourth
	{
		int32 Genuine=1; // Exchange jack B on the first take. The next take crosses the pair.
		int32 Monitor=INDEX_NONE;
		int32 HeardMask=0, TapeMask=0, LastTape=INDEX_NONE;
		int32 Choice=INDEX_NONE;
		bool bAskedForRoomTone=false, bPulseComplete=false;
		double PendingPulse=0.;
		EVerdict Verdict=EVerdict::None;

		bool Audition(int32 Jack,bool Room)
		{
			if (Verdict!=EVerdict::None || (Jack!=0 && Jack!=1)) return false;
			PendingPulse=0.;
			bPulseComplete=false;
			Monitor=Jack;
			bAskedForRoomTone=Room;
			return true;
		}
		void CuePulse(double Duration)
		{
			// End of the first complete three-pulse sequence in the shipped 24 kHz recordings.
			const double End=bAskedForRoomTone ? 3.765 : 1.055;
			PendingPulse=Duration>=End ? End : 0.;
		}
		bool HearThrough(double Playhead)
		{
			if (PendingPulse<=0. || Playhead<PendingPulse) return false;
			PendingPulse=0.;
			bPulseComplete=true;
			HeardMask|=1<<Monitor;
			return true;
		}
		bool FileTape(int32 Tape)
		{
			if (Tape<0 || Tape>2 || Verdict!=EVerdict::None) return false;
			LastTape=Tape; TapeMask|=1<<Tape;
			return true;
		}
		bool Decide(int32 Jack)
		{
			if (!TapeMask || Verdict!=EVerdict::None || Jack<0 || Jack>2) return false;
			Choice=Jack;
			if (Jack==2) Verdict=EVerdict::CutPair;
			else if (Jack!=Genuine) Verdict=EVerdict::BorrowedVoice;
			else Verdict=(TapeMask&1) && HeardMask==3 ? EVerdict::Witness : EVerdict::OpenFile;
			return true;
		}
		void Replay()
		{
			const int32 Next=1-Genuine;
			*this=FFourth();
			Genuine=Next;
		}
		const TCHAR* Title() const
		{
			switch (Verdict)
			{
			case EVerdict::Witness: return TEXT("THE COUNTY WITNESS");
			case EVerdict::OpenFile: return TEXT("AN OPEN FILE");
			case EVerdict::BorrowedVoice: return TEXT("THE BORROWED VOICE");
			case EVerdict::CutPair: return TEXT("CLOSED CIRCUIT");
			default: return TEXT("UNFILED");
			}
		}
		const TCHAR* Return() const
		{
			switch (Verdict)
			{
			case EVerdict::Witness: return TEXT("Ruiz brought Pilar home from the relay booth. Both line checks and the reference reel went into Vela's homicide file. The same Signal 47 trace was on the abandoned jack.");
			case EVerdict::OpenFile: return TEXT("Ruiz found Pilar alive. The desk had no complete comparison of the paired lines against the reference. Vela's file remains open with a witness and an unverified carrier.");
			case EVerdict::BorrowedVoice: return TEXT("The van found a loudspeaker wired to the empty booth. It was speaking in Pilar's voice. The other connection dropped. County lost contact with its witness.");
			case EVerdict::CutPair: return TEXT("Both jacks went dark. Ruiz held the van at the station. The imitation stayed off the county wire. Pilar never reached the desk again.");
			default: return TEXT("");
			}
		}
	};

	enum class EStock { Empty, C60, Reel };

	struct FAirLog
	{
		double Clock = 23*3600.+42*60.;
		double DeskSeconds=0., ProtectedSeconds=0., ReceiptTime=-1., DispatchOpened=-1.;
		EStock Medium=EStock::Empty;
		bool Purchased=false, Coffee=false, Requested=false, Fulfilled=false, Thanked=false, Armed=false, ComparedReceipt=false;
		int32 LateMask=0;
		int32 PendingLine=INDEX_NONE, RecordedLine=INDEX_NONE;
		double ClipLength=0.;

		void Step(double RealSeconds,bool Protected)
		{
			if (!FMath::IsFinite(RealSeconds) || RealSeconds<=0.) return;
			Clock=FS47FreeformSession::AdvanceClock(Clock,.5*RealSeconds);
			if (Protected) ProtectedSeconds+=RealSeconds;
			else DeskSeconds+=RealSeconds;
		}
		bool StampSale()
		{
			if (Purchased) return false;
			Purchased=true; Requested=true; ReceiptTime=Clock;
			return true;
		}
		bool CompareReceipt(int32 Ticket)
		{
			if (Ticket!=2 || !Purchased || ReceiptTime<23*3600.+42*60. || ComparedReceipt) return false;
			ComparedReceipt=true;
			return true;
		}
		void FileCarbon(int32 Ticket)
		{
			if (Ticket>=0 && Ticket<UE_ARRAY_COUNT(Calls) && DispatchOpened>=0. && DeskSeconds-DispatchOpened>90.)
				LateMask|=1<<Ticket;
		}
		bool Thread(EStock New)
		{
			if (Medium!=EStock::Empty || New==EStock::Empty || (New==EStock::C60 && !Purchased)) return false;
			Medium=New; Armed=true;
			return true;
		}
		void Capture(int32 Ticket,int32 Line,double Length)
		{
			PendingLine=(Armed && Ticket==1 && Line>=0 && Length>0.) ? Line : INDEX_NONE;
			ClipLength=Length;
		}
		bool CompleteCapture(double Played)
		{
			if (PendingLine==INDEX_NONE || Played<ClipLength) return false;
			RecordedLine=PendingLine; PendingLine=INDEX_NONE;
			return true;
		}
		static FString Stamp(double Seconds)
		{
			const int32 Minute=(FMath::FloorToInt(Seconds/60.))%(24*60);
			return FString::Printf(TEXT("%02d:%02d"),Minute/60,Minute%60);
		}
		void SkipTo(int32 Next)
		{
			constexpr double Slots[]={23*3600.+42*60.,23*3600.+49*60.,23*3600.+56*60.,86400.+7*60.};
			if (Next>=0 && Next<UE_ARRAY_COUNT(Slots)) Clock=FMath::Max(Clock,Slots[Next]);
		}
	};
	struct FEntry
	{
		EJack Jack = EJack::Cue;
		int32 Route = INDEX_NONE;
		int32 Reached = 0;
		int32 Asked = 0;
		bool Read = false;
		FString Return;
	};

	struct FBroadcast
	{
		int32 Ticket = 0;
		int32 Voice = 1;
		int32 Disc = 1;
		int32 Side = 0;
		int32 LastLine = 0;
		int32 Gaps = 0;
		bool Rolling = false;
		bool Answered = false;
		EJack Patch = EJack::Cue;
		FEntry Log[UE_ARRAY_COUNT(Calls)];
		FString Status;

		bool Finished() const { return Ticket == UE_ARRAY_COUNT(Calls); }
		bool Settled() const { return !Finished() && Log[Ticket].Route!=INDEX_NONE; }
		bool Available() const { return !Finished() && Answered && Log[Ticket].Route == INDEX_NONE; }
		bool OnDisc() const { return Rolling && Disc > 0; }
		int32 Total() const
		{
			int32 Count=0;
			for (const FEntry& Entry : Log) Count += Entry.Reached;
			return Count;
		}
		bool Answer()
		{
			if (Finished() || Answered) return false;
			Answered=true;
			LastLine=0;
			Status=TEXT("Caller in cue. Check the line, then patch your instructions.");
			return true;
		}
		bool CanAsk(int32 Question) const
		{
			if (!Available() || Question<0 || Question>=4) return false;
			const int32 Asked=Log[Ticket].Asked;
			return !(Asked & (1<<Question)) && (Question<2 || (Asked & (1<<(Question-2))));
		}
		void MonitorCut()
		{
			if (OnDisc()) Status=TEXT("The record covers the air while you work in cue.");
			else { ++Gaps; Status=TEXT("Silence on 1420. A record above CUT will cover the next cue."); }
		}
		bool Ask(int32 Question)
		{
			if (!CanAsk(Question)) return false;
			Log[Ticket].Asked |= (1<<Question);
			LastLine=Question+1;
			MonitorCut();
			return true;
		}
		void PullFile()
		{
			if (!Finished() && !Log[Ticket].Read)
			{
				Log[Ticket].Read=true;
				MonitorCut();
			}
		}
		bool Send(int32 Route)
		{
			if (!Available() || Route<0 || Route>1) return false;
			if (Patch==EJack::Cue) { Status=TEXT("Cue reaches your headphones. Patch the county wire or 1420 first."); return false; }
			if (!Voice) { Status=TEXT("Mic fader is at CUT. Raise it and send again."); return false; }
			if (Patch==EJack::Air && OnDisc() && (Disc==2 || Voice+Disc>2))
			{
				Status=TEXT("No readback. The record drowned your voice on 1420. Lower the record and repeat.");
				return false;
			}

			auto& Entry=Log[Ticket];
			Entry.Jack=Patch;
			Entry.Route=Route;
			const bool Air=Patch==EJack::Air;
			if (Route!=Calls[Ticket].SafeRoute)
			{
				static const TCHAR* Lost[]={TEXT("County found both trucks empty at the intake. The lock on the gate was still welded shut."),
					TEXT("Ben unlocked the porch. His key ring came back on the laundry belt. The county could not locate him."),
					TEXT("Five sets of tracks end at the waiting room glass. The county left all five names on the missing sheet.")};
				Entry.Return=Lost[Ticket];
			}
			else if (Ticket==0)
			{
				Entry.Reached=Air ? 2 : 1;
				Entry.Return=Air ? TEXT("Both trucks cleared the north grid. Pilar's brother heard the call on his dash radio.")
					: TEXT("Pilar cleared the grid. The second truck missed the turn. Its handset was still dead.");
			}
			else if (Ticket==1)
			{
				Entry.Reached=Air ? 0 : 1;
				Entry.Return=Air ? TEXT("The porch speaker carried your directions. Ben heard his own voice at the pump-room door before the wire went quiet.")
					: TEXT("Ben closed the pump room from inside. Deputy Ruiz collected him from the linen passage at 00:18.");
			}
			else
			{
				Entry.Reached=Air ? 5 : 4;
				Entry.Return=Air ? TEXT("Etta and all four children reached the basement. The boy at the lamp heard you on his pocket set.")
					: TEXT("Etta and the three children beside her found the basement. The boy at the yard lamp never heard the call.");
			}
			Status=Entry.Return;
			return true;
		}
		bool Advance()
		{
			if (Finished() || Log[Ticket].Route==INDEX_NONE) return false;
			++Ticket;
			Patch=EJack::Cue;
			Answered=false;
			LastLine=0;
			Status=Finished() ? TEXT("Two lamps came up together. Both callers asked for Pilar's line.") : TEXT("The next line is ringing in cue.");
			return true;
		}
	};

	enum class EInstrument { Phone, Console, Files, Teletype, Mixer, Exit };

	EPage InstrumentPage(EInstrument Tool,const FBroadcast& Show,const FFourth& Pair,const FAirLog& Air,
		bool ReturnRead,bool Held,bool Interval)
	{
		switch (Tool)
		{
		case EInstrument::Phone:
			if (Show.Finished()) return Pair.Verdict==EVerdict::None?EPage::Twins:EPage::Quiet;
			if (Show.Settled()) return EPage::Quiet;
			return Held?EPage::Hold:EPage::Desk;
		case EInstrument::Console:
			if (Show.Finished()) return Pair.Verdict==EVerdict::None?EPage::Decision:EPage::Quiet;
			if (Show.Settled() && ReturnRead)
				return Show.Ticket==0 && Air.Medium==EStock::Empty?EPage::Supply:EPage::Advance;
			return Show.Available() && !Held?EPage::Board:EPage::Quiet;
		case EInstrument::Files: return Show.Finished()?EPage::Compare:EPage::Files;
		case EInstrument::Teletype:
			if (Pair.Verdict!=EVerdict::None) return EPage::Close;
			return Show.Settled()?EPage::Receipt:EPage::Quiet;
		case EInstrument::Mixer: return Interval?EPage::Programme:EPage::Mixer;
		case EInstrument::Exit: return EPage::Exit;
		}
		return EPage::Quiet;
	}

	const TCHAR* JackName(EJack Jack)
	{
		if (Jack==EJack::Air) return TEXT("1420 AIR");
		return Jack==EJack::County ? TEXT("COUNTY WIRE") : TEXT("CUE ONLY");
	}
	FWidget Print(const FString& Value,const FSlateFontInfo& Font,FLinearColor Color)
	{
		return SNew(STextBlock).Text(FText::FromString(Value)).Font(Font).ColorAndOpacity(Color).AutoWrapText(true);
	}
	FWidget Panel(FWidget Inside,FLinearColor Surface,float Padding)
	{
		return SNew(SBorder).BorderImage(Box(Surface,C(0x776d52),1,3)).Padding(Padding)[Inside];
	}

	class SDacVu : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SDacVu) {} SLATE_ATTRIBUTE(float, Level) SLATE_END_ARGS()
		void Construct(const FArguments& Args) { Level=Args._Level; ForceVolatile(true); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(170,66); }
		virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
			int32 L,const FWidgetStyle&,bool) const override
		{
			const FVector2f Size=G.GetLocalSize(), Pivot(Size.X*.5f,Size.Y*1.14f);
			auto Point=[Pivot,Size](float Mark,float Radius) {
				const float Theta=FMath::DegreesToRadians(FMath::Lerp(-62.f,62.f,Mark));
				return Pivot+FVector2f(FMath::Sin(Theta)*Size.X*.48f,-FMath::Cos(Theta)*Size.Y)*Radius;
			};
			auto Stroke=[&](FVector2f A,FVector2f B,FLinearColor Colour,float Thickness) {
				FSlateDrawElement::MakeLines(Out,L,G.ToPaintGeometry(),TArray<FVector2f>{A,B},ESlateDrawEffect::None,Colour,true,Thickness);
			};
			for (int32 I=0;I<=12;++I)
			{
				const float Mark=I/12.f;
				const auto Tone=I>=10?C(0xb34325):C(0x463c2c);
				Stroke(Point(Mark,.87f),Point(Mark,I%2?.94f:1.f),Tone,I%2?1.f:2.f);
				if (I<12) Stroke(Point(Mark,.87f),Point((I+1)/12.f,.87f),Tone,1.f);
			}
			const float Needle=FMath::Sqrt(FMath::Clamp(Level.Get(0.f),0.f,1.f));
			Stroke(Point(Needle,.22f),Point(Needle,.96f),C(0x9d301e),2.5f);
			return L;
		}
	private:
		TAttribute<float> Level;
	};

	class SS47LastBroadcast : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47LastBroadcast) {}
			SLATE_ARGUMENT(TFunction<void()>, Exit)
			SLATE_ARGUMENT(TFunction<void()>, PutDown)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			Exit=Args._Exit;
			Floor=Args._PutDown;
			LastClockSample=FPlatformTime::Seconds();
			bBackgroundRoute=FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) && FParse::Param(FCommandLine::Get(),TEXT("S47GamepadBackgroundTest"));
			bWindowActive=FSlateApplication::Get().IsActive();
			bClockLog=FParse::Param(FCommandLine::Get(),TEXT("S47BroadcastClockLog"));
			FSlateApplication::Get().OnApplicationActivationStateChanged().AddSP(SharedThis(this),&SS47LastBroadcast::WindowActive);
			Session.Status=TEXT("Relief operator, take the ringing line. County can hear your instructions on the wire or on 1420.");
			Levels();
			StartProgram(); Audio.Ring(true);
		}
		virtual bool SupportsKeyboardFocus() const override { return true; }
		virtual void Tick(const FGeometry& Geometry,double Time,float Delta) override
		{
			SCompoundWidget::Tick(Geometry,Time,Delta);
			if (ToolOpen) { TickDesk(); CheckPulse(); }
		}
		virtual FReply OnKeyDown(const FGeometry& Geo,const FKeyEvent& Event) override
		{
			const FKey Key=Event.GetKey();
			if (Key==EKeys::Escape || Key==EKeys::Gamepad_FaceButton_Right || Key==EKeys::BackSpace)
			{
				if (!Event.IsRepeat()) Back();
				return FReply::Handled();
			}
			if (Key==EKeys::Enter || Key==EKeys::SpaceBar || Key==EKeys::Gamepad_FaceButton_Bottom)
			{
				if (!Event.IsRepeat()) Press(Selected);
				return FReply::Handled();
			}
			if (Key==EKeys::Tab) { Move(Event.IsShiftDown() ? -1 : 1); return FReply::Handled(); }
			if (Key==EKeys::Up || Key==EKeys::W || Key==EKeys::Gamepad_DPad_Up) { Move(-2); return FReply::Handled(); }
			if (Key==EKeys::Down || Key==EKeys::S || Key==EKeys::Gamepad_DPad_Down) { Move(2); return FReply::Handled(); }
			if (Key==EKeys::Left || Key==EKeys::A || Key==EKeys::Gamepad_DPad_Left) { Horizontal(-1); return FReply::Handled(); }
			if (Key==EKeys::Right || Key==EKeys::D || Key==EKeys::Gamepad_DPad_Right) { Horizontal(1); return FReply::Handled(); }
			return SCompoundWidget::OnKeyDown(Geo,Event);
		}
		virtual FNavigationReply OnNavigation(const FGeometry& Geo,const FNavigationEvent& Event) override
		{
			switch (Event.GetNavigationType())
			{
			case EUINavigation::Up: Move(-2); break;
			case EUINavigation::Down: Move(2); break;
			case EUINavigation::Left: Horizontal(-1); break;
			case EUINavigation::Right: Horizontal(1); break;
			case EUINavigation::Previous: Move(-1); break;
			case EUINavigation::Next: Move(1); break;
			default: return SCompoundWidget::OnNavigation(Geo,Event);
			}
			return FNavigationReply::Stop();
		}
		bool Settled() const
		{
			return Session.Settled();
		}
		bool NeedBlank() const
		{
			return Settled() && Session.Ticket==0 && ReturnRead && Air.Medium==EStock::Empty;
		}
		bool CanAudit() const
		{
			return Session.Finished() && Fourth.Verdict==EVerdict::None && Session.OnDisc();
		}
		bool CanShop(bool Coffee) const
		{
			if (Leaving || bInStore || !Session.OnDisc()) return false;
			if (Coffee) return Settled() && ReturnRead && Session.Ticket==1 && Air.Purchased && !Air.Coffee;
			return NeedBlank() && !Air.Purchased && Audio.RecordIndexNow()==2;
		}
		bool BeginTrip(bool Coffee)
		{
			if (!CanShop(Coffee) || ToolOpen) return false;
			TickClock();
			bInStore=true; CoffeeTrip=Coffee; LastExcursion=Air.DeskSeconds+Air.ProtectedSeconds; TripClock=Air.Clock;
			return true;
		}
		void ListenZone(int32 Zone)
		{
			if (Leaving) return;
			TickClock();
			if (Zone>=0 && Zone<=2) Audio.Listening(Zone==0?EDacListening::Studio:Zone==1?EDacListening::Street:EDacListening::Store);
			if (Zone==3 && bInStore && !CoffeeTrip && Air.StampSale())
			{
				Audio.RequestLine(0);
				UE_LOG(LogTemp,Display,TEXT("S47 Dead Air County C-60 receipt stamped %s"),*FAirLog::Stamp(Air.ReceiptTime));
			}
			if (Zone==4) { Audio.RequestLine(2); Session.Status=TEXT("At the freezer, a customer hums the station ID a beat early."); }
		}
		void EndTrip(bool Coffee,bool Success)
		{
			if (!bInStore || Coffee!=CoffeeTrip || Leaving) return;
			TickClock();
			bInStore=false;
			if (Coffee && Success) Air.Coffee=true;
			Audio.Listening(EDacListening::Studio);
			const double Travel=Air.DeskSeconds+Air.ProtectedSeconds-LastExcursion;
			Session.Status=FString::Printf(TEXT("%s. Now on air: %s, %.0f s in."),Coffee?
				(Success?TEXT("Coffee collected"):TEXT("Back from the shop")):Air.Purchased?TEXT("Blank C-60 received"):TEXT("Returned without a cassette"),Playing(),Audio.RecordElapsed());
			if (Coffee) LastCoffeeReturn=Session.Status;
			UE_LOG(LogTemp,Display,TEXT("S47 Dead Air County store return: coffee=%d bought=%d real=%.3f air=%.3f freeform=%.3f record=%d position=%.3f"),
				Coffee,Air.Purchased,Travel,Air.Clock-TripClock,FS47FreeformSession::AdvanceClock(TripClock,Travel)-TripClock,Audio.RecordIndexNow(),Audio.RecordElapsed());
		}
		void FileReel(int32 Tape)
		{
			if (!CanAudit() || !Fourth.FileTape(Tape)) return;
			Session.Status=TEXT("Bench audition filed. Compare the two phone jacks and sign the dispatch at the console.");
			UE_LOG(LogTemp,Display,TEXT("S47 Dead Air County physical reel filed %d"),Tape);
		}
		FString Aim() const
		{
			if (Fourth.Verdict!=EVerdict::None) return TEXT("Final return at the teletype. Read the county report.");
			if (Session.Finished())
			{
				if (!Fourth.HeardMask) return TEXT("Two phone lamps are ringing. Compare both voices at the telephone.");
				if (!Session.OnDisc() && !Fourth.TapeMask) return TEXT("Start a cover record at the turntable before auditioning the archive reels.");
				if (!Fourth.TapeMask) return TEXT("Archive: take a reel from the shelf and play it at the bench. The county case file is in the rack.");
				return TEXT("Compare the recorded relay with both phone jacks. Sign one jack at the dispatch console.");
			}
			if (NeedBlank())
			{
				if (Air.Purchased) return TEXT("Fresh C-60: load it in the console drawer before the next call.");
				if (CanShop(false)) return TEXT("The long cut covers you. Walk across the street for a C-60 or thread the reserve at the console.");
				return TEXT("No blank cassette. Cue Last Water at the turntable, or thread the reserve reel at the console.");
			}
			if (Settled() && ReturnRead)
			{
				if (Session.Ticket==1 && Air.Requested && !Air.Thanked)
					return TEXT("Open the next line at the console, or play the shop B-side and take the callback at the phone.");
				return TEXT("County return filed. Open the next line at the dispatch console.");
			}
			if (Settled()) return TEXT("County return ready. Take the carbon off the teletype in the control room.");
			if (!Session.Answered) return FString::Printf(TEXT("Telephone ringing: answer line %s at the exchange."),Session.Ticket%2?TEXT("B"):TEXT("A"));
			if (bHeld) return FString::Printf(TEXT("%s is on hold at the telephone. You can read the county file or set the mix."),Calls[Session.Ticket].Name);
			return Session.Patch==EJack::Cue ? TEXT("Caller in headphones. Ask at the phone, check the county file, then patch the dispatch console.") :
				FString::Printf(TEXT("Dispatch console: %s is patched. Give the caller directions when ready."),JackName(Session.Patch));
		}
		void SetDown()
		{
			if (!ToolOpen) return;
			TickClock();
			if (Page==EPage::Twins) EndTwinMonitoring();
			ToolOpen=false;
			UE_LOG(LogTemp,Display,TEXT("S47 Dead Air County put down %s"),*Instrument.ToString());
			Instrument=NAME_None;
			if (Floor) Floor();
		}
		bool UseTool(FName Name)
		{
			if (Leaving || ToolOpen || bInStore) return false;
			EInstrument Tool;
			if (Name==TEXT("phone")) Tool=EInstrument::Phone;
			else if (Name==TEXT("console")) Tool=EInstrument::Console;
			else if (Name==TEXT("mixer")) Tool=EInstrument::Mixer;
			else if (Name==TEXT("files")) Tool=EInstrument::Files;
			else if (Name==TEXT("teletype")) Tool=EInstrument::Teletype;
			else if (Name==TEXT("exit")) Tool=EInstrument::Exit;
			else return false;
			const EPage Shelf=InstrumentPage(Tool,Session,Fourth,Air,ReturnRead,bHeld,IntervalOn);
			if (Shelf==EPage::Files) Session.PullFile();
			TickClock(); ToolOpen=true; Instrument=Name;
			UE_LOG(LogTemp,Display,TEXT("S47 Dead Air County physical tool %s"),*Instrument.ToString());
			Open(Shelf);
			return true;
		}

		void TickWhileWalking() { if (!ToolOpen && !Leaving) TickDesk(); }
	private:
		struct FControl { FString Label; TFunction<void()> Action; };
		FBroadcast Session;
		FFourth Fourth;
		TFunction<void()> Floor;
		FName Instrument;
		bool ToolOpen=false,ReturnRead=false,CoffeeTrip=false,IntervalOn=false;
		double TripClock=0.;
		FAirLog Air;
		double LastClockSample=0., SpokenDuration=0., LastExcursion=0., RequestPlayhead=-1.,ProgramEnd=0.,DispatchLead=0.;
		bool bInStore=false,bHeld=false,bPlayingRecording=false,bWindowActive=true,bBackgroundRoute=false,bReceiptReply=false,bClockLog=false;
		FString LastCoffeeReturn;
		EPage ZoomHome=EPage::Files;
		EPage Page=EPage::Desk;
		int32 Selected=0;
		TArray<FControl> Controls;
		int32 PhoneActions[2]={INDEX_NONE,INDEX_NONE};
		TFunction<void()> Exit;
		FS47LastBroadcastAudio Audio;
		TSharedPtr<SVerticalBox> Copy;
		bool Leaving=false;

		void StartProgram()
		{
			Audio.StationID(); Session.Side=0; Session.Rolling=true;
		}
		void WindowActive(bool Active)
		{
			TickClock();
			bWindowActive=Active;
		}
		void TickClock()
		{
			const double Now=FPlatformTime::Seconds();
			const double Elapsed=Now-LastClockSample;
			LastClockSample=Now;
			if ((!bWindowActive && !bBackgroundRoute) || (ToolOpen && (Page==EPage::Close || Page==EPage::Exit)) || Fourth.Verdict!=EVerdict::None) return;
			const bool Reading=ToolOpen && (Page==EPage::Files || Page==EPage::Photo || Page==EPage::Compare ||
				Page==EPage::Zoom || Page==EPage::Receipt || Page==EPage::Twins);
			const bool Speech=Session.Voice>0 && SpokenDuration>0. && Audio.CallerTransport()<SpokenDuration;
			Air.Step(Elapsed,(Reading || Speech) && !bInStore);
		}
		void RecoverRecording()
		{
			if (Air.CompleteCapture(Audio.CallerTransport()))
				UE_LOG(LogTemp,Display,TEXT("S47 Dead Air County recorded Ben line %d on %s"),Air.RecordedLine,MediumName());
		}
		void TickDesk()
		{
			TickClock();
			if (IntervalOn && (!ToolOpen || Page==EPage::Programme) && Air.Clock>=ProgramEnd) { NextLine(); return; }
			RecoverRecording();
			if (SpokenDuration>0. && Audio.CallerTransport()>=SpokenDuration) SpokenDuration=0.;
			if (Air.Requested && !Air.Fulfilled)
			{
				if (Audio.RecordIndexNow()!=1 || Session.Disc==0) RequestPlayhead=-1.;
				else
				{
					const double Position=Audio.RecordElapsed();
					if (RequestPlayhead<0. || Position<RequestPlayhead) RequestPlayhead=Position;
					if (Position-RequestPlayhead>=4.) { Air.Fulfilled=true; UE_LOG(LogTemp,Display,TEXT("S47 Dead Air County local request aired")); }
				}
			}
		}
		const TCHAR* MediumName() const { return Air.Medium==EStock::C60 ? TEXT("C-60 cassette") : TEXT("station reserve reel"); }
		void Speak(int32 LineIndex)
		{
			RecoverRecording(); bPlayingRecording=bReceiptReply=false;
			SpokenDuration=Audio.Caller(Session.Ticket,LineIndex);
			Air.Capture(Session.Ticket,LineIndex,SpokenDuration);
		}
		void HoldCall()
		{
			RecoverRecording(); Air.PendingLine=INDEX_NONE; SpokenDuration=0.;
			Audio.StopCaller(); bHeld=true; Open(EPage::Hold);
		}
		void Hold()
		{
			Section(Session.Finished()?TEXT("TWO JACKS  /  HOLD"):TEXT("COUNTY LINE  /  HOLD"));
			PhoneActions[Session.Finished()?FMath::Max(0,Fourth.Monitor):Session.Ticket%2]=Controls.Num();
			Line(Session.Finished()?TEXT("Both connections held. Return to headphones.")
				: FString::Printf(TEXT("%s on hold. Resume the connection."),Calls[Session.Ticket].Name),Paper());
			Add(TEXT("Return to headphones"),[this]{bHeld=false; Open(Session.Finished()?EPage::Twins:EPage::Desk);});
			Add(TEXT("Set receiver down"),[this]{SetDown();});
		}
		void LongCut()
		{
			Session.Disc=1; Levels(); Session.Rolling=Audio.Record(2);
			Session.Status=Session.Rolling ? TEXT("Last Water at Caliche is on the air. The exchange holds the next call.")
				: TEXT("The long cut did not start. The reserve reel is in the drawer.");
			Open(EPage::Mixer);
		}
		void PlayRequest()
		{
			if (!Air.Requested) return;
			Session.Disc=1; Levels(); Session.Side=1; Session.Rolling=Audio.Record(1);
			RequestPlayhead=Audio.RecordElapsed();
			Session.Status=TEXT("Playing Waltz for a Missing Calf for Caliche Service.");
			Open(Page);
		}
		void Thanks()
		{
			TickDesk();
			if (!Air.Fulfilled) Session.Status=TEXT("The clerk is waiting for the B-side on the shop radio.");
			else if (!Air.Thanked && Audio.RequestLine(1)>0.)
			{
				Air.Thanked=true;
				Session.Status=TEXT("CALICHE SERVICE: That's the side I meant. We heard it clear across the street. Thanks for playing it.");
				UE_LOG(LogTemp,Display,TEXT("S47 Dead Air County cashier called back"));
			}
			Open(Page);
		}
		void NextLine()
		{
			if (!Session.Advance()) return;
			Audio.StopCaller(); bPlayingRecording=false; SpokenDuration=0.; bHeld=bReceiptReply=false;
			IntervalOn=ReturnRead=false; Audio.Ring(true); SetDown();
		}
		void PlayCapture()
		{
			if (Air.RecordedLine<0) return;
			Air.PendingLine=INDEX_NONE; bPlayingRecording=true;
			SpokenDuration=Audio.Caller(1,Air.RecordedLine);
			Open(Page);
		}
		void Supply()
		{
			Section(TEXT("ENGINEER'S DRAWER  /  LAST BLANK USED"));
			if (!Air.Purchased)
			{
				Line(TEXT("Ben's next call needs a fresh recording. Station petty cash covers a blank C-60 across the street. Or thread the spare reel here in the studio."),Paper());
				Line(TEXT("For the shop, cue Last Water at the turntable and walk out through reception."),Paper(),17);
				Add(TEXT("Thread reserve reel"),[this]{if (Air.Thread(EStock::Reel)) NextLine();});
				Add(TEXT("Close drawer"),[this]{SetDown();});
			}
			else
			{
				Line(FString::Printf(TEXT("Caliche Service  /  %s. One sealed C-60, paid from petty cash. Load it for the laundry call."),*FAirLog::Stamp(Air.ReceiptTime)),Paper());
				Add(TEXT("Load blank cassette"),[this]{if (Air.Thread(EStock::C60)) NextLine();});
				Add(TEXT("Close drawer"),[this]{SetDown();});
			}
		}
		void Programme()
		{
			Section(TEXT("TRANSCRIBED PROGRAM  /  COUNTY LINE"));
			Line(TEXT("The recorded interval covers the air until the next scheduled call. Stay and listen or wind the program clock forward to the ring."),Paper());
			Add(TEXT("Skip to next ring"),[this]{Air.SkipTo(Session.Ticket+1); Air.Clock=FMath::Max(Air.Clock,ProgramEnd); NextLine();});
			Add(TEXT("Step away from turntable"),[this]{SetDown();});
		}

		void Levels()
		{
			static const float VoiceGain[]={0.f,.74f,1.f}, DiscGain[]={0.f,.22f,.88f};
			Audio.SetCallerGain(VoiceGain[Session.Voice]);
			Audio.SetRecordGain(DiscGain[Session.Disc]);
		}
		void Open(EPage Next,int32 Focus=0)
		{
			if (Next!=Page)
			{
				TickClock();
				if (bClockLog)
				{
					auto Name=[](EPage P)->const TCHAR* {switch(P) {
						case EPage::Desk: return TEXT("Desk"); case EPage::Files: return TEXT("Files"); case EPage::Zoom: return TEXT("Zoom");
						case EPage::Photo: return TEXT("Photo"); case EPage::Compare: return TEXT("Compare"); case EPage::Receipt: return TEXT("Receipt");
						case EPage::Mixer: return TEXT("Mixer"); case EPage::Supply: return TEXT("Supply"); case EPage::Programme: return TEXT("Programme");
						default: return TEXT("Other");}};
					UE_LOG(LogTemp,Display,TEXT("S47 broadcast clock: %s -> %s desk=%.3f protected=%.3f air=%.3f"),Name(Page),Name(Next),Air.DeskSeconds,Air.ProtectedSeconds,Air.Clock);
				}
			}
			if (Next==EPage::Zoom && Next!=Page) ZoomHome=Page;
			Page=Next;
			Selected=Focus;
			Build();
		}
		void Back() { SetDown(); }
		void Leave()
		{
			if (Leaving) return;
			Leaving=true;
			Audio.Stop();
			if (Exit) Exit();
		}
		void Move(int32 Distance)
		{
			if (Controls.IsEmpty()) return;
			const int32 N=Controls.Num();
			if (FMath::Abs(Distance)==2 && N>2)
			{
				const int32 Column=Selected%2;
				const int32 Count=(N+1-Column)/2;
				Selected=Column+2*((Selected/2+(Distance>0?1:-1)+Count)%Count);
			}
			else Selected=(Selected+(Distance>0?1:-1)+N)%N;
		}
		void Horizontal(int32 Direction)
		{
			if (Page==EPage::Mixer && (Selected==2 || Selected==3))
				SetPot(Selected==2, (Selected==2 ? Session.Voice : Session.Disc)+Direction);
			else Move(Direction);
		}
		void SetPot(bool Voice,int32 Value)
		{
			int32& Pot=Voice ? Session.Voice : Session.Disc;
			Pot=FMath::Clamp(Value,0,2);
			Levels();
		}
		void Press(int32 Index)
		{
			if (Leaving || !ToolOpen || !Controls.IsValidIndex(Index)) return;
			const auto Action=Controls[Index].Action;
			Action();
		}
		void Add(const FString& Label,TFunction<void()> Action) { Controls.Add({Label,MoveTemp(Action)}); }
		bool Carbon() const { return Page==EPage::Receipt || Page==EPage::Close; }
		void Line(const FString& Text,FLinearColor Colour,float Size=19.f)
		{
			if (Carbon()) Colour=Ink();
			Copy->AddSlot().AutoHeight().Padding(0,2)[Print(Text,Type(Size),Colour)];
		}
		void Section(const FString& Name)
		{
			Copy->AddSlot().AutoHeight().Padding(0,1,0,5)[Print(Name,Carbon()?Type(21):Term(24,1),Carbon()?C(0x85382d):C(0xf6c37e))];
		}
		void Desk()
		{
			const auto& Call=Calls[Session.Ticket];
			if (bHeld) { Hold(); return; }
			if (!Session.Answered)
			{
				Section(FString::Printf(TEXT("LINE %s  /  INCOMING"),Session.Ticket%2?TEXT("B"):TEXT("A")));
				Line(TEXT("Answer the flashing phone lamp."),Paper());
				PhoneActions[Session.Ticket%2]=Controls.Num();
				Add(FString::Printf(TEXT("Answer line %s"),Session.Ticket%2?TEXT("B"):TEXT("A")),[this]{
					if (Session.Answer()) { bHeld=false; Air.DispatchOpened=Air.DeskSeconds; Speak(0); }
					Open(EPage::Desk);
				});
				Add(TEXT("Step away from phone"),[this]{SetDown();});
				return;
			}
			Section(FString(Call.Name).ToUpper()+TEXT("   /   ")+Call.Role);
			Copy->AddSlot().AutoHeight()[SNew(STextBlock).Font(Term(16)).ColorAndOpacity(C(0xd1c3a9)).Text_Lambda([this]{return FText::FromString(FString::Printf(TEXT("COUNTY FILING WINDOW   %.0f s    /    held during replies and reading"),FMath::Max(0.,90.-(Air.DeskSeconds-Air.DispatchOpened))));})];
			Line(bReceiptReply ? EttaStatement() : Call.Lines[Session.LastLine],Paper(),22);
			for (int32 I=0;I<4;++I)
			{
				if (!Session.CanAsk(I)) continue;
				Add(Call.Questions[I],[this,I] {
					if (Session.Ask(I)) Speak(Session.LastLine);
					Open(EPage::Desk);
				});
			}
			Add(TEXT("Repeat last reply"),[this]{if(bReceiptReply) SpokenDuration=Audio.Caller(2,5); else Speak(Session.LastLine);});
			PhoneActions[Session.Ticket%2]=Controls.Num();
			Add(TEXT("Hold this line"),[this]{HoldCall();});
			if (Session.Ticket==2 && Air.Purchased && !Air.ComparedReceipt)
				Add(TEXT("Ask about the shop receipt"),[this]{
					if (!Air.CompareReceipt(Session.Ticket)) return;
					bReceiptReply=true;
					SpokenDuration=Audio.Caller(2,5);
					Session.Status=FString::Printf(TEXT("Till counterfoil %s. Etta heard the empty-shop report over the yard speaker. Added to the transfer slip."),*FAirLog::Stamp(Air.ReceiptTime));
					UE_LOG(LogTemp,Display,TEXT("S47 Dead Air County witness receipt compared: shop=%s | source=yard speaker"),*FAirLog::Stamp(Air.ReceiptTime));
					Open(EPage::Desk);
				});
		}
		static const TCHAR* EttaStatement()
		{
			return TEXT("I said the shop was empty after the late shift started. That's what the yard speaker told us. I couldn't see the register from the bus.");
		}
		void Files()
		{
			const auto& Call=Calls[Session.Ticket];
			Section(Page==EPage::Zoom ? TEXT("READING GLASS  /  COUNTY COPY") : TEXT("STATION FILE  /  COUNTY COPY"));
			const bool Zoom=Page==EPage::Zoom;
			auto Sheet=SNew(SVerticalBox);
			Sheet->AddSlot().AutoHeight().Padding(0,0,0,7)[Print(Call.Document,Type(Zoom?31:25),Ink())];
			Sheet->AddSlot().AutoHeight()[Print(Call.FiledText,Type(Zoom?27:22),Ink())];
			if (Session.Ticket==2)
				Sheet->AddSlot().AutoHeight().Padding(0,9,0,0)[Print(Air.ComparedReceipt?
					FString::Printf(TEXT("CORRECTION  /  Till stamped %s. Etta heard the empty-shop report on the yard speaker. She could not see the counter."),*FAirLog::Stamp(Air.ReceiptTime)):
					TEXT("E. Luna, transfer desk: Nobody traded at the service counter after the 23:42 shift change."),Type(Zoom?24:20),Ink())];
			if (Session.Ticket==1 && Air.Purchased) Sheet->AddSlot().AutoHeight().Padding(0,10,0,0)
				[Print(FString::Printf(TEXT("RECEIPT ENCLOSED  /  CALICHE SERVICE  /  %s  /  ONE BLANK C-60"),*FAirLog::Stamp(Air.ReceiptTime)),Term(19),C(0x156c66))];
			auto Spread=SNew(SHorizontalBox);
			if (Session.Ticket==0)
			{
				static const FSlateBrush* Gate=Picture(S47Image::FromFile(FPaths::ProjectContentDir()/TEXT("LastBroadcast/Art/north-gate.jpg")));
				Spread->AddSlot().FillWidth(.82f).VAlign(VAlign_Center).Padding(0,0,20,0)[SNew(SVerticalBox)
					+SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(Zoom?285.f:225.f)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SImage).Image(Gate)]]]
					+SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)[Print(TEXT("White N  /  north cattle grid"),Type(Zoom?24:20),Ink())]];
			}
			Spread->AddSlot().FillWidth(1)[Sheet];
			Copy->AddSlot().AutoHeight()[Panel(Spread,C(0xf0e2bb),20)];
			if (Zoom) { Add(TEXT("Put down reading glass"),[this]{Open(ZoomHome);}); return; }
			Add(TEXT("Put file away"),[this]{SetDown();});
			Add(TEXT("Enlarge evidence"),[this]{Open(EPage::Zoom);});
		}
		void Mixer()
		{
			Section(TEXT("PROGRAM MIX  /  STUDIO A"));
			Line(TEXT("A record at BED covers private cue. A record at FULL can bury a public announcement. The county wire bypasses the record bus."),Paper());
			Add(Session.Rolling ? TEXT("Stop turntable") : TEXT("Start turntable"),[this] {
				if (Session.Rolling) { Audio.Record(-1); Session.Rolling=false; }
				else { Session.Rolling=true; Audio.Record(Session.Side); }
				Open(EPage::Mixer,0);
			});
			Add(Session.Side ? TEXT("Cue side A") : TEXT("Cue side B"),[this]{
				Session.Side=1-Session.Side;
				if (Session.Rolling) Audio.Record(Session.Side);
				Open(EPage::Mixer,1);
			});
			Add(TEXT("Voice fader"),[this]{SetPot(true,(Session.Voice+1)%3);});
			Add(TEXT("Record fader"),[this]{SetPot(false,(Session.Disc+1)%3);});
			if (NeedBlank() && !Air.Purchased) Add(TEXT("Cue the long cut"),[this]{LongCut();});
			if (Air.Requested) Add(TEXT("Play requested B-side"),[this]{PlayRequest();});
			if (Settled() && ReturnRead && Session.Ticket==1) Add(TEXT("Recorded interval"),[this]{
				Session.Disc=1; Levels(); Session.Rolling=Audio.Record(3);
				if (!Session.Rolling) return;
				IntervalOn=true; ProgramEnd=FMath::Max(Air.Clock+90.,23*3600.+56*60.); Open(EPage::Programme);
			});
			if (Session.Ticket==1 && Air.RecordedLine!=INDEX_NONE) Add(TEXT("Play recorded call"),[this]{PlayCapture();});
			if (Session.Ticket==1 && bPlayingRecording && Air.RecordedLine>=0)
				Line(FString(MediumName())+TEXT("  /  ")+Calls[1].Lines[Air.RecordedLine],Paper());
			Add(TEXT("Step away from turntable"),[this]{SetDown();});
		}
		void Board()
		{
			Section(TEXT("PATCH BAY  /  OUTGOING"));
			Line(TEXT("COUNTY goes down a private pair to this caller. AIR sends your directions to every radio in range. A second listener may need to hear you. An imitation may be listening too."),Paper());
			Add(TEXT("Patch county wire"),[this]{Patch(EJack::County);});
			Add(TEXT("Patch 1420 air"),[this]{Patch(EJack::Air);});
			Add(TEXT("Give directions"),[this]{Open(EPage::Route);});
			Add(TEXT("Set down patch cords"),[this]{SetDown();});
		}
		void Patch(EJack Target)
		{
			Session.Patch=Target;
			Session.Status=FString(TEXT("Outgoing instructions patched to "))+JackName(Target)+TEXT(".");
			Open(EPage::Board,2);
		}
		void Route()
		{
			const auto& Call=Calls[Session.Ticket];
			Section(FString(TEXT("DIRECT "))+FString(Call.Name).ToUpper());
			Line(TEXT("Name the destination. Once the directions go out, the county records the result."),Paper());
			for (int32 I=0;I<2;++I)
				Add(Call.Routes[I],[this,I] {
					if (Session.Send(I)) { Air.FileCarbon(Session.Ticket); DispatchLead=Air.DeskSeconds-Air.DispatchOpened; RecoverRecording(); Air.PendingLine=INDEX_NONE; SpokenDuration=0.; Audio.StopCaller(); SetDown(); }
					else Open(EPage::Route);
				});
			Add(TEXT("Switchboard"),[this]{Open(EPage::Board);});
			Add(TEXT("Set down patch cords"),[this]{SetDown();});
		}
		void Receipt()
		{
			const auto& Call=Calls[Session.Ticket];
			const auto& Entry=Session.Log[Session.Ticket];
			Section(TEXT("COUNTY RETURN  /  ")+FString(Call.Name).ToUpper());
			Line(FString::Printf(TEXT("%s  /  %s"),JackName(Entry.Jack),Call.Routes[Entry.Route]),C(0xc5bfaa));
			Line(Entry.Return,Paper(),21);
			Line(FString::Printf(TEXT("County filing window / %s  •  active handling %.0f s"),(Air.LateMask&(1<<Session.Ticket)) ? TEXT("morning supplement"):TEXT("on time"),DispatchLead),Ink(),16);
			Add(ReturnRead ? TEXT("Put carbon back") : TEXT("Acknowledge county return"),[this]{ReturnRead=true; SetDown();});
			if (!LastCoffeeReturn.IsEmpty()) Line(LastCoffeeReturn,Ink(),17);
			if (Air.Thanked) Line(TEXT("CALICHE SERVICE: That's the side I meant. We heard it clear across the street. Thanks for playing it."),Ink(),17);
		}
		void CheckPulse()
		{
			if (Fourth.PendingPulse>0. && Fourth.HearThrough(Audio.CallerElapsed()))
				UE_LOG(LogTemp,Display,TEXT("S47 Dead Air County heard relay on jack %d"),Fourth.Monitor);
		}
		void EndTwinMonitoring()
		{
			CheckPulse();
			Fourth.PendingPulse=0.;
			Audio.StopCaller();
		}
		void HearTwin(int32 Jack,bool Room=false)
		{
			CheckPulse();
			if (!Fourth.Audition(Jack,Room)) return;
			const double Duration=Audio.Caller(3,(Room ? 2 : 0)+(Jack==Fourth.Genuine ? 0 : 1));
			if (Session.Voice>0) Fourth.CuePulse(Duration);
			Session.Status=Duration<=0. ? TEXT("No audio return. Try this jack again.") :
				Session.Voice==0 ? TEXT("The voice fader is at CUT. Raise it and listen again.") :
				TEXT("Both lamps remain lit. You can switch jacks without disconnecting either caller.");
			Open(EPage::Twins);
		}
		void TwinDesk()
		{
			Section(TEXT("LINE A + LINE B  /  SAME VOICE"));
			if (Fourth.Monitor==INDEX_NONE)
				Line(TEXT("Two exchange lamps blink together. Both callers give Pilar Ortiz's name. Transmitter engineer Tomas Vela has been killed at the relay booth. A county van is waiting for the jack you connect."),Paper(),20);
			else
			{
				Line(FString(Fourth.Monitor==0?TEXT("A  /  "):TEXT("B  /  "))+(Fourth.bAskedForRoomTone
					? TEXT("\"I'll keep the receiver open. Listen to the line.\"")
					: TEXT("\"I found the engineer. There's a man in the relay booth. Can you hear me?\"")),Paper(),20);
				Copy->AddSlot().AutoHeight().Padding(0,2)[SNew(STextBlock).AutoWrapText(true).Font(Type(18)).ColorAndOpacity(C(0xb9d9a9))
					.Text_Lambda([this] {
						if (!Fourth.bPulseComplete) return FText::FromString(Fourth.PendingPulse>0. ? TEXT("Line monitor: listening...") : TEXT("Line monitor: no complete return."));
						return FText::FromString(Fourth.Monitor==Fourth.Genuine ? TEXT("Line monitor: short, short, long.") : TEXT("Line monitor: long, short, short."));
					})];
			}
			if (Fourth.LastTape>=0)
				Line(Fourth.LastTape==0 ? TEXT("COUNTY LINE CHECK  /  short, short, long.") :
					Fourth.LastTape==1 ? TEXT("RETURN LOOP  /  long, short, short.") :
					TEXT("WEATHER DESK  /  short, long, short."),C(0xedce94),17);
			PhoneActions[0]=Controls.Num();
			Add(TEXT("Listen to line A"),[this]{HearTwin(0);});
			PhoneActions[1]=Controls.Num();
			Add(TEXT("Listen to line B"),[this]{HearTwin(1);});
			if (Fourth.Monitor!=INDEX_NONE) Add(TEXT("Ask for room tone"),[this]{HearTwin(Fourth.Monitor,true);});
		}
		void Compare()
		{
			Section(TEXT("SHERIFF'S TELETYPE  /  CASE 86-47"));
			auto Sheet=SNew(SVerticalBox);
			Sheet->AddSlot().AutoHeight()[Print(TEXT("23:37  /  Transmitter engineer Tomas Vela. Death recorded as homicide at the relay booth."),Type(Page==EPage::Zoom?29:22),Ink())];
			Sheet->AddSlot().AutoHeight().Padding(0,6)[Print(TEXT("Ortiz logged the relay van at the north grid. Its carbon shows Vela was headed to the booth. At his missed 23:37 test the logger picked up Signal 47 with the exciter cold. REYES initialled the SARO recording. The killer is unidentified."),Type(Page==EPage::Zoom?27:21),Ink())];
			Sheet->AddSlot().AutoHeight()[Print(TEXT("Compare the order of the three relay sounds with the county reference on the archive bench. A voice alone will not identify the wire."),Type(Page==EPage::Zoom?27:21),Ink())];
			Copy->AddSlot().AutoHeight()[Panel(Sheet,C(0xe8dbb8),13)];
			if (Page==EPage::Zoom) { Add(TEXT("Put down reading glass"),[this]{Open(ZoomHome);}); return; }
			Add(TEXT("Step away"),[this]{SetDown();});
			Add(TEXT("Examine relay photograph"),[this]{Open(EPage::Photo);});
			Add(TEXT("Enlarge evidence"),[this]{Open(EPage::Zoom);});
		}
		void Photograph()
		{
			Section(TEXT("CASE 86-47  /  EXHIBIT B"));
			static const FSlateBrush* Photo=Picture(S47Image::FromFile(FPaths::ProjectContentDir()/TEXT("LastBroadcast/Art/relay-scene.jpg")));
			Copy->AddSlot().AutoHeight().HAlign(HAlign_Center)
				[SNew(SBox).WidthOverride(Page==EPage::Zoom?735.f:585.f).HeightOverride(Page==EPage::Zoom?490.f:390.f)[SNew(SImage).Image(Photo).Visibility(EVisibility::HitTestInvisible)]];
			Line(TEXT("Relay booth, east fence. The door stands open. Prints cross the gravel toward the white pickup. Nobody is visible in the booth."),Paper(),17);
			if (Page==EPage::Zoom) { Add(TEXT("Put down reading glass"),[this]{Open(ZoomHome);}); return; }
			Add(TEXT("Return to case file"),[this]{Open(EPage::Compare,1);});
			Add(TEXT("Enlarge evidence"),[this]{Open(EPage::Zoom);});
		}
		void Decision()
		{
			Section(TEXT("DISPATCH SLIP  /  SIGN ONE JACK"));
			Line(TEXT("The selected caller gets the private van frequency. County traces the voice at that end. Cutting both jacks keeps the van here and leaves the witness on her own."),Paper(),19);
			Line(Fourth.TapeMask ? TEXT("Bench audition entered. The other reels and both phone jacks remain available until you sign.")
				: TEXT("No bench audition on file. Cover the program, collect a reel and play it at the bench."),C(0xeac68a),17);
			if (Fourth.TapeMask)
			{
				Add(TEXT("Connect line A"),[this]{SignPair(0);});
				Add(TEXT("Connect line B"),[this]{SignPair(1);});
				Add(TEXT("Cut both lines"),[this]{SignPair(2);});
			}
			Add(TEXT("Step away"),[this]{SetDown();});
		}
		void SignPair(int32 Choice)
		{
			if (!Fourth.Decide(Choice)) return;
			Audio.Stop(); Session.Rolling=false;
			UE_LOG(LogTemp,Display,TEXT("S47 Dead Air County signed pair: %s | jack %d | heard %d | tapes %d"),Fourth.Title(),Choice,Fourth.HeardMask,Fourth.TapeMask);
			SetDown();
		}
		void Closing()
		{
			Section(Fourth.Title());
			Line(Fourth.Return(),Paper(),18);
			Line(FString::Printf(TEXT("FIRST THREE CALLS  /  %d ACCOUNTED FOR, %d MISSING"),Session.Total(),8-Session.Total()),C(0xe9c28e),18);
			for (int32 I=0;I<UE_ARRAY_COUNT(Calls);++I)
			{
				const auto& Entry=Session.Log[I];
				Line(FString::Printf(TEXT("%s  %d/%d  •  %s  /  %s"),Calls[I].Name,Entry.Reached,Calls[I].People,
					Calls[I].Routes[Entry.Route],JackName(Entry.Jack)),Paper(),17);
			}
			if (Air.ComparedReceipt) Line(FString::Printf(TEXT("Transfer slip amended / %s purchase contradicts the yard speaker. Etta had no view of the sales counter."),*FAirLog::Stamp(Air.ReceiptTime)),Ink(),16);
			if (Air.LateMask) {
				FString Late;
				for (int32 I=0;I<UE_ARRAY_COUNT(Calls);++I) if (Air.LateMask&(1<<I)) { if (!Late.IsEmpty()) Late+=TEXT(", "); Late+=Calls[I].Name; }
				Line(TEXT("Morning filing supplement: ")+Late,Ink(),16);
			}
			if (Air.Medium!=EStock::Empty) Line(FString::Printf(TEXT("Recording: %s / %s. Request: %s."),MediumName(),Air.RecordedLine>=0?TEXT("laundry caller filed"):TEXT("no complete reply"),Air.Thanked?TEXT("cashier called back"):Air.Fulfilled?TEXT("B-side aired"):TEXT("no dedication filed")),Ink(),16);
			Line(FString::Printf(TEXT("Operator log: %d private cues left dead air."),Session.Gaps),C(0xe9c28e),18);
			Add(TEXT("Replay broadcast"),[this]{
				Audio.Stop(); Session=FBroadcast(); Air=FAirLog(); Fourth.Replay(); LastCoffeeReturn.Reset(); bHeld=bPlayingRecording=bReceiptReply=false; RequestPlayhead=-1.; SpokenDuration=0.; LastClockSample=FPlatformTime::Seconds(); Levels(); StartProgram(); Audio.Ring(true); ReturnRead=IntervalOn=CoffeeTrip=false; SetDown();
			});
			Add(TEXT("Return to title"),[this]{Leave();});
		}
		const TCHAR* Playing() const
		{
			if (Audio.StationIDOn()) return TEXT("STATION ID");
			static const TCHAR* Titles[]={TEXT("Dry Creek After Dark"),TEXT("Waltz for a Missing Calf"),TEXT("Last Water at Caliche"),TEXT("County Line Instrumental")};
			const int32 I=Audio.RecordIndexNow();
			return I>=0 && I<UE_ARRAY_COUNT(Titles)?Titles[I]:TEXT("STOP");
		}
		bool VoiceLive() const
		{
			return !bHeld && !bInStore && !Session.Finished() && Session.Answered && Session.Patch==EJack::Air &&
				Session.Voice>0 && SpokenDuration>0. && Audio.CallerElapsed()<SpokenDuration && !bPlayingRecording;
		}
		FWidget StationStrip()
		{
			static const auto* Logo=Picture(S47Image::FromFile(FPaths::ProjectContentDir()/TEXT("LastBroadcast/Art/caliche-1420.jpg")));
			const auto Row=SNew(SHorizontalBox);
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,12,0)
				[SNew(SBox).WidthOverride(121).HeightOverride(62)[SNew(SImage).Image(Logo).Visibility(EVisibility::HitTestInvisible)]];
			auto Ident=SNew(SVerticalBox);
			Ident->AddSlot().AutoHeight()[Print(TEXT("DEAD AIR COUNTY"),Display(28),C(0xf3dfb8))];
			Ident->AddSlot().AutoHeight()[SNew(STextBlock).Font(Term(16)).ColorAndOpacity(C(0x9be1cb)).Text_Lambda([this]{
				return FText::FromString(FString::Printf(TEXT("1420 AM  /  MAY %s 1986    %s"),Air.Clock>=86400.?TEXT("05"):TEXT("04"),*FAirLog::Stamp(Air.Clock)));
			})];
			Row->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Ident];
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
				[SNew(SBorder).Padding(FMargin(10,3)).BorderImage_Lambda([this]{return Box(VoiceLive()?C(0xb53222):C(0x3a4640),C(0xafa384),1,2);})
					[SNew(STextBlock).Font(Term(20)).ColorAndOpacity(Paper()).Text_Lambda([this]{return FText::FromString(VoiceLive()?TEXT("ON AIR"):
						bHeld || Page==EPage::Hold ? TEXT("HOLD"):TEXT("CUE"));})]];
			return Row;
		}
		enum class ELineLamp { Idle, Ring, Phones, Hold };
		ELineLamp LampFor(int32 Jack) const
		{
			if (!Session.Finished())
			{
				if (Jack!=Session.Ticket%2) return ELineLamp::Idle;
				if (Page==EPage::Hold || bHeld) return ELineLamp::Hold;
				return Session.Answered ? ELineLamp::Phones : ELineLamp::Ring;
			}
			if (Page==EPage::Hold) return ELineLamp::Hold;
			if (Fourth.Monitor==INDEX_NONE) return ELineLamp::Ring;
			return Fourth.Monitor==Jack ? ELineLamp::Phones : ELineLamp::Hold;
		}
		FWidget PhoneKey(int32 Jack)
		{
			const int32 Action=PhoneActions[Jack];
			const ELineLamp State=LampFor(Jack);
			const bool Idle=State==ELineLamp::Idle;
			const TCHAR* Legend=State==ELineLamp::Ring ? TEXT("RING") :
				State==ELineLamp::Phones ? TEXT("PHONES") : State==ELineLamp::Hold ? TEXT("HOLD") : TEXT("IDLE");
			const FLinearColor Letter=Idle ? C(0xdfd6c4) : C(0x222821);
			auto Lens=SNew(SOverlay)
				+SOverlay::Slot()[SNew(SBorder).Padding(0).BorderImage(Box(FLinearColor::White,C(0x231f19),1,7))
					.BorderBackgroundColor_Lambda([State]{
						if (State==ELineLamp::Ring)
						{
							const float Pulse=.5f+.5f*float(FMath::Sin(FPlatformTime::Seconds()*5.));
							return FMath::Lerp(C(0xdf9435),C(0xffdc77),Pulse);
						}
						if (State==ELineLamp::Phones) return C(0x9cd7bd);
						return State==ELineLamp::Hold ? C(0xe1ba7d) : C(0x575a50);
					})]
				+SOverlay::Slot().VAlign(VAlign_Top).Padding(7,3,7,0)[SNew(SBox).HeightOverride(3)
					[SNew(SBorder).Padding(0).BorderImage(Box(C(0xfff0c5,Idle?.21f:.82f),FLinearColor::Transparent,0,2))]]
				+SOverlay::Slot().VAlign(VAlign_Bottom).Padding(3,0,3,2)[SNew(SBox).HeightOverride(5)
					[SNew(SBorder).Padding(0).BorderImage(Box(C(0x362819,.46f),FLinearColor::Transparent,0,2))]]
				+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
					[SNew(SHorizontalBox)
						+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4,0,10,0)
						[SNew(STextBlock).Text(FText::FromString(Jack==0?TEXT("LINE A"):TEXT("LINE B")))
							.Font(Term(25,2)).ColorAndOpacity(Letter).AutoWrapText(false)]
						+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,4,0)
						[SNew(STextBlock).Text(FText::FromString(Legend)).Font(Term(18,2)).ColorAndOpacity(Letter).AutoWrapText(false)]];
			const auto Cap=SNew(SBox).HeightOverride(76)
				[SNew(SBorder).Padding(3).BorderImage_Lambda([this,Action] {
					return Box(Action!=INDEX_NONE && Selected==Action?FLinearColor::White:C(0x807961),C(0x211e19),1,7);
				})[SNew(SBorder).Padding(4).BorderImage(Box(C(0x292924),C(0xa39a7f),1,6))[Lens]]];
			if (Action==INDEX_NONE) return SNew(SBox).Visibility(EVisibility::HitTestInvisible)[Cap];
			static const FButtonStyle Bare=FButtonStyle().SetNormal(*Box(FLinearColor::Transparent)).SetHovered(*Box(FLinearColor::Transparent))
				.SetPressed(*Box(C(0x5e5141)));
			return SNew(SButton).ButtonStyle(&Bare).ContentPadding(0).IsFocusable(false)
				.OnHovered_Lambda([this,Action]{Selected=Action;})
				.OnClicked_Lambda([this,Action]{Press(Action);return FReply::Handled();})[Cap];
		}
		FWidget PhoneBank()
		{
			auto Bank=SNew(SHorizontalBox);
			for (int32 Jack=0; Jack<2; ++Jack)
				Bank->AddSlot().FillWidth(1).Padding(4,2)[PhoneKey(Jack)];
			return SNew(SBorder).Padding(FMargin(6,4)).BorderImage(Box(C(0x403f35),C(0x9f977c),1,5))[Bank];
		}

		FWidget Key(int32 Index)
		{
			static const FButtonStyle Style=FButtonStyle()
				.SetNormal(*Box(C(0xc4bb9e),C(0xe1d5ae),1,2)).SetHovered(*Box(C(0xe4d5a8),C(0xfbeac0),1,2)).SetPressed(*Box(C(0xa79b7f),C(0x5b584c),1,2));
			return SNew(SBorder).Padding(2)
				.BorderImage_Lambda([this,Index]{return Box(Selected==Index ? FLinearColor::White : C(0x666655));})
				[SNew(SButton).ButtonStyle(&Style).ContentPadding(FMargin(9,5)).IsFocusable(false)
					.OnHovered_Lambda([this,Index]{Selected=Index;})
					.OnClicked_Lambda([this,Index]{Press(Index);return FReply::Handled();})
					[Print(Controls[Index].Label,Term(20),C(0x252a25))]];
		}
		FWidget Fader(bool Voice)
		{
			const auto Lane=SNew(SVerticalBox);
			const auto Dial=SNew(SOverlay)
				+SOverlay::Slot()[SNew(SBorder).Padding(0).BorderImage(Box(C(0xe2ce96),C(0x49483a),3,5))]
				+SOverlay::Slot().Padding(5,5)[SNew(SDacVu).Level_Lambda([this,Voice]{const FVector2D Level=Audio.Meters();return float(Voice?Level.Y:Level.X);})]
				+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0,0,0,4)[Print(TEXT("VU"),Term(14,2),Ink())];
			Lane->AddSlot().AutoHeight().Padding(4,2,4,8)[SNew(SBox).HeightOverride(83)[Dial]];
			Lane->AddSlot().AutoHeight()[SNew(STextBlock).Font(Term(20)).ColorAndOpacity(Paper())
				.Text_Lambda([this,Voice]{
					static const TCHAR* VoiceStops[]={TEXT("CUT"),TEXT("NOMINAL"),TEXT("BOOST")};
					static const TCHAR* DiscStops[]={TEXT("CUT"),TEXT("BED"),TEXT("FULL")};
					return FText::FromString(Voice ? FString(TEXT("VOICE  /  "))+VoiceStops[Session.Voice]+(Session.Patch==EJack::Cue?TEXT("  •  CUE"):TEXT("")) :
						FString(TEXT("RECORD  /  "))+DiscStops[Session.Disc]);
				})];
			const auto Scale=SNew(SVerticalBox);
			for (const TCHAR* Mark:{TEXT("+6"),TEXT("0"),TEXT("CUT")})
				Scale->AddSlot().FillHeight(1).VAlign(VAlign_Center)[Print(Mark,Term(15),C(0xdbcdad))];
			Lane->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,5,0,3)
				[SNew(SBox).HeightOverride(87)[SNew(SHorizontalBox)
					+SHorizontalBox::Slot().AutoWidth().Padding(0,0,9,0)[Scale]
					+SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(42)
						[SNew(SSlider).Orientation(Orient_Vertical).IsFocusable(false).StepSize(.5f)
							.SliderBarColor(C(0xbba880)).SliderHandleColor(Voice ? C(0xffab67) : C(0x8ed9c2))
							.Value_Lambda([this,Voice]{return float(Voice ? Session.Voice : Session.Disc)*.5f;})
							.OnValueChanged_Lambda([this,Voice](float V){SetPot(Voice,FMath::RoundToInt(2*V));})]]]];
			return Lane;
		}
		FWidget JackLamp(const FString& Label,bool Connected,bool Live)
		{
			const FLinearColor Glow=Live ? C(0xffae61) : Connected ? C(0xc1dc9c) : C(0x414a40);
			auto Strip=SNew(SHorizontalBox)
				+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)
					[SNew(SBox).WidthOverride(9).HeightOverride(9)[SNew(SBorder).Padding(0).BorderImage(Box(Glow,C(0x252d23),1,5))]]
				+SHorizontalBox::Slot().AutoWidth()[Print(Label,Term(15),C(0xdbd3b5))];
			return SNew(SBorder).Padding(FMargin(7,2)).BorderImage(Box(C(0x262c28),C(0x626553),1,2))[Strip];
		}
		FWidget CarbonSheet(FWidget Text)
		{
			auto Sheet=SNew(SHorizontalBox);
			for (int Side=0; Side<2; ++Side)
			{
				if (Side==1) Sheet->AddSlot().FillWidth(1).Padding(9,0)[Text];
				auto Holes=SNew(SVerticalBox);
				for (int I=0; I<6; ++I)
					Holes->AddSlot().FillHeight(1).VAlign(VAlign_Center)
						[SNew(SBox).WidthOverride(5).HeightOverride(5)[SNew(SBorder).Padding(0).BorderImage(Box(C(0x857f68),FLinearColor::Transparent,0,3))]];
				Sheet->AddSlot().AutoWidth()[Holes];
			}
			return Panel(Sheet,C(0xe4dbbc),11);
		}
		void Build()
		{
			Controls.Reset();
			PhoneActions[0]=PhoneActions[1]=INDEX_NONE;
			Copy=SNew(SVerticalBox);
			switch (Page)
			{
			case EPage::Desk: Desk(); break;
			case EPage::Files: Files(); break;
			case EPage::Mixer: Mixer(); break;
			case EPage::Board: Board(); break;
			case EPage::Route: Route(); break;
			case EPage::Receipt: Receipt(); break;
			case EPage::Twins: TwinDesk(); break;
			case EPage::Compare: Compare(); break;
			case EPage::Photo: Photograph(); break;
			case EPage::Decision: Decision(); break;
			case EPage::Close: Closing(); break;
			case EPage::Supply: Supply(); break;
			case EPage::Programme: Programme(); break;
			case EPage::Hold: Hold(); break;
			case EPage::Zoom:
				if (ZoomHome==EPage::Photo) Photograph(); else if (ZoomHome==EPage::Compare) Compare(); else Files();
				break;
			case EPage::Quiet:
				Section(Instrument.ToString().ToUpper());
				Line(Aim(),Paper());
				if (Instrument==TEXT("phone") && Air.Requested && !Air.Thanked && Settled() && Session.Ticket==1)
					Add(TEXT("Take cashier callback"),[this]{Thanks();});
				Add(TEXT("Step away"),[this]{SetDown();});
				break;
			case EPage::Advance:
				Section(TEXT("PATCH BAY  /  EXCHANGE"));
				Line(TEXT("The return is filed. Release the exchange to ring the next caller."),Paper());
				if (Session.Ticket==1) Line(TEXT("A recorded interval is available at the turntable before the next caller."),Paper(),17);
				Add(Session.Ticket==2?TEXT("Take both lines"):TEXT("Take next line"),[this]{NextLine();});
				Add(TEXT("Set down patch cords"),[this]{SetDown();});
				break;
			case EPage::Exit:
				Section(TEXT("LEAVE THE STUDIO?"));
				Line(Fourth.Verdict!=EVerdict::None ? TEXT("The county has received your final report.") : TEXT("Leaving ends this broadcast. A new broadcast begins with the first call."),Paper());
				Add(TEXT("Stay in studio"),[this]{SetDown();});
				Add(TEXT("Return to title"),[this]{Leave();});
				break;
			}
			Selected=FMath::Clamp(Selected,0,Controls.Num()-1);
			if (Page==EPage::Mixer)
			{
				static const FSlateBrush* Sleeve=Picture(S47Image::FromFile(FPaths::ProjectContentDir()/TEXT("LastBroadcast/Art/missing-calf.jpg")));
				auto Mixer=SNew(SHorizontalBox)
					+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,16,0)[SNew(SBox).WidthOverride(132).HeightOverride(132)[SNew(SImage).Image(Sleeve)]]
					+SHorizontalBox::Slot().FillWidth(1).Padding(5)[Fader(true)]
					+SHorizontalBox::Slot().FillWidth(1).Padding(5)[Fader(false)];
				Copy->AddSlot().AutoHeight().Padding(0,9,0,3)[Mixer];
				Line(TEXT("Sleeve / Waltz for a Missing Calf. Sponsor requests that we call the cattle auction postponed. The cattle declined to cancel."),C(0xe4ca9b),16);
			}
			if (!(Page==EPage::Desk && !Session.Answered) && Page!=EPage::Hold && !Session.Status.IsEmpty() && Page!=EPage::Close && Page!=EPage::Receipt && Page!=EPage::Exit && Page!=EPage::Photo)
				Copy->AddSlot().AutoHeight().Padding(0,8,0,0)[Print(Session.Status,Term(17),C(0xd3bb88))];
			auto Buttons=SNew(SVerticalBox);
			for (int32 I=Page==EPage::Twins?2:0;I<Controls.Num();I+=2)
			{
				auto Pair=SNew(SHorizontalBox);
				Pair->AddSlot().FillWidth(1).Padding(0,2,3,2)[Key(I)];
				Pair->AddSlot().FillWidth(1).Padding(3,2,0,2)[Controls.IsValidIndex(I+1) ? Key(I+1) : SNullWidget::NullWidget];
				Buttons->AddSlot().AutoHeight()[Pair];
			}
			auto Docket=SNew(SVerticalBox);
			Docket->AddSlot().AutoHeight()[StationStrip()];
			Docket->AddSlot().AutoHeight().Padding(0,4,0,6)[SNew(STextBlock).Font(Term(17)).ColorAndOpacity(C(0xb6d8c2))
				.Text_Lambda([this]{return FText::FromString(FString::Printf(TEXT("PROGRAM   %s     /     %s"),Playing(),JackName(Session.Patch)));})];
			auto Lamps=SNew(SHorizontalBox);
			const bool Telephone=Page==EPage::Desk || Page==EPage::Hold || Page==EPage::Twins;
			if (!Telephone && Session.Finished() && Fourth.Verdict==EVerdict::None)
			{
				Lamps->AddSlot().AutoWidth().Padding(0,0,4,0)[JackLamp(TEXT("LINE A"),true,Fourth.Monitor==0)];
				Lamps->AddSlot().AutoWidth()[JackLamp(TEXT("LINE B"),true,Fourth.Monitor==1)];
			}
			else if (!Telephone)
			{
				Lamps->AddSlot().AutoWidth().Padding(0,0,4,0)[JackLamp(TEXT("PHONE"),Session.Answered,false)];
				Lamps->AddSlot().AutoWidth()[JackLamp(TEXT("DISC"),Session.OnDisc(),false)];
			}
			if (Page==EPage::Twins)
			{
				// The photographed lamps light together. The adjacent pilot tracks the jack in the operator's headphones.
				static const FSlateBrush* Faceplate=Picture(S47Image::FromFile(FPaths::ProjectContentDir()/TEXT("LastBroadcast/Art/line-panel.jpg")));
				const auto TelephoneFace=SNew(SHorizontalBox)
					+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[SNew(SBox).WidthOverride(350).HeightOverride(350.f*221.f/735.f)
							[SNew(SImage).Image(Faceplate).Visibility(EVisibility::HitTestInvisible)]]
					+SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(12,0,0,0)
						[PhoneBank()];
				Docket->AddSlot().AutoHeight().Padding(0,0,0,7)[TelephoneFace];
			}
			else if (Telephone) Docket->AddSlot().AutoHeight().Padding(0,0,0,7)[PhoneBank()];
			else Docket->AddSlot().AutoHeight().Padding(0,0,0,7)[Lamps];
			const bool Evidence=Page==EPage::Files || Page==EPage::Compare || Page==EPage::Photo || Page==EPage::Zoom;
			if (Evidence) Docket->AddSlot().AutoHeight().HAlign(HAlign_Left)
				[SNew(SBorder).Padding(FMargin(12,3)).BorderImage(Box(C(0x83cbb6)))[Print(TEXT("CALICHE COUNTY  /  EVIDENCE"),Term(18,1),Ink())]];
			Docket->AddSlot().AutoHeight()[Carbon()?CarbonSheet(Copy.ToSharedRef()):Copy.ToSharedRef()];
			Docket->AddSlot().AutoHeight().Padding(0,10,0,0)[Buttons];
			Docket->AddSlot().AutoHeight().Padding(0,6,0,0)[SNew(STextBlock).Font(Term(15)).ColorAndOpacity(C(0xbdbcae))
				.Text_Lambda([]{return FText::FromString(S47Gamepad::UsingGamepad()
					?TEXT("D-pad / stick  Select     A  Use     B  Step away")
					:TEXT("Arrows / Tab  Select     Enter  Use     Esc  Step away"));})];
			const FWidget Body=Panel(Docket,Evidence?C(0x293d36):Page==EPage::Mixer?C(0x463727):C(0x1d322e,.96f),16);
			const FWidget Console=Evidence?Body:S47BroadcastFaceplate::Wrap(Body);
			const float Width=Evidence ? (Page==EPage::Zoom?1180.f:1020.f) : Page==EPage::Mixer?925.f:760.f;
			ChildSlot[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
				[SNew(SBox).WidthOverride(1440).HeightOverride(810)[SNew(SOverlay)
					+SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Fill).Padding(26,15,0,20)
					[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left).VAlign(VAlign_Bottom)
						[SNew(SBox).WidthOverride(Width)[Console]]]]]];
		}
	};
}

namespace S47LastBroadcast
{
	FStudio MakeStudio(TFunction<void()> Exit,TFunction<void()> PutDown)
	{
		const auto Desk=SNew(SS47LastBroadcast).Exit(MoveTemp(Exit)).PutDown(MoveTemp(PutDown));
		FStudio Studio;
		Studio.Panel=Desk;
		Studio.Use=[Desk](FName Name){return Desk->UseTool(Name);};
		Studio.Objective=[Desk]{return Desk->Aim();};
		Studio.Tape=[Desk](int32 Tape){Desk->FileReel(Tape);};
		Studio.Zone=[Desk](int32 Zone){Desk->ListenZone(Zone);};
		Studio.MayShop=[Desk](bool Coffee){return Desk->CanShop(Coffee);};
		Studio.BeginShop=[Desk](bool Coffee){return Desk->BeginTrip(Coffee);};
		Studio.StoreReturn=[Desk](bool Coffee,bool Success){Desk->EndTrip(Coffee,Success);};
		Studio.MayAuditTape=[Desk]{return Desk->CanAudit();};
		Studio.TickFloor=[Desk]{Desk->TickWhileWalking();};
		return Studio;
	}
	bool SelfTest()
	{
		FBroadcast Run;
		auto Check=[](bool Passed,const TCHAR* Requirement) {
			if (!Passed) UE_LOG(LogTemp,Error,TEXT("S47 Dead Air County selftest failed: %s"),Requirement);
			return Passed;
		};
		bool Good=true;
		{
			FBroadcast Show;
			FAirLog Air;
			FFourth Pair;
			auto At=[&](EInstrument Tool,bool Read=false,bool Held=false) {return InstrumentPage(Tool,Show,Pair,Air,Read,Held,false);};
			Good &= Check(At(EInstrument::Phone)==EPage::Desk && At(EInstrument::Console)==EPage::Quiet &&
				At(EInstrument::Teletype)==EPage::Quiet,TEXT("first ring belongs to the exchange and opens no dispatch or return"));
			Show.Answer(); Show.Ask(0);
			Good &= Check(At(EInstrument::Files)==EPage::Files && At(EInstrument::Mixer)==EPage::Mixer &&
				At(EInstrument::Console)==EPage::Board && At(EInstrument::Phone)==EPage::Desk && Show.LastLine==1 &&
				At(EInstrument::Phone,false,true)==EPage::Hold && At(EInstrument::Console,false,true)==EPage::Quiet,
				TEXT("a live call survives use of another instrument; explicit hold and resume stay at the telephone"));
			Show.Patch=EJack::County; Show.Send(Calls[0].SafeRoute);
			Good &= Check(At(EInstrument::Teletype)==EPage::Receipt && At(EInstrument::Console)==EPage::Quiet &&
				At(EInstrument::Console,true)==EPage::Supply && At(EInstrument::Phone)==EPage::Quiet,
				TEXT("case return is collected at teletype before the console can accept a blank"));
			Air.Thread(EStock::Reel); Show.Advance();
			Good &= Check(At(EInstrument::Phone)==EPage::Desk && At(EInstrument::Teletype)==EPage::Quiet,
				TEXT("next case rings at the phone and clears the previous return"));
			for (int32 I=1;I<UE_ARRAY_COUNT(Calls);++I) {
				Show.Answer(); Show.Patch=EJack::County; Show.Send(Calls[I].SafeRoute);
				Good &= Check(At(EInstrument::Console,true)==EPage::Advance && Show.Advance(),TEXT("filed return releases next exchange"));
			}
			Good &= Check(At(EInstrument::Phone)==EPage::Twins && At(EInstrument::Files)==EPage::Compare &&
				At(EInstrument::Console)==EPage::Decision && At(EInstrument::Teletype)==EPage::Quiet,
				TEXT("twin circuits, evidence and dispatch live at distinct instruments"));
			Pair.FileTape(0); Pair.Decide(2);
			Good &= Check(At(EInstrument::Teletype)==EPage::Close && At(EInstrument::Phone)==EPage::Quiet,
				TEXT("only the teletype prints the signed final report"));
		}
		Good &= Check(!Run.Ask(0) && !Run.Advance() && !Run.Send(0),TEXT("ringing line cannot dispatch itself"));
		for (int32 I=0;I<UE_ARRAY_COUNT(Calls);++I)
		{
			Good &= Check(Run.Answer() && !Run.Answer() && !Run.Ask(2),TEXT("once-only answer and gated follow-up"));
			const int32 PriorGaps=Run.Gaps;
			Run.Rolling=false;
			Good &= Check(Run.Ask(0) && Run.LastLine==1 && Run.Gaps==PriorGaps+1,TEXT("uncovered cue leaves a gap"));
			Run.Rolling=true;
			Run.Disc=1;
			Run.PullFile(); Run.PullFile();
			Good &= Check(Run.Ask(2) && Run.LastLine==3 && !Run.Ask(2) && Run.Log[I].Read && Run.Gaps==PriorGaps+1,TEXT("record covers file and limited follow-up"));
			Good &= Check(Run.Ask(1) && Run.LastLine==2 && Run.Ask(3) && Run.LastLine==4,TEXT("second independent question branch"));
			const int32 Route=Calls[I].SafeRoute;
			Good &= Check(!Run.Send(Route),TEXT("cue is private monitoring"));
			Run.Patch=I==1 ? EJack::County : EJack::Air;
			Run.Voice=0;
			Good &= Check(!Run.Send(Route),TEXT("cut mic cannot transmit"));
			Run.Voice=1; Run.Disc=2;
			if (Run.Patch==EJack::Air) Good &= Check(!Run.Send(Route),TEXT("record masks air instructions"));
			if (Run.Patch==EJack::Air) Run.Disc=1;
			Good &= Check(Run.Send(Route) && !Run.Send(Route) && Run.Log[I].Reached==Calls[I].People && Run.Advance(),TEXT("correct destination and recipient yield one county return"));
		}
		Good &= Check(Run.Finished() && Run.Total()==8 && Run.Gaps==3 && !Run.Advance(),TEXT("one signed full recovery for all eight people"));
		FBroadcast Alternate;
		for (int32 I=0;I<UE_ARRAY_COUNT(Calls);++I)
		{
			Alternate.Answer(); Alternate.Patch=I==1?EJack::Air:EJack::County;
			Good &= Check(Alternate.Send(Calls[I].SafeRoute) && Alternate.Advance(),TEXT("alternate routing remains playable"));
		}
		Good &= Check(Alternate.Total()==5 && !Alternate.Log[1].Reached,TEXT("imitator hears public address and isolated listeners miss private wire"));
		Alternate=FBroadcast();
		Good &= Check(!Alternate.Finished() && !Alternate.Answered && !Alternate.Rolling && Alternate.Total()==0 && Alternate.Gaps==0,TEXT("replay resets deck, line and carbon"));
		for (int32 I=0;I<UE_ARRAY_COUNT(Calls);++I)
		{
			Alternate.Answer(); Alternate.Patch=EJack::Air;
			Good &= Check(Alternate.Send(1-Calls[I].SafeRoute) && Alternate.Advance(),TEXT("mistaken destination remains a valid instruction"));
		}
		Good &= Check(Alternate.Finished() && Alternate.Total()==0,TEXT("wrong routes close with loss report"));
		FFourth Pair;
		Good &= Check(!Pair.Decide(1) && !Pair.FileTape(-1),TEXT("empty-handed return cannot file an audition"));
		Pair.Audition(0,false); Pair.CuePulse(0.);
		Good &= Check(!Pair.HearThrough(10.) && !Pair.HeardMask && !Pair.bPulseComplete,TEXT("missing clip cannot identify a wire"));
		Pair.CuePulse(5.105);
		Good &= Check(!Pair.HearThrough(1.054) && !Pair.HeardMask,TEXT("partial greeting sequence discloses no cadence"));
		Pair.Audition(1,true); Pair.CuePulse(5.44);
		Good &= Check(!Pair.HearThrough(3.764) && Pair.HearThrough(3.765) && Pair.HeardMask==2,TEXT("switch cancels the old wire, room tone credits only after its third pulse"));
		Pair.Audition(0,false); Pair.CuePulse(5.105);
		Good &= Check(Pair.HearThrough(1.055) && Pair.HeardMask==3 && Pair.FileTape(0) && Pair.FileTape(2),TEXT("another uninterrupted listen can identify the first wire"));
		Good &= Check(Pair.Decide(1) && Pair.Verdict==EVerdict::Witness && !Pair.Decide(0),TEXT("confirmed county witness once, even after another audition"));
		Pair.Replay();
		Good &= Check(Pair.Genuine==0 && Pair.HeardMask==0 && !Pair.Decide(0),TEXT("replay crosses pair and clears the investigation"));
		Pair.FileTape(1); Pair.Audition(0,false); Pair.Decide(0);
		Good &= Check(Pair.Verdict==EVerdict::OpenFile,TEXT("correct intuition without matching evidence leaves the carrier unidentified"));
		Pair.Replay(); Pair.FileTape(1); Pair.Decide(0);
		Good &= Check(Pair.Verdict==EVerdict::BorrowedVoice,TEXT("false testimony draws the county van away"));
		Pair.Replay(); Pair.FileTape(2); Pair.Decide(2);
		Good &= Check(Pair.Verdict==EVerdict::CutPair,TEXT("operator may deliberately isolate both jacks"));
		FAirLog Schedule;
		const double Start=Schedule.Clock,Freeform=FS47FreeformSession::AdvanceClock(Start,60.);
		Schedule.Step(40.,false); Schedule.Step(20.,true);
		Good &= Check(FMath::Abs((Schedule.Clock-Start)*2.-(Freeform-Start))<.0001 && Schedule.DeskSeconds==40. && Schedule.ProtectedSeconds==20.,TEXT("sixty active seconds advance a separate clock at half Freeform, with twenty seconds protected from the filing deadline"));
		Good &= Check(!Schedule.Thread(EStock::C60) && Schedule.StampSale() && !Schedule.StampSale() && Schedule.ReceiptTime==Schedule.Clock,TEXT("cash till can stamp exactly one C-60 at the actual broadcast time"));
		Good &= Check(!Schedule.CompareReceipt(1) && Schedule.CompareReceipt(2) && !Schedule.CompareReceipt(2),TEXT("only a later witness can correct the empty-counter claim against the stamped purchase once"));
		Schedule.DispatchOpened=Schedule.DeskSeconds; Schedule.Step(180.,true); Schedule.FileCarbon(0);
		Good &= Check(Schedule.LateMask==0,TEXT("reading for three minutes cannot defer the county carbon"));
		Schedule.Step(91.,false); Schedule.FileCarbon(0);
		Good &= Check(Schedule.LateMask==1,TEXT("a late return is carried into the morning supplement"));
		Good &= Check(Schedule.Thread(EStock::C60) && !Schedule.Thread(EStock::Reel),TEXT("paid cassette threads once"));
		Schedule.Capture(0,2,4.); Good &= Check(!Schedule.CompleteCapture(8.),TEXT("the prior call never goes on the new cassette"));
		Schedule.Capture(1,0,4.); Good &= Check(!Schedule.CompleteCapture(3.99) && Schedule.CompleteCapture(4.) && Schedule.RecordedLine==0,TEXT("next complete pre-fader reply is recoverable and partial speech is not"));
		Schedule.SkipTo(2); Good &= Check(Schedule.Clock>=23*3600.+56*60.,TEXT("a prerecorded interval may cut directly to the next caller"));
		const double AfterSkip=Schedule.Clock; Schedule.SkipTo(1); Good &= Check(Schedule.Clock==AfterSkip,TEXT("a late programme never rewinds the clock"));
		FAirLog Reserve; Good &= Check(Reserve.Thread(EStock::Reel) && !Reserve.Purchased && Reserve.ReceiptTime<0.,TEXT("the in-studio reserve works without a store sale"));
		Good &= Check(!Reserve.CompareReceipt(2),TEXT("no purchase creates no contradictory receipt"));
		Reserve.Capture(1,1,2.); Good &= Check(Reserve.CompleteCapture(2.) && Reserve.RecordedLine==1,TEXT("the reserve records the same real incoming call"));
		return Good;
	}
}
