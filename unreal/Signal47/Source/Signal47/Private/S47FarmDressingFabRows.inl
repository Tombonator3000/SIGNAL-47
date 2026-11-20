// FAB-FACTORY-20261120 (S47FabFactory.h): the FAB pack's props on the farm. Written by hand, not by layout.py, and drawn only while
// s47.fab.Factory is on and the pack is here (/Game/OvergrownFactoryENV, never in Git). Same columns as PropRows and SolidRows; every
// row is another kit's mesh (Fit), stood on the foot of its bounds. Checked by SelfTest against the same places as the rest.
const FPropRow FabPropRows[]={
 // a steel wheelbarrow in front of the barn, east of its doors and the aisle's way out
 {TEXT("fab_barrow"),TEXT("/Game/OvergrownFactoryENV/Meshes/Props/SM_TrolleyCart_01.SM_TrolleyCart_01"),141.300,180.300,200.00,2,200},
 // a wooden crate beside it
 {TEXT("fab_crate"),TEXT("/Game/OvergrownFactoryENV/Meshes/Props/SM_WoodenCrate_01.SM_WoodenCrate_01"),143.100,179.700,8.00,2,220},
 // two drums by the fuel tank and the jerry cans
 {TEXT("fab_drum1"),TEXT("/Game/OvergrownFactoryENV/Meshes/Props/SM_Barrel_02.SM_Barrel_02"),108.700,177.700,30.00,2,180},
 {TEXT("fab_drum2"),TEXT("/Game/OvergrownFactoryENV/Meshes/Props/SM_Barrel_02.SM_Barrel_02"),109.350,178.420,140.00,2,180},
};
const FSolidRow FabSolidRows[]={
 {true,141.300,180.300,0.6,0,TEXT("fab_barrow")},
 {true,143.100,179.700,0.75,0,TEXT("fab_crate")},
 {true,108.700,177.700,0.36,0,TEXT("fab_drum1")},
 {true,109.350,178.420,0.36,0,TEXT("fab_drum2")},
};
