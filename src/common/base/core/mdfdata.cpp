#include "common/base/core/mdfdata.h"
#include "common/base/core/e_file.h"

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

void MdfData::Read(EFile* s)
{
    s->Read(&hierarchical, sizeof(hierarchical));
    s->Read(&intVerts, sizeof(intVerts));
    s->Read(&drawSorted, sizeof(drawSorted));
    s->Read(&weldable, sizeof(weldable));
    s->Read(&dontFrontPlaneFade, sizeof(dontFrontPlaneFade));
    s->Read(&dontInterestFade, sizeof(dontInterestFade));
    s->Read(&dontCull, sizeof(dontCull));
    s->Read(&isWall, sizeof(isWall));
    s->Read(&useLattice, sizeof(useLattice));
    s->Read(&morphTarget, sizeof(morphTarget));
    s->Read(&hasMorphTargets, sizeof(hasMorphTargets));
    s->Read(&castsShadows, sizeof(castsShadows));
    s->Read(&receivesShadows, sizeof(receivesShadows));
    s->Read(&dynamicSubdivision, sizeof(dynamicSubdivision));
}

void MdfData::Write(EFile* s) const
{
    s->Write(&hierarchical, sizeof(hierarchical));
    s->Write(&intVerts, sizeof(intVerts));
    s->Write(&drawSorted, sizeof(drawSorted));
    s->Write(&weldable, sizeof(weldable));
    s->Write(&dontFrontPlaneFade, sizeof(dontFrontPlaneFade));
    s->Write(&dontInterestFade, sizeof(dontInterestFade));
    s->Write(&dontCull, sizeof(dontCull));
    s->Write(&isWall, sizeof(isWall));
    s->Write(&useLattice, sizeof(useLattice));
    s->Write(&morphTarget, sizeof(morphTarget));
    s->Write(&hasMorphTargets, sizeof(hasMorphTargets));
    s->Write(&castsShadows, sizeof(castsShadows));
    s->Write(&receivesShadows, sizeof(receivesShadows));
    s->Write(&dynamicSubdivision, sizeof(dynamicSubdivision));
}
