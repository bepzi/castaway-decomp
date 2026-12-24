#include "common/engine/manager/e_shaderman.h"
#include "target/game/interactor/blueprintgrid.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/egevert.h"
#include "common/engine/resource/e_rshader.h"
#include "common/base/core/e_vec2.h"
#include "target/game/global.h"
#include "target/game/eorhouse.h"
#include "common/engine/resource/e_resource.h"
#include "target/game/simulator/objectdata/objectdataobjdefinition.h"
#include "common/engine/utility/textureutils.h"
#include "common/engine/graphics/e_texture.h"
#include "common/engine/graphics/e_texturedef.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_shader.h"
#include "common/engine/manager/e_resourceman.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/ctilept.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "common/base/core/wcharutil.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/base/e_standard_macros.h"

static const int kGridSegmentSize = 64;

enum GridColor
{
    kGridColorNone = 0,
    kGridColorRed = 1,
    kGridColorGreen = 2,
    kGridColorBlue = 3,
    kGridColorYellow = 4,
    kGridColorCyan = 5,
    kGridColorMagenta = 6
};

unsigned int InteractorModule::BluePrintGrid::m_Palette[kNumColors];
InteractorModule::GridMode InteractorModule::BluePrintGrid::m_gridMode = kGridModeNormal;
bool InteractorModule::BluePrintGrid::m_bGridModeHasChanged = true;
cXObject* InteractorModule::BluePrintGrid::m_pObjectInHand = NULL;

const unsigned char InteractorModule::BluePrintGrid::m_Colors[kNumColors][4] = {
    { 0x00, 0x00, 0x00, 0x00 }, { 0xFF, 0x00, 0x00, 0x3F }, { 0x00, 0xFF, 0x00, 0x3F }, { 0x00, 0x00, 0xFF, 0x3F },
    { 0xFF, 0xFF, 0x00, 0x3F }, { 0x00, 0xFF, 0xFF, 0x3F }, { 0xFF, 0x00, 0xFF, 0x3F }
};

InteractorModule::GridSegment::GridSegment() { m_pShader = new ERShader; }

InteractorModule::GridSegment::~GridSegment()
{
    if (m_pShader)
    {
        _shaderman.DelRef(m_pShader, EResourceManager::DISABLE_CACHING);
        m_pShader = NULL;
    }
}

InteractorModule::BluePrintGrid::BluePrintGrid()
{
    cFixedWorld* world = GetFixedWorld();
    char resourceName[24];

    m_xSize = world->GetYSize() - 1;
    m_ySize = world->GetXSize() - 1;

    m_xCount = ceilf(m_xSize / (float)kGridSegmentSize);
    m_yCount = ceilf(m_ySize / (float)kGridSegmentSize);
    m_segmentCount = m_xCount * m_yCount;
    m_gridSegments = new GridSegment[m_segmentCount];

    for (int y = 0; y < m_yCount; y++)
    {
        for (int x = 0; x < m_xCount; x++)
        {
            int segmentIndex = x + y * m_xCount;
            GridSegment* pSeg = &m_gridSegments[segmentIndex];

            Sprintf(resourceName, "*blueprintgrid_%d*", segmentIndex);
            InitializeShader(pSeg->GetERShader(), resourceName);

            pSeg->m_x0 = x * kGridSegmentSize + 1;
            pSeg->m_x1 = (pSeg->m_x0 + kGridSegmentSize - 1 < m_xSize) ? pSeg->m_x0 + kGridSegmentSize - 1 : m_xSize;
            pSeg->m_y0 = y * kGridSegmentSize + 1;
            pSeg->m_y1 = (pSeg->m_y0 + kGridSegmentSize - 1 < m_ySize) ? pSeg->m_y0 + kGridSegmentSize - 1 : m_ySize;
        }
    }

    m_bGridModeHasChanged = true;
    BuildTextures();
}

InteractorModule::BluePrintGrid::~BluePrintGrid()
{
    if (m_gridSegments)
    {
        SAFE_DELETE_ARR(m_gridSegments);
    }

    m_segmentCount = 0;
    m_xCount = 0;
    m_yCount = 0;
}

void InteractorModule::BluePrintGrid::InitializeShader(ERShader* pShader, char* resourceName)
{
    for (int i = 0; i < kNumColors; i++)
    {
        unsigned char color[4];
        color[0] = m_Colors[i][0];
        color[1] = m_Colors[i][1];
        color[2] = m_Colors[i][2];
        color[3] = (unsigned char)((float)m_Colors[i][3] / 255.0 * (float)TextureUtils::s_fullAlphaValue);
        TextureUtils::ArrayToColor32(color, &m_Palette[i]);
    }

    ETextureDef td;
    td.name = resourceName;
    td.ysize = kGridSegmentSize;
    td.xsize = kGridSegmentSize;
#if defined(EA_PLATFORM_REVOLUTION)
    td.flags |= E_TEXDEF_SWIZZLED;
#endif
    td.bitsPerImagePixel = 32;
    td.imageFormat = E_TEX_IMAGE_RGBA;
    ETexture* pTexture = _pGfx->CreateTexture(td);

    unsigned int shaderID = EResourceManager::CalcId(resourceName, true);
    pShader->CreateEShaderForTexture(pTexture);
    pShader->SetResSize(sizeof(*pShader));
    pShader->SetResId(shaderID);
    pShader->GetRTextureForRenderPass(0)->SetResId(shaderID);
    // POTENTIAL RETAIL BUG: passes the ID as the size
    pShader->GetRTextureForRenderPass(0)->SetResSize(shaderID);
    pShader->GetShader()->ClearZTest();
    _shaderman.AddResource(pShader, shaderID);
}

void InteractorModule::BluePrintGrid::BuildTextures()
{
    if (!m_pObjectInHand)
    {
        return;
    }
    if (!m_bGridModeHasChanged)
    {
        return;
    }

    m_bGridModeHasChanged = false;

    cFixedWorld* world = GetFixedWorld();
    bool isMultiTile = m_pObjectInHand->IsMultiTile();
    if (!isMultiTile)
    {
        ObjSelector* pObjSelector = m_pObjectInHand->GetSelector();
        if (pObjSelector)
        {
            ObjDefinition* pObjDefinition = pObjSelector->GetDefinition();
            if (pObjDefinition && pObjDefinition->type == kObjTypePlacement)
            {
                isMultiTile = true;
            }
        }
    }

    for (int segmentIndex = 0; segmentIndex < m_segmentCount; segmentIndex++)
    {
        GridSegment* pSeg = &m_gridSegments[segmentIndex];
        ETexture* pDest = pSeg->GetERShader()->GetShader()->GetTexture(0);
        bool bDestTextureSwizzled = TextureUtils::PrepareTextureForUpdateBegin(pDest);

        int pitchX;
        int pitchY;
        pDest->UpdateBegin(E_TEXUPDATE_READWRITE);
        unsigned int* destPixels = (unsigned int*)pDest->UpdateMipLevel(0, pitchX, pitchY);
        unsigned int destWidth = pDest->GetXSize();

        for (int tileY = pSeg->m_y0; tileY <= pSeg->m_y1; tileY++)
        {
            for (int tileX = pSeg->m_x0; tileX <= pSeg->m_x1; tileX++)
            {
                CTilePt currentTile(tileY, tileX, 0);
                unsigned char paletteIndex = kGridColorRed;
                if (isMultiTile)
                {
                    if (world->IsBuildable(currentTile))
                    {
                        paletteIndex = kGridColorNone;
                    }
                }
                else if (world->IsPlaceable(currentTile))
                {
                    paletteIndex = kGridColorNone;
                }

                destPixels[(tileY - 1) * destWidth + (tileX - 1)] = m_Palette[paletteIndex];
            }
        }

        pDest->UpdateEnd();
        TextureUtils::PostUpdateEnd(pDest, bDestTextureSwizzled);
    }
}

void InteractorModule::BluePrintGrid::Draw(ERC* rc)
{
    if (!m_pObjectInHand)
    {
        return;
    }

    BuildTextures();
    for (int segmentIndex = 0; segmentIndex < m_segmentCount; segmentIndex++)
    {
        GridSegment* pSeg = &m_gridSegments[segmentIndex];
        float l = pSeg->m_x0;
        float r = pSeg->m_x1;
        float t = pSeg->m_y0;
        float b = pSeg->m_y1;

        int lotId = _globals._pCurHouse->GetLotNum();
        float k_z = InteractorVisualizer::s_gridDrawOffset[lotId - 1];

        float w = (r - l + 1.0f) / kGridSegmentSize;
        float h = (b - t + 1.0f) / kGridSegmentSize;

        pSeg->GetERShader()->Select(rc, 0);

        EGEVert v[4];
        v[0].color[0] = 0xFF;
        v[0].color[1] = 0xFF;
        v[0].color[2] = 0xFF;
        v[0].color[3] = 0x80;
        v[0].normal[0] = 0;
        v[0].normal[1] = 0;
        v[0].normal[2] = InteractorVisualizer::kNormalOne;
        v[0].normal[3] = InteractorVisualizer::kNormalW;
        v[0].tc = EVec2(w, 0.0f);
        v[0].vModel.Set(1.0f + r, t, k_z, 1.0f);

        v[1] = v[0];
        v[1].tc = EVec2(0.0f, 0.0f);
        v[1].vModel.Set(l, t, k_z, 1.0f);

        v[2] = v[0];
        v[2].tc = EVec2(w, h);
        v[2].vModel.Set(1.0f + r, 1.0f + b, k_z, 1.0f);

        v[3] = v[0];
        v[3].tc = EVec2(0.0f, h);
        v[3].vModel.Set(l, 1.0f + b, k_z, 1.0f);

        rc->TriStrip(v, 4);
    }
}
