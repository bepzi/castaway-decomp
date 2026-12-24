#include "target/game/cas/simimagemaker.h"
#include "common/engine/manager/e_textureman.h"
#include "common/engine/graphics/e_rendersurface.h"
#include "common/engine/graphics/e_texture.h"
#include "common/base/core/e_rtquantize.h"
#include "common/engine/utility/textureutils.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_texturedef.h"
#include "target/game/global.h"
#include "target/game/cas/casutils.h"
#include "target/game/cas/simmodel.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec2.h"

#include "target/game/simrenderer.h"
#include "target/game/assets/animations.h"
#include "target/game/assets/characters.h"
#include "common/base/e_standard_macros.h"

static const unsigned int kShadowMapImageSize = 128;
static const unsigned int kSmallImageSize = 32;
static const unsigned int kLargeImageSize = 64;

EVec4 CharacterImageMaker::kDefaultBackgroundColor(1.0f, 0.0f, 1.0f, 1.0f);
EVec3 CharacterImageMaker::kDefaultLightAmbientColor(0.1f, 0.1f, 0.1f);
EVec3 CharacterImageMaker::kDefaultDirLightColor[ELights::kMaxDirLights] = {
    EVec3(0.6f, 0.6f, 0.8f),
    EVec3(0.9f, 0.9f, 0.8f),
    EVec3(1.2f, 1.2f, 1.2f),
    EVec3(0.0f, 0.0f, 0.0f),
};
EVec3 CharacterImageMaker::kDefaultDirLightDir[ELights::kMaxDirLights] = {
    EVec3(-1.0f, -1.0f, -1.1f),
    EVec3(1.0f, -1.0f, 0.0f),
    EVec3(1.0f, 1.0f, 0.5f),
    EVec3(0.0f, 0.0f, 0.0f),
};
EVec3 CharacterImageMaker::kDefaultCameraPos(-0.23f, 1.6f, 1.62f);
EVec3 CharacterImageMaker::kDefaultCameraTarget(0.02f, 0.0f, 1.67f);
EVec3 CharacterImageMaker::kDefaultCameraUp(0.0f, 0.0f, 1.0f);
const unsigned int CharacterImageMaker::kDefaultImageWidth = 32;
const unsigned int CharacterImageMaker::kDefaultImageHeight = 32;
const unsigned int CharacterImageMaker::kDefaultImageDepth = 8;
const int CharacterImageMaker::kDefaultLightNumDir = 3;
const int CharacterImageMaker::kDefaultLightNumPoint = 0;
const unsigned char CharacterImageMaker::kClearPinkArray[4] = { 255, 0, 255 };
const unsigned char CharacterImageMaker::kCatalogBackgroundColorArray[4] = { 90, 90, 110 };
#if defined(EA_PLATFORM_PS2)
const unsigned char CharacterImageMaker::BACKGROUND_THRESHOLD_VALUE = 0xFD;
const unsigned char CharacterImageMaker::BACKGROUND_THRESHOLD_VALUE_16 = 0xF8;
#else
const unsigned char CharacterImageMaker::BACKGROUND_THRESHOLD_VALUE = 0xA2;
const unsigned char CharacterImageMaker::BACKGROUND_THRESHOLD_VALUE_16 = 200;
#endif
const unsigned char CharacterImageMaker::FURCARD_BACKGROUND_THRESHOLD_VALUE = 0x80;
const unsigned char CharacterImageMaker::ONE_MINUS_FURCARD_BACKGROUND_THRESHOLD_VALUE = 0x7F;
const unsigned int SimImageMaker::kDefaultAnimID[Character::kNumSimGenders] = { kAnimation_af_cas_idle,
                                                                                kAnimation_am_cas_idle };
const unsigned int SimImageMaker::kSkeletonID[Character::kNumSimGenders] = { kCharacter_female_adult,
                                                                             kCharacter_female_adult };
const float CharacterImageMaker::kDefaultCameraFOV = 14.0f;

CharacterImageMaker::CharacterImageMaker()
    : m_width(kDefaultImageWidth)
    , m_height(kDefaultImageHeight)
    , m_depth(kDefaultImageDepth)
    , m_bSepia(false)
    , m_bUseShadowMapAsRenderSurface(false)
    , m_nSpecies(Character::kSimFemale)
    , m_pSkinShader(NULL)
    , m_camPos(kDefaultCameraPos)
    , m_camTarget(kDefaultCameraTarget)
    , m_camUp(kDefaultCameraUp)
    , m_camFOV(kDefaultCameraFOV)
    , m_animId(SimImageMaker::kDefaultAnimID[0])
    , m_pBackgroundTexture(NULL)
    , m_pSimModel(NULL)
{
}

CharacterImageMaker::~CharacterImageMaker() {}

void CharacterImageMaker::OverrideImageSize(unsigned int width, unsigned int height, unsigned int depth)
{
    m_width = width;
    m_height = height;
    m_depth = depth;
}

void CharacterImageMaker::OverridePose(unsigned int animId) { m_animId = animId; }

void CharacterImageMaker::OverrideCamera(const EVec3& camPos, const EVec3& camTarget, const EVec3& camUp, float camFOV)
{
    m_camPos = camPos;
    m_camTarget = camTarget;
    m_camUp = camUp;
    m_camFOV = camFOV;
}

void CharacterImageMaker::OverrideBackground(unsigned int bgTexId)
{
    SAFE_DEL_REF(m_pBackgroundTexture);
    if (bgTexId)
    {
        m_pBackgroundTexture = _textureman.AddRef(bgTexId, NULL, 0);
    }
}

void CharacterImageMaker::RenderCharacter(ERC* prc)
{
    SimRenderer::Render(prc, m_pSimModel, m_ac, m_pSkinShader, m_ac.GetNodeMatrices(), m_ac.GetNodeCount(), true, true,
                        true);
}

ETexture* CharacterImageMaker::CreateImage(bool bCatalogThumbnail)
{
    if (m_bUseShadowMapAsRenderSurface)
    {
        m_width = kShadowMapImageSize;
        m_height = kShadowMapImageSize;
        m_depth = 32;
    }

    if (!m_bUseShadowMapAsRenderSurface && m_width == kSmallImageSize && m_height == kSmallImageSize)
    {
        return CreateImage32x32(bCatalogThumbnail);
    }

    ERC* prc = _pGfx->Open(RC_IMMEDIATE);
    E3DWindow window;
    InitWindow(window, prc);

    _globals.m_pWhiteShader->Select(prc, 0);
    prc->Rect(EVec2(0, 0), EVec2(1, 1), EVec2(0, 1), EVec2(1, 0), kDefaultBackgroundColor, 0.0f);
#if defined(EA_PLATFORM_REVOLUTION)
    prc->Rect(EVec2(1.01f, 1.01f), EVec2(-0.01f, -0.01f), EVec2(0, 1), EVec2(1, 0), kDefaultBackgroundColor, 0.0f);
#endif

    prc->Lights(&m_lights);
    PoseCharacter(prc);
    RenderCharacter(prc);
    _pGfx->Flush();

    ETextureDef td;
    td.name = "*SimImageMaker_temp*";
    td.xsize = m_width;
    td.ysize = m_height;
    td.bitsPerImagePixel = (m_depth == 16) ? 16 : 32;
    td.imageFormat = E_TEX_IMAGE_RGBA;
    td.paletteFormat = E_TEX_PALETTE_NONE;
    td.paletteSize = 0;
#if defined(EA_PLATFORM_REVOLUTION)
    td.flags |= E_TEXDEF_SWIZZLED;
    if (m_depth == 16)
    {
        td.imageFormat = E_TEX_NGC_RGB5A3;
    }
#endif

    ETexture* pOriginalTexture = _pGfx->CreateTexture(td);
    ERenderSurface* pRenderSurface = window.m_pRenderSurface;
#if defined(EA_PLATFORM_REVOLUTION)
    prc->RenderSurface(NULL, EWindow::kDefaultRenderSurface);
#endif
    pRenderSurface->CopyToTexture(pOriginalTexture);
    prc->RenderSurface(NULL, EWindow::kDefaultRenderSurface);
    window.SetRenderSurface(NULL, EWindow::kDefaultRenderSurface);
    window.Select(prc);

    if (!m_bUseShadowMapAsRenderSurface)
    {
        _pGfx->Destroy(pRenderSurface);
    }

    _pGfx->Close(prc);
    TextureUtils::VerticalFlip(pOriginalTexture);
    if (m_bSepia)
    {
        TextureUtils::MakeTextureSepiaTone(pOriginalTexture);
    }

    ETexture* pFinalTexture = CopyToFinalImage(pOriginalTexture, bCatalogThumbnail);
    GFX_SAFE_DESTROY(pOriginalTexture);
    return pFinalTexture;
}

void CharacterImageMaker::InitWindow(E3DWindow& window, ERC* prc)
{
    ERenderSurface* pRenderSurface = NULL;
    if (m_bUseShadowMapAsRenderSurface)
    {
        pRenderSurface = _pGfx->GetShadowMapRenderSurface();
    }

    if (!pRenderSurface)
    {
        if (m_bUseShadowMapAsRenderSurface)
        {
            m_bUseShadowMapAsRenderSurface = false;
        }

        ERenderSurfaceDef rsd;
        rsd.bgColor = EVec3(0.0f);
        rsd.xsize = m_width;
        rsd.ysize = m_height;
        rsd.format = (m_depth == 16) ? E_RSD_FORMAT_16BIT : E_RSD_FORMAT_32BIT;
        rsd.zformat = 0;

        _pGfx->Flush();
        _pGfx->DiscardAllVram();
        pRenderSurface = _pGfx->CreateRenderSurface(rsd);
    }

    window.SetProjection(m_camFOV, 1.0f, 0.05f, 5.0f);
    window.SetRenderSurface(pRenderSurface, EWindow::kDefaultRenderSurface);
    window.SetLookAt(m_camPos, m_camTarget, m_camUp);
    window.Select(prc);
}

static const unsigned char kClearPinkMaxGreen = 2;
static const unsigned char kClearPinkMaxGreen16 = 8;
static const unsigned int kFinalPaletteSize = 256;
static const unsigned int kQuantizerMaxMemory = 31 * 1024;

ETexture* CharacterImageMaker::CopyToFinalImage(ETexture* pOriginalTexture, bool bCatalogThumbnail)
{
    int pitchX;
    int pitchY;
    unsigned int nBackgroundDepth = 0;
    if (m_pBackgroundTexture && (m_pBackgroundTexture->m_pTexture->GetXSize() != m_width ||
                                 m_pBackgroundTexture->m_pTexture->GetYSize() != m_height))
    {
        SAFE_DEL_REF(m_pBackgroundTexture);
    }

    ETextureDef td;
    td.xsize = m_width;
    td.ysize = m_height;
    td.bitsPerImagePixel = m_depth;
    td.paletteSize = kFinalPaletteSize;
    td.name = "*SimImageMaker_final*";

    if (m_depth == 8)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        td.imageFormat = E_TEX_NGC_C8_32;
        td.flags |= E_TEXDEF_SWIZZLED;
#else
        td.imageFormat = E_TEX_IMAGE_PAL;
#endif
        td.flags &= ~E_TEXDEF_TILE_MASK;
        td.paletteFormat = E_TEX_PALETTE_RGBA;
        td.bitsPerPaletteEntry = 32;
    }
    else
    {
        td.imageFormat = E_TEX_IMAGE_RGBA;
#if defined(EA_PLATFORM_REVOLUTION)
        if (td.bitsPerImagePixel == 16)
        {
            td.imageFormat = E_TEX_NGC_RGB5A3;
        }
#endif
        td.flags &= ~E_TEXDEF_TILE_MASK;
        td.paletteFormat = E_TEX_PALETTE_NONE;
        td.bitsPerPaletteEntry = 0;
    }

    ETexture* pFinalTexture = _pGfx->CreateTexture(td);
    if (!pFinalTexture)
    {
        return NULL;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    pOriginalTexture->ClearSwizzleFlag();
    pFinalTexture->ClearSwizzleFlag();
#endif
    pOriginalTexture->UpdateBegin(E_TEXUPDATE_READONLY);
    pFinalTexture->UpdateBegin(E_TEXUPDATE_DISCARD);

    bool bBackgroundTextureSwizzled = false;
    if (m_pBackgroundTexture)
    {
        nBackgroundDepth = m_pBackgroundTexture->m_pTexture->GetBitsPerImagePixel();
        bBackgroundTextureSwizzled = TextureUtils::PrepareTextureForUpdateBegin(m_pBackgroundTexture->m_pTexture);
        m_pBackgroundTexture->m_pTexture->UpdateBegin(E_TEXUPDATE_READONLY);
    }

    unsigned int numPixels = m_width * m_height;
    unsigned int i;
    unsigned char colorArray[4];
    void* pBackgroundPixels = NULL;
    unsigned int* pBackgroundPalette = NULL;

    if (m_pBackgroundTexture)
    {
        pBackgroundPixels = m_pBackgroundTexture->m_pTexture->UpdateMipLevel(0, pitchX, pitchY);
        if (nBackgroundDepth == 8)
        {
            pBackgroundPalette = (unsigned int*)m_pBackgroundTexture->m_pTexture->UpdatePalette();
        }
    }

    if (m_depth == 32)
    {
        unsigned int* pOriginalPixels = (unsigned int*)pOriginalTexture->UpdateMipLevel(0, pitchX, pitchY);
        unsigned int* pFinalPixels = (unsigned int*)pFinalTexture->UpdateMipLevel(0, pitchX, pitchY);

        for (i = 0; i < numPixels; i++)
        {
            TextureUtils::ColorToArray32(pOriginalPixels[i], colorArray);
            bool bClearPink = colorArray[0] >= BACKGROUND_THRESHOLD_VALUE && colorArray[1] <= kClearPinkMaxGreen &&
                              colorArray[2] >= BACKGROUND_THRESHOLD_VALUE;
            bool bBackground = colorArray[0] >= FURCARD_BACKGROUND_THRESHOLD_VALUE &&
                               colorArray[1] <= ONE_MINUS_FURCARD_BACKGROUND_THRESHOLD_VALUE &&
                               colorArray[2] >= FURCARD_BACKGROUND_THRESHOLD_VALUE &&
                               colorArray[3] < FURCARD_BACKGROUND_THRESHOLD_VALUE;

            if (bClearPink || bBackground)
            {
                if (pBackgroundPixels)
                {
                    switch (nBackgroundDepth)
                    {
                        case 8:
                            pFinalPixels[i] = pBackgroundPalette[((unsigned char*)pBackgroundPixels)[i]];
                            break;
                        case 32:
                            pFinalPixels[i] = ((unsigned int*)pBackgroundPixels)[i];
                            break;
                        default:
                            pFinalPixels[i] = 0;
                            break;
                    }
                }
                else if (bCatalogThumbnail)
                {
                    TextureUtils::ArrayToColor32(kCatalogBackgroundColorArray, &pFinalPixels[i]);
                }
                else
                {
                    pFinalPixels[i] = 0;
                }
            }
            else
            {
                colorArray[3] = TextureUtils::s_fullAlphaValue;
                TextureUtils::ArrayToColor32(colorArray, &pFinalPixels[i]);
            }
        }
    }
    else if (m_depth == 16)
    {
        unsigned short* pOriginalPixels = (unsigned short*)pOriginalTexture->UpdateMipLevel(0, pitchX, pitchY);
        unsigned short* pFinalPixels = (unsigned short*)pFinalTexture->UpdateMipLevel(0, pitchX, pitchY);
        unsigned short nColor;

        for (i = 0; i < numPixels; i++)
        {
            unsigned char red = colorArray[0] = PIXEL_RED_1555(pOriginalPixels[i]);
            unsigned char green = colorArray[1] = PIXEL_GREEN_1555(pOriginalPixels[i]);
            unsigned char blue = colorArray[2] = PIXEL_BLUE_1555(pOriginalPixels[i]);
            colorArray[3] = TextureUtils::s_fullAlphaValue;

            if (red >= BACKGROUND_THRESHOLD_VALUE_16 && green <= kClearPinkMaxGreen16 &&
                blue >= BACKGROUND_THRESHOLD_VALUE_16)
            {
                if (pBackgroundPixels)
                {
                    switch (nBackgroundDepth)
                    {
                        case 8:
                            TextureUtils::ColorToArray32(pBackgroundPalette[((unsigned char*)pBackgroundPixels)[i]],
                                                         colorArray);
                            TextureUtils::ArrayToColor16(colorArray, &nColor);
                            pFinalPixels[i] = nColor;
                            break;
                        case 32:
                            TextureUtils::ColorToArray32(((unsigned int*)pBackgroundPixels)[i], colorArray);
                            TextureUtils::ArrayToColor16(colorArray, &nColor);
                            pFinalPixels[i] = nColor;
                            break;
                        default:
                            pFinalPixels[i] = 0;
                            break;
                    }
                }
                else
                {
                    pFinalPixels[i] = 0;
                }
            }
            else
            {
                pFinalPixels[i] = pOriginalPixels[i];
            }
        }
    }
    else if (m_depth == 8)
    {
        ERTQuantize* pQuantize = new ERTQuantize;
        if (!pQuantize->Init(kFinalPaletteSize - 1, kQuantizerMaxMemory, NULL, NULL, true))
        {
            if (m_pBackgroundTexture)
            {
                m_pBackgroundTexture->m_pTexture->UpdateEnd();
                TextureUtils::PostUpdateEnd(m_pBackgroundTexture->m_pTexture, bBackgroundTextureSwizzled);
            }

            delete pQuantize;
            return NULL; // POTENTIAL RETAIL BUG: leaks pFinalTexture
        }

        unsigned int* pOriginalPixels = (unsigned int*)pOriginalTexture->UpdateMipLevel(0, pitchX, pitchY);
#if defined(EA_PLATFORM_REVOLUTION)
        unsigned int* pFinalPalette = (unsigned int*)pFinalTexture->UpdatePaletteDeswizzled();
#else
        unsigned int* pFinalPalette = (unsigned int*)pFinalTexture->UpdatePalette();
#endif
        unsigned char* pFinalPixels = (unsigned char*)pFinalTexture->UpdateMipLevel(0, pitchX, pitchY);

        for (i = 0; i < numPixels; i++)
        {
            TextureUtils::ColorToArray32(pOriginalPixels[i], colorArray);
            pQuantize->AddPixel(colorArray);
        }

        pQuantize->Compute();
        unsigned int paletteSize = pQuantize->GetFullPaletteSize();
        unsigned int color;
        for (i = 0; i < paletteSize; i++)
        {
            pQuantize->GetPaletteEntry(i, colorArray);
            colorArray[3] = TextureUtils::s_fullAlphaValue;
            TextureUtils::ArrayToColor32(colorArray, &color);
            pFinalPalette[i] = color;
        }

        unsigned int backgroundEntry = paletteSize++;
        pFinalPalette[backgroundEntry] = 0;

        unsigned int offset;
        for (unsigned int y = 0; y < m_height; y++)
        {
            for (unsigned int x = 0; x < m_width; x++)
            {
                offset = x + y * m_width;
                TextureUtils::ColorToArray32(pOriginalPixels[offset], colorArray);
#if defined(EA_PLATFORM_REVOLUTION)
                if (x == m_width - 1 || y == 0)
                {
                    colorArray[0] = 0xFF;
                    colorArray[1] = 0;
                    colorArray[2] = 0xFF;
                }
#endif

                if (colorArray[0] >= BACKGROUND_THRESHOLD_VALUE && colorArray[1] <= kClearPinkMaxGreen &&
                    colorArray[2] >= BACKGROUND_THRESHOLD_VALUE)
                {
                    pFinalPixels[offset] = backgroundEntry;
                }
                else
                {
                    pFinalPixels[offset] = pQuantize->GetClosestColor(colorArray);
                }
            }
        }

        SAFE_DELETE(pQuantize);
    }

    pOriginalTexture->UpdateEnd();
    pFinalTexture->UpdateEnd();
#if defined(EA_PLATFORM_REVOLUTION)
    pOriginalTexture->SetSwizzleFlag();
    pFinalTexture->SetSwizzleFlag();
#endif

    if (m_pBackgroundTexture)
    {
        m_pBackgroundTexture->m_pTexture->UpdateEnd();
        TextureUtils::PostUpdateEnd(m_pBackgroundTexture->m_pTexture, bBackgroundTextureSwizzled);
    }

    return pFinalTexture;
}

static const unsigned char kAlphaThreshold = 32;

ETexture* CharacterImageMaker::CreateImage32x32(bool bCatalogThumbnail)
{
    int originalDepth = m_depth;

    OverrideImageSize(kLargeImageSize, kLargeImageSize, 32);
    ETexture* pLargeTexture = CreateImage(bCatalogThumbnail);
    if (!pLargeTexture)
    {
        return NULL;
    }

    ETextureDef td(pLargeTexture->m_textureDef);
    td.ysize = kSmallImageSize;
    td.xsize = kSmallImageSize;
    ETexture* pSmallTexture = _pGfx->CreateTexture(td);
    if (!pSmallTexture)
    {
        GFX_SAFE_DESTROY(pLargeTexture);
        return NULL;
    }

    unsigned int clearPink;
    TextureUtils::ArrayToColor32(kClearPinkArray, &clearPink);
    TextureUtils::CopyTexture32To32Half(pLargeTexture, pSmallTexture, kAlphaThreshold, clearPink);
    GFX_SAFE_DESTROY(pLargeTexture);

    OverrideImageSize(kSmallImageSize, kSmallImageSize, originalDepth);
    ETexture* pFinalTexture = CopyToFinalImage(pSmallTexture, bCatalogThumbnail);
    GFX_SAFE_DESTROY(pSmallTexture);
    return pFinalTexture;
}

SimImageMaker::SimImageMaker(SimModelTSC6* pSimModel)
{
    Init();
    m_pSimModel = pSimModel;
}

SimImageMaker::~SimImageMaker() { Shutdown(); }

bool SimImageMaker::Init()
{
    SetToDefaultValues();
    return true;
}

void SimImageMaker::Shutdown()
{
    SAFE_DEL_REF(m_pBackgroundTexture);
    memset(m_pModels, 0, sizeof(m_pModels));
}

void SimImageMaker::Reset()
{
    Shutdown();
    Init();
    SetToDefaultValues();
}

void SimImageMaker::SetToDefaultValues()
{
    SetSpecies(Character::kSimFemale);
    SetSkinShader(NULL);
    m_width = kDefaultImageWidth;
    m_height = kDefaultImageHeight;
    m_depth = kDefaultImageDepth;
    m_bSepia = false;
    SAFE_DELETE(m_pSimModel);
    memset(m_pModels, 0, sizeof(m_pModels));
    m_animId = kDefaultAnimID[SimModelTSC6::ConvertSpeciesToGenderIndex(m_nSpecies)];

    m_camPos = kDefaultCameraPos;
    m_camTarget = kDefaultCameraTarget;
    m_camUp = kDefaultCameraUp;
    m_camFOV = kDefaultCameraFOV;

    m_lights.amb.vColor = kDefaultLightAmbientColor;
    m_lights.numPoint = kDefaultLightNumPoint;
    m_lights.numDir = kDefaultLightNumDir;
    for (int i = 0; i < kDefaultLightNumDir; i++)
    {
        m_lights.dir[i].vColor = kDefaultDirLightColor[i];
        m_lights.dir[i].vDir = kDefaultDirLightDir[i];
        m_lights.dir[i].vDir.Normalize();
    }
}

void SimImageMaker::SetModel(Character::eBodyPart bodyPart, const EIStaticModel* pModel)
{
    unsigned int bodyPartIndex = CasUtils::GetBodyPartIndex(bodyPart);
    m_pModels[bodyPartIndex] = (EIStaticModel*)pModel;
}

void SimImageMaker::SetImageModels(Sim::eImageModelSetType imageModelSetType)
{
    if (!m_pSimModel)
    {
        return;
    }

    Character::eBodyPart bodyParts[Character::kSIM_NUM_BODY_PARTS_TSC6];
    memset(bodyParts, 0, sizeof(bodyParts));
    unsigned int numParts = 0;
    m_pSimModel->GetImageModels(imageModelSetType, bodyParts, Character::kSIM_NUM_BODY_PARTS_TSC6, numParts);
    for (unsigned int i = 0; i < numParts; i++)
    {
        SetModel(bodyParts[i], m_pSimModel->GetModelPart(bodyParts[i]));
    }
}

void SimImageMaker::SetPortraitModels() {}

void SimImageMaker::PoseCharacter(ERC* prc)
{
    EMat4 mSimOrient;
    unsigned int skeletonIndex = SimModelTSC6::ConvertSpeciesToGenderIndex(m_nSpecies);
    m_ac.Init(kSkeletonID[skeletonIndex], E_AC_SINGLE_ANIM_TYPE, 0);
    m_ac.SetTrackAnim(E_AC_IDLE_TRACK, m_animId, E_AC_BLEND_DEFAULT, -1.0f, NULL);
    m_ac.SetModelScaler(kModelFixedToFloat);

    EAnimController::CalcOrientMatrix(EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(1.0f, 1.0f, 1.0f),
                                      mSimOrient);
    m_ac.ClearLastComputeFrame();
    m_ac.Compute(mSimOrient);
    m_ac.ClearLastComputeFrame();

    unsigned int numNodes = m_ac.GetNodeCount();
    EMat4* nodes = m_ac.GetNodeMatrices();
    prc->ModelMatrixList(nodes, numNodes);
}

void SimImageMaker::SetSpecies(Character::eSpecies species)
{
    m_nSpecies = species;
    m_animId = kDefaultAnimID[SimModelTSC6::ConvertSpeciesToGenderIndex(species)];
}

void SimImageMaker::RenderCharacter(ERC* prc)
{
    SimRenderer::Render(prc, m_pSimModel, (const EIStaticModel**)m_pModels, m_ac, m_pSkinShader, m_ac.GetNodeMatrices(),
                        m_ac.GetNodeCount());
}
