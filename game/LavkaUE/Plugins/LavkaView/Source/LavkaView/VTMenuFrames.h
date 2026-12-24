#pragma once
#include "CoreMinimal.h"

#if PLATFORM_MAC
struct FVTMenuFrames {
 virtual ~FVTMenuFrames() = default;
 virtual bool Next(class UTexture2D* Target,double Now,double& Position)=0;
 static TSharedPtr<FVTMenuFrames> Create(const FString& Path);
};
#endif
