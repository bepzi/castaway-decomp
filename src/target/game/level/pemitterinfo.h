#ifndef TARGET_GAME_LEVEL_PEMITTERINFO_H
#define TARGET_GAME_LEVEL_PEMITTERINFO_H

#include "target/game/level/pmatrix4.h"
#include "target/game/level/pvector4.h"

struct _ptableinfo
{
    char sName[32];
    float fProbablitity;
    char sEmitters[3][32];
};

enum PEmitterInfoFlag
{
    PEMITTERINFO_FLAG_DRAW_PREV_POS = 1 << 4,
    PEMITTERINFO_FLAG_DRAW_PPREV_POS = 1 << 5,
    PEMITTERINFO_FLAG_UNKNOWN6 = 1 << 6,
    PEMITTERINFO_FLAG_UNKNOWN7 = 1 << 7,
    PEMITTERINFO_FLAG_CELLS = 1 << 11,
    PEMITTERINFO_FLAG_ANIMATED_CELLS = 1 << 12,
    PEMITTERINFO_FLAG_UNKNOWN15 = 1 << 15,
    PEMITTERINFO_FLAG_UNKNOWN16 = 1 << 16,
    PEMITTERINFO_FLAG_UNKNOWN18 = 1 << 18,
    PEMITTERINFO_FLAG_TYPE1 = 1 << 19,
    PEMITTERINFO_FLAG_TYPE2 = 1 << 20,
    PEMITTERINFO_FLAG_MODEL = 1 << 21,
    PEMITTERINFO_FLAG_UNKNOWN23 = 1 << 23,
    PEMITTERINFO_FLAG_MODELS = 1 << 25
};

struct pemitterinfo
{
    PMatrix4 LcsWcs;
    PVector4 Turbulence;
    PVector4 IColor;
    PVector4 TColor1;
    PVector4 TColor2;
    PVector4 FColor;
    float fClrRatio;
    float fClrRatio2;
    float fLifeMin;
    float fLifeVar;
    float fVelMin;
    float fVelVar;
    float fMassVar;
    float fIScale;
    float fTScale;
    float fFScale;
    float fSclRatio;
    float fSpinVar;
    float fDrag;
    float fELife;
    float fERate;
    float fGravity;
    float fPlaneW;
    float fPlaneH;
    float fConeRad;
    char sTexName[32];
    float nMaxParticles;
    int nEVol;
    unsigned int DataSetMax;
    unsigned int nFlags;
    float fScaleMulX;
    float fScaleMulY;
    float fScaleMulZ;
    float fRot;
    float fCellU;
    float fCellV;
    float fDataSetRate;
    float fCellOrgU;
    float fCellOrgV;
    float fOOCR;
    float fOOCR2MinusCR;
    float fOOOneMinusCR2;
    float fOOSR;
    float fOOOneMinusSR;
    float fEInterval;
    PVector4 AABBMin;
    PVector4 AABBMax;
    unsigned int nTableInfo;
    _ptableinfo TableInfo[8];
};

#endif
