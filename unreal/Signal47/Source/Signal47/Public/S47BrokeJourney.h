#pragma once
#include "CoreMinimal.h"

// GAMEPLAY-03 / P1-P2 (TODO; MASTER_PLAN_20261122 lane A2, with MODE-03C, MODE-05B and ECON-FOLLOW-20261122): the broke journey as one
// native run. Day 15, the budget at $0 (and a standing requisition with -S47BrokeDebt=N), no relay in SARO's stock, a burnt command
// relay at the next ordinary antenna, and the Jeep stuck to the axle in the churned mud round the stock tank on the old grade
// (s47.econ.FollowWinch's mud), the operator at its cargo rack. From there only what a player does: the spade (the winch is $95 and not
// owned), the drive home, the evening's desk cards at OPS (pay clears the requisition first), the drive to Caliche for the relay (over
// the counter, or the emergency requisition after 20:00), the drive back, GARAGE RECEIVING, the antenna's cabinet, and the night watch
// card. Every game minute and every dollar is logged; it passes when the journey fits the shift day it starts in (to 08:00) with the
// money at or above zero. -S47FreeformTest -S47BrokeJourneyTest -UserDir=/tmp/s47-broke (S47BrokeJourneyTest.cpp); F10, Economy (M7):
// "Broke journey (GAMEPLAY-03)" sets the same start in the game as it stands, to play by hand. Nothing here is saved.
namespace S47BrokeJourney
{
 // The start: 17:00, the truck 9.5 m east and 2 m south of the tank's middle (well inside the mud, clear of the tank and its trough),
 // nosed east toward the highway; the operator 3 m behind it, at the rack.
 inline constexpr double StartHour=17,TruckOffX=9.5,TruckOffZ=2,BehindM=3;
 // A walk the test does not make (a declared placement): game seconds it would take on foot at the walker's pace (1.9 m/s, the way
 // round things 1.4 times the straight line), by the clock's rate at Clock (26 game seconds a real one by day, 14.7 by night).
 inline constexpr double WalkMps=1.9,WalkDetour=1.4;
 SIGNAL47_API double WalkGameSeconds(double Metres,double Clock);
 // The expected timeline from the rules as they stand, a line each: the log of the test and the F10 line say it. CardPay: a good card
 // on its day ($9 with ECON-TUNE21), RelayPrice: the counter's, DigMinutes: the spade's, CardMinutes: the write-up's (ECON-FOLLOW).
 SIGNAL47_API TArray<FString> Plan(int32 Debt,int32 CardPay,int32 RelayPrice,double DigMinutes,int32 CardMinutes);
}
