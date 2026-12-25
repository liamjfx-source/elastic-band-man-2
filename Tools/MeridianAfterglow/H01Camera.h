#pragma once

#include "H01Night.h"
#include "Engine/Scene.h"

namespace EBMH01Night
{
    // Apply a floor only after dusk. BaseSun can be sampled while the sun
    // is already down on a cold launch, producing a noon bias at midnight.
    // Keep E1's tighter highlight protection close to the marquee district.
    inline float Outdoor(float Original, double Night, float Approach)
    {
        const float Floor = FMath::Lerp(-4.95f, -3.55f, Approach);
        return FMath::Max(Original, FMath::Lerp(-9.5f, Floor, static_cast<float>(Night)));
    }

    inline float ApproachMix(const FVector& Feet)
    {
        // Match the city's exposure before crossing the real polygon.
        return static_cast<float>(EBMDayNight::Smooth(-27800., -20800., Feet.Y));
    }

    inline void Grade(FPostProcessSettings& Settings, double Night, float Approach)
    {
        // Deep blue shadow detail and a low blue-black toe even when sky
        // radiance reaches zero. Do not tint the whites of bright signage.
        const float T = static_cast<float>(Night);
        const float Gamma = 1.f + FMath::Lerp(.16f, .28f, Approach) * T;
        Settings.bOverride_ColorGammaShadows = true;
        Settings.ColorGammaShadows = FVector4(1., 1., 1., Gamma);
        Settings.bOverride_ColorOffsetShadows = true;
        Settings.ColorOffsetShadows = FVector4(.00055 * T, .00145 * T, .0035 * T, 0.);
    }

    inline void ResetGrade(FPostProcessSettings& Settings, const FPostProcessSettings& Saved)
    {
        Settings.bOverride_ColorGammaShadows = Saved.bOverride_ColorGammaShadows;
        Settings.ColorGammaShadows = Saved.ColorGammaShadows;
        Settings.bOverride_ColorOffsetShadows = Saved.bOverride_ColorOffsetShadows;
        Settings.ColorOffsetShadows = Saved.ColorOffsetShadows;
    }
}
