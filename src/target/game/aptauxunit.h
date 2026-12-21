#ifndef TARGET_GAME_APTAUXUNIT_H
#define TARGET_GAME_APTAUXUNIT_H


enum AptAuxUnitType
{
    AptAuxUnitType_None = 0,
    AptAuxUnitType_TriSolid = 1,
    AptAuxUnitType_TriLinear = 2,
    AptAuxUnitType_TriRadial = 3,
    AptAuxUnitType_TriTiled = 4,
    AptAuxUnitType_TriClipped = 5,
    AptAuxUnitType_LineSolid = 6
};

struct AptAuxPrimList
{
    int nPrims;
    float* pData;
};

struct AptAuxUnitTriSolid
{ unsigned int nColour; };

struct AptAuxUnitTriTiled
{
    unsigned int nColour;
    float afMatrix[16];
    unsigned int nBitmapCharID;
    int nTextureID;
    float afUVs[4];
};

struct AptAuxUnitLineSolid
{ unsigned int nColour; };

struct AptAuxUnit
{
    AptAuxUnitType eType;
    AptAuxPrimList prims;

    union
    {
        AptAuxUnitTriSolid triSolid;
        AptAuxUnitTriTiled triTiled;
        AptAuxUnitTriTiled triClipped;
        AptAuxUnitLineSolid lineSolid;
    };
};

#endif
