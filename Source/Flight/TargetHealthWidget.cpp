#include "TargetHealthWidget.h"
#include "Components/ProgressBar.h"

void UTargetHealthWidget::SetHealthPercent(float Percent)
{
    if (PB_TargetHealth)
    {
        PB_TargetHealth->SetPercent(FMath::Clamp(Percent, 0.f, 1.f));
    }
}

void UTargetHealthWidget::SetName(FText Name)
{
    if (PB_TargetName)
    {
        PB_TargetName->SetText(Name);
    }
}
