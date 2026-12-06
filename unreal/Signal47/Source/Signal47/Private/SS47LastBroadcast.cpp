#include "SS47LastBroadcast.h"
#include "S47GameStyle.h"
#include "S47Gamepad.h"
#include "S47LastBroadcastAudio.h"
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
			TEXT("Acequia gate roster / 4 May"), TEXT("White N marks the north cattle grid. Lift the latch for the service road. South intake gate demolished in March. Public works trucks monitor 1420 when field handsets fail."), {TEXT("North cattle grid"), TEXT("South intake gate")}, 0, 2},
		{TEXT("Ben Montoya"), TEXT("Night custodian"), TEXT("23:49"),
			{TEXT("Who can hear this phone?"), TEXT("What are you carrying?"), TEXT("Turn down the porch radio."), TEXT("Which door takes that key?")},
			{TEXT("I'm calling from a wall phone behind the laundry. I heard my own voice on the radio asking them to open up."),
			 TEXT("I've got the listening end of the county wire patched into this phone. The porch loudspeaker carries 1420 all night."),
			 TEXT("There's a square brass key on my ring. Somebody outside keeps offering me another one through the letter slot."),
			 TEXT("I just turned the porch radio down. The voice outside turned down with it. You can still hear me on the wire, can't you?"),
			 TEXT("The square key turns the pump-room lock. I can reach it through the linen passage without stepping outdoors.")},
			TEXT("Laundry key register / maintenance"), TEXT("Presidio Laundry. Square brass key opens the pump room off the linen passage. Porch PA receives local AM. County wire has its own copper pair to the back wall phone."), {TEXT("Porch speaker"), TEXT("Pump room")}, 1, 1},
		{TEXT("Etta Luna"), TEXT("School bus driver"), TEXT("23:56"),
			{TEXT("Are all the children with you?"), TEXT("Describe the yard."), TEXT("Can you signal the missing child?"), TEXT("Check the bell across the yard.")},
			{TEXT("I'm walking the last children off the bus. Something with my face is sitting in the driver's seat. Its hands are on the horn."),
			 TEXT("Three kids are holding my belt. The last one ran toward the yard lamp with a little radio pressed to his ear."),
			 TEXT("I can see a brick wall and a steel hatch. A bell keeps ringing in the glass waiting room across the yard."),
			 TEXT("I'll stand at the mouth of the brick passage. If you get on the air, the boy can follow my whistle from the lamp."),
			 TEXT("The bell in the waiting room is swinging, but its clapper is on the pavement out here beside me.")},
			TEXT("Caliche school transfer slip / bay 3"), TEXT("Shelter drill. Use the brick passage to the county basement. Glass waiting room condemned, bell disconnected. School radio club issued pocket sets on 1420 for the walk home."), {TEXT("Brick passage"), TEXT("Glass waiting room")}, 0, 5},
	};

	enum class EJack { Cue, County, Air };
	enum class EPage { Desk, Files, Mixer, Board, Route, Receipt, Close, Exit };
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
				static const TCHAR* Lost[]={TEXT("At daybreak the two trucks were found empty at the intake. The lock on the gate was still welded shut."),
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
			Status=Finished() ? TEXT("County carbon received. The transmitter is yours to sign off.") : TEXT("The next line is ringing in cue.");
			return true;
		}
	};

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

	class SS47LastBroadcast : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47LastBroadcast) {}
			SLATE_ARGUMENT(TFunction<void()>, Exit)
			SLATE_ARGUMENT(TFunction<void(FName)>, View)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			Exit=Args._Exit;
			View=Args._View;
			Session.Status=TEXT("Relief operator, take the ringing line. County can hear your instructions on the wire or on 1420.");
			Levels();
			Audio.Ring(true);
			Open(EPage::Desk);
		}
		virtual bool SupportsKeyboardFocus() const override { return true; }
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
	private:
		struct FControl { FString Label; TFunction<void()> Action; };
		FBroadcast Session;
		EPage Page=EPage::Desk,ExitFrom=EPage::Desk;
		int32 Selected=0;
		TArray<FControl> Controls;
		TFunction<void()> Exit;
		TFunction<void(FName)> View;
		FS47LastBroadcastAudio Audio;
		TSharedPtr<SVerticalBox> Copy;
		bool Leaving=false;

		void Levels()
		{
			static const float VoiceGain[]={0.f,.74f,1.f}, DiscGain[]={0.f,.22f,.88f};
			Audio.SetCallerGain(VoiceGain[Session.Voice]);
			Audio.SetRecordGain(DiscGain[Session.Disc]);
		}
		void Open(EPage Next,int32 Focus=0)
		{
			Page=Next;
			Selected=Focus;
			if (View)
			{
				const FName Camera=Page==EPage::Files ? TEXT("tape_shelf") :
					(Page==EPage::Receipt || Page==EPage::Close) ? TEXT("teletype") : TEXT("console");
				if (Camera!=LastView) { LastView=Camera; View(Camera); }
			}
			Build();
		}
		FName LastView;
		void Back()
		{
			if (Page==EPage::Exit) { Open(ExitFrom); return; }
			if (Page==EPage::Receipt || Page==EPage::Desk || Page==EPage::Close)
			{
				ExitFrom=Page; Open(EPage::Exit); return;
			}
			Open(EPage::Desk);
		}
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
			if (Leaving || !Controls.IsValidIndex(Index)) return;
			const auto Action=Controls[Index].Action;
			Action();
		}
		void Add(const FString& Label,TFunction<void()> Action) { Controls.Add({Label,MoveTemp(Action)}); }
		void Line(const FString& Text,FLinearColor Colour,float Size=19.f)
		{
			Copy->AddSlot().AutoHeight().Padding(0,2)[Print(Text,Type(Size),Colour)];
		}
		void Section(const FString& Name)
		{
			Copy->AddSlot().AutoHeight().Padding(0,1,0,5)[Print(Name,Term(24,1),C(0xf6c37e))];
		}
		void Common()
		{
			Add(TEXT("Station files"),[this]{Session.PullFile(); Open(EPage::Files);});
			Add(TEXT("Mixing desk"),[this]{Open(EPage::Mixer);});
		}
		void Desk()
		{
			const auto& Call=Calls[Session.Ticket];
			if (!Session.Answered)
			{
				Section(FString::Printf(TEXT("LINE %d  /  INCOMING"),Session.Ticket+1));
				Line(Session.Ticket==0 ? TEXT("The phone lamp is blinking. Put the caller in your headphones. The transmitter stays on its own bus until you patch out.")
					: TEXT("Another line is flashing on the exchange."),Paper());
				Add(FString::Printf(TEXT("Answer line %d"),Session.Ticket+1),[this]{
					if (Session.Answer()) Audio.Caller(Session.Ticket,0);
					Open(EPage::Desk);
				});
				Common();
				Add(TEXT("Leave studio"),[this]{Back();});
				return;
			}
			Section(FString(Call.Name).ToUpper()+TEXT("   /   ")+Call.Role);
			Line(Call.Lines[Session.LastLine],Paper(),22);
			for (int32 I=0;I<4;++I)
			{
				if (!Session.CanAsk(I)) continue;
				Add(Call.Questions[I],[this,I] {
					if (Session.Ask(I)) Audio.Caller(Session.Ticket,Session.LastLine);
					Open(EPage::Desk);
				});
			}
			Common();
			Add(TEXT("Switchboard"),[this]{Open(EPage::Board);});
			Add(TEXT("Give directions"),[this]{Open(EPage::Route);});
			Add(TEXT("Repeat last reply"),[this]{Audio.Caller(Session.Ticket,Session.LastLine);});
		}
		void Files()
		{
			const auto& Call=Calls[Session.Ticket];
			Section(TEXT("STATION FILE  /  COUNTY COPY"));
			auto Sheet=SNew(SVerticalBox);
			Sheet->AddSlot().AutoHeight()[Print(Call.Document,Type(21),Ink())];
			Sheet->AddSlot().AutoHeight().Padding(0,10,0,0)[Print(Call.FiledText,Type(20),Ink())];
			Copy->AddSlot().AutoHeight()[Panel(Sheet,C(0xe8dbb8),15)];
			Add(TEXT("Return to console"),[this]{Open(EPage::Desk);});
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
			Add(TEXT("Return to console"),[this]{Open(EPage::Desk);});
		}
		void Board()
		{
			Section(TEXT("PATCH BAY  /  OUTGOING"));
			Line(TEXT("COUNTY goes down a private pair to this caller. AIR sends your directions to every radio in range. A second listener may need to hear you. An imitation may be listening too."),Paper());
			Add(TEXT("Patch county wire"),[this]{Patch(EJack::County);});
			Add(TEXT("Patch 1420 air"),[this]{Patch(EJack::Air);});
			Add(TEXT("Return to console"),[this]{Open(EPage::Desk);});
		}
		void Patch(EJack Target)
		{
			Session.Patch=Target;
			Session.Status=FString(TEXT("Outgoing instructions patched to "))+JackName(Target)+TEXT(".");
			Open(EPage::Desk);
		}
		void Route()
		{
			const auto& Call=Calls[Session.Ticket];
			Section(FString(TEXT("DIRECT "))+FString(Call.Name).ToUpper());
			Line(TEXT("Name the destination. Once the directions go out, the county records the result."),Paper());
			for (int32 I=0;I<2;++I)
				Add(Call.Routes[I],[this,I] {
					if (Session.Send(I)) { Audio.StopCaller(); Open(EPage::Receipt); }
					else Open(EPage::Route);
				});
			Add(TEXT("Switchboard"),[this]{Open(EPage::Board);});
			Add(TEXT("Mixing desk"),[this]{Open(EPage::Mixer);});
			Add(TEXT("Return to caller"),[this]{Open(EPage::Desk);});
		}
		void Receipt()
		{
			const auto& Call=Calls[Session.Ticket];
			const auto& Entry=Session.Log[Session.Ticket];
			Section(TEXT("COUNTY RETURN  /  ")+FString(Call.Name).ToUpper());
			Line(FString::Printf(TEXT("%s  /  %s"),JackName(Entry.Jack),Call.Routes[Entry.Route]),C(0xc5bfaa));
			Line(Entry.Return,Paper(),21);
			Add(Session.Ticket==2 ? TEXT("Sign off") : TEXT("Take next line"),[this]{
				if (!Session.Advance()) return;
				if (Session.Finished())
				{
					Audio.Stop(); Session.Rolling=false; Open(EPage::Close);
				}
				else { Audio.Ring(true); Open(EPage::Desk); }
			});
		}
		void Closing()
		{
			Section(FString::Printf(TEXT("00:18  /  %d ACCOUNTED FOR, %d MISSING"),Session.Total(),8-Session.Total()));
			for (int32 I=0;I<UE_ARRAY_COUNT(Calls);++I)
			{
				const auto& Entry=Session.Log[I];
				Line(FString::Printf(TEXT("%s  %d/%d  •  %s  /  %s"),Calls[I].Name,Entry.Reached,Calls[I].People,
					Calls[I].Routes[Entry.Route],JackName(Entry.Jack)),Paper(),17);
			}
			Line(FString::Printf(TEXT("Operator log: %d private cues left dead air."),Session.Gaps),C(0xe9c28e),18);
			Add(TEXT("Replay broadcast"),[this]{
				Audio.Stop(); Session=FBroadcast(); Levels(); Audio.Ring(true); Open(EPage::Desk);
			});
			Add(TEXT("Return to title"),[this]{Leave();});
		}
		FWidget Key(int32 Index)
		{
			static const FButtonStyle Style=FButtonStyle()
				.SetNormal(*Box(C(0x343735))).SetHovered(*Box(C(0x4b4e46))).SetPressed(*Box(C(0x614f34)));
			return SNew(SBorder).Padding(2)
				.BorderImage_Lambda([this,Index]{return Box(Selected==Index ? C(0xffbd69) : C(0x54564f));})
				[SNew(SButton).ButtonStyle(&Style).ContentPadding(FMargin(9,5)).IsFocusable(false)
					.OnHovered_Lambda([this,Index]{Selected=Index;})
					.OnClicked_Lambda([this,Index]{Press(Index);return FReply::Handled();})
					[Print(Controls[Index].Label,Term(19),Paper())]];
		}
		FWidget Fader(bool Voice)
		{
			const auto Lane=SNew(SVerticalBox);
			Lane->AddSlot().AutoHeight()[SNew(STextBlock).Font(Term(17)).ColorAndOpacity(Paper())
				.Text_Lambda([this,Voice]{
					static const TCHAR* VoiceStops[]={TEXT("CUT"),TEXT("PROGRAM"),TEXT("BOOST")};
					static const TCHAR* DiscStops[]={TEXT("CUT"),TEXT("BED"),TEXT("FULL")};
					return FText::FromString(Voice ? FString(TEXT("VOICE  /  "))+VoiceStops[Session.Voice] :
						FString(TEXT("RECORD  /  "))+DiscStops[Session.Disc]);
				})];
			Lane->AddSlot().AutoHeight().Padding(0,5,8,8)[SNew(SSlider).IsFocusable(false).StepSize(.5f)
				.SliderHandleColor(Voice ? C(0xe7a76c) : C(0xa8cab6))
				.Value_Lambda([this,Voice]{return float(Voice ? Session.Voice : Session.Disc)*.5f;})
				.OnValueChanged_Lambda([this,Voice](float V){SetPot(Voice,FMath::RoundToInt(2*V));})];
			return Lane;
		}
		void Build()
		{
			Controls.Reset();
			Copy=SNew(SVerticalBox);
			switch (Page)
			{
			case EPage::Desk: Desk(); break;
			case EPage::Files: Files(); break;
			case EPage::Mixer: Mixer(); break;
			case EPage::Board: Board(); break;
			case EPage::Route: Route(); break;
			case EPage::Receipt: Receipt(); break;
			case EPage::Close: Closing(); break;
			case EPage::Exit:
				Section(TEXT("LEAVE THE STUDIO?"));
				Line(Session.Finished() ? TEXT("The county has received your final report.") : TEXT("Leaving ends this broadcast. A new broadcast begins with the first call."),Paper());
				Add(TEXT("Stay in studio"),[this]{Open(ExitFrom);});
				Add(TEXT("Return to title"),[this]{Leave();});
				break;
			}
			Selected=FMath::Clamp(Selected,0,Controls.Num()-1);
			if (Page==EPage::Mixer)
			{
				Line(Session.Side==0 ? TEXT("SIDE A   /   Dry Creek After Dark") : TEXT("SIDE B   /   Waltz for a Missing Calf"),C(0xdfc991),18);
				Line(TEXT("Sponsor's copy: please call the cattle auction postponed. The cattle have not agreed to a cancellation."),C(0xc5b99b),15);
				Copy->AddSlot().AutoHeight().Padding(0,8,0,0)[SNew(SHorizontalBox)
					+SHorizontalBox::Slot().FillWidth(1)[Fader(true)]+SHorizontalBox::Slot().FillWidth(1)[Fader(false)]];
			}
			if (!Session.Status.IsEmpty() && Page!=EPage::Close && Page!=EPage::Receipt && Page!=EPage::Exit)
				Copy->AddSlot().AutoHeight().Padding(0,8,0,0)[Print(Session.Status,Term(17),C(0xd3bb88))];
			auto Buttons=SNew(SVerticalBox);
			for (int32 I=0;I<Controls.Num();I+=2)
			{
				auto Pair=SNew(SHorizontalBox);
				Pair->AddSlot().FillWidth(1).Padding(0,2,3,2)[Key(I)];
				Pair->AddSlot().FillWidth(1).Padding(3,2,0,2)[Controls.IsValidIndex(I+1) ? Key(I+1) : SNullWidget::NullWidget];
				Buttons->AddSlot().AutoHeight()[Pair];
			}
			auto Docket=SNew(SVerticalBox);
			auto Header=SNew(SHorizontalBox);
			Header->AddSlot().FillWidth(1)[Print(TEXT("DEAD AIR COUNTY"),Display(31),Paper())];
			Header->AddSlot().AutoWidth().VAlign(VAlign_Center)
				[Print(FString::Printf(TEXT("1420 AM    %s"),Session.Finished()?TEXT("00:18"):Calls[Session.Ticket].Time),Term(20),C(0xe9a867))];
			Docket->AddSlot().AutoHeight()[Header];
			const FString Bus=Session.Rolling ? Session.Side ? TEXT("SIDE B") : TEXT("SIDE A") : TEXT("STOP");
			Docket->AddSlot().AutoHeight().Padding(0,2,0,12)[Print(FString::Printf(TEXT("MAY 04 1986     •     DISC  %s     •     OUT  %s"),*Bus,JackName(Session.Patch)),Term(16),C(0xb6c4af))];
			Docket->AddSlot().AutoHeight()[Copy.ToSharedRef()];
			Docket->AddSlot().AutoHeight().Padding(0,10,0,0)[Buttons];
			Docket->AddSlot().AutoHeight().Padding(0,6,0,0)[SNew(STextBlock).Font(Term(15)).ColorAndOpacity(C(0xbdbcae))
				.Text_Lambda([]{return FText::FromString(S47Gamepad::UsingGamepad()
					?TEXT("D-pad / stick  Select     A  Use     B  Back")
					:TEXT("Arrows / Tab  Select     Enter  Use     Esc  Back"));})];
			// Anchor the compact desk overlay to the left. The studio camera remains visible across the right side.
			ChildSlot[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
				[SNew(SBox).WidthOverride(1440).HeightOverride(810)[SNew(SOverlay)
					+SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(32,20,0,30)
					[SNew(SBox).WidthOverride(695)
						[Panel(Docket,C(0x182322,.97f),17)]]]]];
		}
	};
}

namespace S47LastBroadcast
{
	TSharedRef<SWidget> Make(TFunction<void()> Exit,TFunction<void(FName)> View)
	{
		return SNew(SS47LastBroadcast).Exit(MoveTemp(Exit)).View(MoveTemp(View));
	}
	bool SelfTest()
	{
		FBroadcast Run;
		auto Check=[](bool Passed,const TCHAR* Requirement) {
			if (!Passed) UE_LOG(LogTemp,Error,TEXT("S47 Dead Air County selftest failed: %s"),Requirement);
			return Passed;
		};
		bool Good=true;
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
		return Good;
	}
}
