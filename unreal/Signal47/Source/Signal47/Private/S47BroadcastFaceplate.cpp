#include "S47BroadcastFaceplate.h"
#include "S47GameStyle.h"
#include "S47Image.h"
#include "Widgets/Layout/SBorder.h"

TSharedRef<SWidget> S47BroadcastFaceplate::Wrap(TSharedRef<SWidget> Controls)
{
 // Nine-slice the rack so the mounting screws keep their size on short and tall pages.
 static const FSlateBrush Frame=[] {
  FSlateBrush Brush=*S47Game::Picture(S47Image::FromFile(FPaths::ProjectContentDir()/TEXT("LastBroadcast/Art/rack-frame.jpg")));
  Brush.DrawAs=ESlateBrushDrawType::Box;
  Brush.Margin=FMargin(.13f);
  Brush.SetImageSize(FVector2D(160.f,160.f));
  return Brush;
 }();
 return SNew(SBorder).BorderImage(&Frame).Padding(FMargin(12,15,12,11))[Controls];
}
