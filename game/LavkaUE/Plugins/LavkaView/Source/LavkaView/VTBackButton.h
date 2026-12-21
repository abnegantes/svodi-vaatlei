#pragma once
#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "VTBackButton.generated.h"

// Shared presentation. The host screen owns focus and the navigation action.
// Keep this struct in a UPROPERTY so the brushes retain their textures.
USTRUCT()
struct FVTBackButton
{
 GENERATED_BODY()

 bool Load(const TCHAR* Action=TEXT("Back"));
 void Reset();
 const FSlateBrush& Brush(bool bHovered, bool bFocused) const
 {
  return (bHovered || bFocused) ? Highlight : Normal;
 }
 static bool Hit(const FVector2f& Point, const FBox2f& Bounds)
 {
  // Ignore the transparent margins on either side of the copper frame.
  const float Margin = Bounds.GetSize().X * (4.f / 222.f);
  return Point.X >= Bounds.Min.X + Margin && Point.X < Bounds.Max.X - Margin
      && Point.Y >= Bounds.Min.Y && Point.Y < Bounds.Max.Y;
 }

private:
 UPROPERTY(Transient) FSlateBrush Normal;
 UPROPERTY(Transient) FSlateBrush Highlight;
};
