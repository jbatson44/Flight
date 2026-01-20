#include "PlayerHUDWidget.h"
#include "PlayerHealthWidget.h"
#include "TargetHealthWidget.h"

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

void UPlayerHUDWidget::HideTargetHealth()
{
    if (TargetHealth)
    {
        TargetHealth->SetVisibility(ESlateVisibility::Hidden);
    }
}
