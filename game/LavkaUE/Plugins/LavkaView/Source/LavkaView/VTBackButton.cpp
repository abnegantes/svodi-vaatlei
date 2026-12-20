#include "VTBackButton.h"
#include "Engine/Texture2D.h"

bool FVTBackButton::Load()
{
 auto LoadBrush = [](FSlateBrush& Brush, const TCHAR* State)
 {
  const FString Name = FString::Printf(TEXT("T_VT_Back_Copper_RU_%s"), State);
  const FString Path = FString::Printf(TEXT("/Game/VT/UI/Buttons/%s.%s"), *Name, *Name);
  UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, *Path);
  if (!Texture)
  {
   UE_LOG(LogTemp, Error, TEXT("Missing shared button texture %s"), *Path);
   return false;
  }
  Brush.DrawAs = ESlateBrushDrawType::Image;
  Brush.SetResourceObject(Texture);
  return true;
 };
 if (LoadBrush(Normal, TEXT("Normal")) && LoadBrush(Highlight, TEXT("Hovered"))) return true;
 Reset();
 return false;
}

void FVTBackButton::Reset()
{
 Normal.SetResourceObject(nullptr);
 Highlight.SetResourceObject(nullptr);
}
