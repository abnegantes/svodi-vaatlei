#pragma once
#include "CoreMinimal.h"
#include "VTOfferingTypes.generated.h"

UENUM(BlueprintType)
enum class EVTOfferingError : uint8 {
 None, WrongPhase, InvalidId, StaleRevision, InsufficientResidue, OfferUnavailable, MissingCard
};

// Capture once when the player starts dragging. The destination is chosen on drop.
USTRUCT(BlueprintType)
struct FVTOfferingRequest {
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly,Category="VT|Offerings") FGuid RunId;
 UPROPERTY(BlueprintReadOnly,Category="VT|Offerings") FGuid RequestId;
 UPROPERTY(BlueprintReadOnly,Category="VT|Offerings") int32 ExpectedRevision=0;
};

USTRUCT(BlueprintType)
struct FVTOfferingResult {
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly,Category="VT|Offerings") EVTOfferingError Error=EVTOfferingError::None;
 UPROPERTY(BlueprintReadOnly,Category="VT|Offerings") FGuid CouponId;
 // Matches the zero-based word0 ... word10 artwork in the prototype.
 UPROPERTY(BlueprintReadOnly,Category="VT|Offerings") int32 WordIndex=INDEX_NONE;
};
