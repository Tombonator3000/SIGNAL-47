#pragma once

#include "S47Freeform.h"
#include "S47CountyMap.h"
#include "Misc/Paths.h"
#include "S47FieldTicker.h"
#include "S47HiveFieldManifest.h"
#include "S47NightTally.h"
#include "S47Crosstalk.h"
#include "S47HiveAuthor.h"
#include "S47HiveMark.h"
#include "S47CaseTokens.h"
#include "S47PointOut.h"
#include "S47Glance.h"
#include "S47TextCritic.h"
#include "S47TextFix.h"
#include "S47PhotoOwn.h"
#include "S47PhotoGaze.h"
#include "S47PhotoLoop.h"
#include "S47CasesWard.h"
#include "S47GearEdge.h"
#include "S47AlienAgenda.h"
#include "S47M1Follow.h"
#include "S47EconFollow.h"
#include "HAL/IConsoleManager.h"
#include "S47ArrayWork.h"
#include "S47IndoorAudio.h"
#include "S47CloseEncounter.h"
#include "S47CameraKit.h"
#include "S47DirectorCam.h"
#include "S47DevWaves.h"
#include "S47SaroWallWatch.h"
#include "S47GoalLine.h"
#include "S47RuleBreak.h"
#include "S47IdleLure.h"
#include "S47Balloon.h"
#include "S47SaroSave.h"
#include "S47Saves.h"
#include "S47SaroNight.h"
#include "S47StationFiles.h"
#include "S47SaroPower.h"
#include "S47RoomLights.h"
#include "S47Image.h"
#include "S47FreeformAudioDesk.h"
#include "S47RoomDecor.h"
#include "S47PropsReuse.h"
#include "S47RoadAnchors.h"
#include "S47LoopDesk.h"
#include "S47FarmSite.h"
#include "S47Taken.h"
#include "S47TakenBill.h"
#include "S47DeputyRound.h"
#include "S47NightLog.h"
#include "S47Tape.h"
#include "S47Handling.h"
#include "S47SaroCot.h"
#include "S47Hide.h"
#include "S47Attention.h"
#include "S47DoorLoop.h"
#include "S47SaroKnows.h"
#include "S47SaroLocks.h"
#include "S47SaroRoomThings.h"
#include "S47OfficePapers.h"
#include "S47PinBoard.h"
#include "S47Enlarger.h"
#include "S47Darkroom.h"
#include "S47WardReport.h"
#include "S47Answer.h"
#include "S47LeftGear.h"
#include "S47LocationCards.h"
#include "S47Openings.h"
#include "S47Outfit.h"
#include "S47Places.h"
#include "S47DreadPrinter.h"
#include "S47LoopLedger.h"
#include "S47LoopWeek1.h"
#include "S47Script.h"
#include "S47Witness.h"
#include "S47EventPlaces.h"
#include "S47Predecessor.h"
#include "S47Mail.h"
#include "S47RadioTips.h"
#include "S47TownSites.h"
#include "S47TownMap.h"
#include "S47TownUse.h"
#include "S47Townsfolk.h"
#include "S47Visitors.h"
#include "S47MotelNight.h"
#include "S47FieldLife.h"
#include "S47TrailCamera.h"
#include "S47NightRhythm.h"
#include "S47Rhythm.h"
#include "S47AlienKinds.h"
#include "S47ScriptPlayer.h"
#include "S47Aftermath.h"
#include "S47Dread30.h"
#include "S47SaroDisturbed.h"
#include "S47FarmNight.h"
#include "S47IndoorDread.h"
#include "S47SaroMoved.h"
#include "S47FarmHouse.h"
#include "SS47TapeScope.h"
#include "S47FreeformTerminal.h"
#include "SS47Widgets.h"
#include "S47FreeformRecords.h"
#include "S47GameStyle.h"
#include "S47ReceiverReadout.h"
#include "S47ReceiverSound.h"
#include "S47RxSearch.h"
#include "SS47ScreenView.h"
#include "CoreGlobals.h"
#include "UObject/GarbageCollection.h"
#include "S47FreeformDirector.h"
#include "S47MissionAlderete.h"
#include "S47FirstOut.h"
#include "S47FreeformWorld.h"
#include "S47FieldRadio.h"
#include "S47HudGauges.h"
#include "S47MessageQueue.h"
#include "S47TonightNote.h"
#include "S47CaseFieldTests.h"
#include "S47Cairn.h"
#include "S47Main.h"
#include "S47MissionMine.h"
#include "S47HighwayUfo.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "S47Album.h"
#include "S47FieldCamera.h"
#include "S47Story.h"
#include "S47Web.h"
#include "S47UI.h"
#include "S47Kit.h"
#include "S47Docs.h"
#include "S47Audio.h"
#include "S47Walker.h"
#include "S47World.h"
#include "S47Flow.h"
#include "S47Happenings.h"
#include "S47Tension.h"
#include "S47Hive.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47WeekCaseChurch.h"
#include "S47WeekCaseField.h"
#include "S47WeekCurve.h"
#include "S47Fatigue.h"
#include "S47WeatherLive.h"
#include "S47Observing.h"
#include "S47Inter.h"
#include "S47Keys.h"
#include "S47Gamepad.h"
#include "S47RxLook.h"
#include "S47SkyAcquire.h"
#include "SS47RxLook.h"
#include "S47Three.h"
#include "S47Thoughts.h"
#include "S47SmallHints.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Brushes/SlateColorBrush.h"
#include "S47UiSound.h"
#include "S47StrikeField.h"
#include "S47SignalBasis.h"
#include "S47SignalInstrument.h"
#include "S47SignalKept.h"
#include "S47NumbersStation.h"

namespace S47FreeformLocal
{
	inline const TCHAR* const MotorKey=TEXT("freeform");
	inline constexpr double SecondsPerDay=86400., RealDay=1800., RealNight=2700.;
	inline constexpr double PulsarPeriod=1.1879;
	static_assert(PulsarPeriod==S47SignalBasis::PulsarPeriod,"SIGNAL-EXT-02: the shared basis keeps the pulsar's period");
	inline constexpr int32 PhotoStrip=6;
	inline constexpr double TicksIn=9.30,TicksOut=12.60;
	inline const double Ticks[]={9.30,9.48,9.66,9.84,11.40,11.60,11.80,12.00,12.20,12.40,12.60};
	inline const FVector2D Cross[]={{0,.5},{0,-.5},{.5,0},{-.5,0},{0,0}};
	inline const double BeamOffsets[]={-.5,.5,0};
	inline constexpr TCHAR DayReferenceId[]=TEXT("FF-D0003-REFERENCE-DAYLIGHT");
	inline constexpr TCHAR NightReferenceId[]=TEXT("FF-D0003-REFERENCE-NIGHT");

	struct FBasisEar
	{
		double Was=-1;int32 Source=-1;uint32 Told=0;const void* Session=nullptr;
		S47SignalInstrument::FMotion Motion;double DishAz[32]={},DishEl[32]={};int32 Dishes=0;uint64 MotionFrame=0;double Share=1;
		int32 FaultWas=0;double FaultFor=0;uint32 FaultTold=0;FString FaultJob;
		double AudioWas=-1;
		void Silence(){Was=-1;AudioWas=-1;Dishes=0;MotionFrame=0;Motion=S47SignalInstrument::FMotion();Share=1;FaultWas=0;FaultFor=0;}
	};
	extern FBasisEar BasisEar;

	struct FKeptEar{const void* Session=nullptr;FString Told;};
	extern FKeptEar KeptEar;

	bool Basis(int32 Source);
	void BasisBeep(US47Audio& A,const S47SignalBasis::FSound& S,double Delay=0);
	void BasisSounds(US47Audio& A,int32 Source,double From,double To,double Length,float C);
	void BasisTick(US47Audio& A,int32 Source,float C);
	const FS47Profile& CardOf(const FS47FreeformSession::FJob& J);
	double TrueOffDeg(const FS47FreeformSession::FJob& J);
	void InstrumentSounds(US47Audio& A,int32 Source,double From,double To,double Length,float C,const S47SignalInstrument::FHeard& H,double Far);
	void InstrumentTick(US47Audio& A,int32 Source,float C,double Far);
	bool UseCapturedSound(const S47CaptureSound::FTrack* Capture,bool NoSound);
	double SafeNum(const S47J::FObj& O,const TCHAR* K,double D=0);
	int32 SafeInt(const S47J::FObj& O,const TCHAR* K,int32 D=0);
	bool Specialized(const FString& Id);
	bool MarkCoversTicks(double In,double Out);
	uint32 TakeSeed(const FS47FreeformSession::FJob& J,int32 Tape);
	float TakeClarity(const FS47FreeformSession::FJob& J);
	int32 TapeSource(const FS47FreeformSession::FJob* J,bool bControl);
	const S47SignalKept::FTake* KeptOf(const FS47FreeformSession::FJob* J,bool bControl=false);
	void KeptSounds(US47Audio& A,const S47SignalKept::FTake& K,double From,double To,double Length,float Fallback);
	void KeptTick(US47Audio& A,const S47SignalKept::FTake& K,double At,float Fallback);
	FString MarkedAsHeard(const FS47FreeformSession::FJob& J);
	double BeamLevel(double ActualAz,double SourceAz);
	FString InstrumentConclusion(const FString& Id);
	bool JsonVersion(const S47J::FObj& O);
	bool EncoderChanged(const FVector2D& Before,const FVector2D& After);
	using ECaseCondition=FS47FreeformCases::ECondition;
	ECaseCondition CaseCondition(int32 Line,int32 Test);
	FString CaseTestName(int32 Line,int32 Test);
	FString LateStep(int32 Line,const TMap<FString,FString>& Kept);
	FString JoinAnd(const TArray<FString>& L);
	FString DeskText(bool bKnown,bool bEarlier,double Minutes,int32 Tonight,double Hour,bool bEyes=true);
	FString StageText(FS47FreeformSession::EJobStage Stage);
	bool DayThreePair(const FS47FreeformSession::FJob& Job);
	bool ReferenceWindow(double Clock,bool bNight);
	FString R8aGridIds(FString Text);
	void S47PointArrayAtPace(AS47Web* W,double Az,double El,double Base);
	FString SupplyPartName(const FString& Part);
	FString StatusWord(const FS47FreeformSession::FJob& J,bool bSelected);
	TArray<FString> S47StationPages(const FString& Text,int32 Wide,int32 Budget);
	int32 CaseStepRank(FS47FreeformSession::ECaseStep S);
}

using namespace S47FreeformLocal;

namespace S47RestWake
{
	inline constexpr uint32 SaltBigMotel=0x4e333042u,SaltRoust=0x4e333052u,SaltOwn=0x4e33304fu,SaltGate=0x4e333047u;
	inline constexpr double SlotS=1800.;
	int64 SlotOf(double Clock);
	float Draw(bool bSeeded,int32 Seed,int32 Night,double StartClock,uint32 Salt);
	bool SelfTest(TArray<FString>& Lines);
}
