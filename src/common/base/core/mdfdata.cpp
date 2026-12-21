#include "common/base/core/mdfdata.h"

MdfData::MdfData()
{
    hierarchical = false;
    intVerts = false;
    drawSorted = false;
    weldable = false;
    dontFrontPlaneFade = false;
    dontInterestFade = false;
    dontCull = false;
    isWall = false;
    useLattice = false;
    morphTarget = false;
    hasMorphTargets = false;
    castsShadows = false;
    receivesShadows = false;
    dynamicSubdivision = false;
}
