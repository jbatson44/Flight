#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "PlayerAmmoWidget.generated.h"

/**
 * 
 */
UCLASS()
class FLIGHT_API UPlayerAmmoWidget : public UUserWidget
{
	GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable)
    void SetAmmoReserve(int ammo);
    void SetAmmoMagazine(int ammo);

protected:
    // Must match the ProgressBar name in the widget blueprint
    UPROPERTY(meta = (BindWidget))
    UTextBlock* MagazineAmmo;
    UPROPERTY(meta = (BindWidget))
    UTextBlock* ReserveAmmo;
};
