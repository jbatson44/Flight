// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerAmmoWidget.h"

void UPlayerAmmoWidget::SetAmmoReserve(int ammo)
{
    if (ReserveAmmo)
    {
        ReserveAmmo->SetText(FText::AsNumber(ammo));
    }
}
void UPlayerAmmoWidget::SetAmmoMagazine(int ammo)
{
    if (MagazineAmmo)
    {
        MagazineAmmo->SetText(FText::AsNumber(ammo));
    }
}