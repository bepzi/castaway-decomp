#ifndef COMMON_BASE_CORE_MDFDATA_H
#define COMMON_BASE_CORE_MDFDATA_H

struct MdfData
{
    MdfData();

    bool hierarchical;
    bool intVerts;
    bool drawSorted;
    bool weldable;
    bool dontFrontPlaneFade;
    bool dontInterestFade;
    bool dontCull;
    bool isWall;
    bool useLattice;
    bool morphTarget;
    bool hasMorphTargets;
    bool castsShadows;
    bool receivesShadows;
    bool dynamicSubdivision;
};

#endif
