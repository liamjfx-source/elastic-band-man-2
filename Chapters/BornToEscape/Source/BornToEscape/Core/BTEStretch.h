#pragma once
// Unchanged, pinned EB2 stretch range, gesture, arc selection and gravity.
#if __has_include("Borrowed/EBMStretchTargetRules.h")
#include "Borrowed/EBMStretchTargetRules.h"
#else
#include "../../../../../Source/ElasticBandManV2/StretchTargeting/EBMStretchTargetRules.h"
#endif
#include "BTEVector.h"
namespace bte {
namespace stretch=EBMStretchTarget;
inline stretch::Point cm(V v){return {100.*v.x,100.*v.y,100.*v.z};}
inline V metres(stretch::Point v){return {v.x*.01,v.y*.01,v.z*.01};}
}
