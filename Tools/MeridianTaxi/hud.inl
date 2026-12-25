// Draw in the existing AEBMHUD::DrawHUD after menu and modal priority.
// Invoke once, on the unobstructed world layer. Preserve the normal HUD
// at an idle stand. The chooser and trip have exclusive world input.
if(auto* TaxiPC=GetOwningPlayerController())
{
    UEBMSkyTaxiService::Paint(*this,*TaxiPC);
    if(UEBMSkyTaxiService::Busy(*TaxiPC)) return;
}

