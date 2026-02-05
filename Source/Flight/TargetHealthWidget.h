#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "TargetHealthWidget.generated.h"

class UProgressBar;

UCLASS()
class FLIGHT_API UTargetHealthWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable)
    void SetHealthPercent(float Percent);
    UFUNCTION(BlueprintCallable)
    void SetName(FText Name);

protected:
    UPROPERTY(meta = (BindWidget))
    UProgressBar* PB_TargetHealth;
    UPROPERTY(meta = (BindWidget))
    UTextBlock* PB_TargetName;
};
