#ifndef TARGET_GAME_APTAUXGEOINFO_H
#define TARGET_GAME_APTAUXGEOINFO_H


struct AptAuxShape;
struct AptAuxTexRemap;

struct AptAuxGeoInfo
{
    char szMagic[24];
    int nShapeIDs;
    AptAuxShape* aShapes;
    int nRemappedTextures;
    AptAuxTexRemap* remappedTextures;
    void* textureAssets;
};

#endif
