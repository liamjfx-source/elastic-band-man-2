#pragma once
class UWorld;
namespace EBMZermatt
{
    // Opt-in development terrain only. No fares, teleports or map deletion.
    bool InstallRegionPreview(UWorld& World);
    void VerifyStaticPreview(UWorld& World);
}



