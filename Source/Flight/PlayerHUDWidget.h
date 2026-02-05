#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PlayerHUDWidget.generated.h"

class UPlayerHealthWidget;
class UTargetHealthWidget;
class UPlayerAmmoWidget;

UCLASS()
class FLIGHT_API UPlayerHUDWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable)
    void SetPlayerHealth(float Percent);

    UFUNCTION(BlueprintCallable)
    void SetPlayerAmmo (int magazineAmmo, int reserveAmmo);

    UFUNCTION(BlueprintCallable)
    void SetTargetHealth(float Percent);

    UFUNCTION(BlueprintCallable)
    void SetTargetName(FText Name);

    UFUNCTION(BlueprintCallable)
    void ShowTargetHealth();

    UFUNCTION(BlueprintCallable)
    void HideTargetHealth();

protected:
    // Bound via UMG
    UPROPERTY(meta = (BindWidget))
    UPlayerHealthWidget* PlayerHealth;

    UPROPERTY(meta = (BindWidget))
    UTargetHealthWidget* TargetHealth;

    UPROPERTY(meta = (BindWidget))
    UPlayerAmmoWidget* PlayerAmmo;
};
