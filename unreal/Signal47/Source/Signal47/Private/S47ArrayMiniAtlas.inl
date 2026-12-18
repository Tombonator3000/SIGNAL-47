// Written by Tools/arraymini/make_assets.py: do not edit. Where each part sits in T_ArrayMini_Parts, and on the photo.
struct FArmPart{int32 X,Y,W,H;double Px,Py;}; // Px,Py: the top left on the photo (0 when the drawing places it)
constexpr double ArmAtlasW=1024,ArmAtlasH=1024,ArmBoxW=1672,ArmBoxH=941;
constexpr FArmPart ArmPart_base{624,571,128,128,0,0};
constexpr FArmPart ArmPart_bolt{216,740,40,40,0,0};
constexpr FArmPart ArmPart_bolt_hole{260,740,40,40,0,0};
constexpr FArmPart ArmPart_crank{72,740,140,60,0,0};
constexpr FArmPart ArmPart_fuse_empty{950,571,40,112,0,0};
constexpr FArmPart ArmPart_fuse_new{338,571,50,162,0,0};
constexpr FArmPart ArmPart_glow{4,740,64,64,0,0};
constexpr FArmPart ArmPart_knob{544,353,192,192,1187,169};
constexpr FArmPart ArmPart_motor_gone{4,353,204,214,336,566};
constexpr FArmPart ArmPart_motor_new{720,4,204,214,336,566};
constexpr FArmPart ArmPart_motor_old{512,4,204,214,336,566};
constexpr FArmPart ArmPart_relay{374,4,134,240,0,0};
constexpr FArmPart ArmPart_relay_gone0{212,353,162,196,831,104};
constexpr FArmPart ArmPart_relay_gone1{378,353,162,196,977,104};
constexpr FArmPart ArmPart_shaft{826,571,120,120,0,0};
constexpr FArmPart ArmPart_socket{492,571,128,128,0,0};
constexpr FArmPart ArmPart_soot{392,571,96,160,0,0};
constexpr FArmPart ArmPart_splice{4,4,366,345,684,596};
constexpr FArmPart ArmPart_tray{4,571,330,165,0,0};
constexpr FArmPart ArmPart_trim{756,571,66,126,0,0};
constexpr double ArmFuseX[6]={316,406.6,497.2,587.8,678.4,769};
constexpr double ArmRelayX[2]={921,1067};
constexpr double ArmKnobX=1283,ArmKnobY=265,ArmKnobTurn=0.5802; // the handle on the photo points this many radians short of straight down
constexpr double ArmGlandDown=58;
// the meter: T_ArrayMini_Meter is 1472 x 920; pivot, needle radius and half sweep (radians), the trim slot and the lock lamp, in its pixels
constexpr double ArmMeterW=1472,ArmMeterH=920,ArmPivotX=732,ArmPivotY=696,ArmNeedleR=478,ArmSweep=0.87266,ArmSlotX0=230,ArmSlotX1=1190,ArmSlotY=752,ArmLampX=1312,ArmLampY=752,ArmCardY1=580;
constexpr double ArmRollW=1254,ArmRollH=706;
