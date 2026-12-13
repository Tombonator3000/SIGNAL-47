#include "S47RoomDecor.h"
#include "S47Album.h"
#include "S47PhotoGaze.h"
#include "S47Audio.h"
#include "S47Darkroom.h"
#include "S47DarkroomWall.h"
#include "S47Dossier.h"
#include "S47Freeform.h"
#include "S47FreeformWorld.h"
#include "S47Gamepad.h"
#include "S47Handling.h"
#include "S47Image.h"
#include "S47Inter.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47PlasterCast.h"
#include "S47SaroCot.h"
#include "S47SaroInside.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"

static TAutoConsoleVariable<int32> CVarRoomDecor(TEXT("s47.room.Decor"),1,
 TEXT("ROOM-DECOR-20261106-03: 1 (default) frames in the photo lab, Dale's office, the records room and over the field cot, posters bought in Caliche or found, and a shelf at SARO for kept things (a stone, a nodding spaceman, a plaster positive); 0 the four frames on the control room's west wall only, as before (what was had and hung is kept in the save)."),
 ECVF_Default);
static TAutoConsoleVariable<int32> CVarDecorSlotFace(TEXT("s47.look.DecorSlotFace"),1,
 TEXT("LOOKS-M6-20261125: 1 (default) a room's frame whose measuring line goes on past the wall its slot names (the records room's east face at x -1.0 stops no trace; the line met the office's west wall 0.11 m further, so frame and poster hung inside the wall) hangs on the named face; 0 where the line met something, as up to 0.9.209. Read when a frame is placed (a new load)."),
 ECVF_Default);

namespace
{
 // Above the corner PC, clear of the file cabinets and the room's corner.
 constexpr double SlotZ[FS47RoomDecor::SlotCount]={.85,1.75,2.65,3.55};
 constexpr double FrameCardOut=.012; // WALL-PINS-20261202: a moved pin this far out from its frame's measured face
 constexpr double SlotY=1.82,FrameW=.76,FrameH=.58,PictureW=.66,PictureH=.48,FallbackWall=-6.2;

 // ---------- ROOM-DECOR-20261106-03 ----------
 // A poster's frame, 2:3 as the prints are (1024 x 1536).
 constexpr double PosterFrameW=.53,PosterFrameH=.76,PosterW=.47,PosterH=.705;
 const TCHAR* const CubePath=TEXT("/Engine/BasicShapes/Cube.Cube");
 const TCHAR* const BallPath=TEXT("/Engine/BasicShapes/Sphere.Sphere");
 const TCHAR* const CylPath=TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
 const TCHAR* const BasePath=TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
 // The cinema posters' own plane (Tools/cinemaposters/README.md): 100 x 100 cm, face +Z, u along its x, v along its y.
 const TCHAR* const PlanePath=TEXT("/Game/Signal47/Art/CinemaPosters/SM_CinemaPosterPlane.SM_CinemaPosterPlane");
 const TCHAR* const ShelfId=TEXT("ff:decor:shelf");
 constexpr int32 CotSpec=-2,MaxTries=3;
 // LOOKS-M6-20261125: how far past a room slot's Reach a measured face may lie before the frame goes on the slot's own face instead
 constexpr double SlotFaceSlack=.03;
 // The rooms' frames: where to stand to measure (three: x, the frame's middle's height, z), the way to the wall, and how far it is
 // (S47SaroClip's wall boxes). The room's group, so the frame shows and hides with the room.
 struct FRoomSlot{const TCHAR* Key;const TCHAR* Room;const TCHAR* Parent;double X,Y,Z,DX,DZ,Reach;};
 const FRoomSlot RoomSlots[]={
  // the photo lab (walls inside x 12.8..19.0, z -5.8..0.8, 3.0 m; its door in the west wall at z -1.7..-0.7): the south wall, clear
  // of the door's swing, and over the low records cabinet (SM_PhotoLab_RecordsDetail: x 15.7..18.3, a metre high)
  {TEXT("lab:0"),TEXT("PHOTO LAB"),TEXT("yard.occluders[2]"),14.25,1.65,-.15,0,1,.95},
  {TEXT("lab:1"),TEXT("PHOTO LAB"),TEXT("yard.occluders[2]"),17.0,1.75,-.15,0,1,.95},
  // Dale's office (x -0.82..1.77, z 7.3..10.31, 2.8 m): its east wall, over the chair, clear of the door's swing and the window
  {TEXT("office:0"),TEXT("DALE'S OFFICE"),TEXT("annex.group"),1.0,1.66,8.5,1,0,.77},
  {TEXT("office:1"),TEXT("DALE'S OFFICE"),TEXT("annex.group"),1.0,1.66,9.45,1,0,.77},
  // the records room (x -6.0..-1.0, z 6.8..10.5): its east wall, between the card index (z 7.95) and the bookcase (from z 10.12)
  {TEXT("records:0"),TEXT("RECORDS"),TEXT("annex.group"),-1.8,1.68,9.15,1,0,.8},
 };
 // The cot's frame: on the wall it stands along, its middle this high over the floor and this far toward the foot from the cot's
 // middle; the shelf there: at the head, its board's top this high.
 constexpr double CotFrameY=1.45,CotFrameAlong=.30,CotShelfBack=.53,CotShelfTop=1.10;
 const TCHAR* const CotKey=TEXT("cot:0");
 // The shelf in the control room: on the west wall's painted face (x -5.993, S47EastWingProps), over the filing cabinets (from z -1.48,
 // their tops at 1.32, the radio on them at z -1.15) between the calendar (z -1.90) and the first frame (from z 0.47).
 constexpr double ShelfX=-5.2,ShelfZ=-.8,ShelfReach=.793,ShelfTopY=1.80;
 constexpr double ShelfW=.80,ShelfD=.21,ShelfT=.025,SpotStep=.26;
 FVector Three(const FVector& U){return FVector(U.X,U.Z,U.Y);} // an Unreal direction in three's axes
 FVector AlongOf(const FVector& N){return FVector(-N.Z,0,N.X);}
 // The first solid thing on the line (FS47Handling::Solid: drawn, not glass or a light's shaft), the player and the decor not counted.
 bool SolidHit(UWorld* World,const FVector& A3,const FVector& B3,FCollisionQueryParams Q,FHitResult& Out)
 {
  for(int32 Pass=0;Pass<6;++Pass)
  {
   if(!World->LineTraceSingleByChannel(Out,S47Three::ToUE(A3),S47Three::ToUE(B3),ECC_Visibility,Q))return false;
   if(FS47Handling::Solid(Out.GetComponent()))return true;
   Q.AddIgnoredComponent(Out.GetComponent());
  }
  return false;
 }
 // The words new here, for the word check (S47Dossier::LintWords).
 const TCHAR* const ShelfDeskWords=TEXT("A plank shelf on two steel brackets, over the filing cabinets. Three places on it, for what you keep.");
 const TCHAR* const ShelfCotWords=TEXT("A plank shelf on two steel brackets, over the head of the cot. Three places on it, for what you keep.");
 const TCHAR* const NoPostersWords=TEXT("No posters yet. The souvenir shop and the Feed & Seed in Caliche sell them, and one is out there to be found.");
 const TCHAR* const PosterBoughtWords=TEXT("Rolled up under your arm. At SARO, E on any frame hangs it.");
 const TCHAR* const PosterFoundWords=TEXT("You work the tacks out and roll it up. At SARO, E on any frame hangs it.");
 // SARO-WALLS-20261127 (s47.saro.WallFinds)
 const TCHAR* const PosterBoughtPinWords=TEXT("Rolled up under your arm. At SARO, hang it in a frame, or pin it to any wall from a frame's list.");
 const TCHAR* const PosterFoundPinWords=TEXT("You work the tacks out and roll it up. At SARO, hang it in a frame, or pin it to any wall from a frame's list.");
 const TCHAR* const PinWallWords=TEXT("Pin it to a wall");
 // WALL-PINS-20261202 (s47.room.WallPins)
 const TCHAR* const PosterBoughtWallWords=TEXT("Rolled up under your arm. At SARO, pin it to any wall: YOUR POSTERS in the album.");
 const TCHAR* const PosterFoundWallWords=TEXT("You work the tacks out and roll it up. At SARO, pin it to any wall: YOUR POSTERS in the album.");
 const TCHAR* const PostersHeadWords=TEXT("Rolled up at SARO. Pin one to any wall inside the building; pinned again, it moves.");
 const TCHAR* const PinAgainWords=TEXT("Move it to another wall");
 const TCHAR* const BobbleBoughtWords=TEXT("Wrapped in a sheet of newspaper. At SARO he goes on the shelf.");
 const TCHAR* const BobbleSaleWords=TEXT("A spaceman with his head on a spring, for a shelf, not a dash. He nods at anybody who comes near.");
 const TCHAR* const StoneWords=TEXT("The stone goes on the shelf, with a little of the land's dust under it.");
 const TCHAR* const NoStoneWords=TEXT("A stone off the land: pick one up out there with the throw key and bring it in, in your hand or your pocket.");
 const TCHAR* const ShelfFullWords=TEXT("The shelf is full. Take something off it first.");
}

static TAutoConsoleVariable<int32> CVarWallFinds(TEXT("s47.saro.WallFinds"),1,
 TEXT("SARO-WALLS-20261127 (Tom 27 Nov: «finne, kjøpe bilder, foto, plakater som man kan henge rundt»): 1 (default) three more pictures (a motel card at the gas station, the 1420 card in its lobby, a road map found at the mine), and every poster had can be pinned straight on any wall at SARO as well as hung in a frame; 0 the six posters, in frames only, as before (what was had or pinned stays in the save)."),
 ECVF_Default);

static TAutoConsoleVariable<int32> CVarWallPins(TEXT("s47.room.WallPins"),1,
 TEXT("WALL-PINS-20261202 (Tom 2 Dec: «henge opp bilder/plakater ... i alle rom på SARO, direkte på veggene»): 1 (default) no frames in any SARO room (the west wall's four included; the shelf stays); prints and posters go straight on the walls (s47.saro.PinAnywhere), a save's framed ones pinned once where their frames were, and the posters had pinned from the album's YOUR POSTERS or the shelf; 0 the frames as before (what was framed shows in its frame again). Read when a session begins."),
 ECVF_Default);

bool FS47RoomDecor::On(){return CVarRoomDecor.GetValueOnGameThread()!=0;}
// (review 2 Dec: no frames only while a print and a poster can both go straight on any wall; else the frames as before)
bool FS47RoomDecor::PinsWanted(bool bCvar,bool bAnywhere,bool bFinds){return bCvar&&bAnywhere&&bFinds;}
bool FS47RoomDecor::Pins(){return PinsWanted(CVarWallPins.GetValueOnAnyThread()!=0,FS47DarkroomWall::Anywhere(),Finds());}
bool FS47RoomDecor::Finds(){return On()&&CVarWallFinds.GetValueOnAnyThread()!=0;}
bool FS47RoomDecor::Offered(const FPoster& P){return !P.bWallFind||Finds();}

const TArray<FS47RoomDecor::FPoster>& FS47RoomDecor::Posters()
{
 // The Plaza's two one-sheets (Tools/cinemaposters, cooked: /Game/Signal47/Art/CinemaPosters), the comet poster and the observatory's
 // own (the web version's pictures, Content/WebData/art). All of them made up; no names, no brands.
 static const TArray<FPoster> P={
  {TEXT("desert_sky"),TEXT("THE DESERT SKY"),TEXT("/Game/Signal47/Art/CinemaPosters/T_Cinema_DesertSky.T_Cinema_DesertSky"),nullptr,TEXT("souvenir"),nullptr,2,
   TEXT("A one-sheet off the Plaza's last run, THE DESERT SKY: a man walking a night road under a big moon. He got a stack of them when the picture closed."),
   TEXT("A man walking a night road under a moon too big for it. A Plaza presentation."),false},
  {TEXT("matinee"),TEXT("FRIDAY MATINEE"),TEXT("/Game/Signal47/Art/CinemaPosters/T_Cinema_FridayMatinee.T_Cinema_FridayMatinee"),nullptr,TEXT("souvenir"),nullptr,1,
   TEXT("The Plaza's matinee bill: a rocket, an elephant in a hat and two children in the front row. A dollar, he says, and it cheers up any wall."),
   TEXT("A rocket, an elephant in a hat, two children in the front row of the Plaza Theatre. Very cheerful, and very loud for this wall."),false},
  {TEXT("halley"),TEXT("THE COMET"),nullptr,TEXT("halleyPoster"),TEXT("feed"),nullptr,1,
   TEXT("A stack of comet posters by the register: the comet over a mesa, and a blank box at the foot for your own dates. The feed man has one on his door."),
   TEXT("The comet over a mesa, its tail down the sky, and a blank box at the foot where somebody meant to write the nights."),false},
  {TEXT("saro"),TEXT("THE OBSERVATORY"),nullptr,TEXT("saro"),nullptr,TEXT("backroom"),0,
   TEXT("Tacked to the wall beside the north window, curling at the corners: the observatory's own poster, the dish drawn in white on black. The paper over the dish is worn shiny, as if a thumb was pressed to it, over and over."),
   TEXT("SOUTHWEST ASTRONOMICAL RESEARCH OBSERVATORY, the dish drawn in white on black. It hung for years by the window in the old house's back room, the one that looks this way."),false},
  // ART-01 / ROOM-DECOR-03 (23 Nov): two more to find, both made without image generation. "listen" is SARO's own staff print (the same art as the
  // one on the control room's west wall, ScreenArt runtime/poster_listen); "skywatch" is a 1984 stencil-copied flyer typeset with the project's own
  // fonts (ScreenArt/tools/typeset_skywatch.py; its text is PROP_CONTACT_FLYER_1984). Neither is sold: they are on the walls of the old house's
  // kitchen and the line shack, the same take-down button as the observatory's. A missing image only leaves the frame empty, as for any poster.
  {TEXT("listen"),TEXT("LISTEN. RECORD. ANALYZE. UNDERSTAND."),nullptr,TEXT("listen"),nullptr,TEXT("kitchen"),0,
   TEXT("Rolled up behind the icebox with a rubber band round it, a spare of the staff print that hangs in the control room: LISTEN, RECORD, ANALYZE, UNDERSTAND, and the dish under a low moon."),
   TEXT("The observatory's staff print: four words, a dish and a low moon. Somebody printed more than the building has walls for."),false},
  {TEXT("skywatch"),TEXT("KEEP WATCH. KEEP NOTES."),nullptr,TEXT("skywatch1984"),nullptr,TEXT("shack"),0,
   TEXT("Tacked beside the calendar, a purple stencil copy gone soft: SKY WATCH, AN OPEN EVENING, MAY 18, 1984. Below, in typewriter type, a note on how to look at the sky without climbing anything."),
   TEXT("A stencil-copied flyer for a public talk on distant lights, May 1984. It says in plain words that nothing confirmed will be presented."),false},
  // SARO-WALLS-20261127 (s47.saro.WallFinds): three more, all the project's own screen art (ArtSource/ScreenArt, art-ids.json): the Sierra
  // Motor Court's sign (runtime/sign_sierra_on) as the motel's give-away counter card, the radio station's card (runtime/sign_1420) and
  // the state road map (runtime/map_new_mexico). Made up, no brands.
  {TEXT("sierra"),TEXT("SIERRA MOTOR COURT"),nullptr,TEXT("sierra"),TEXT("gas"),nullptr,1,
   TEXT("A stiff counter card from the rack by the door: the Sierra Motor Court's sign in red and blue, CLEAN ROOMS and VACANCY. The motel leaves a box of them; the attendant says nobody ever takes the hint."),
   TEXT("The Sierra Motor Court's sign on a counter card, the neon drawn on. VACANCY, it says, as it always does."),true},
  {TEXT("nightline"),TEXT("1420 AM NIGHT LINE"),nullptr,TEXT("sign1420"),TEXT("radio"),nullptr,1,
   TEXT("A card from the lobby's stack, 1420 AM NIGHT LINE in cream on green. A dollar for the station's coffee can. Earl signs the back if you ask."),
   TEXT("The night line's card from the radio station in town. Somebody is always up on 1420."),true},
  {TEXT("roadmap"),TEXT("NEW MEXICO ROAD MAP"),nullptr,TEXT("map"),nullptr,TEXT("mine"),0,
   TEXT("Folded into a crack in the timbers by the adit, dry and soft as cloth: a state road map. Somebody marked it in red pencil, an X and a circle with a question mark, years ago by the look of it."),
   TEXT("A state road map gone soft at the folds, an X and a circled question mark in red pencil. Whoever marked it never wrote down why."),true},
 };
 return P;
}

const FS47RoomDecor::FPoster* FS47RoomDecor::PosterOf(const FString& Id)
{
 return Posters().FindByPredicate([&Id](const FPoster& P){return Id==P.Id;});
}

FString FS47RoomDecor::KeepName(const FString& Keep)
{
 if(Keep==TEXT("stone"))return TEXT("a stone off the land");
 if(Keep==TEXT("bobble"))return TEXT("the nodding spaceman");
 if(Keep.StartsWith(TEXT("cast:")))
 {
  const S47Cast::EShape Shape=S47Cast::ShapeOfId(Keep.Mid(5));
  if(Shape!=S47Cast::EShape::None&&Shape!=S47Cast::EShape::Count)return TEXT("a plaster positive, ")+S47Cast::Label(Shape);
 }
 return FString();
}

UTexture2D* FS47RoomDecor::PosterTexture(const FString& PosterId)
{
 const FPoster* P=PosterOf(PosterId);if(!P)return nullptr;
 if(P->Asset)return LoadObject<UTexture2D>(nullptr,P->Asset,nullptr,LOAD_NoWarn|LOAD_Quiet);
 return P->Art?S47Image::Art(P->Art):nullptr;
}

int32 FS47RoomDecor::ParentNode(const TCHAR* Path) const
{
 if(!M||!IsValid(M->Web)||!Path)return -1;
 const FS47Obj O=M->Web->Obj(Path);
 return O?O.I:-1;
}

UStaticMeshComponent* FS47RoomDecor::Piece(const FString& Name,int32 Parent,UStaticMesh* Mesh,const FLinearColor& Color,float Rough,UMaterialInstanceDynamic*& OutMat)
{
 OutMat=nullptr;
 if(!M||!IsValid(M->Web)||!Mesh)return nullptr;
 UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,BasePath);if(!Base)return nullptr;
 OutMat=UMaterialInstanceDynamic::Create(Base,M->Web);OutMat->SetVectorParameterValue(TEXT("Color"),Color);OutMat->SetScalarParameterValue(TEXT("Roughness"),Rough);OutMat->SetScalarParameterValue(TEXT("NativeLighting"),1);
 const FS47WebNode* Node=M->Web->Node(Parent);
 // (a name of its own in the scene, even if a build is tried again after a half-made one)
 auto* C=NewObject<UStaticMeshComponent>(M->Web,MakeUniqueObjectName(M->Web,UStaticMeshComponent::StaticClass(),FName(*Name)));C->SetMobility(EComponentMobility::Movable);
 if(Node&&Node->Comp.IsValid())C->SetupAttachment(Node->Comp.Get());else C->SetupAttachment(M->Web->GetRootComponent());
 C->SetStaticMesh(Mesh);C->SetMaterial(0,OutMat);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->RegisterComponent();
 return C;
}

bool FS47RoomDecor::MakePieces(FFrame& F,int32 Parent,const FString& Tag)
{
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,CubePath);if(!Cube)return false;
 UStaticMesh* Plane=bOn?LoadObject<UStaticMesh>(nullptr,PlanePath,nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
 UMaterialInstanceDynamic* BorderMat=nullptr;UMaterialInstanceDynamic* PictureMat=nullptr;
 auto* Border=Piece(TEXT("S47DecorFrame")+Tag,Parent,Cube,FLinearColor(.055,.035,.02),.7f,BorderMat);
 auto* Picture=Piece(TEXT("S47DecorPicture")+Tag,Parent,Plane?Plane:Cube,FLinearColor(.72,.68,.58),.7f,PictureMat);
 if(!Border||!Picture)return false;
 // The frame's thin side along N, its width along the wall (a west-wall frame stands unturned, as it always has)
 const FVector NU=S47Three::DirToUE(F.N);
 const FQuat Turn=FRotationMatrix::MakeFromXZ(NU,FVector::UpVector).ToQuat();
 Border->SetWorldLocationAndRotation(S47Three::ToUE(F.At+F.N*.015),Turn);
 F.bPlane=Plane!=nullptr;
 if(F.bPlane)
 {
  // as the Plaza hangs its posters (S47TownRemodel): the plane's x to the viewer's right, its y down, its face into the room
  const FVector Down(0,0,-1);
  Picture->SetWorldLocationAndRotation(S47Three::ToUE(F.At+F.N*.0335),FRotationMatrix::MakeFromXY(FVector::CrossProduct(Down,NU),Down).ToQuat());
 }
 else Picture->SetWorldLocationAndRotation(S47Three::ToUE(F.At+F.N*.032),Turn);
 Border->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Border->SetCollisionResponseToAllChannels(ECR_Ignore);Border->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);Border->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
 F.Border=Border;F.Picture=Picture;F.Material=PictureMat;
 F.Object=M->Web->ObjAt(M->Web->AdoptNode(Border,Parent,F.Id));
 M->Web->AdoptNode(Picture,Parent,F.Id+TEXT(":picture"));
 Shape(F,false);
 F.bPlaced=true;
 return true;
}

void FS47RoomDecor::Shape(FFrame& F,bool bPoster)
{
 const double BW=bPoster?PosterFrameW:FrameW,BH=bPoster?PosterFrameH:FrameH,PW=bPoster?PosterW:PictureW,PH=bPoster?PosterH:PictureH;
 if(UStaticMeshComponent* B=F.Border.Get())B->SetWorldScale3D(FVector(.03,BW,BH));
 if(UStaticMeshComponent* P=F.Picture.Get())P->SetWorldScale3D(F.bPlane?FVector(PW,PH,1):FVector(.006,PW,PH));
 F.bPosterShape=bPoster;
}

bool FS47RoomDecor::Build()
{
 if(bBuilt)return true;
 if(!M||!IsValid(M->Web))return false;
 const FS47Obj Room=M->Web->Obj(TEXT("room.group"));if(!Room)return false;
 const auto* Node=M->Web->Node(Room.I);if(!Node||!Node->Comp.IsValid())return false;
 if(!LoadObject<UStaticMesh>(nullptr,CubePath)||!LoadObject<UMaterialInterface>(nullptr,BasePath))return false;
 // The wall's real face, so a frame neither floats nor sinks into it.
 double Wall=FallbackWall;
 FHitResult Hit;FCollisionQueryParams Query(TEXT("S47RoomDecor"),true);
 if(M->Web->GetWorld()&&M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(FVector(-3,SlotY,SlotZ[1])),S47Three::ToUE(FVector(-8,SlotY,SlotZ[1])),ECC_Visibility,Query))Wall=S47Three::ToThree(Hit.ImpactPoint).X;
 UE_LOG(LogTemp,Display,TEXT("S47: room decor wall at x=%.3f"),Wall);
 // (the frames are sized by Shape: a west-wall frame as it always was, its thin side along x)
 for(int32 I=0;I<SlotCount;++I)
 {
  FFrame F;F.Id=FString::Printf(TEXT("ff:decor:%d"),I);F.Spec=-1;F.Room=TEXT("WALL");
  F.At=FVector(Wall,SlotY,SlotZ[I]);F.N=FVector(1,0,0);F.bMeasured=true;
  // WALL-PINS-20261202: no frame on the wall; only where it was, for a save's print to be pinned there
  if(FramesOn(bPins)&&!MakePieces(F,Room.I,FString::FromInt(I)))return false;
  Frames.Add(F);
 }
 bBuilt=true;return true;
}

void FS47RoomDecor::AddRoomSlots()
{
 for(const FFrame& F:Frames)if(F.Spec!=-1)return; // once
 for(int32 S=0;S<int32(UE_ARRAY_COUNT(RoomSlots));++S)
 {
  FFrame F;F.Key=RoomSlots[S].Key;F.Room=RoomSlots[S].Room;F.Spec=S;F.Id=TEXT("ff:decor:")+F.Key;
  Frames.Add(F);
 }
 FFrame Cot;Cot.Key=CotKey;Cot.Room=TEXT("FIELD COT");Cot.Spec=CotSpec;Cot.Id=TEXT("ff:decor:")+Cot.Key;
 Frames.Add(Cot);
}

void FS47RoomDecor::BindFrame(const FFrame& F)
{
 if(!M||!IsValid(M->Inter)||!F.Object)return;
 const TWeakPtr<uint8> Guard=Life;
 const FString Id=F.Id;FS47Interactable I;I.Id=Id;I.Object=F.Object;I.Range=3.2;
 I.Label=[this,Guard,Id]{return Guard.IsValid()?Label(Id):FString();};
 I.Use=[this,Guard,Id]{if(Guard.IsValid())Use(Id);};
 I.Examine=[this,Guard,Id]{return Guard.IsValid()?Examine(Id):FString();};
 M->Inter->Add(I);M->Web->MarkUsable(F.Object.I,Id);
}

void FS47RoomDecor::BindShelf()
{
 if(!M||!IsValid(M->Inter)||!Rig.Pick)return;
 const TWeakPtr<uint8> Guard=Life;
 const FString Id=ShelfId;FS47Interactable I;I.Id=Id;I.Object=Rig.Pick;I.Range=2.6;
 I.Label=[this,Guard,Id]{return Guard.IsValid()?Label(Id):FString();};
 I.Use=[this,Guard,Id]{if(Guard.IsValid())Use(Id);};
 I.Examine=[this,Guard,Id]{return Guard.IsValid()?Examine(Id):FString();};
 M->Inter->Add(I);M->Web->MarkUsable(Rig.Pick.I,Id);
}

void FS47RoomDecor::Bind()
{
 if(!M||!IsValid(M->Inter))return;
 for(const FFrame& F:Frames)if(F.bPlaced)BindFrame(F);
 if(Rig.bPlaced)BindShelf();
}

void FS47RoomDecor::Show(bool bShow)
{
 // (what is drawn is the web's to say, room by room: AdoptNode; this only takes the decor out of the game and back)
 for(const FFrame& F:Frames)
 {
  const bool bUp=bShow&&F.bPlaced&&(F.Spec==-1||bOn);
  for(const auto& C:{F.Border,F.Picture})if(UStaticMeshComponent* P=C.Get())
  {
   P->SetHiddenInGame(!bUp);
   if(C==F.Border)P->SetCollisionEnabled(bUp?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
  }
 }
 ShowShelf(bShow&&bOn);
}

void FS47RoomDecor::Read(const S47J::FObj& Saved)
{
 WallSaved=Saved.IsValid()?S47J::Strs(Saved,TEXT("frames")):TArray<FString>();
 RoomsSaved.Reset();Owned.Reset();Keeps.Reset();Migrated.Reset();
 if(Saved.IsValid())for(const FString& K:S47J::Strs(Saved,TEXT("pinned")))if(K.Contains(TEXT("|"))&&!Migrated.Contains(K))Migrated.Add(K.Left(160)); // WALL-PINS-20261202
 for(FString& S:Shelf)S.Reset();
 if(!Saved.IsValid())return;
 if(const S47J::FObj R=S47J::Obj(Saved,TEXT("rooms")))
  for(const auto& KV:R->Values){FString V;if(KV.Value.IsValid()&&KV.Value->TryGetString(V)&&!V.IsEmpty())RoomsSaved.Add(FString(*KV.Key),V);}
 for(const FString& P:S47J::Strs(Saved,TEXT("posters")))if(PosterOf(P)&&!Owned.Contains(P))Owned.Add(P);
 for(const FString& K:S47J::Strs(Saved,TEXT("keep")))if(!KeepName(K).IsEmpty()&&!Keeps.Contains(K))Keeps.Add(K);
 const TArray<FString> Standing=S47J::Strs(Saved,TEXT("shelf"));
 for(int32 I=0;I<ShelfSpots;++I)
 {
  const FString K=Standing.IsValidIndex(I)?Standing[I]:FString();
  if(!K.IsEmpty()&&Keeps.Contains(K)&&SpotOf(K)<0)Shelf[I]=K; // one thing, one place
 }
}

void FS47RoomDecor::Fill()
{
 int32 Wall=0;
 for(FFrame& F:Frames)
 {
  if(F.Spec==-1){F.PhotoId=WallSaved.IsValidIndex(Wall)?WallSaved[Wall]:FString();++Wall;}
  else{const FString* V=RoomsSaved.Find(F.Key);F.PhotoId=V?*V:FString();}
 }
}

void FS47RoomDecor::Begin(const S47J::FObj& Saved)
{
 Stop();if(!M||!IsValid(M->Web))return;
 if(Scene.Get()!=M->Web){bBuilt=false;Frames.Reset();Rig=FShelfRig();BobbleSpot=-1;}
 Scene=M->Web;Life=MakeShared<uint8>(0);bActive=true;
 bOn=On();bPins=Pins();MigrateIn=0;
 // WALL-PINS-20261202: -S47WallPinsDemo (pictures and the in-game check): a new game's decor as an older save had it, the comet poster in
 // the control room's second west-wall frame and the Plaza's one-sheet in the photo lab's second frame, to see them moved onto the walls
 // (never in a shipping build, and only in a session with no decor saved yet: a loaded save is never touched)
 bool bDemo=false;
#if !UE_BUILD_SHIPPING
 bDemo=FParse::Param(FCommandLine::Get(),TEXT("S47WallPinsDemo"))&&(!Saved.IsValid()||Saved->Values.Num()==0);
#endif
 if(bDemo)
 {
  const auto Demo=S47J::New();
  S47J::Set(Demo,TEXT("frames"),TArray<FString>{TEXT(""),TEXT("poster:halley"),TEXT(""),TEXT("")});
  const auto Rooms=S47J::New();Rooms->SetStringField(TEXT("lab:1"),TEXT("poster:desert_sky"));S47J::Set(Demo,TEXT("rooms"),Rooms);
  S47J::Set(Demo,TEXT("posters"),TArray<FString>{TEXT("halley"),TEXT("desert_sky")});
  UE_LOG(LogTemp,Display,TEXT("S47: room decor: wall pins demo: two posters in frames, as an older save (s47.room.WallPins %d)"),bPins?1:0);
  Read(Demo);
 }
 else Read(Saved);
 bWobble=bNear=false;Spring.Settle();PlaceIn=0;
 if(!Build())return;
 if(bOn)AddRoomSlots();
 Fill();
 Bind();Show(true);
 bApply=true;
}

void FS47RoomDecor::Stop()
{
 bActive=false;bApply=false;Life.Reset();Show(false);
}

void FS47RoomDecor::Step(double Dt)
{
 if(!bActive||!M)return;
 if(!bBuilt)
 {
  // the control room was not there yet when the session began: again, now and then
  PlaceIn-=Dt;if(PlaceIn>0)return;PlaceIn=2;
  if(!Build())return;
  if(bOn)AddRoomSlots();
  Fill();Bind();Show(true);bApply=true;
 }
 // The album is restored after the session begins, so the prints go up on the first tick that can see it.
 if(bApply&&M->Night&&M->Night->Album)
 {
  bApply=false;
  for(FFrame& F:Frames)if(F.bPlaced)Apply(F);
 }
 // SARO-INSIDE-20261201: an empty frame's card follows s47.look.SaroInside (the frames wait on the player's prints; nothing hangs in them)
 // (re-review: only the control room west wall's four album frames, Spec -1; the rooms' frames elsewhere keep their card)
 if(FS47SaroInside::On()!=bInsideWas){bInsideWas=FS47SaroInside::On();for(FFrame& F:Frames)if(F.bPlaced&&F.Spec==-1&&F.PhotoId.IsEmpty())Apply(F);}
 // WALL-PINS-20261202: what a save had framed goes up on the wall where its frame was, once the album is back
 if(bPins&&M->Night&&M->Night->Album){MigrateIn-=Dt;if(MigrateIn<=0){MigrateIn=1.5;MigrateHeld();}}
 if(!bOn)return;
 // the other rooms' frames and the shelf, once their rooms are drawn (a few measurements a second at most, until all stand)
 PlaceIn-=Dt;
 if(PlaceIn<=0){PlaceIn=1.5;TryPlace();}
 StepBobble(Dt);
}

S47J::FObj FS47RoomDecor::Save() const
{
 const auto O=S47J::New();TArray<FString> Ids;
 if(bBuilt){for(const FFrame& F:Frames)if(F.Spec==-1)Ids.Add(F.PhotoId);}
 else Ids=WallSaved;
 S47J::Set(O,TEXT("frames"),Ids);
 // ROOM-DECOR-20261106-03: what a room's frame holds; a frame not built this time (the cvar at 0) keeps what it had
 const auto R=S47J::New();
 for(const auto& KV:RoomsSaved)R->SetStringField(KV.Key,KV.Value);
 for(const FFrame& F:Frames)if(F.Spec!=-1){if(F.PhotoId.IsEmpty())R->RemoveField(F.Key);else R->SetStringField(F.Key,F.PhotoId);}
 if(R->Values.Num()>0)S47J::Set(O,TEXT("rooms"),R);
 if(Owned.Num()>0)S47J::Set(O,TEXT("posters"),Owned);
 if(Keeps.Num()>0)S47J::Set(O,TEXT("keep"),Keeps);
 if(Migrated.Num()>0)S47J::Set(O,TEXT("pinned"),Migrated); // WALL-PINS-20261202
 bool bAny=false;for(const FString& S:Shelf)bAny|=!S.IsEmpty();
 if(bAny)S47J::Set(O,TEXT("shelf"),TArray<FString>{Shelf[0],Shelf[1],Shelf[2]});
 return O;
}

const FS47AlbumShot* FS47RoomDecor::Shot(const FString& PhotoId) const
{
 if(PhotoId.IsEmpty()||!M||!M->Night||!M->Night->Album)return nullptr;
 return M->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& S){return S.Id==PhotoId;});
}

void FS47RoomDecor::Apply(FFrame& Frame)
{
 const bool bPosterId=Frame.PhotoId.StartsWith(PosterTag);
 UTexture2D* Texture=nullptr;
 if(bPosterId)
 {
  const FString Id=Frame.PhotoId.Mid(FCString::Strlen(PosterTag));
  Texture=bOn&&HasPoster(Id)?PosterTexture(Id):nullptr;
  if(!Texture&&(bOn||!PosterOf(Id)))Frame.PhotoId.Empty(); // (with the cvar at 0 a poster stays in the save, the frame shown empty)
 }
 else
 {
  const FS47AlbumShot* S=Shot(Frame.PhotoId);
  Texture=S&&S->IsDeveloped()&&!S->bUnavailable?S47Image::FromDataUrl(S->Url):nullptr;
  if(!Texture)Frame.PhotoId.Empty(); // A print that is gone leaves an empty frame, never a stale picture.
 }
 const bool bPoster=Texture&&bPosterId;
 if(bPoster!=Frame.bPosterShape)Shape(Frame,bPoster);
 if(auto* Mat=Frame.Material.Get())
 {
  // (SARO-INSIDE-20261201: an empty frame's cream card read as a row of blank white boards; with s47.look.SaroInside it is a dark
  // grey-green backing board, an empty display frame waiting on a print)
  Mat->SetVectorParameterValue(TEXT("Color"),Texture?FLinearColor::White:FS47SaroInside::On()&&Frame.Spec==-1?FLinearColor(.16f,.17f,.15f):FLinearColor(.72,.68,.58));
  Mat->SetScalarParameterValue(TEXT("UseMap"),Texture?1.f:0.f);Mat->SetScalarParameterValue(TEXT("MapIsLinear"),0.f);
  if(Texture)Mat->SetTextureParameterValue(TEXT("Map"),Texture);
  Mat->SetVectorParameterValue(TEXT("MapU"),FLinearColor(1,0,0,0));Mat->SetVectorParameterValue(TEXT("MapV"),FLinearColor(0,1,0,0));
  // Night prints would go black on a dim wall; a little of their own light keeps them readable (a poster a little less).
  Mat->SetScalarParameterValue(TEXT("UseEmissiveMap"),Texture?1.f:0.f);
  if(Texture)
  {
   const float Glow=bPoster?.32f:.45f;
   Mat->SetTextureParameterValue(TEXT("EmissiveMap"),Texture);Mat->SetVectorParameterValue(TEXT("Emissive"),FLinearColor(Glow,Glow,Glow));
   Mat->SetVectorParameterValue(TEXT("EmU"),FLinearColor(1,0,0,0));Mat->SetVectorParameterValue(TEXT("EmV"),FLinearColor(0,1,0,0));
  }
  else Mat->SetVectorParameterValue(TEXT("Emissive"),FLinearColor::Black);
 }
}

void FS47RoomDecor::Knock(const FVector& At3,float Gain,float Rate) const
{
 // (no sound of its own yet: a soft knock on the wall or the plank)
 if(!M||!M->Audio)return;
 FS47Sound S;S.At=At3;S.Gain=Gain;S.Rate=Rate;
 M->Audio->Sfx(TEXT("thudSoft"),S);
}

bool FS47RoomDecor::Hang(int32 Slot,const FString& PhotoId)
{
 if(!Frames.IsValidIndex(Slot)||!Frames[Slot].bPlaced)return false;
 if(PhotoId.StartsWith(PosterTag))
 {
  if(!bOn||!HasPoster(PhotoId.Mid(FCString::Strlen(PosterTag))))return false;
 }
 else
 {
  const FS47AlbumShot* S=Shot(PhotoId);if(!S||!S->IsDeveloped()||S->bUnavailable)return false;
 }
 for(FFrame& F:Frames)if(F.PhotoId==PhotoId){F.PhotoId.Empty();if(F.bPlaced)Apply(F);} // One print, one frame.
 // SARO-WALLS-20261127: one poster, one place: off the wall if it was pinned there
 if(PhotoId.StartsWith(PosterTag)&&M&&M->Freeform&&M->Freeform->Darkroom)if(FS47DarkroomWall* W=M->Freeform->Darkroom->Wall())W->Unpin(PhotoId);
 for(auto It=RoomsSaved.CreateIterator();It;++It)if(It->Value==PhotoId)It.RemoveCurrent();
 Frames[Slot].PhotoId=PhotoId;Apply(Frames[Slot]);
 Knock(Frames[Slot].At,.22f,1.7f);
 UE_LOG(LogTemp,Display,TEXT("S47: room decor: %s hung in frame %s (%s)"),*PhotoId,*Frames[Slot].Id,*Frames[Slot].Room);
 M->RequestAutosave();
 return true;
}

void FS47RoomDecor::TakeDown(int32 Slot)
{
 if(!Frames.IsValidIndex(Slot))return;
 Frames[Slot].PhotoId.Empty();if(Frames[Slot].bPlaced)Apply(Frames[Slot]);
 M->RequestAutosave();
}

void FS47RoomDecor::LeaveFrames(const FString& PhotoId)
{
 if(PhotoId.IsEmpty())return;
 bool bAny=false;
 for(FFrame& F:Frames)if(F.PhotoId==PhotoId){F.PhotoId.Empty();if(F.bPlaced)Apply(F);bAny=true;}
 for(auto It=RoomsSaved.CreateIterator();It;++It)if(It->Value==PhotoId){It.RemoveCurrent();bAny=true;}
 for(FString& W:WallSaved)if(W==PhotoId){W.Empty();bAny=true;}
 if(bAny)UE_LOG(LogTemp,Display,TEXT("S47: room decor: %s out of its frame (pinned on a wall)"),*PhotoId);
}

bool FS47RoomDecor::HoldsPhoto(const FString& PhotoId) const
{
 if(PhotoId.IsEmpty()||bPins)return false; // (WALL-PINS-20261202: no frame holds it; a pinned print may be thrown away, and comes down)
 if(!bBuilt)return WallSaved.Contains(PhotoId);
 return Frames.ContainsByPredicate([&](const FFrame& F){return (F.bPlaced||F.Spec==-1)&&F.PhotoId==PhotoId;});
}

int32 FS47RoomDecor::PlacedCount() const
{
 int32 N=0;for(const FFrame& F:Frames)N+=F.bPlaced?1:0;return N;
}

FString FS47RoomDecor::Label(const FString& Id) const
{
 if(!bActive)return FString();
 if(Id==ShelfId)
 {
  if(!bOn||!Rig.bPlaced)return FString();
  int32 N=0;for(const FString& S:Shelf)N+=S.IsEmpty()?0:1;
  return N?FString::Printf(TEXT("Your shelf / %d of %d places used"),N,ShelfSpots):FString(TEXT("Your shelf / set something on it"));
 }
 const FFrame* F=Frames.FindByPredicate([&](const FFrame& X){return X.Id==Id;});
 if(!F||!F->bPlaced||(F->Spec!=-1&&!bOn))return FString();
 if(F->PhotoId.IsEmpty())return bOn?TEXT("Empty frame / hang a photograph or a poster"):TEXT("Empty frame / hang a photograph");
 return F->PhotoId.StartsWith(PosterTag)?TEXT("Your poster / change it"):TEXT("Your photograph / change it");
}

FString FS47RoomDecor::Examine(const FString& Id) const
{
 if(!bActive)return FString();
 if(Id==ShelfId)
 {
  if(!bOn||!Rig.bPlaced)return FString();
  TArray<FString> Standing;for(const FString& S:Shelf)if(!S.IsEmpty())Standing.Add(KeepName(S));
  return Standing.IsEmpty()?FString(TEXT("A plank shelf, empty, waiting on something worth keeping.")):TEXT("On the shelf: ")+FString::Join(Standing,TEXT(", "))+TEXT(".");
 }
 const FFrame* F=Frames.FindByPredicate([&](const FFrame& X){return X.Id==Id;});
 if(F&&F->PhotoId.StartsWith(PosterTag))
  if(const FPoster* P=PosterOf(F->PhotoId.Mid(FCString::Strlen(PosterTag))))return FString(P->Name)+TEXT(". ")+P->Look;
 return Label(Id);
}

bool FS47RoomDecor::Use(const FString& Id)
{
 if(!bActive)return false;
 if(Id==ShelfId)
 {
  if(!bOn||!Rig.bPlaced)return false;
  OpenShelf();return true;
 }
 const int32 Slot=Frames.IndexOfByPredicate([&](const FFrame& X){return X.Id==Id;});
 if(Slot==INDEX_NONE||!Frames[Slot].bPlaced||(Frames[Slot].Spec!=-1&&!bOn))return false;
 OpenPanel(Slot);return true;
}

void FS47RoomDecor::OpenPanel(int32 Slot)
{
 if(!M||!M->UI||!M->Night||!M->Night->Album||!Frames.IsValidIndex(Slot))return;
 TArray<S47Kit::FW> Rows;
 const auto Close=[this]{if(M&&M->UI)M->UI->Close();};
 const FString Here=Frames[Slot].PhotoId;
 if(!Here.IsEmpty())Rows.Add(S47Kit::Button(Here.StartsWith(PosterTag)?TEXT("Take this poster down"):TEXT("Take this photograph down"),[this,Slot,Close]{TakeDown(Slot);Close();}));
 const TSharedRef<SScrollBox> List=SNew(SScrollBox);int32 Count=0;
 const auto& Shots=M->Night->Album->Shots();
 for(int32 I=Shots.Num()-1;I>=0;--I)
 {
  const FS47AlbumShot& S=Shots[I];
  if(!S.IsDeveloped()||S.bUnavailable||S.Id==Here)continue;
  UTexture2D* Texture=S47Image::FromDataUrl(S.Url);if(!Texture)continue;
  const FString PhotoId=S.Id;++Count;
  List->AddSlot().Padding(0,0,0,8)
  [
   S47Kit::Two(S47Kit::Image(Texture,200.f),S47Kit::Col({
    S47Kit::Small((S.Place.IsEmpty()?FString():S.Place+TEXT(" / "))+S47PhotoGaze::PrintCaption(S)),
    S47Kit::Button(HoldsPhoto(PhotoId)?TEXT("Move here"):TEXT("Hang here"),[this,Slot,PhotoId,Close]{Hang(Slot,PhotoId);Close();})}),.32f,.68f)
  ];
 }
 if(Count)Rows.Add(SNew(SBox).MaxDesiredHeight(bOn?400:520)[List]);
 else Rows.Add(S47Kit::Text(TEXT("No developed photographs to hang. Expose film with the field camera and develop it at the wet bench.")));
 // ROOM-DECOR-20261106-03: the posters had, bought or found
 if(bOn)
 {
  Rows.Add(S47Kit::Section(TEXT("POSTERS")));
  int32 Have=0;
  for(const FPoster& P:Posters())
  {
   if(!HasPoster(P.Id))continue;
   ++Have;
   const FString PosterId=FString(PosterTag)+P.Id;
   if(PosterId==Here)continue;
   UTexture2D* T=PosterTexture(P.Id);
   TArray<S47Kit::FW> Parts{S47Kit::Small(FString(P.Name)+TEXT(". ")+P.Look),
    S47Kit::Button(HoldsPhoto(PosterId)?TEXT("Move here"):TEXT("Hang here"),[this,Slot,PosterId,Close]{Hang(Slot,PosterId);Close();})};
   // SARO-WALLS-20261127 (s47.saro.WallFinds): or straight on a wall, anywhere in SARO (the print's own pin, FS47DarkroomWall)
   FS47DarkroomWall* Wl=M->Freeform&&M->Freeform->Darkroom?M->Freeform->Darkroom->Wall():nullptr;
   if(Wl&&Wl->CanPin(PosterId))
    Parts.Add(S47Kit::Button(PinWallWords,[this,PosterId]{FS47DarkroomWall* W=M&&M->Freeform&&M->Freeform->Darkroom?M->Freeform->Darkroom->Wall():nullptr;if(M&&M->UI)M->UI->Close();if(W)W->Hold(PosterId);}));
   Rows.Add(S47Kit::Two(T?S47Kit::Image(T,90.f):S47Kit::Small(P.Name),S47Kit::Col(Parts),.18f,.82f));
  }
  if(!Have)Rows.Add(S47Kit::Small(NoPostersWords));
 }
 const FString Title=Frames[Slot].Spec==-1?FString(TEXT("SARO / WALL")):TEXT("SARO / ")+Frames[Slot].Room;
 M->UI->Open(S47Kit::Shell(M->UI,Title,S47Kit::Col(Rows),860));
}

// ---------- ROOM-DECOR-20261106-03: the rooms' frames and the shelf, measured on their walls ----------

bool FS47RoomDecor::Measure(const FVector& From,const FVector& Toward,double Reach,double HalfW,double HalfH,FVector& OutAt,FVector& OutN,FString& Why) const
{
 UWorld* World=M&&IsValid(M->Web)?M->Web->GetWorld():nullptr;
 if(!World){Why=TEXT("no world");return false;}
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47RoomDecor),true);
 if(M->Player)Q.AddIgnoredActor(M->Player.Get());
 for(const FFrame& F:Frames)if(const UStaticMeshComponent* B=F.Border.Get())Q.AddIgnoredComponent(B);
 if(const UStaticMeshComponent* B=Rig.Board.Get())Q.AddIgnoredComponent(B);
 const double Far=Reach+.4;
 FHitResult H;
 if(!SolidHit(World,From,From+Toward*Far,Q,H)){Why=FString::Printf(TEXT("no wall within %.2f m"),Far);return false;}
 const double D=H.Distance/100.;
 if(D<Reach-.25){Why=FString::Printf(TEXT("%s stands %.2f m short of the wall"),H.GetComponent()?*H.GetComponent()->GetName():TEXT("something"),Reach-D);return false;}
 if(FVector::DotProduct(Three(H.ImpactNormal),-Toward)<.9){Why=TEXT("the face there is not square to the room");return false;}
 // the four corners: the same face within 2 cm, so nothing stands out of the wall where the frame would hang
 const FVector Along=AlongOf(Toward);
 for(const double SW:{-1.,1.})for(const double SH:{-1.,1.})
 {
  const FVector C=From+Along*(SW*HalfW)+FVector(0,SH*HalfH,0);
  FHitResult HC;
  if(!SolidHit(World,C,C+Toward*Far,Q,HC)){Why=TEXT("the wall ends behind a corner");return false;}
  if(FMath::Abs(HC.Distance/100.-D)>.02){Why=FString::Printf(TEXT("a corner meets %s %.2f m off the face"),HC.GetComponent()?*HC.GetComponent()->GetName():TEXT("something"),D-HC.Distance/100.);return false;}
 }
 OutAt=From+Toward*D;OutN=-Toward;
 return true;
}

bool FS47RoomDecor::CotWall(FVector& OutFrom,FVector& OutToward,double& OutReach,FVector& OutAlong) const
{
 const FS47SaroCot* Cot=M&&M->Freeform?M->Freeform->Cot.Get():nullptr;
 if(!Cot||!FS47SaroCot::Enabled()||!Cot->Built()||!IsValid(M->Web)||!M->Web->GetWorld())return false;
 // the wall the cot stands along: the nearer of its two long sides, at the frame's height
 const FVector C=Cot->Center();const bool bZ=Cot->AlongZ();
 const FVector From(C.X,C.Y+CotFrameY,C.Z);
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47RoomDecor),true);
 if(M->Player)Q.AddIgnoredActor(M->Player.Get());
 double Best=1e9;FVector Way=FVector::ZeroVector;
 for(const double S:{-1.,1.})
 {
  const FVector T=bZ?FVector(S,0,0):FVector(0,0,S);FHitResult H;
  if(SolidHit(M->Web->GetWorld(),From,From+T*1.2,Q,H)&&H.Distance/100.<Best){Best=H.Distance/100.;Way=T;}
 }
 if(Best>1.2)return false;
 OutFrom=From;OutToward=Way;OutReach=Best;OutAlong=bZ?FVector(0,0,1):FVector(1,0,0);
 return true;
}

bool FS47RoomDecor::PlaceFrame(FFrame& F)
{
 if(F.bPlaced)return true;
 int32 P=-1;
 if(!MeasureSlot(F,P))return false;
 if(!MakePieces(F,P,TEXT("_")+F.Key.Replace(TEXT(":"),TEXT("_"))))return false;
 UE_LOG(LogTemp,Display,TEXT("S47: room decor: frame %s in the %s at %s"),*F.Key,*F.Room,*F.At.ToCompactString());
 return true;
}

bool FS47RoomDecor::MeasureSlot(FFrame& F,int32& OutParent)
{
 if(F.bMeasured){OutParent=ParentNode(*SlotGroup(F));return OutParent>=0;}
 FVector From,Toward,Along(0,0,0);double Reach=0;const TCHAR* Parent=nullptr;
 if(F.Spec>=0&&F.Spec<int32(UE_ARRAY_COUNT(RoomSlots)))
 {
  const FRoomSlot& S=RoomSlots[F.Spec];From=FVector(S.X,S.Y,S.Z);Toward=FVector(S.DX,0,S.DZ);Reach=S.Reach;Parent=S.Parent;
 }
 else if(F.Spec==CotSpec)
 {
  if(!CotWall(From,Toward,Reach,Along))return false;
  From+=Along*CotFrameAlong;Parent=TEXT("ext.group");
 }
 else return false;
 const int32 P=ParentNode(Parent);
 if(P<0||!M->Web->ObjAt(P).Shown())return false; // its room is not drawn now: measured when it is
 FVector At,N;FString Why;
 if(!Measure(From,Toward,Reach,FMath::Max(FrameW,PosterFrameW)*.5-.02,FMath::Max(FrameH,PosterFrameH)*.5-.04,At,N,Why))
 {
  if(++F.Tries>=MaxTries)UE_LOG(LogTemp,Warning,TEXT("S47: room decor: no frame %s in the %s: %s"),*F.Key,*F.Room,*Why);
  return false;
 }
 // LOOKS-M6-20261125 (s47.look.DecorSlotFace): a room slot's Reach is its wall's drawn face (S47SaroClip's wall boxes); a line that met
 // something further on went through a face that stops no trace, and the frame on it would hang inside the wall
 if(F.Spec>=0&&CVarDecorSlotFace.GetValueOnGameThread()!=0)
 {
  const double Met=FVector::DotProduct(At-From,Toward);
  if(Met>Reach+SlotFaceSlack)
  {
   UE_LOG(LogTemp,Display,TEXT("S47: room decor: frame %s: the line met a face %.2f m past the slot's wall; hung on the wall's face (s47.look.DecorSlotFace)"),*F.Key,Met-Reach);
   At=From+Toward*Reach;
  }
 }
 F.At=At;F.N=N;F.bMeasured=true;OutParent=P;
 return true;
}

FString FS47RoomDecor::SlotGroup(const FFrame& F) const
{
 if(F.Spec>=0&&F.Spec<int32(UE_ARRAY_COUNT(RoomSlots)))return RoomSlots[F.Spec].Parent;
 return F.Spec==CotSpec?FString(TEXT("ext.group")):FString(TEXT("room.group"));
}

void FS47RoomDecor::TryPlace()
{
 if(!bOn||!bBuilt||!M||!IsValid(M->Web)||!M->Web->IsLoaded())return;
 bool bOpen=!Rig.bPlaced&&Rig.Tries<MaxTries;
 // (WALL-PINS-20261202: no frames; only a slot whose frame held something is measured, for its pin)
 for(const FFrame& F:Frames)bOpen|=bPins?!F.bMeasured&&!F.PhotoId.IsEmpty()&&F.Tries<MaxTries:!F.bPlaced&&F.Tries<MaxTries;
 if(!bOpen||M->Web->Area()!=TEXT("saro"))return; // (all up, or given up on: nothing more to measure)
 if(bPins)for(FFrame& F:Frames)
 {
  int32 P=-1;
  if(!F.bMeasured&&!F.PhotoId.IsEmpty()&&F.Tries<MaxTries&&MeasureSlot(F,P))UE_LOG(LogTemp,Display,TEXT("S47: room decor: frame %s's place in the %s at %s (for its pin, s47.room.WallPins)"),*F.Key,*F.Room,*F.At.ToCompactString());
 }
 else for(FFrame& F:Frames)
 {
  if(F.bPlaced||F.Tries>=MaxTries||!PlaceFrame(F))continue;
  BindFrame(F);
  if(!bApply)Apply(F); // (else with the rest, once the album is back)
 }
 if(!Rig.bPlaced&&Rig.Tries<MaxTries)PlaceShelf();
}

bool FS47RoomDecor::PlaceShelf()
{
 if(Rig.bPlaced)return true;
 // the control room first, over the filing cabinets; else at the head of the field cot
 // (the control room is measured MaxTries times while it is drawn, a round apart (TryPlace, 1.5 s), before the cot is tried: a first
 // measurement in the seconds after a load can meet a loose prop on the line or a collider not in yet; and while there is no cot to
 // stand it by, the control room again)
 FVector From,Toward,Along;double Reach=0,Top=0;
 const bool bCot=Rig.RoomTries>=MaxTries&&CotWall(From,Toward,Reach,Along);
 const TCHAR* const Parent=bCot?TEXT("ext.group"):TEXT("room.group");
 const FString Room=bCot?TEXT("field cot's corner"):TEXT("control room");
 if(bCot)
 {
  const double Floor=From.Y-CotFrameY;
  From-=Along*CotShelfBack;From.Y=Floor+CotShelfTop+.15;Top=Floor+CotShelfTop;
 }
 else{From=FVector(ShelfX,ShelfTopY+.15,ShelfZ);Toward=FVector(-1,0,0);Reach=ShelfReach;Top=ShelfTopY;}
 const int32 P=ParentNode(Parent);
 if(P<0||!M->Web->ObjAt(P).Shown())return false;
 FVector At,N;FString Why;
 if(!Measure(From,Toward,Reach,ShelfW*.5-.02,.11,At,N,Why))
 {
  if(bCot)
  {
   // the cot's tries end it (TryPlace stops at MaxTries), as a frame's do
   if(++Rig.Tries>=MaxTries){UE_LOG(LogTemp,Warning,TEXT("S47: room decor: no shelf at SARO, the control room and the %s tried: %s"),*Room,*Why);}
   else{UE_LOG(LogTemp,Display,TEXT("S47: room decor: no shelf in the %s: %s"),*Room,*Why);}
  }
  else if(Rig.RoomTries<MaxTries)
  {
   // (said for the first MaxTries; after them, while there is no cot, the control room is measured again without a word)
   ++Rig.RoomTries;
   UE_LOG(LogTemp,Display,TEXT("S47: room decor: no shelf in the %s (%d of %d): %s"),*Room,Rig.RoomTries,MaxTries,*Why);
  }
  return false;
 }
 Rig.Where=bCot?1:0;
 At.Y=Top;Rig.At=At;Rig.N=N;Rig.Room=Room;
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,CubePath);if(!Cube)return false;
 const FVector A=AlongOf(N),Up(0,1,0);
 const FQuat Turn=FRotationMatrix::MakeFromXZ(S47Three::DirToUE(N),FVector::UpVector).ToQuat();
 // (sizes in the shelf's own axes: out from the wall, along it, up)
 auto Fixed=[&](const TCHAR* Name,const FVector& At3,const FVector& SizeM,uint32 Hex,float Rough)->UStaticMeshComponent*
 {
  UMaterialInstanceDynamic* Mt=nullptr;
  UStaticMeshComponent* C=Piece(FString(TEXT("S47DecorShelf"))+Name,P,Cube,S47Three::Hex(Hex),Rough,Mt);if(!C)return nullptr;
  C->SetWorldLocationAndRotation(S47Three::ToUE(At3),Turn);C->SetWorldScale3D(SizeM);C->SetCastShadow(true);
  M->Web->AdoptNode(C,P,FString(TEXT("ff:decor:shelf:"))+Name);Rig.Fixed.Add(C);
  return C;
 };
 UStaticMeshComponent* Board=Fixed(TEXT("Board"),At+N*(ShelfD*.5)-Up*(ShelfT*.5),FVector(ShelfD,ShelfW,ShelfT),0x5a3e27,.7f);
 if(!Board)return false;
 // the board is solid to the eye and to a thing set down or thrown (FS47Handling): a mug can stand on it too
 Board->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Board->SetCollisionResponseToAllChannels(ECR_Ignore);Board->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
 Rig.Board=Board;
 for(const double S:{-1.,1.})
 {
  const FVector Side=A*(S*(ShelfW*.5-.08)); // (A is the viewer's left: S<0 the right-hand bracket)
  Fixed(S<0?TEXT("BracketWallR"):TEXT("BracketWallL"),At+Side+N*.006-Up*(ShelfT+.08),FVector(.012,.025,.16),0x30302e,.5f);
  Fixed(S<0?TEXT("BracketArmR"):TEXT("BracketArmL"),At+Side+N*(ShelfD*.45)-Up*(ShelfT+.006),FVector(ShelfD*.85,.025,.012),0x30302e,.5f);
 }
 // what E is aimed at: a box round the board and the things on it, never drawn
 UMaterialInstanceDynamic* PickMat=nullptr;
 UStaticMeshComponent* Pick=Piece(TEXT("S47DecorShelfPick"),P,Cube,FLinearColor::Black,1.f,PickMat);
 if(!Pick)return false;
 Pick->SetWorldLocationAndRotation(S47Three::ToUE(At+N*(ShelfD*.5+.01)+Up*.12),Turn);Pick->SetWorldScale3D(FVector(ShelfD+.04,ShelfW+.02,.32));
 Pick->SetHiddenInGame(true);
 Pick->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Pick->SetCollisionResponseToAllChannels(ECR_Ignore);Pick->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
 Rig.PickBox=Pick;
 Rig.Pick=M->Web->ObjAt(M->Web->AdoptNode(Pick,P,ShelfId));
 // the parts each place shows (made once, shaped and shown for what stands there)
 for(int32 I=0;I<ShelfSpots;++I)for(int32 B=0;B<BitsPerSpot;++B)
 {
  UMaterialInstanceDynamic* Mt=nullptr;
  UStaticMeshComponent* C=Piece(FString::Printf(TEXT("S47DecorShelfBit%d_%d"),I,B),P,Cube,FLinearColor::White,.8f,Mt);
  if(!C)continue;
  C->SetHiddenInGame(true);C->SetCastShadow(true);C->SetWorldLocationAndRotation(S47Three::ToUE(At),Turn);C->SetWorldScale3D(FVector(.01));
  M->Web->AdoptNode(C,P,FString::Printf(TEXT("ff:decor:shelf:bit%d_%d"),I,B));
  Rig.Bits[I][B].C=C;Rig.Bits[I][B].Mat=Mt;
 }
 Rig.bPlaced=true;
 BindShelf();
 ShowShelf(bActive&&bOn);
 UE_LOG(LogTemp,Display,TEXT("S47: room decor: the shelf in the %s at %s"),*Room,*At.ToCompactString());
 return true;
}

void FS47RoomDecor::ShowShelf(bool bShow)
{
 for(const auto& W:Rig.Fixed)if(UStaticMeshComponent* C=W.Get())C->SetHiddenInGame(!bShow);
 if(UStaticMeshComponent* C=Rig.Board.Get())C->SetCollisionEnabled(bShow?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
 if(UStaticMeshComponent* C=Rig.PickBox.Get())C->SetCollisionEnabled(bShow?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
 if(bShow)ApplyShelf();
 else for(auto& Spot:Rig.Bits)for(FShelfPart& B:Spot)if(UStaticMeshComponent* C=B.C.Get())C->SetHiddenInGame(true);
}

void FS47RoomDecor::SetPart(FShelfPart& P,UStaticMesh* Mesh,const FVector& AtUE,const FQuat& Q,const FVector& SizeM,const FLinearColor& Color,float Rough)
{
 UStaticMeshComponent* C=P.C.Get();if(!C||!Mesh)return;
 if(C->GetStaticMesh()!=Mesh)C->SetStaticMesh(Mesh);
 // (the basic shapes are a metre: the cube's side, the sphere across, the cylinder across and tall)
 C->SetWorldLocationAndRotation(AtUE,Q);C->SetWorldScale3D(SizeM);
 if(UMaterialInstanceDynamic* Mt=P.Mat.Get()){Mt->SetVectorParameterValue(TEXT("Color"),Color);Mt->SetScalarParameterValue(TEXT("Roughness"),Rough);}
 C->SetHiddenInGame(false);
}

void FS47RoomDecor::ApplyShelf()
{
 BobbleSpot=-1;
 if(!Rig.bPlaced)return;
 for(auto& Spot:Rig.Bits)for(FShelfPart& B:Spot)if(UStaticMeshComponent* C=B.C.Get())C->SetHiddenInGame(true);
 if(!bActive||!bOn)return;
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,CubePath);
 UStaticMesh* Ball=LoadObject<UStaticMesh>(nullptr,BallPath);
 UStaticMesh* Cyl=LoadObject<UStaticMesh>(nullptr,CylPath);
 const FVector A=AlongOf(Rig.N),Up(0,1,0);
 const FQuat Turn=FRotationMatrix::MakeFromXZ(S47Three::DirToUE(Rig.N),FVector::UpVector).ToQuat();
 for(int32 I=0;I<ShelfSpots;++I)
 {
  const FString& K=Shelf[I];
  if(K.IsEmpty())continue;
  // on the board's top, its middle; place 0 at the viewer's left as they face the wall (A, AlongOf, is their left), so the panel's
  // LEFT / MIDDLE / RIGHT are where the things stand, and the first thing set down goes on the left
  const FVector Base=Rig.At+Rig.N*.10+A*((1-I)*SpotStep);
  FShelfPart* Bits=Rig.Bits[I];
  if(K==TEXT("stone"))
  {
   // a fist-sized stone off the land, lying as it was put down
   SetPart(Bits[0],Ball,S47Three::ToUE(Base+Up*.035),Turn*FQuat(FVector::UpVector,.6),FVector(.09,.105,.072),S47Three::Hex(0x8a7c69),.95f);
  }
  else if(K==TEXT("bobble"))
  {
   // the nodding spaceman: a pale green body, his big head on its spring, two black eyes (PoseBobble turns the head)
   BobbleSpot=I;BobbleAt=Base+Up*.15;HeadPivot=S47Three::ToUE(Base+Up*.088);
   SetPart(Bits[0],Cyl,S47Three::ToUE(Base+Up*.045),Turn,FVector(.05,.05,.09),S47Three::Hex(0xa3b39a),.55f);
   SetPart(Bits[1],Ball,HeadPivot,Turn,FVector(.08,.085,.074),S47Three::Hex(0xa9b8a0),.5f);
   SetPart(Bits[2],Ball,HeadPivot,Turn,FVector(.012,.024,.032),S47Three::Hex(0x0b0b0c),.15f);
   SetPart(Bits[3],Ball,HeadPivot,Turn,FVector(.012,.024,.032),S47Three::Hex(0x0b0b0c),.15f);
  }
  else if(K.StartsWith(TEXT("cast:")))
  {
   // a plaster positive, stood up and leaning back on the wall, the print raised on its face the right way up
   const S47Cast::EShape Sh=S47Cast::ShapeOfId(K.Mid(5));
   const FQuat Lean=Turn*FQuat(FVector(0,1,0),FMath::DegreesToRadians(-10.));
   const FVector Mid=S47Three::ToUE(Base-Rig.N*.04+Up*.101);
   SetPart(Bits[0],Cube,Mid,Lean,FVector(.03,.15,.2),S47Three::Hex(0xe8e2d2),.95f);
   FVector2D Print(.07,.09);
   switch(Sh)
   {
   case S47Cast::EShape::Small:Print=FVector2D(.05,.09);break;
   case S47Cast::EShape::Low:Print=FVector2D(.075,.075);break;
   case S47Cast::EShape::Tall:Print=FVector2D(.045,.125);break;
   case S47Cast::EShape::Pad:Print=FVector2D(.085,.085);break;
   case S47Cast::EShape::Hoof:Print=FVector2D(.08,.07);break;
   case S47Cast::EShape::Claw:Print=FVector2D(.06,.12);break;
   default:break;
   }
   SetPart(Bits[1],Ball,Mid+Lean.RotateVector(FVector(1.6,0,0)),Lean,FVector(.012,Print.X,Print.Y),S47Three::Hex(0xd6cfbd),.95f);
  }
 }
 if(BobbleSpot>=0)PoseBobble();
}

void FS47RoomDecor::PoseBobble()
{
 if(BobbleSpot<0||!Rig.bPlaced)return;
 const FVector NU=S47Three::DirToUE(Rig.N),AU=S47Three::DirToUE(AlongOf(Rig.N));
 const FQuat Turn=FRotationMatrix::MakeFromXZ(NU,FVector::UpVector).ToQuat();
 // the head on its pivot: a nod about the shelf's length, a lean about the way he faces (FS47BobbleSpring's angles)
 const FQuat Head=FQuat(AU,Spring.Nod)*FQuat(NU,Spring.Lean)*Turn;
 FShelfPart* Bits=Rig.Bits[BobbleSpot];
 if(UStaticMeshComponent* C=Bits[1].C.Get())C->SetWorldLocationAndRotation(HeadPivot+Head.RotateVector(FVector(0,0,4.2)),Head);
 for(int32 E=0;E<2;++E)if(UStaticMeshComponent* C=Bits[2+E].C.Get())
 {
  const double S=E==0?-1.:1.;
  C->SetWorldLocationAndRotation(HeadPivot+Head.RotateVector(FVector(3.6,2.0*S,4.9)),Head*FQuat(FVector::UpVector,.35*S));
 }
}

void FS47RoomDecor::StepBobble(double Dt)
{
 if(BobbleSpot<0||!Rig.bPlaced||!M)return;
 // he nods at you when you come near (theatrical: a thing at SARO that greets you), and once more after you have been away
 if(M->Player)
 {
  const double D=FVector::Dist(M->Player->Pos,BobbleAt);
  if(!bNear&&D<2.2){bNear=true;Spring.Kick(1.8,.4);bWobble=true;}
  else if(bNear&&D>3.2)bNear=false;
 }
 if(!bWobble||Dt<=0)return;
 Spring.Step(Dt,FVector(0,-9.81,0)); // standing still on the plank: the spring takes it back upright
 PoseBobble();
 if(FMath::Abs(Spring.Nod)+FMath::Abs(Spring.Lean)+.05*(FMath::Abs(Spring.NodV)+FMath::Abs(Spring.LeanV))<.0015){Spring.Settle();PoseBobble();bWobble=false;}
}

int32 FS47RoomDecor::FreeSpot() const
{
 for(int32 I=0;I<ShelfSpots;++I)if(Shelf[I].IsEmpty())return I;
 return -1;
}

int32 FS47RoomDecor::SpotOf(const FString& Keep) const
{
 for(int32 I=0;I<ShelfSpots;++I)if(Shelf[I]==Keep)return I;
 return -1;
}

bool FS47RoomDecor::SetOnShelf(int32 Spot,const FString& Keep)
{
 if(Spot<0||Spot>=ShelfSpots||!HasKeep(Keep)||!Shelf[Spot].IsEmpty())return false;
 for(FString& S:Shelf)if(S==Keep)S.Reset(); // one thing, one place
 Shelf[Spot]=Keep;
 ApplyShelf();
 if(Keep==TEXT("bobble")){Spring.Kick(2.6,.9);bWobble=true;} // he settles in with a nod
 Knock(Rig.At+Rig.N*.1,.18f,Keep==TEXT("stone")?1.2f:1.8f);
 UE_LOG(LogTemp,Display,TEXT("S47: room decor: %s on the shelf, place %d"),*Keep,Spot);
 if(M)M->RequestAutosave();
 return true;
}

void FS47RoomDecor::TakeOffShelf(int32 Spot)
{
 if(Spot<0||Spot>=ShelfSpots||Shelf[Spot].IsEmpty())return;
 Shelf[Spot].Reset();
 ApplyShelf();
 if(M)M->RequestAutosave();
}

bool FS47RoomDecor::StoneOnShelf(int32 Spot)
{
 if(!M||!M->Freeform)return false;
 if(Spot<0){if(M->UI)M->UI->Toast(ShelfFullWords,3);return false;}
 if(!HasKeep(TEXT("stone")))
 {
  FS47Handling* Hands=M->Freeform->Handling.Get();
  if(!Hands||!Hands->GiveLandStone()){if(M->UI)M->UI->Toast(NoStoneWords,4);return false;}
  Keeps.Add(TEXT("stone"));
 }
 if(!SetOnShelf(Spot,TEXT("stone")))return false;
 if(M->UI)M->UI->Toast(StoneWords,3.5f);
 return true;
}

bool FS47RoomDecor::PourPositive(int32 CastN)
{
 if(!M||!M->Freeform)return false;
 FS47FreeformSession& F=*M->Freeform;
 const FS47PlasterCasts::FCast* C=F.Casts.Find(CastN);
 if(!C||C->Stage!=S47Cast::EStage::Shelved)return false;
 const FString Keep=FString(TEXT("cast:"))+S47Cast::ShapeId(C->Shape);
 const int32 Spot=FreeSpot();
 if(HasKeep(Keep)||KeepName(Keep).IsEmpty())return false;
 if(Spot<0){if(M->UI)M->UI->Toast(ShelfFullWords,3);return false;}
 // one cast's worth of the Feed & Seed's plaster, in the cast on the parts shelf, as a mould (FS47FreeformWorld: the week's cost line)
 if(!F.Field||!F.Field->UseFieldSupply(S47Cast::PlasterId)){if(M->UI)M->UI->Toast(S47Cast::NoPlasterToast(),4);return false;}
 Keeps.Add(Keep);
 SetOnShelf(Spot,Keep);
 if(M->UI)M->UI->Toast(FString::Printf(TEXT("You oil cast no. %d and pour a positive off it. When it is set it stands on the shelf: %s, raised, the right way up."),CastN,*S47Cast::Label(C->Shape)),5);
 UE_LOG(LogTemp,Display,TEXT("S47: room decor: a positive poured off cast %d (%s)"),CastN,*Keep);
 return true;
}

void FS47RoomDecor::OpenShelf()
{
 if(!M||!M->UI||!M->Freeform||!Rig.bPlaced)return;
 FS47FreeformSession& F=*M->Freeform;
 TArray<S47Kit::FW> Rows;
 const auto Reopen=[this]{OpenShelf();};
 Rows.Add(S47Kit::Text(Rig.Where==1?ShelfCotWords:ShelfDeskWords));
 static const TCHAR* const Places[ShelfSpots]={TEXT("LEFT"),TEXT("MIDDLE"),TEXT("RIGHT")};
 for(int32 I=0;I<ShelfSpots;++I)
 {
  if(Shelf[I].IsEmpty()){Rows.Add(S47Kit::Small(FString(Places[I])+TEXT(": nothing")));continue;}
  Rows.Add(S47Kit::Two(S47Kit::Small(FString(Places[I])+TEXT(": ")+KeepName(Shelf[I])),S47Kit::Button(TEXT("Take it off"),[this,I,Reopen]{TakeOffShelf(I);Reopen();}),.7f,.3f));
 }
 if(BobbleSpot>=0)Rows.Add(S47Kit::Button(TEXT("Flick the spaceman's head"),[this]{Spring.Kick(3.2,1.1);bWobble=true;Knock(BobbleAt,.08f,2.4f);if(M&&M->UI)M->UI->Close();}));
 Rows.Add(S47Kit::Section(TEXT("PUT ON THE SHELF")));
 const bool bRoom=FreeSpot()>=0;
 const FString Full=ShelfFullWords;
 for(const FString& K:Keeps)
 {
  if(SpotOf(K)>=0)continue;
  Rows.Add(S47Kit::Two(S47Kit::Small(KeepName(K)),S47Kit::Button(TEXT("Set it on the shelf"),[this,K,Reopen]{SetOnShelf(FreeSpot(),K);Reopen();},false,bRoom,Full),.7f,.3f));
 }
 // a stone off the land, from the hand or the pocket
 if(!HasKeep(TEXT("stone")))
 {
  const bool bStone=F.Handling&&F.Handling->HasLandStone();
  Rows.Add(S47Kit::Two(S47Kit::Small(bStone?FString(TEXT("The stone you brought in off the land.")):FString(NoStoneWords)),
   S47Kit::Button(TEXT("Set the stone on the shelf"),[this,Reopen]{StoneOnShelf(FreeSpot());Reopen();},false,bStone&&bRoom,bStone?Full:FString(TEXT("No stone in your hand or your pocket."))),.7f,.3f));
 }
 // a positive off a cast on the parts shelf, one of each kind of print
 {
  const int32 Plaster=F.Field?F.Field->InventoryCount(S47Cast::PlasterId):0;
  TSet<int32> Offered;
  for(const FS47PlasterCasts::FCast& C:F.Casts.All())
  {
   if(C.Stage!=S47Cast::EStage::Shelved)continue;
   const FString Keep=FString(TEXT("cast:"))+S47Cast::ShapeId(C.Shape);
   if(KeepName(Keep).IsEmpty()||HasKeep(Keep)||Offered.Contains(int32(C.Shape)))continue;
   Offered.Add(int32(C.Shape));
   const int32 N=C.N;
   Rows.Add(S47Kit::Two(S47Kit::Small(FString::Printf(TEXT("Cast no. %d on the parts shelf, %s. A positive poured off it shows the print the right way up."),N,*S47Cast::Label(C.Shape))),
    S47Kit::Button(TEXT("Pour a positive / plaster for one cast"),[this,N,Reopen]{PourPositive(N);Reopen();},false,Plaster>0&&bRoom,Plaster>0?Full:S47Cast::NoPlasterToast()),.7f,.3f));
  }
 }
 if(!HasKeep(TEXT("bobble")))Rows.Add(S47Kit::Small(TEXT("The souvenir shop in Caliche keeps nodding spacemen in a bin by the register.")));
 // WALL-PINS-20261202: the posters rolled up here, for any wall (no frames to hang them in)
 if(bPins&&Finds()){Rows.Add(S47Kit::Section(TEXT("YOUR POSTERS")));PosterPinRows(Rows,nullptr);}
 Rows.Add(S47Kit::Button(TEXT("Leave it"),[this]{if(M&&M->UI)M->UI->Close();}));
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("SARO / SHELF"),S47Kit::Col(Rows),780));
}

// ---------- the town's counters and the land ----------

void FS47RoomDecor::ShopRows(const FString& Counter,TArray<TSharedRef<SWidget>>& Rows,TFunction<void()> Reopen)
{
 if(!On()||!M||!M->Freeform)return;
 const int32 Cash=M->Freeform->Budget();
 bool bHead=false;
 const auto Head=[&Rows,&bHead]{if(!bHead){bHead=true;Rows.Add(S47Kit::Section(TEXT("FOR THE WALLS AT SARO")));}};
 for(const FPoster& P:Posters())
 {
  if(!P.Counter||Counter!=P.Counter||!Offered(P))continue;
  Head();
  const FString Id=P.Id;const bool bHave=HasPoster(Id);
  Rows.Add(S47Kit::Two(S47Kit::Small(bHave?FString(P.Name)+(Finds()?(Pins()?TEXT(": yours, rolled up at SARO. Pin it to any wall there."):TEXT(": yours, rolled up at SARO. Hang it in a frame there or pin it to any wall.")):TEXT(": yours, rolled up at SARO. E on any frame there hangs it.")):FString(P.Sale)),
   S47Kit::Button(FString::Printf(TEXT("%s / $%d"),P.Name,P.Price),[this,Id,Reopen]{BuyPoster(Id);if(Reopen)Reopen();},false,!bHave&&Cash>=P.Price),.7f,.3f));
 }
 if(Counter==TEXT("souvenir"))
 {
  Head();
  const bool bHave=HasKeep(TEXT("bobble"));
  Rows.Add(S47Kit::Two(S47Kit::Small(bHave?FString(TEXT("Your nodding spaceman is at SARO, for the shelf.")):FString(BobbleSaleWords)),
   S47Kit::Button(FString::Printf(TEXT("A nodding spaceman / $%d"),BobblePrice),[this,Reopen]{BuyBobble();if(Reopen)Reopen();},false,!bHave&&Cash>=BobblePrice),.7f,.3f));
 }
}

void FS47RoomDecor::PlaceRows(const FString& Place,TArray<TSharedRef<SWidget>>& Rows)
{
 if(!On()||!M)return;
 for(const FPoster& P:Posters())
 {
  if(!P.Found||Place!=P.Found||HasPoster(P.Id)||!Offered(P))continue;
  const FString Id=P.Id;
  Rows.Add(S47Kit::Text(P.Sale));
  Rows.Add(S47Kit::Button(TEXT("Take the poster down and roll it up"),[this,Id]{TakePoster(Id);if(M&&M->UI)M->UI->Close(true);}));
 }
}

bool FS47RoomDecor::BuyPoster(const FString& Id)
{
 const FPoster* P=PosterOf(Id);
 if(!P||!P->Counter||HasPoster(Id)||!Offered(*P)||!M||!M->Freeform)return false;
 if(!M->Freeform->Spend(P->Price)){if(M->UI)M->UI->Toast(M->Freeform->FeedbackText(),4);return false;}
 Owned.Add(Id);
 if(M->UI)M->UI->Toast(Finds()?(Pins()?PosterBoughtWallWords:PosterBoughtPinWords):PosterBoughtWords,4);
 UE_LOG(LogTemp,Display,TEXT("S47: room decor: poster %s bought for $%d"),*Id,P->Price);
 M->RequestAutosave();
 return true;
}

bool FS47RoomDecor::TakePoster(const FString& Id)
{
 const FPoster* P=PosterOf(Id);
 if(!P||!P->Found||HasPoster(Id)||!Offered(*P)||!M)return false;
 Owned.Add(Id);
 if(M->UI)M->UI->Toast(Finds()?(Pins()?PosterFoundWallWords:PosterFoundPinWords):PosterFoundWords,4);
 UE_LOG(LogTemp,Display,TEXT("S47: room decor: poster %s found and taken"),*Id);
 M->RequestAutosave();
 return true;
}

bool FS47RoomDecor::BuyBobble()
{
 if(HasKeep(TEXT("bobble"))||!M||!M->Freeform)return false;
 if(!M->Freeform->Spend(BobblePrice)){if(M->UI)M->UI->Toast(M->Freeform->FeedbackText(),4);return false;}
 Keeps.Add(TEXT("bobble"));
 if(M->UI)M->UI->Toast(BobbleBoughtWords,4);
 UE_LOG(LogTemp,Display,TEXT("S47: room decor: a nodding spaceman bought"));
 M->RequestAutosave();
 return true;
}

// ---------- WALL-PINS-20261202: no frames; a save's framed things pinned where their frames were, the posters pinned from a list ----------

bool FS47RoomDecor::PinOnce(TArray<FS47DarkroomWall::FPin>& Pins,TArray<FString>& Done,const FString& Key,const FS47DarkroomWall::FPin& P)
{
 if(Key.IsEmpty()||P.Id.IsEmpty()||Done.Contains(Key))return false;
 Done.Add(Key);
 if(Pins.ContainsByPredicate([&P](const FS47DarkroomWall::FPin& X){return X.Id==P.Id;}))return false; // (one print, one poster, one place)
 FS47DarkroomWall::AddPin(Pins,P);
 return true;
}

void FS47RoomDecor::MigrateHeld()
{
 FS47DarkroomWall* W=M&&M->Freeform&&M->Freeform->Darkroom?M->Freeform->Darkroom->Wall():nullptr;
 if(!bPins||!W)return;
 for(int32 I=0;I<Frames.Num();++I)
 {
  const FFrame& F=Frames[I];
  if(!F.bMeasured||F.PhotoId.IsEmpty())continue;
  const FString Key=F.Id+TEXT("|")+F.PhotoId;
  if(Migrated.Contains(Key))continue;
  // (a print not back in the album yet, or a poster without its picture: tried again next round; a print thrown away stays in the
  // frame's entry and is never pinned)
  if(!W->CanPin(F.PhotoId))continue;
  // (a little out from the measured face, where the frame's card was: the west wall's painted face stands 5 mm in front of the face the
  // frames' trace meets, x -5.993 against -5.998, and a pin a few millimetres out of the trace's face hid behind the paint)
  FS47DarkroomWall::FPin P;P.Id=F.PhotoId;P.N=F.N.GetSafeNormal();P.At=F.At+P.N*FrameCardOut;P.Group=SlotGroup(F);
  P.Tilt=FS47DarkroomWall::TiltFor(int32(GetTypeHash(Key)&1023))*.2; // straight, or nearly: it hung in a frame
  TArray<FS47DarkroomWall::FPin> Pins=W->Pins();
  const bool bNew=PinOnce(Pins,Migrated,Key,P)&&W->TakeMigrated(P);
  UE_LOG(LogTemp,Display,TEXT("S47: room decor: %s from frame %s (%s) %s at %s (s47.room.WallPins)"),*F.PhotoId,*F.Id,*F.Room,
   bNew?TEXT("pinned on the wall"):TEXT("already on the wall, not pinned again"),*F.At.ToCompactString());
  if(M)M->RequestAutosave();
 }
}

bool FS47RoomDecor::Framed(const FString& Id) const
{
 if(bPins||Id.IsEmpty()||!bActive)return false;
 const FString Tail=TEXT("|")+Id;
 if(!Migrated.ContainsByPredicate([&Tail](const FString& K){return K.EndsWith(Tail);}))return false;
 if(Frames.ContainsByPredicate([&Id,this](const FFrame& F){return F.PhotoId==Id&&(F.Spec==-1||bOn);}))return true;
 if(!bBuilt&&WallSaved.Contains(Id))return true;
 if(bOn)for(const auto& KV:RoomsSaved)if(KV.Value==Id)return true;
 return false;
}

bool FS47RoomDecor::AnyPosterToPin() const
{
 if(!bActive||!Pins()||!Finds())return false;
 for(const FString& P:Owned)if(PosterTexture(P))return true;
 return false;
}

void FS47RoomDecor::PosterPinRows(TArray<TSharedRef<SWidget>>& Rows,TFunction<void()> After)
{
 FS47DarkroomWall* Wl=M&&M->Freeform&&M->Freeform->Darkroom?M->Freeform->Darkroom->Wall():nullptr;
 int32 Have=0;
 for(const FPoster& P:Posters())
 {
  if(!HasPoster(P.Id))continue;
  ++Have;
  const FString PosterId=FString(PosterTag)+P.Id;
  UTexture2D* T=PosterTexture(P.Id);
  TArray<S47Kit::FW> Parts{S47Kit::Small(FString(P.Name)+TEXT(". ")+P.Look)};
  if(Wl&&Wl->CanPin(PosterId))
   Parts.Add(S47Kit::Button(Wl->IsPinned(PosterId)?PinAgainWords:PinWallWords,[this,PosterId,After]
   {
    FS47DarkroomWall* W=M&&M->Freeform&&M->Freeform->Darkroom?M->Freeform->Darkroom->Wall():nullptr;
    if(M&&M->UI)M->UI->Close();
    if(W)W->Hold(PosterId);
    if(After)After();
   },Have==1&&!After));
  Rows.Add(S47Kit::Two(T?S47Kit::Image(T,90.f):S47Kit::Small(P.Name),S47Kit::Col(Parts),.18f,.82f));
 }
 if(!Have)Rows.Add(S47Kit::Small(NoPostersWords));
}

void FS47RoomDecor::OpenPosters()
{
 if(!M||!M->UI||!bActive)return;
 TArray<S47Kit::FW> Rows;
 Rows.Add(S47Kit::Text(PostersHeadWords));
 PosterPinRows(Rows,nullptr);
 Rows.Add(S47Kit::Button(TEXT("Leave them rolled up"),[this]{if(M&&M->UI)M->UI->Close();}));
 Rows.Add(S47Kit::Small(S47Gamepad::Hint(TEXT("Click or Up/Down + Enter to choose a poster. Esc closes."),TEXT("D-pad: browse posters   A: pin to wall   B: close"))));
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("SARO / YOUR POSTERS"),S47Kit::Col(Rows),780));
}

// ---------- the pure rules (tested) ----------

bool FS47RoomDecor::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&](bool b,const FString& What){Lines.Add(FString::Printf(TEXT("%s room decor: %s"),b?TEXT("PASS"):TEXT("FAIL"),*What));bOk&=b;};
 // the posters: one id each, a picture each, sold at a known counter for a price or found at a place for nothing
 {
  TSet<FString> Ids;bool bAll=true;
  for(const FPoster& P:Posters())
  {
   const FString C=P.Counter?FString(P.Counter):FString();
   // (SARO-WALLS-20261127: the gas station's counter and the radio station's lobby sell the new ones only)
   bAll&=!Ids.Contains(P.Id)&&(P.Asset||P.Art)&&(P.Counter?(P.Price>0&&P.Price<=3&&!P.Found&&(C==TEXT("souvenir")||C==TEXT("feed")||(P.bWallFind&&(C==TEXT("gas")||C==TEXT("radio"))))):(P.Found&&P.Price==0));
   Ids.Add(P.Id);
  }
  int32 Old=0,New=0,Sold=0,Found=0;
  for(const FPoster& P:Posters()){(P.bWallFind?New:Old)++;if(P.Counter)++Sold;else ++Found;}
  Check(bAll&&Old==6&&PosterOf(TEXT("halley"))&&PosterOf(TEXT("listen"))&&PosterOf(TEXT("skywatch"))&&!PosterOf(TEXT("nothing")),TEXT("six posters (halley, listen, skywatch among them), each sold at the souvenir shop or the Feed & Seed or found at a place, each with its picture"));
  Check(New==3&&Sold>=3&&Sold<=5&&Found>=4&&PosterOf(TEXT("sierra"))&&PosterOf(TEXT("nightline"))&&PosterOf(TEXT("roadmap"))&&PosterOf(TEXT("roadmap"))->Found==FString(TEXT("mine")),
   TEXT("SARO-WALLS-20261127: three more pictures (the gas station's motel card, the 1420 card, the road map found at the mine): five for sale at a few dollars, four to find, one place each"));
  TSet<FString> Places;bool bOnePerPlace=true;for(const FPoster& P:Posters())if(P.Found){bOnePerPlace&=!Places.Contains(P.Found);Places.Add(P.Found);}
  Check(bOnePerPlace,TEXT("at most one picture to find at each place"));
 }
 // the words: Freeform's check, as the casts' and the counters' are
 {
  TArray<FString> Said;
  for(const FPoster& P:Posters()){Said.Add(P.Name);Said.Add(P.Sale);Said.Add(P.Look);}
  for(const TCHAR* W:{ShelfDeskWords,ShelfCotWords,NoPostersWords,PosterBoughtWords,PosterFoundWords,PosterBoughtPinWords,PosterFoundPinWords,PinWallWords,PosterBoughtWallWords,PosterFoundWallWords,PostersHeadWords,PinAgainWords,BobbleBoughtWords,BobbleSaleWords,StoneWords,NoStoneWords,ShelfFullWords})Said.Add(W);
  Said.Add(KeepName(TEXT("stone")));Said.Add(KeepName(TEXT("bobble")));Said.Add(KeepName(TEXT("cast:hoof")));
  const FString Why=S47Dossier::LintWords(Said);
  Check(Why.IsEmpty(),FString::Printf(TEXT("every new line passes the word check%s%s"),Why.IsEmpty()?TEXT(""):TEXT(": "),*Why.Left(300)));
 }
 Check(KeepName(TEXT("stone"))==TEXT("a stone off the land")&&!KeepName(TEXT("cast:hoof")).IsEmpty()&&KeepName(TEXT("cast:nothing")).IsEmpty()&&KeepName(TEXT("rock")).IsEmpty(),TEXT("kept things: a stone, the spaceman, a positive of a known print; nothing else"));
 // a save and a load give the same; an older save (frames only) has nothing had and nothing hung elsewhere
 {
  FS47RoomDecor A(nullptr);
  A.WallSaved={TEXT("p1"),TEXT(""),TEXT("poster:matinee"),TEXT("")};
  A.RoomsSaved.Add(TEXT("lab:0"),TEXT("poster:halley"));A.RoomsSaved.Add(TEXT("cot:0"),TEXT("p2"));
  A.Owned={TEXT("halley"),TEXT("matinee"),TEXT("saro")};A.Keeps={TEXT("stone"),TEXT("bobble"),TEXT("cast:hoof")};
  A.Shelf[0]=TEXT("stone");A.Shelf[2]=TEXT("cast:hoof");
  const S47J::FObj S=A.Save();
  FS47RoomDecor B(nullptr);B.Read(S47J::Read(S47J::Write(S)));
  Check(S47J::Write(B.Save())==S47J::Write(S)&&B.HasPoster(TEXT("saro"))&&B.HasKeep(TEXT("bobble"))&&B.ShelfAt(2)==TEXT("cast:hoof")&&B.ShelfAt(1).IsEmpty()&&B.HoldsPhoto(TEXT("p1")),TEXT("a save round trip keeps the frames, the rooms, the posters, the kept things and the shelf"));
  const auto Old=S47J::New();S47J::Set(Old,TEXT("frames"),TArray<FString>{TEXT("p1"),TEXT(""),TEXT(""),TEXT("")});
  FS47RoomDecor C(nullptr);C.Read(Old);
  const S47J::FObj Back=C.Save();
  Check(C.Owned.IsEmpty()&&C.Keeps.IsEmpty()&&C.FreeSpot()==0&&!Back->HasField(TEXT("rooms"))&&!Back->HasField(TEXT("posters"))&&!Back->HasField(TEXT("shelf"))&&S47J::Strs(Back,TEXT("frames")).Num()==SlotCount,TEXT("an older save loads: the four frames, nothing else had or hung"));
  // a shelf naming something not had, or one thing twice, is read as empty there
  const auto Odd=S47J::New();S47J::Set(Odd,TEXT("keep"),TArray<FString>{TEXT("stone"),TEXT("rock")});S47J::Set(Odd,TEXT("shelf"),TArray<FString>{TEXT("stone"),TEXT("stone"),TEXT("bobble")});
  FS47RoomDecor D(nullptr);D.Read(Odd);
  Check(D.ShelfAt(0)==TEXT("stone")&&D.ShelfAt(1).IsEmpty()&&D.ShelfAt(2).IsEmpty()&&!D.HasKeep(TEXT("rock")),TEXT("one thing in one place, and only what is had"));
 }

 // ---------- WALL-PINS-20261202 ----------
 {
  using FPin=FS47DarkroomWall::FPin;
  Check(Pins()==(CVarWallPins.GetValueOnAnyThread()!=0&&FS47DarkroomWall::Anywhere()&&Finds()),FString::Printf(TEXT("s47.room.WallPins as set now (%d): frames %s"),CVarWallPins.GetValueOnAnyThread(),Pins()?TEXT("left out"):TEXT("built")));
  Check(PinsWanted(true,true,true)&&!PinsWanted(true,false,true)&&!PinsWanted(true,true,false)&&!PinsWanted(false,true,true),TEXT("no frames only while prints and posters can both be pinned anywhere (s47.saro.PinAnywhere and s47.saro.WallFinds); else the frames as before"));
  Check(!FramesOn(true)&&FramesOn(false),TEXT("frames absent with s47.room.WallPins 1, built as before with 0"));
  // a save with a print in a west-wall frame and a poster in the photo lab's
  FS47RoomDecor A(nullptr);
  A.WallSaved={TEXT(""),TEXT("free4@40"),TEXT(""),TEXT("")};A.RoomsSaved.Add(TEXT("lab:0"),TEXT("poster:halley"));A.Owned={TEXT("halley")};
  FPin Pr;Pr.Id=TEXT("free4@40");Pr.At=FVector(-5.99,SlotY,SlotZ[1]);Pr.N=FVector(1,0,0);Pr.Group=TEXT("room.group");
  FPin Po;Po.Id=TEXT("poster:halley");Po.At=FVector(14.25,1.65,.8);Po.N=FVector(0,0,-1);Po.Group=TEXT("yard.occluders[2]");
  TArray<FPin> Wall;
  const bool bFirst=PinOnce(Wall,A.Migrated,TEXT("ff:decor:1|free4@40"),Pr);
  Check(bFirst&&Wall.Num()==1&&Wall[0].Id==Pr.Id&&Wall[0].At.Equals(Pr.At)&&Wall[0].Group==TEXT("room.group"),TEXT("a save with a held frame becomes exactly one pin, at the frame's place, in its room's group"));
  // the second load: the decor and the wall read back from their saves; nothing pinned twice, the frame's entry kept
  FS47RoomDecor B(nullptr);B.Read(S47J::Read(S47J::Write(A.Save())));
  TArray<FPin> Again=FS47DarkroomWall::ReadPins(S47J::Read(S47J::Write(FS47DarkroomWall::SavePins(Wall))));
  const bool bSecond=PinOnce(Again,B.Migrated,TEXT("ff:decor:1|free4@40"),Pr);
  Check(!bSecond&&Again.Num()==1&&B.WallSaved.IsValidIndex(1)&&B.WallSaved[1]==TEXT("free4@40")&&B.Migrated.Num()==1,TEXT("loading twice gives no duplicate, and the frame's entry stays in the save"));
  // taken down by the player, it does not come back on the next load
  TArray<FPin> Down;
  Check(!PinOnce(Down,B.Migrated,TEXT("ff:decor:1|free4@40"),Pr)&&Down.Num()==0,TEXT("a pin taken down after the move never comes back"));
  // a poster already pinned by the player elsewhere: one poster, one place
  TArray<FPin> Had;FPin Else=Po;Else.At=FVector(-3,1.5,-6.9);Had.Add(Else);
  Check(!PinOnce(Had,B.Migrated,TEXT("ff:decor:lab:0|poster:halley"),Po)&&Had.Num()==1&&Had[0].At.Equals(Else.At)&&B.Migrated.Contains(TEXT("ff:decor:lab:0|poster:halley")),
   TEXT("a poster already on a wall is not pinned a second time from its frame"));
  // against the one cap: a full wall takes it, the oldest coming down
  TArray<FPin> Full;for(int32 I=0;I<FS47DarkroomWall::Cap;++I){FPin X=Pr;X.Id=FString::Printf(TEXT("old%d@%d"),I,I);Full.Add(X);}
  TArray<FString> Done;
  Check(PinOnce(Full,Done,TEXT("ff:decor:cot:0|free9@9"),[&Pr]{FPin X=Pr;X.Id=TEXT("free9@9");return X;}())&&Full.Num()==FS47DarkroomWall::Cap&&Full.Last().Id==TEXT("free9@9")&&Full[0].Id==TEXT("old1@1"),
   TEXT("a moved pin counts against the one cap of 80"));
  // with the cvar at 0 the frame shows it again and the pin made from it stays hidden; at 1 it is on the wall
  B.bActive=true;B.bPins=false;
  const bool bFramed0=B.Framed(TEXT("free4@40"));
  B.bPins=true;
  Check(bFramed0&&!B.Framed(TEXT("free4@40"))&&!B.Framed(TEXT("free5@50")),TEXT("at 0 a moved print shows in its frame only; at 1 on the wall"));
  B.bActive=false;
  // an older save (no "pinned") moves nothing yet
  FS47RoomDecor C(nullptr);const auto Old=S47J::New();S47J::Set(Old,TEXT("frames"),TArray<FString>{TEXT("p1"),TEXT(""),TEXT(""),TEXT("")});C.Read(Old);
  Check(C.Migrated.IsEmpty()&&!C.Save()->HasField(TEXT("pinned")),TEXT("an older save has nothing moved and writes no \"pinned\""));
 }
 return bOk;
}
