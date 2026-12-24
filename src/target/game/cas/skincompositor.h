#ifndef TARGET_GAME_CAS_SKINCOMPOSITOR_H
#define TARGET_GAME_CAS_SKINCOMPOSITOR_H

class CasSimDescription;
class ERTexture;
class ETexture;
struct TextureBlendInfo;

class SkinCompositor
{
public:
    static const unsigned char s_fullAlphaValue;

public:
    SkinCompositor();
    ~SkinCompositor();
    void Reset(unsigned short nDestSize);
    void CreateSkinQuadrantHiRes(ERTexture* pSimPartsTexture, unsigned char nQuadrant, CasSimDescription& simDesc);
    void CreateSkinQuadrantLoRes(ERTexture* pSimPartsTexture, unsigned char nQuadrant, CasSimDescription& simDesc);
    bool CreateSkinQuadrantPrecomposited(ERTexture* pSimPartsTexture, unsigned int nResID, bool bHighRes);
    void CreateSkin(ERTexture* pSimPartsTexture, unsigned char nQuadrant, CasSimDescription& simDesc, bool bInGame);
    void InitScratchpadTextures(unsigned short destSize);
    void InitSkinTexture();
    void FinalizeSkinTexture();
    void LoadAllTextureLayers(const CasSimDescription& simDesc);
    void BlendTexture(const TextureBlendInfo& textureBlendInfo);
    void GetFinalReflectionMask();

private:
    ETexture* m_pBaseTexture;
    unsigned int* m_pBaseTexturePixels;
    unsigned char* m_pReflectionMask;
    ERTexture* m_pFinalTexture;
    unsigned int m_nSkinTextureID;
    unsigned short m_destSize;
    unsigned char m_quadrant;
    bool m_isDestPalettized;
    bool m_bInGame;
};
extern unsigned short gSimPartsMapSizeMultiplier_CAS;
extern unsigned short gSimPartsMapSizeMultiplier_Game;

#endif
