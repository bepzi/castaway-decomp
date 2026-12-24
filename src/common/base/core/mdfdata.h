#ifndef COMMON_BASE_CORE_MDFDATA_H
#define COMMON_BASE_CORE_MDFDATA_H

class EFile;

struct MdfData
{
    MdfData();
    void Read(EFile* s);
    void Write(EFile* s) const;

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
