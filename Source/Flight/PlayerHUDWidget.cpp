#include "PlayerHUDWidget.h"
#include "PlayerHealthWidget.h"
#include "TargetHealthWidget.h"
#include "PlayerAmmoWidget.h"

void UPlayerHUDWidget::SetPlayerHealth(float Percent)
{
    if (PlayerHealth)
    {
        PlayerHealth->SetHealthPercent(Percent);
    }
}

void UPlayerHUDWidget::SetTargetHealth(float Percent)
{
    if (TargetHealth)
    {
        TargetHealth->SetHealthPercent(Percent);
    }
}

void UPlayerHUDWidget::ShowTargetHealth()
{
    if (TargetHealth)
    {
        TargetHealth->SetVisibility(ESlateVisibility::Visible);
    }
}

void UPlayerHUDWidget::SetTargetName(FText Name)
{
    if (TargetHealth)
    {
        TargetHealth->SetName(Name);
    }
}

void UPlayerHUDWidget::HideTargetHealth()
{
    if (TargetHealth)
    {
        TargetHealth->SetVisibility(ESlateVisibility::Hidden);
    }
}

void UPlayerHUDWidget::SetPlayerAmmo(int magazineAmmo, int reserveAmmo)
{
    if (PlayerAmmo)
    {
        PlayerAmmo->SetAmmoMagazine(magazineAmmo);
        PlayerAmmo->SetAmmoReserve(reserveAmmo);
	}
}