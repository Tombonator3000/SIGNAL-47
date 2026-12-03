#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Widgets/SWidget.h"
#include "S47Rx.h"
// SARO 1986 workstation kit, drawn on the physical CRT glass (1200 x 900 Slate units).
// Look follows Tom's five screen mockups of 3 November 2026: green phosphor on black,
// amber for the selected item and the next action, outlined panels, live plots.
namespace S47FreeformTerminal
{
 using FW=TSharedRef<SWidget>;
 FW Text(const FString& Value,int32 Tone=0);
 FW Text(TAttribute<FString> Value,TAttribute<int32> Tone);
 FW Paper(const FString& Value);
 FW Small(const FString& Value);
 // HORROR-CRIT4-20261203 (s47.hive.OpsType): Small showing the first Shown() characters of Whole (a cursor after them while it is not
 // whole), over the whole text drawn clear, so the row has its full height from the first frame and nothing below it moves; the text
 // is made again only when the count changes
 FW SmallTyping(const FString& Whole,TFunction<int32()> Shown);
 // WHY-GREY-20261115 (Tom, d74 playtest: grey keys with no reason): Why, when given, is a small dimmed line under the key while it is
 // grey, saying why and what can be done now; the pad's focus can land on it (S47Kit::Why). T::Why wraps a key built otherwise.
 FW Button(const FString& Label,TFunction<void()> Action,bool Primary=false,TAttribute<bool> Enabled=true,TAttribute<FString> Why=TAttribute<FString>());
 FW ButtonLive(TAttribute<FString> Label,TFunction<void()> Action,bool Primary=false,TAttribute<bool> Enabled=true,TAttribute<FString> Why=TAttribute<FString>());
 FW Why(FW Key,TAttribute<bool> Enabled,TAttribute<FString> Reason);
 FW Pair(FW Left,FW Right);
 FW Knob(const FString& Label,TAttribute<FString> Shown,float Min,float Max,float Step,TAttribute<float> Value,TFunction<void(float)> OnChange);
 FW Frame(const FString& Title,FW Body,TSharedPtr<SWidget> Footer=nullptr);
 // The reel deck's own look (Tom's reference, 5 Nov): dark olive, cream text, amber action. Widgets
 // built while one of these lives keep it; the green workstation screens are untouched.
 struct FReelLook { FReelLook(); ~FReelLook(); };
 // D45-20261110 (Tom: the reel deck must fit one screen without scrolling): Frame's header and footer on a fixed faceplate, the
 // body clipped to its place instead of scrolled. The owner gives it its size (1200 x 900 in a scale box). No tube effects.
 FW Faceplate(const FString& Title,FW Body,TSharedPtr<SWidget> Footer=nullptr);
 // D45-20261110: the faceplate's small parts: a square lamp (its colour live), and a live line of text at a size and colour of its own
 // (bWrap: wraps to its column; the owner gives it the height it may take).
 FW Lamp(TAttribute<FLinearColor> Lit,float Size=12);
 FW Note(TAttribute<FString> Value,int32 Size,TAttribute<FLinearColor> Colour,bool bWrap=true);
 FW Toggle(const FString& Text,TAttribute<bool> On,TFunction<void()> Action,TAttribute<bool> Enabled=true); // filled when on
 FW Filled(const FString& Text,TFunction<void()> Action,TAttribute<bool> Enabled=true); // the one thing to do
 // The right-hand header clock ("DAY 01 | 19:10"). The owner clears it when it stops.
 void SetClock(TFunction<FString()> Clock);
 // CASES-OPS-20261109: the left-hand header ("SARO OPS V4.2  TERM 1  OPR NIGHT", as Story's operations system heads its screen).
 // Empty: the old "SARO / LOCAL WORKSTATION". The owner clears it with the clock.
 void SetStation(const FString& Station);
 // D81-HEADERS-20261116: a painted header (SS47RxHeader, the receiver's) for the next Frame in place of its one-line station row; the
 // page's title then stands in an amber box under it, as on the receiver. Null: the one-line row. The owner clears it with the clock.
 void SetHeader(TSharedPtr<SWidget> Header);
 // TOM-TRACK-20261117 (Tom, d98: «TRACKING / ARRAY CONTROL»-linja skal bort): the next Frame shows no amber title box under its painted
 // header for a page of this title (the title still names the page for its sound, scroll and idle glass).
 void HideTitleTab(const FString& Title);
 // FIX-20261110: the operator's feedback and the tube's own life (the look itself is unchanged).
 // Sound: one sink for every control on the station. Kind 0 key, 1 the amber/primary action,
 // 2 a menu line or tab, 3 a knob step, 4 the cursor arriving on a control.
 // FEEL-TIERS-20261117: 5 a key pressed while it is off (its reason shows in the status line), 6 a primary action refused, 7 a
 // primary action taken (the chip, after the action has answered: kind 1 is then only the key's own click).
 void SetSound(TFunction<void(int32 Kind)> Sink);
 // A primary key's action says whether it went (false: the low no instead of the chip). Unsaid counts as went.
 void Answer(bool bOk);
 // LOOP-R7A-20261117: the action played its own phase or milestone sound (FS47FreeformSession::TierSound): its chip (7) is left out.
 void Sounded();
 bool RefusalShown();     // a key pressed while off, in the last 4 s
 FString RefusalLine();   // "NOT NOW: <ITS REASON>", or "NOT AVAILABLE NOW" without one
 bool RefusalSelfTest(TArray<FString>& Lines);
 // 0..1, what is on the air around the station: lines drop out and the picture tears with it.
 void SetInterference(TFunction<float()> Level);
 float Interference();
 // The set was just switched on: the open terminal and the idle pictures open from a line. D45-20261110: only when the supply
 // comes back (FS47FreeformSession::Step), not each time the operator sits down.
 void PowerOn();
 double PowerAge(); // seconds since PowerOn
 // D45-20261110 (Tom: the band was too big and always there; not like a real CRT): the tube's one rare, faint, soft hum bar,
 // shared by the open terminal and the idle picture on the monitor across the room (SS47Crt). Seed: the screen (0 array status,
 // 1 receiver, 2 tracking, 3 OPS), so both pictures of one monitor agree. A is 0 while there is none, which is most of the time.
 struct FHum { float Y=0,H=0,A=0; };
 FHum HumBar(double T,int32 Seed,float ScreenH);
 void PaintHum(FSlateWindowElementList& Out,int32 Layer,const FGeometry& G,const FVector2f& Size,int32 Seed,const FLinearColor& Phosphor);
 void PaintPowerOn(FSlateWindowElementList& Out,int32 Layer,const FGeometry& G,const FVector2f& Size,const FLinearColor& Phosphor);
 void SetHumScreen(int32 Screen); // the screen the next Frame is for; -1 none. The owner clears it with the clock.
 // D45-2: the tracking plot's search tick (Near 0 far off to 1 on the source) and how near a plot position is to the source. The
 // owner gives both while its terminal is open and clears them when it closes.
 void SetProbeSound(TFunction<void(float Near)> Sink);
 void SetNearness(TFunction<double(FVector2D AzEl)> Near);
 // TRACK-PEAK-20261124: the plot holds an even search tick at nearness 1 for Seconds after the marker reaches the source, one every
 // Gap seconds (0: none, as before). The owner sets it with the sinks.
 void SetProbeHold(double Seconds,double Gap);
 // TOM-TRACK-20261117: one search tick at this nearness (the AZ/EL keys' step heard, as a drag is); nothing without a sink
 void Probe(float Near);
 bool SelfTest(TArray<FString>& Report);

 // --- Workstation layout (UI-03) ---
 // RX-TABS-DUE-20261113: Due (live; tabs only) marks the tab that holds the next step: an amber "*" stays beside its label while the
 // label and its frame breathe amber at 1 Hz (DueLevel). Never on the selected tab. The label text itself is unchanged.
 struct FNav { FString Label; bool bSelected=false; TFunction<void()> Action; bool bAttention=false; TFunction<bool()> Due; };
 FW Nav(const TArray<FNav>& Items);                 // vertical menu, selected item filled amber
 FW Tabs(const TArray<FNav>& Items);                // horizontal tabs, selected filled green
 // RX-TABS-DUE-20261113: the calm-flash setting, asked while painting (the owner sets it; none: not calm). DueLevel is the due cue's
 // brightness 0..1: a sine at 1 Hz (two changes of direction a second), held at 1 when calm. DueRing lays that breathing amber frame
 // over a key while Due() says it is the one to press; it takes no clicks and moves no layout.
 void SetCalm(TFunction<bool()> Calm);
 bool CalmNow();
 float DueLevel(double Seconds,bool bCalm);
 FW DueRing(FW Inner,TFunction<bool()> Due);
 // PT160 (playtest d160, 382->383: the receiver's lock moved the TUNE page ~20 px as the grey key's reason went away, and clicks missed):
 // a Big key with a why-line (Big(...,Why)) laid over a room as tall as the key and WhyLines lines of its reason, so the reason coming
 // and going never moves the page around it. The room is an invisible stand-in (Hidden: measured, never drawn, hit or focused).
 FW HoldRoom(FW Key,int32 WhyLines=2);
 // RX-LOOK-20261113 (-> M3, M6; Tom 13 November: «Få receiver til grafisk å se mer ut som bilde nr. to. Masse FX.»): the receiver PC's
 // own frame, on every one of its tabs, after Tom's reference picture: the header (a dish emblem, SARO OPS, the station's name, the
 // date and clock, the array's pointing), the tab row behind the page's title in an amber box (the same labels, selected look and due
 // cue as Tabs), the state banner, the page in a body that must not need scrolling, the next step in words, and a row of the keys
 // that work here. Header and Banner are painted widgets the owner makes (SS47RxLook); the frame only places them. The frame takes
 // the keys OnKey answers true to (F1 to F5 for the tabs), tells BodyHeight every frame how high the body may be (units), and keeps
 // the tube's own life as Frame has it (the hum bar, what is on the air, the set coming on).
 struct FRxFrame
 {
  FString Title;
  TArray<FNav> Tabs;
  TSharedPtr<SWidget> Header,Banner,Body;
  TAttribute<FString> Prompt;TAttribute<bool> Urgent=false;
  TArray<FString> Keys,PadKeys;
  TSharedPtr<float> BodyHeight;
  TFunction<bool(const FKey&)> OnKey;
 };
 FW RxFrame(const FRxFrame& In);
 // The body that frame leaves on a glass so high (units, the picture's own margin already taken off): for a page that has to know
 // before the first frame, and for the self-test.
 float RxBodyRoom(float High);
 // A panel of the receiver's frame: a thin double line round the body, the title set into the line at the top left, and a live
 // note set into it at the top right.
 FW RxPanel(const FString& Title,FW Body,TAttribute<FString> Right=FString());
 // A small key for the receiver's frame (as Button, lower: the frame has no room for the tall ones). RX-LOOK gjennomgang 14 Nov:
 // bFocusable false for a key that must not take the keys from the page's own key target when clicked (the sky chart's step keys:
 // a click on one gave it the keyboard, and the arrows then walked between keys while the key row said ARROWS STEER).
 FW RxKey(const FString& Label,TFunction<void()> Action,bool Primary=false,TAttribute<bool> Enabled=true,int32 Size=22,bool bFocusable=true);
 FW Panel(const FString& Title,FW Body,bool bFilledHeader=false);
 FW Heading(const FString& Value,int32 Size=30);    // amber section title
 FW Banner(TAttribute<FString> Value,TAttribute<bool> Urgent=true); // amber framed status line, pulses when urgent
 // Kind: 0 outline green, 1 primary amber outline, 2 filled green
 FW Big(TAttribute<FString> Label,TFunction<void()> Action,int32 Kind=0,TAttribute<bool> Enabled=true,TAttribute<FString> Why=TAttribute<FString>());
 struct FRow { TArray<FString> Cells; bool bSelected=false; TFunction<void()> Action; FString Badge; };
 // D48-20261110: Size is the rows' type size (the head stays 22); an empty Head draws no head row. A cell may hold a line break.
 FW Table(const TArray<FString>& Head,const TArray<float>& Widths,const TArray<FRow>& Rows,int32 Size=23);
 // OPS-RECORDS-20261115 (Tom 15 November, d74 on the TV with a gamepad: «OPS findings må redesignes så den utnytter plassen bedre»):
 // the records list that fills the glass down to its foot, with the whole record beside it (or under it when the type is too large
 // for two columns). A column whose cells are all empty is left out; a cell too long for its column ends at a word, with "...".
 // The list itself has the keys (the owner gives it to OpenTerminal as KeysTo): UP / DOWN (D-pad, left stick) move the marker,
 // PAGE UP / DOWN and HOME / END jump, LB / RB (TAB, SHIFT+TAB) step the tabs, A / ENTER opens the row (OnOpen) or reads its record
 // (RIGHT too: UP / DOWN and the right stick then scroll it; A, LEFT or another row back), LEFT goes on to the OPS menu. B leaves the
 // screen, as everywhere on the glass (SS47ScreenView). Moving the marker builds nothing again; OnPick only tells the owner.
 struct FRecordRow { FString Key; TArray<FString> Cells; int32 Group=0; bool bNew=false; FString Head,Body; TArray<FString> Facts; };
 struct FRecordList
 {
  TArray<FString> Head;
  TArray<float> Widths;   // per column: > 0 a share of the room left (the record's title), < 0 the cell's own width, at most -Width characters
  TArray<FRecordRow> Rows;
  int32 Selected=0,Size=23;
  FString Empty,OpenLabel; // Empty: said when there are no rows; OpenLabel: what A does when OnOpen is given ("NEXT PAGE")
  TFunction<void(int32)> OnPick,OnOpen,OnTab; // OnTab: -1 or +1
  TFunction<FW(int32)> Detail; // the record's panel for a row; none: its Head, Facts and Body
 };
 FW RecordList(const FRecordList& In);
 // The words of Text that fit Width ("..." after the last whole word that fits); Text itself when it fits. One word longer than
 // the width is cut inside itself, the only time a word is (a place name of one long word in a narrow column).
 FString FitWords(const FString& Text,float Width,TFunctionRef<float(const FString&)> Measure);
 FW Value(const FString& Label,TAttribute<FString> Shown,bool bAmber=false); // label left, value right
 FW Readout(const FString& Label,TAttribute<FString> Shown,TAttribute<float> Fill=-1.f); // big number, optional bar
 FW Meter(const FString& Label,TAttribute<FString> Shown,TAttribute<float> Fill); // one line (name left, value right) over a thin progress bar
 FW Display(const FString& Label,TAttribute<FString> Value,TAttribute<FString> State); // name and state on one line, the value large beneath
 FW Control(const FString& Label,TAttribute<FString> Shown,float Min,float Max,float Step,TAttribute<float> Value,TFunction<void(float)> OnChange);
 FW Spectrum(TFunction<FS47Rx()> Receiver,TFunction<FS47Profile()> Card,TFunction<double()> Quality);
 // R8A-20261117: SourceAt, when given, is the selected source's AZ / EL, drawn as a labelled ring with a dashed line from the marker
 // (TOM-TRACK-20261117: an X below 0 draws no ring and no legend line: the source is not found yet)
 FW SkyPlot(TFunction<FVector2D()> Target,TFunction<FVector2D()> Current,const FString& Source,TFunction<void(FVector2D)> OnAim=nullptr,TFunction<bool()> OnTarget=nullptr,TFunction<FVector2D()> SourceAt=nullptr);
 // LOOP-DESK-20261120: Pick, when given, is told the point clicked (0 north, 1 south, 2 east, 3 west, 4 centre: the session's order)
 FW FivePoint(TFunction<int32()> Done,TFunction<bool()> Running,TFunction<bool()> Required,TFunction<void(int32)> Pick=nullptr);
 // D48-20261110 (D46-14): the TUNE page's fine-tuning window (the spectrum zoomed on the target, the tuned marker moving as the dial turns,
 // the peak growing with the carrier lock) and the DATA page's spectrogram (Sample: time 0..1, frequency 0..1 to brightness 0..1; Has false: nothing yet).
 // TUNE-VARIETY-20261124 (Tom 24 Nov: "make the tuning signals look different every time"): the zoom's own look for one job, fixed by
 // a seed (the job's id, its night and the game's seed), never drawn again per frame. The kind keeps its meaning (0 a point source: a
 // narrow peak; 1 the pulsar: a narrow peak that ticks; 2 the hydrogen line: a broad hump with its core); then within the kind where
 // the target stands in the window (Place, -1..1 of the half window from the centre, never at it), the peak's width and strength, a
 // weaker lobe beside it (in peak widths, past the hold window) that sways (Drift: signed, the noise runs that way too), the noise
 // floor and its grain, and up to two narrow spurs well clear of the target. bOn false: the look as before. Pure.
 struct FTuneLook
 {
  bool bOn=false;int32 Kind=0;
  float Place=0,Width=1,Strength=1,LobeAt=0,LobeGain=0,Drift=0,Floor=1,Grain=1;
  int32 Spurs=0;float SpurAt[2]={0,0},SpurGain[2]={0,0};
  bool Same(const FTuneLook& O)const;
  float Apart(const FTuneLook& O)const; // how far apart two looks are by eye (1: plainly different)
 };
 FTuneLook TuneLook(uint32 Seed,int32 Source,bool bOn);
 int32 TuneKind(int32 Source); // 0 point source, 1 pulsar, 2 hydrogen line
 FW TuneZoom(TFunction<FS47Rx()> Receiver,TFunction<FS47Profile()> Card,TFunction<double()> Quality,float Height=190,TFunction<FTuneLook()> Look=nullptr);
 FW Spectrogram(TFunction<float(float,float)> Sample,TFunction<bool()> Has,float Height);
 // State per element: 0 ready, 1 selected, 2 isolated/fault, 3 moving
 FW AntennaGrid(int32 Count,TFunction<FString(int32)> Label,TFunction<int32(int32)> State,TFunction<void(int32)> Pick);
 FW Columns(const TArray<TPair<float,FW>>& Columns,float Gap=14);
 FW Split(const TArray<TPair<float,FW>>& Columns);   // one outlined strip, vertical rules between columns
 FW TitleRow(const FString& Left,TAttribute<FString> Right);
 // FIX-20261110: a frame off the video digitizer, in the tube's own phosphor (no image: nothing to read yet). With an action it
 // is a key, framed amber when it is the one selected.
 FW Picture(class UTexture2D* Image,float Width,const FString& Caption=FString(),bool bSelected=false,TFunction<void()> Action=nullptr,bool bDue=false);
}
