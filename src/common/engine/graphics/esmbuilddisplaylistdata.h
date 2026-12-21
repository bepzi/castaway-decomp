#ifndef COMMON_ENGINE_GRAPHICS_ESMBUILDDISPLAYLISTDATA_H
#define COMMON_ENGINE_GRAPHICS_ESMBUILDDISPLAYLISTDATA_H

struct MdfData;

struct ESMBuildDisplayListData
{
    ESMBuildDisplayListData(const char* owner, const MdfData* mdf, float fMinX, float fMaxX)
    {
        pOwner = owner;
        pMdfData = mdf;
        minX = fMinX;
        maxX = fMaxX;
        blHasAlphaShader_out = false;
    }

    const char* pOwner;
    const MdfData* pMdfData;
    float minX;
    float maxX;
    bool blHasAlphaShader_out;
};

#endif
