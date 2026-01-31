#include "PlayerHealthWidget.h"
#include "Components/ProgressBar.h"

void UPlayerHealthWidget::SetHealthPercent(float Percent)
{
    if (PB_Health)
    {
        PB_Health->SetPercent(FMath::Clamp(Percent, 0.f, 1.f));
    }
}
