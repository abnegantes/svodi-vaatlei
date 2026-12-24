#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "VTBackButton.h"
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
 // About is a subview of the menu. Page remains zero until a new game starts.
 UPROPERTY(Transient,BlueprintReadOnly,Category="VT") bool bAboutOpen=false;
 UPROPERTY(Transient,BlueprintReadOnly,Category="VT") int32 AboutTab=0;
 UFUNCTION(BlueprintCallable,Category="VT") void SelectAboutTab(int32 Index);
 UFUNCTION(BlueprintCallable,Category="VT") void BackToMenu();
 UFUNCTION(BlueprintCallable,Category="VT") bool ContinueIntro();
 void StartIntro();
 bool Advance();
 void Shutdown();
 bool SettingsOpen=false;
 int32 SettingIndex=0;
 void LeaveSettings();
 void SettingsKey(FKey Key);
 void StepChoice(bool Up);
 uint64 LastActivation=MAX_uint64;
 virtual FReply NativeOnKeyDown(const FGeometry&,const FKeyEvent&) override;
 virtual FReply NativeOnMouseMove(const FGeometry&,const FPointerEvent&) override;
 virtual void NativeOnMouseLeave(const FPointerEvent&) override;
 virtual FReply NativeOnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
 virtual int32 NativePaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
private:
 UPROPERTY(Transient) TObjectPtr<class UMediaTexture> Frames;
 UPROPERTY(Transient) FSlateBrush Video;
 UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Slides;
 UPROPERTY(Transient) FSlateBrush Screen;
 UPROPERTY(Transient) FSlateBrush Labels;
 UPROPERTY(Transient) TArray<FSlateBrush> AboutArt;
 UPROPERTY(Transient) FVTBackButton BackButton;
 UPROPERTY(Transient) FVTBackButton ContinueArt;
 TOptional<bool> ContinuePointerHit;
 bool UpdateContinueHover(double Now);
 float ContinueAlpha=0,ContinueHover=0;
 double LeavingAt=-1,LastTickAt=0;
 bool LoadAbout();
 void HandleAboutKey(const FKey& Key);
 bool bBackFocused=false;
 void UpdateHover(int32 Index);
 void Activate(int32 Index);
 void PollPointer(APlayerController* PC);
 FVector2f PreviousPointer=FVector2f(-1,-1);
 void UpdateMenuFade(double Now);
 int32 Hovered=INDEX_NONE;
 int32 PreviousTab=0;
 double TabChanged=0;
 double TransitionStart=-1;
 bool TargetAbout=false;
 double StartedAt=0;
 double VideoStartedAt=0,LastProgress=0,LastPosition=-1;
#if PLATFORM_MAC
 TSharedPtr<struct FVTMenuFrames> NativeMovie;
#endif
 float VideoBlend=0;
 void OpenVideo();
 void UpdateVideo(double Now);
 float Fade=0;
 void Select(int32 Index);
 void ShowPage(int32 Index);
 void StopVideo();
};
