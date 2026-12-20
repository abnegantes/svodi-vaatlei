#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "VTMainMenu.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FVTNewGameRequested);

UCLASS()
class UVTMainMenu : public UUserWidget
{
 GENERATED_BODY()
public:
 UPROPERTY(EditDefaultsOnly,Category="VT") TObjectPtr<class UMaterialInterface> TitleMaterial;
 UPROPERTY(EditDefaultsOnly,Category="VT") TObjectPtr<class UMaterialInterface> InkMaterial;
 UPROPERTY(EditDefaultsOnly,Category="VT") TArray<TObjectPtr<class UTexture2D>> Illustrations;
 UPROPERTY(EditDefaultsOnly,Category="VT") TArray<TObjectPtr<UTexture2D>> Captions;
 UPROPERTY(EditDefaultsOnly,Category="VT") TArray<TObjectPtr<UTexture2D>> Choices;
 UPROPERTY(Transient,BlueprintReadOnly,Category="VT") TObjectPtr<class UMediaPlayer> Movie;
 UPROPERTY(Transient,BlueprintReadOnly,Category="VT") int32 Page=0;
 UPROPERTY(Transient,BlueprintReadOnly,Category="VT") int32 Selection=0;
 UFUNCTION(BlueprintCallable,Category="VT") void ConfirmChoice(int32 Index);
 UPROPERTY(BlueprintAssignable,Category="VT") FVTNewGameRequested OnNewGameRequested;
 bool InitializeOpening();
 void StartIntro();
 bool Advance();
 void Shutdown();
 virtual FReply NativeOnKeyDown(const FGeometry&,const FKeyEvent&) override;
 virtual FReply NativeOnMouseMove(const FGeometry&,const FPointerEvent&) override;
 virtual FReply NativeOnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
 virtual int32 NativePaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
private:
 UPROPERTY(Transient) TObjectPtr<class UMediaTexture> Frames;
 UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> Title;
 UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Slides;
 UPROPERTY(Transient) FSlateBrush Screen;
 UPROPERTY(Transient) FSlateBrush Labels;
 double StartedAt=0;
 double VideoStartedAt=0;
 float Fade=0;
 void Select(int32 Index);
 void ShowPage(int32 Index);
 void StopVideo();
};
