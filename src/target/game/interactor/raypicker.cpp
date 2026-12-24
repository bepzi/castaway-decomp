#include "target/game/interactor/raypicker.h"
#include "common/base/core/e_debug.h"
#include "target/game/iobject.h"
#include "common/engine/graphics/e_material.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_texture.h"
#include "common/engine/graphics/e_window.h"
#include "common/engine/graphics/e_rendersurface.h"
#include "common/engine/utility/textureutils.h"
#include "common/base/core/e_bound3.h"
#include "common/engine/graphics/e_rc.h"
#include "target/game/global.h"
#include "target/game/camera.h"
#include "target/game/eorhouse.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/eroom.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/base/core/e_vec2.h"
#include "target/game/simrenderer.h"
#include "target/game/esim.h"
#include "common/base/core/e_string.h"
#include "common/engine/utility/tgawriter.h"
#include <float.h>
#include <stdio.h>
#if defined(EA_PLATFORM_PS2)
#include <sifdev.h>
#include <sifrpc.h>
#endif

static const int kPickImageWidth = 128;
static const int kPickImageHeight = 64;
static const int kPickImageBitDepth = 32;
static const int kPickSamplingRadius = 5;
static const float kFloorHitPortion = 0.5f;
static const int kNumColorLevels = 10;
static const float kColorLevelStep = 0.1f;
static const float kColorLevelBias = 0.001f;
static const int kMaxDumpPathLength = 32;

#if defined(EA_PLATFORM_PS2)
static const int kPickColorStep = 1;
static const int kPickColorOffset = 0;
static const float kPickColorMax = 128.0f;
static const float kPickColorBias = 1.0f / kPickColorMax;
#elif defined(EA_PLATFORM_REVOLUTION)
static const int kPickColorStep = 8;
static const int kPickColorOffset = 2;
static const float kPickColorMax = 255.0f;
static const float kPickColorBias = 0.0f;
#else
static const int kPickColorStep = 1;
static const int kPickColorOffset = 0;
static const float kPickColorMax = 255.0f;
static const float kPickColorBias = 0.0f;
#endif

RayPicker::RayPicker()
{
    m_ScreenWidth = SCREEN_WIDTH;
    m_ScreenHeight = SCREEN_HEIGHT;
    m_FinalRenderTargetWidth = kPickImageWidth;
    m_FinalRenderTargetHeight = kPickImageHeight;
    m_RenderTargetBitDepth = kPickImageBitDepth;
    m_RenderTargetTexture = NULL;
    m_bUseMultisampling = false;
    m_SamplingValue = kPickSamplingRadius;
}

RayPicker::~RayPicker() {}

void RayPicker::GetColorFromFrameBuffer(ETexture* tex, int x, int y, unsigned char* final_colors)
{
    unsigned char colorArray[4] = { 0 };
    int pitchX = 0;
    int pitchY = 0;
    void* tex_data = tex->UpdateMipLevel(0, pitchX, pitchY);
    TextureUtils::ColorToArray32(((const unsigned int*)tex_data)[x + (pitchX / 4) * y], colorArray);
    final_colors[0] = colorArray[0];
    final_colors[1] = colorArray[1];
    final_colors[2] = colorArray[2];
    final_colors[3] = colorArray[3];
}

void RayPicker::InitWindow(E3DWindow& window, ERC* prc)
{
    ERenderSurfaceDef rsd;
    rsd.bgColor = EVec3(0.0f);
    rsd.xsize = m_FinalRenderTargetWidth;
    rsd.ysize = m_FinalRenderTargetHeight;
    rsd.format = m_RenderTargetBitDepth != 16 ? E_RSD_FORMAT_32BIT : E_RSD_FORMAT_16BIT;
    rsd.zformat = 0;

    _pGfx->Flush();
    _pGfx->DiscardAllVram();

    ERenderSurface* pRenderSurface = _pGfx->CreateRenderSurface(rsd);
    window.SetRenderSurface(pRenderSurface, EWindow::kDefaultRenderSurface);
    window.Select(prc);
}

eastl::vector<ISimInstance*, eastl::allocator>& RayPicker::CreateImage(
    const eastl::vector<ISimInstance*, eastl::allocator>& hit_objects_vector,
    int screen_x,
    int screen_y,
    const eastl::vector<EInstance*, eastl::allocator>&,
    eastl::vector<ISimInstance*, eastl::allocator>& final_hit_list,
    bool& out_hitFloor,
    bool&)
{
    E3DWindow* win = _globals.GetWin();
    if (!win)
    {
        return final_hit_list;
    }

    ERC* prc = _pGfx->Open(RC_IMMEDIATE);
    win->Select(prc);
    InitWindow(*win, prc);
    EShader::DirtyShader();
    _globals.m_pWhiteShader->Select(prc, 0);

    EMaterial defMat;
    prc->Material(&defMat);

    EVec4 bckgnd_color(0.0f, 0.0f, 0.0f, 1.0f);
    prc->Rect(EVec2(0, 0), EVec2(1, 1), EVec2(0, 1), EVec2(1, 0), bckgnd_color, 0.0f);
#if defined(EA_PLATFORM_REVOLUTION)
    prc->Rect(EVec2(1, 1), EVec2(0, 0), EVec2(0, 1), EVec2(1, 0), bckgnd_color, 0.0f);
#endif

    int sz = hit_objects_vector.size();
    prc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    prc->ZTest(true, E_ZTEST_LESS, 0, 0);

    ELights lightList;
    lightList.numDir = 0;
    lightList.numPoint = 0;
    prc->EnableGeometryModes(E_GEOMETRY_LIGHTING);
    prc->Lights(&lightList);

    prc->DisableRasterModes(E_RASTER_ALPHABLEND, 0);
#if defined(EA_PLATFORM_REVOLUTION)
    prc->DisableRasterModes(E_RASTER_DITHER, 0);
#else
    prc->DisableRasterModes(E_RASTER_TEXTURE, 0);
    prc->DisableRasterModes(E_RASTER_ANTIALIAS, 0);
#endif
    prc->Stencil(E_STENCILWRITE_COLOR_ALPHA, E_STENCILTEST_NONE, 1);

    int i;
    unsigned char color_table[kNumColorLevels] = { 25, 51, 76, 102, 127, 153, 178, 204, 229, 255 };

    for (i = 0; i < sz; i++)
    {
        ISimInstance* next_obj = hit_objects_vector[i];
        ERModel* current_model = next_obj->GetModel();
        bool current_is_person = false;
        bool is_person = next_obj->GetXOb()->IsPerson();
        if (is_person && !next_obj->GetXOb()->GetPerson()->GetServiceNPC())
        {
            current_is_person = true;
        }

        if (!current_model && !current_is_person)
        {
            continue;
        }

        EAnimController* pAC = next_obj->GetAnimController();
        int nNodes = 0;
        EMat4* pmNodes = NULL;
        bool has_animation = ((ISimsObjectModel*)next_obj)->GetNumAnimationTracks() != 0;
        if (pAC)
        {
            nNodes = pAC->GetNodeCount();
            pmNodes = pAC->GetNodeMatrices();
        }

        if (!current_is_person)
        {
            if (current_model->AreMatsInDLs() && current_model)
            {
                prc->ModelMatrixList(pmNodes, nNodes);
            }
            else if (pAC && nNodes > 0 && pmNodes && has_animation)
            {
                prc->ModelMatrices(pmNodes, nNodes);
            }
            else
            {
                EMat4 mOrient;
                if (pAC && pmNodes && has_animation)
                {
                    mOrient = *pmNodes;
                }
                else
                {
                    mOrient = next_obj->GetAdjDrawMatrix();
                }

                float height = ((ISimsObjectModel*)next_obj)->GetHeightOffset();
                mOrient.d[3][2] += height;
                prc->ModelMatrix(&mOrient);
            }
        }

        lightList.amb.vColor =
            EVec3((i % kNumColorLevels + 1) * kColorLevelStep + kColorLevelBias,
                  ((i / kNumColorLevels) % kNumColorLevels + 1) * kColorLevelStep + kColorLevelBias, 0.0f);
        prc->EnableGeometryModes(E_GEOMETRY_LIGHTING);
        prc->Lights(&lightList);

        if (current_is_person)
        {
            SimRenderer::RenderNoShader(prc, ((ESim*)next_obj)->GetSimModel(), *pAC, NULL, pmNodes, nNodes, false);
        }
        else if (current_model)
        {
            current_model->DrawGeometry(prc);
        }
    }

    _pGfx->Flush();
    ETextureDef td;
    td.name = "*Picker_Image*";
    td.xsize = kPickImageWidth;
    td.ysize = kPickImageHeight;
    td.bitsPerImagePixel = kPickImageBitDepth;
    td.imageFormat = E_TEX_IMAGE_RGBA;
    td.paletteFormat = E_TEX_PALETTE_NONE;
    td.paletteSize = 0;
#if defined(EA_PLATFORM_REVOLUTION)
    td.flags |= E_TEXDEF_SWIZZLED;
    if (m_RenderTargetBitDepth == 16)
    {
        td.imageFormat = E_TEX_NGC_RGB5A3;
    }
#endif

    ETexture* m_RenderTargetTexture = _pGfx->CreateTexture(td);
    ERenderSurface* pRenderSurface = win->m_pRenderSurface;
#if defined(EA_PLATFORM_REVOLUTION)
    prc->RenderSurface(NULL, EWindow::kDefaultRenderSurface);
#endif

    pRenderSurface->CopyToTexture(m_RenderTargetTexture);
    // POTENTIAL RETAIL BUG: null check after use
    if (!m_RenderTargetTexture)
    {
        return final_hit_list;
    }

    bool bSrcTextureSwizzled = TextureUtils::PrepareTextureForUpdateBegin(m_RenderTargetTexture);
    m_RenderTargetTexture->UpdateBegin(E_TEXUPDATE_READONLY);

#if defined(EA_PLATFORM_PS2)
    static int s_imageCount = 0;
    static const char* s_szFileFormat = "host0:c:\\rendertarget%d.tga";
    char fileName[kMaxDumpPathLength];
    Sprintf(fileName, s_szFileFormat, s_imageCount++);
    printf("Writing tga to file %s\n", fileName);

    int file = sceOpen(fileName, SCE_WRONLY | SCE_CREAT | SCE_TRUNC);
    if (file < 0)
    {
        printf("opening %s failed\n", fileName);
    }
    else
    {
        unsigned char header[TGA_INFO::kHeaderSize] = { 0 };
        header[2] = TGA_INFO::kImageTypeTrueColor;
        header[12] = td.xsize & 0xFF;
        header[13] = td.xsize >> 8;
        header[14] = td.ysize & 0xFF;
        header[15] = td.ysize >> 8;
        header[16] = td.bitsPerImagePixel;
        if (sceWrite(file, header, sizeof(header)) != sizeof(header))
        {
            printf("writing tga header failed\n");
        }

        int pitchX = 0;
        int pitchY = 0;
        void* pixels = m_RenderTargetTexture->UpdateMipLevel(0, pitchX, pitchY);
        int imageSize = pitchX * td.ysize;
        if (sceWrite(file, pixels, imageSize) != imageSize)
        {
            printf("writing tga image failed\n");
        }

        sceClose(file);
        printf("tga written: %s\n", fileName);
    }
#elif defined(EA_PLATFORM_REVOLUTION)
    TGAWriter writer;
    writer.Write("c:\\test.tga", m_RenderTargetTexture, false, false, NULL, false);
#endif

    int buffer_x = m_FinalRenderTargetWidth * (screen_x / m_ScreenWidth);
    int buffer_y = m_FinalRenderTargetHeight * (screen_y / m_ScreenHeight);

    unsigned char colorArray[4];
    GetColorFromFrameBuffer(m_RenderTargetTexture, buffer_x, buffer_y, colorArray);

    if (!colorArray[0] && !colorArray[1])
    {
        out_hitFloor = true;
    }

    int index = -1;
    for (i = 0; i < sz; i++)
    {
        if (color_table[i % kNumColorLevels] == colorArray[0] &&
            color_table[(i / kNumColorLevels) % kNumColorLevels] == colorArray[1])
        {
            index = i;
            break;
        }
    }

    if (index != -1)
    {
        final_hit_list.push_back(hit_objects_vector[index]);
    }

    m_RenderTargetTexture->UpdateEnd();
    TextureUtils::PostUpdateEnd(m_RenderTargetTexture, bSrcTextureSwizzled);
    GFX_SAFE_DESTROY(m_RenderTargetTexture);

    prc->RenderSurface(NULL, EWindow::kDefaultRenderSurface);
    win->SetRenderSurface(NULL, EWindow::kDefaultRenderSurface);
#if defined(EA_PLATFORM_REVOLUTION)
    prc->EnableRasterModes(E_RASTER_DITHER, 0);
#endif
    win->Select(prc);

    _pGfx->Destroy(pRenderSurface);
#if defined(EA_PLATFORM_REVOLUTION)
    prc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
#endif
    _pGfx->Close(prc);

    return final_hit_list;
}

EInstance* RayPicker::FindClosestArchitectureHit(ESimsCam* pCamera,
                                                 unsigned int screen_x,
                                                 unsigned int screen_y,
                                                 float& dist,
                                                 eastl::vector<EInstance*, eastl::allocator>& vNearestWalls,
                                                 bool increase_bbox)
{
    EVec2 current_screen_pos(screen_x / m_ScreenWidth, screen_y / m_ScreenHeight);
    EVec3 ray_dir;
    _globals.TransformToWorld(current_screen_pos, ray_dir);

    E3DWindow* win = _globals.GetWin();
    if (!win)
    {
        return NULL;
    }

    EVec3 cam_pos(win->m_lookPos);
    ERLevel* level = _globals._pCurHouse->GetRLevel();
    int num_instances = level->GetNumInstances();

    EInstance* closest_instance = NULL;
    float nearest_distance = FLT_MAX;
    for (int i = 0; i < num_instances; i++)
    {
        EInstance* instance = level->GetInstance(i);
        if (!instance->IsWall() || instance->IsShadow())
        {
            continue;
        }

        EBound3 mBound(instance->GetBounds());
        float hit_dist = FLT_MAX;
        EVec3 hit_pos;

        EVec3 bbox_max(mBound.vMax);
        EVec3 bbox_min(mBound.vMin);
        if (m_bUseMultisampling && increase_bbox)
        {
            float delta_x = bbox_max.x - bbox_min.x;
            float delta_y = bbox_max.y - bbox_min.y;
            if (delta_x == 1.0f)
            {
                bbox_max.x += 1.0f;
                bbox_min.x -= 1.0f;
            }
            else if (delta_y == 1.0f)
            {
                bbox_max.y += 1.0f;
                bbox_min.y -= 1.0f;
            }
        }

        EBound3 new_bound(bbox_min, bbox_max);
        bool obj_hit = IntersectRayAABB(cam_pos, ray_dir, new_bound, hit_dist, hit_pos);
        E_ASSERT(hit_dist >= 0.0f);
        float near_plane = pCamera->GetNearPlane();

        if (m_bUseMultisampling && obj_hit && hit_dist != 0.0f && hit_dist > near_plane && !instance->IsHidden())
        {
            bool is_wall_down = ((EIWallPart*)instance)->IsDown();
            if (!is_wall_down)
            {
                vNearestWalls.push_back(instance);
            }
        }

        if (obj_hit && hit_dist < nearest_distance && hit_dist != 0.0f && hit_dist > near_plane &&
            !instance->IsHidden())
        {
            bool is_wall_down = ((EIWallPart*)instance)->IsDown();
            if (!is_wall_down)
            {
                closest_instance = instance;
                nearest_distance = hit_dist;
                dist = nearest_distance;
            }
        }
    }

    return closest_instance;
}

eastl::vector<ISimInstance*, eastl::allocator>& RayPicker::CreateImageMultiSampled(
    const eastl::vector<ISimInstance*, eastl::allocator>& hit_objects_vector,
    int screen_x,
    int screen_y,
    const eastl::vector<EInstance*, eastl::allocator>&,
    eastl::vector<ISimInstance*, eastl::allocator>& final_hit_list,
    bool& out_hitFloor,
    bool&)
{
    E3DWindow* win = _globals.GetWin();
    if (!win)
    {
        return final_hit_list;
    }

    ERC* prc = _pGfx->Open(RC_IMMEDIATE);
    win->Select(prc);
    InitWindow(*win, prc);
    EShader::DirtyShader();
    _globals.m_pWhiteShader->Select(prc, 0);

    EMaterial defMat;
    prc->Material(&defMat);

    EVec4 bckgnd_color(0.0f, 0.0f, 0.0f, 1.0f);
    prc->Rect(EVec2(0, 0), EVec2(1, 1), EVec2(0, 1), EVec2(1, 0), bckgnd_color, 0.0f);
#if defined(EA_PLATFORM_REVOLUTION)
    prc->Rect(EVec2(1, 1), EVec2(0, 0), EVec2(0, 1), EVec2(1, 0), bckgnd_color, 0.0f);
#endif

    int sz = hit_objects_vector.size();
    prc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    prc->ZTest(true, E_ZTEST_LESS, 0, 0);

    ELights lightList;
    lightList.numDir = 0;
    lightList.numPoint = 0;
    prc->EnableGeometryModes(E_GEOMETRY_LIGHTING);
    prc->Lights(&lightList);

    prc->DisableRasterModes(E_RASTER_ALPHABLEND, 0);
#if defined(EA_PLATFORM_REVOLUTION)
    prc->DisableRasterModes(E_RASTER_DITHER, 0);
#else
    prc->DisableRasterModes(E_RASTER_TEXTURE, 0);
    prc->DisableRasterModes(E_RASTER_ANTIALIAS, 0);
#endif
    prc->Stencil(E_STENCILWRITE_COLOR_ALPHA, E_STENCILTEST_NONE, 1);

    static const int kNumPickColors = 64;
    int i;
    unsigned short color_table[kNumPickColors];
    int colorStep = kPickColorStep;
    // POTENTIAL RETAIL BUG: last entry stays uninitialized
    for (i = 0; i < kNumPickColors - 1; i++)
    {
        color_table[i] = (unsigned short)(i + 1) * colorStep + kPickColorOffset;
    }

    for (i = 0; i < sz; i++)
    {
        ISimInstance* next_obj = hit_objects_vector[i];
        ERModel* current_model = next_obj->GetModel();
        bool current_is_person = false;
        bool is_person = next_obj->GetXOb()->IsPerson();
        if (is_person && !next_obj->GetXOb()->GetPerson()->GetServiceNPC())
        {
            current_is_person = true;
        }

        if (!current_model && !current_is_person)
        {
            continue;
        }

        EAnimController* pAC = next_obj->GetAnimController();
        int nNodes = 0;
        EMat4* pmNodes = NULL;
        bool has_animation = ((ISimsObjectModel*)next_obj)->GetNumAnimationTracks() != 0;
        if (pAC)
        {
            nNodes = pAC->GetNodeCount();
            pmNodes = pAC->GetNodeMatrices();
        }

        if (!current_is_person)
        {
            if (current_model->AreMatsInDLs() && current_model)
            {
                prc->ModelMatrixList(pmNodes, nNodes);
            }
            else if (pAC && nNodes > 0 && pmNodes && has_animation)
            {
                prc->ModelMatrices(pmNodes, nNodes);
            }
            else
            {
                EMat4 mOrient;
                if (pAC && pmNodes && has_animation)
                {
                    mOrient = *pmNodes;
                }
                else
                {
                    mOrient = next_obj->GetAdjDrawMatrix();
                }

                float height = ((ISimsObjectModel*)next_obj)->GetHeightOffset();
                mOrient.d[3][2] += height;
                prc->ModelMatrix(&mOrient);
            }
        }

        int ctIdx = eastl::min(i, kNumPickColors - 1);
        lightList.amb.vColor = EVec3(0.0f, color_table[ctIdx] / kPickColorMax + kPickColorBias, 0.0f);
        prc->EnableGeometryModes(E_GEOMETRY_LIGHTING);
        prc->Lights(&lightList);

        if (current_is_person)
        {
            SimRenderer::RenderNoShader(prc, ((ESim*)next_obj)->GetSimModel(), *pAC, NULL, pmNodes, nNodes, false);
        }
        else if (current_model)
        {
            current_model->DrawGeometry(prc);
        }
    }

#if defined(EA_PLATFORM_REVOLUTION)
    for (int idx = 0; idx <= sz; idx++)
    {
        int ctIdx = eastl::min(idx, kNumPickColors - 1);
        color_table[ctIdx] = (idx + 1) * kPickColorStep;
    }
#endif

    _pGfx->Flush();
    ETextureDef td;
    td.name = "*Picker_Image*";
    td.xsize = kPickImageWidth;
    td.ysize = kPickImageHeight;
    td.bitsPerImagePixel = kPickImageBitDepth;
    td.imageFormat = E_TEX_IMAGE_RGBA;
    td.paletteFormat = E_TEX_PALETTE_NONE;
    td.paletteSize = 0;
#if defined(EA_PLATFORM_REVOLUTION)
    td.flags |= E_TEXDEF_SWIZZLED;
    if (m_RenderTargetBitDepth == 16)
    {
        td.imageFormat = E_TEX_NGC_RGB5A3;
    }
#endif

    ETexture* m_RenderTargetTexture = _pGfx->CreateTexture(td);
    ERenderSurface* pRenderSurface = win->m_pRenderSurface;
#if defined(EA_PLATFORM_REVOLUTION)
    prc->ZClear(0.0f, 0.0f, 1.02f, 1.02f, 1.0f);
    prc->RenderSurface(NULL, EWindow::kDefaultRenderSurface);
#endif

    pRenderSurface->CopyToTexture(m_RenderTargetTexture);
    // POTENTIAL RETAIL BUG: null check after use
    if (!m_RenderTargetTexture)
    {
        return final_hit_list;
    }

    bool bSrcTextureSwizzled = TextureUtils::PrepareTextureForUpdateBegin(m_RenderTargetTexture);
    m_RenderTargetTexture->UpdateBegin(E_TEXUPDATE_READONLY);

    int min_x = 0;
    int max_x = 0;
    int min_y = 0;
    int max_y = 0;

    float x_normalized = screen_x / m_ScreenWidth;
    float y_normalized = screen_y / m_ScreenHeight;
    int buffer_x = m_FinalRenderTargetWidth * x_normalized;
    int buffer_y = m_FinalRenderTargetHeight * y_normalized;

    min_x = buffer_x - m_SamplingValue;
    min_x = eastl::max(0, min_x);
    max_x = buffer_x + m_SamplingValue;
    max_x = eastl::min(max_x, m_FinalRenderTargetWidth - 1);
    min_y = buffer_y - m_SamplingValue;
    min_y = eastl::max(0, min_y);
    max_y = buffer_y + m_SamplingValue;
    max_y = eastl::min(max_y, m_FinalRenderTargetHeight - 1);

    int x;
    int y;
    int floorPixelHits = 0;
    for (x = min_x; x <= max_x; x++)
    {
        for (y = min_y; y <= max_y; y++)
        {
            unsigned char colorArray[4];
            GetColorFromFrameBuffer(m_RenderTargetTexture, x, y, colorArray);
            unsigned char green_color = colorArray[1];
            if (green_color)
            {
                int index = -1;
                for (int i = 0; i <= sz; i++)
                {
                    int ctIdx = eastl::min(i, kNumPickColors - 1);
                    if (color_table[ctIdx] == green_color)
                    {
                        index = i;
                        break;
                    }
                }

                if (index != -1 && index < sz)
                {
                    ISimInstance** it =
                        eastl::find(final_hit_list.begin(), final_hit_list.end(), hit_objects_vector[index]);
                    if (it == final_hit_list.end())
                    {
                        final_hit_list.push_back(hit_objects_vector[index]);
                    }
                }
            }
            else
            {
                floorPixelHits++;
            }
        }
    }

    float threshHold = kFloorHitPortion * ((max_x - min_x + 1) * (max_y - min_y + 1));
    if (floorPixelHits > threshHold)
    {
        out_hitFloor = true;
    }

    m_RenderTargetTexture->UpdateEnd();
    TextureUtils::PostUpdateEnd(m_RenderTargetTexture, bSrcTextureSwizzled);
    GFX_SAFE_DESTROY(m_RenderTargetTexture);

    prc->RenderSurface(NULL, EWindow::kDefaultRenderSurface);
    win->SetRenderSurface(NULL, EWindow::kDefaultRenderSurface);
#if defined(EA_PLATFORM_REVOLUTION)
    prc->EnableRasterModes(E_RASTER_DITHER, 0);
#endif
    win->Select(prc);

    _pGfx->Destroy(pRenderSurface);
#if defined(EA_PLATFORM_REVOLUTION)
    prc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
#endif
    _pGfx->Close(prc);

    return final_hit_list;
}

eastl::vector<EInstance*, eastl::allocator>& RayPicker::CreateImageMultiSampledWithWalls(
    const eastl::vector<ISimInstance*, eastl::allocator>& hit_objects_vector,
    int screen_x,
    int screen_y,
    const eastl::vector<EInstance*, eastl::allocator>& vWalls,
    eastl::vector<EInstance*, eastl::allocator>& final_hit_list,
    bool& out_hitFloor,
    bool& out_hitWall)
{
    E3DWindow* win = _globals.GetWin();
    if (!win)
    {
        return final_hit_list;
    }

    ERC* prc = _pGfx->Open(RC_IMMEDIATE);
    win->Select(prc);
    InitWindow(*win, prc);
    EShader::DirtyShader();
    _globals.m_pWhiteShader->Select(prc, 0);

    EMaterial defMat;
    prc->Material(&defMat);

    EVec4 bckgnd_color(0.0f, 0.0f, 0.0f, 1.0f);
    prc->Rect(EVec2(0, 0), EVec2(1, 1), EVec2(0, 1), EVec2(1, 0), bckgnd_color, 0.0f);
#if defined(EA_PLATFORM_REVOLUTION)
    prc->Rect(EVec2(1, 1), EVec2(0, 0), EVec2(0, 1), EVec2(1, 0), bckgnd_color, 0.0f);
#endif

    int sz = hit_objects_vector.size();
    prc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    prc->ZTest(true, E_ZTEST_LESS, 0, 0);

    ELights lightList;
    lightList.numDir = 0;
    lightList.numPoint = 0;
    prc->EnableGeometryModes(E_GEOMETRY_LIGHTING);
    prc->Lights(&lightList);

    prc->DisableRasterModes(E_RASTER_ALPHABLEND, 0);
#if defined(EA_PLATFORM_REVOLUTION)
    prc->DisableRasterModes(E_RASTER_DITHER, 0);
#else
    prc->DisableRasterModes(E_RASTER_TEXTURE, 0);
    prc->DisableRasterModes(E_RASTER_ANTIALIAS, 0);
#endif
    prc->Stencil(E_STENCILWRITE_COLOR_ALPHA, E_STENCILTEST_NONE, 1);

    static const int kNumPickColors = 64;
    int i;
    unsigned short color_table[kNumPickColors];
    int colorStep = kPickColorStep;
    // POTENTIAL RETAIL BUG: last entry stays uninitialized
    for (i = 0; i < kNumPickColors - 1; i++)
    {
        color_table[i] = (unsigned short)(i + 1) * colorStep + kPickColorOffset;
    }

    for (i = 0; i < sz; i++)
    {
        ISimInstance* next_obj = hit_objects_vector[i];
        ERModel* current_model = next_obj->GetModel();
        bool current_is_person = false;
        bool is_person = next_obj->GetXOb()->IsPerson();
        if (is_person && !next_obj->GetXOb()->GetPerson()->GetServiceNPC())
        {
            current_is_person = true;
        }

        if (!current_model && !current_is_person)
        {
            continue;
        }

        EAnimController* pAC = next_obj->GetAnimController();
        int nNodes = 0;
        EMat4* pmNodes = NULL;
        bool has_animation = ((ISimsObjectModel*)next_obj)->GetNumAnimationTracks() != 0;
        if (pAC)
        {
            nNodes = pAC->GetNodeCount();
            pmNodes = pAC->GetNodeMatrices();
        }

        if (!current_is_person)
        {
            if (current_model->AreMatsInDLs() && current_model)
            {
                prc->ModelMatrixList(pmNodes, nNodes);
            }
            else if (pAC && nNodes > 0 && pmNodes && has_animation)
            {
                prc->ModelMatrices(pmNodes, nNodes);
            }
            else
            {
                EMat4 mOrient;
                if (pAC && pmNodes && has_animation)
                {
                    mOrient = *pmNodes;
                }
                else
                {
                    mOrient = next_obj->GetAdjDrawMatrix();
                }

                float height = ((ISimsObjectModel*)next_obj)->GetHeightOffset();
                mOrient.d[3][2] += height;
                prc->ModelMatrix(&mOrient);
            }
        }

        int ctIdx = eastl::min(i, kNumPickColors - 1);
        lightList.amb.vColor = EVec3(0.0f, color_table[ctIdx] / kPickColorMax + kPickColorBias, 0.0f);
        prc->EnableGeometryModes(E_GEOMETRY_LIGHTING);
        prc->Lights(&lightList);

        if (current_is_person)
        {
            SimRenderer::RenderNoShader(prc, ((ESim*)next_obj)->GetSimModel(), *pAC, NULL, pmNodes, nNodes, false);
        }
        else if (current_model)
        {
            current_model->DrawGeometry(prc);
        }
    }

    int numWalls = vWalls.size();
    for (i = 0; i < numWalls; i++)
    {
        EIWallPart* next_wall = (EIWallPart*)vWalls[i];
        ERModel* current_model = next_wall->GetModel();
        if (!current_model)
        {
            continue;
        }

        EMat4 mOrient(next_wall->GetAdjDrawMatrix());
        prc->ModelMatrix(&mOrient);

        int ctIdx = eastl::min(i, kNumPickColors - 1);
        lightList.amb.vColor = EVec3(color_table[ctIdx] / kPickColorMax + kPickColorBias, 0.0f, 0.0f);
        prc->EnableGeometryModes(E_GEOMETRY_LIGHTING);
        prc->Lights(&lightList);
        current_model->DrawGeometry(prc);
    }

#if defined(EA_PLATFORM_REVOLUTION)
    for (int idx = 0; idx <= sz; idx++)
    {
        int ctIdx = eastl::min(idx, kNumPickColors - 1);
        color_table[ctIdx] = (idx + 1) * kPickColorStep;
    }
#endif

    _pGfx->Flush();
    ETextureDef td;
    td.name = "*Picker_Image*";
    td.xsize = kPickImageWidth;
    td.ysize = kPickImageHeight;
    td.bitsPerImagePixel = kPickImageBitDepth;
    td.imageFormat = E_TEX_IMAGE_RGBA;
    td.paletteFormat = E_TEX_PALETTE_NONE;
    td.paletteSize = 0;
#if defined(EA_PLATFORM_REVOLUTION)
    td.flags |= E_TEXDEF_SWIZZLED;
    if (m_RenderTargetBitDepth == 16)
    {
        td.imageFormat = E_TEX_NGC_RGB5A3;
    }
#endif

    ETexture* m_RenderTargetTexture = _pGfx->CreateTexture(td);
    ERenderSurface* pRenderSurface = win->m_pRenderSurface;
#if defined(EA_PLATFORM_REVOLUTION)
    prc->ZClear(0.0f, 0.0f, 1.02f, 1.02f, 1.0f);
    prc->RenderSurface(NULL, EWindow::kDefaultRenderSurface);
#endif

    pRenderSurface->CopyToTexture(m_RenderTargetTexture);
    // POTENTIAL RETAIL BUG: null check after use
    if (!m_RenderTargetTexture)
    {
        return final_hit_list;
    }

    bool bSrcTextureSwizzled = TextureUtils::PrepareTextureForUpdateBegin(m_RenderTargetTexture);
    m_RenderTargetTexture->UpdateBegin(E_TEXUPDATE_READONLY);

    int min_x = 0;
    int max_x = 0;
    int min_y = 0;
    int max_y = 0;

    float x_normalized = screen_x / m_ScreenWidth;
    float y_normalized = screen_y / m_ScreenHeight;
    int buffer_x = m_FinalRenderTargetWidth * x_normalized;
    int buffer_y = m_FinalRenderTargetHeight * y_normalized;

    min_x = buffer_x - m_SamplingValue;
    min_x = eastl::max(0, min_x);
    max_x = buffer_x + m_SamplingValue;
    max_x = eastl::min(max_x, m_FinalRenderTargetWidth - 1);
    min_y = buffer_y - m_SamplingValue;
    min_y = eastl::max(0, min_y);
    max_y = buffer_y + m_SamplingValue;
    max_y = eastl::min(max_y, m_FinalRenderTargetHeight - 1);

    int x;
    int y;
    int floorPixelHits = 0;
    int wallPixelHits = 0;
    for (x = min_x; x <= max_x; x++)
    {
        for (y = min_y; y <= max_y; y++)
        {
            unsigned char colorArray[4];
            GetColorFromFrameBuffer(m_RenderTargetTexture, x, y, colorArray);
            unsigned char green_color = colorArray[1];
            if (green_color)
            {
                int index = -1;
                for (int i = 0; i <= sz; i++)
                {
                    int ctIdx = eastl::min(i, kNumPickColors - 1);
                    if (color_table[ctIdx] == green_color)
                    {
                        index = i;
                        break;
                    }
                }

                if (index != -1 && index < sz)
                {
                    EInstance** it =
                        eastl::find(final_hit_list.begin(), final_hit_list.end(), hit_objects_vector[index]);
                    if (it == final_hit_list.end())
                    {
                        final_hit_list.push_back(hit_objects_vector[index]);
                    }
                }
            }
            else if (colorArray[0])
            {
                int index = -1;
                for (int i = 0; i < numWalls; i++)
                {
                    int ctIdx = eastl::min(i, kNumPickColors - 1);
                    if (color_table[ctIdx] == colorArray[0])
                    {
                        index = i;
                        break;
                    }
                }

                if (index != -1)
                {
                    wallPixelHits++;
                    EInstance** it = eastl::find(final_hit_list.begin(), final_hit_list.end(), vWalls[index]);
                    if (it == final_hit_list.end())
                    {
                        final_hit_list.push_back(vWalls[index]);
                    }
                }
            }
            else
            {
                floorPixelHits++;
            }
        }
    }

    float threshHold = kFloorHitPortion * ((max_x - min_x + 1) * (max_y - min_y + 1));
    if (floorPixelHits > threshHold)
    {
        out_hitFloor = true;
    }
    if (wallPixelHits > threshHold)
    {
        out_hitWall = true;
    }

    m_RenderTargetTexture->UpdateEnd();
    TextureUtils::PostUpdateEnd(m_RenderTargetTexture, bSrcTextureSwizzled);
    GFX_SAFE_DESTROY(m_RenderTargetTexture);

    prc->RenderSurface(NULL, EWindow::kDefaultRenderSurface);
    win->SetRenderSurface(NULL, EWindow::kDefaultRenderSurface);
#if defined(EA_PLATFORM_REVOLUTION)
    prc->EnableRasterModes(E_RASTER_DITHER, 0);
#endif
    win->Select(prc);

    _pGfx->Destroy(pRenderSurface);
#if defined(EA_PLATFORM_REVOLUTION)
    prc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
#endif
    _pGfx->Close(prc);

    return final_hit_list;
}

EInstance* RayPicker::FindClosestBasedOnBBox(const eastl::vector<EInstance*, eastl::allocator>& vObjects,
                                             ESimsCam* pCamera,
                                             unsigned int screen_x,
                                             unsigned int screen_y,
                                             float& dist,
                                             EVec3& hit_point)
{
    EVec2 current_screen_pos(screen_x / m_ScreenWidth, screen_y / m_ScreenHeight);
    EVec3 ray_dir;
    _globals.TransformToWorld(current_screen_pos, ray_dir);

    E3DWindow* win = _globals.GetWin();
    if (!win)
    {
        return NULL;
    }

    EVec3 cam_pos(win->m_lookPos);
    int num_instances = vObjects.size();

    EInstance* closest_instance = NULL;
    float nearest_distance = FLT_MAX;
    for (int i = 0; i < num_instances; i++)
    {
        EInstance* instance = vObjects[i];
        EBound3 mBound(instance->GetBounds());

        float hit_dist = FLT_MAX;
        bool obj_hit = IntersectRayAABB(cam_pos, ray_dir, mBound, hit_dist, hit_point);
        E_ASSERT(hit_dist >= 0.0f);
        float near_plane = pCamera->GetNearPlane();

        if (obj_hit && hit_dist < nearest_distance && hit_dist != 0.0f && hit_dist > near_plane)
        {
            nearest_distance = hit_dist;
            dist = nearest_distance;
            closest_instance = instance;
        }
    }

    return closest_instance;
}
