#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PlayerHealthWidget.generated.h"

class UProgressBar;

UCLASS()
class FLIGHT_API UPlayerHealthWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable)
    void SetHealthPercent(float Percent);

protected:
    // Must match the ProgressBar name in the widget blueprint
    UPROPERTY(meta = (BindWidget))
    UProgressBar* PB_Health;
};
