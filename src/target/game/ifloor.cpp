#include <stddef.h>
#include <string.h>
#include "common/engine/resource/e_rshader.h"
#include "common/engine/graphics/e_graphics.h"
#include "target/game/efloortilestrip.h"
#include "target/game/ifloor.h"
#include "common/base/core/e_typeinfo.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec4.h"
#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_redblacktree.h"
#include "target/game/level/e_lightgrid.h"
#include "common/base/core/fastallocpool.h"
#include "common/base/e_standard_heap.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/objectiterator.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/simulator/core/rooms.h"
#include "common/engine/graphics/e_material.h"
#include "target/game/efloorvertexspan.h"

#if defined(EA_PLATFORM_REVOLUTION)
#include <revolution/BASE/PPCArch.h>
#include <revolution/OS/OSCache.h>
#endif
#include "target/game/interactor/floortile.h"
#include "target/game/global.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/graphics/e_shader.h"
#include "common/engine/graphics/e_shaderdef.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/base/core/e_mat4.h"
#include "target/game/weather/weather_manager.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/ctilept.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

static const int kFloorVertexSize = 16;
static const int kMaxFloorStrips = 400;

enum FloorStripColBits
{
    kFloorStripColMask = 0x3F,
    kFloorStripDiagLower = 0x40,
    kFloorStripDiagUpper = 0x80,
    kFloorStripDiagMask = kFloorStripDiagLower | kFloorStripDiagUpper
};

EVec3 _mFloorVecZero;
TRedBlackTree<unsigned int, EIFloor*> EIFloor::m_floors;
EFloorShdTblNode EFloorShdTblNode::_eFloorOrderTable[kMaxFloorTiles];
TNodeList<EFloorStripInfo> EFloorShdTblNode::m_stripsForLighting[kNumStripLists];
static EVec3 _lightingBuffer[ELightGrid::kGridSize * ELightGrid::kGridSize];
FastAllocPool* g_eIFloorAllocPool;
void* g_pFloorAllocPoolBuffer;
unsigned int EIFloor::m_nAlloced;
ERShader* EIFloor::m_sCeilingShader;
bool EFloorShdTblNode::m_bTableInited;
bool EIFloor::m_bRebuildFloors;
E_IMPLEMENT_TYPE(EIFloor, 0);
EVec3 _hlcolor(1.0f, 1.0f, 0.65f);

EFloorShdTblNode::EFloorShdTblNode() : m_stripList(true) { m_pShader = NULL; }

EFloorShdTblNode::~EFloorShdTblNode() {}

void EFloorShdTblNode::CleanUp()
{
    m_stripList.RemoveAll();
    SAFE_DEL_REF(m_pShader);
}

EFloorStripInfo::~EFloorStripInfo() {}

unsigned char EFloorStripInfo::GetCol1() const { return m_data.m_bitf.m_col1; }

unsigned char EFloorStripInfo::GetCol0() const { return m_data.m_bitf.m_col0; }

unsigned char EFloorStripInfo::GetRow() const { return m_data.m_bitf.m_row; }

EFloorStripInfo::EFloorStripInfo()
{
    m_data.m_mask = 0;
    m_data.m_bitf.m_room = 0xff;
}

void EFloorStripInfo::SetCol1(unsigned char v) { m_data.m_bitf.m_col1 = v; }

void EFloorStripInfo::SetCol0(unsigned char v) { m_data.m_bitf.m_col0 = v; }

void EFloorStripInfo::SetRow(unsigned char v) { m_data.m_bitf.m_row = v; }

bool EFloorShdTblNode::CheckForObjectsInFloor(const CTilePt& pt)
{
    ObjectIterator i(pt, ObjectIterator::kAll);
    for (; !i.finished(); ++i)
    {
        cXObject* pTempOb = *i;
        if (pTempOb->GetDef()->miscFlags & kObjDefMiscFlagZeroExtentOverrideMask)
        {
            return true;
        }
        if (pTempOb->GetFlags() & kObjFlagInFloor)
        {
            return true;
        }
    }

    return false;
}

void EvaluateFloorLights(const ELightGrid& lightGrid, int roomId, EVec3& ambLight, EVec3& dirLight)
{
    const ELightGrid::RoomData* rd = lightGrid.GetRoomData(roomId);
    if (rd->m_ambient.m_light)
    {
        ambLight = rd->m_ambient.m_color;
    }
    else
    {
        ambLight = EVec3(0.0f);
    }

    int nIndexOfStrongestDirectional = rd->GetStrongestDirectionalLightIndex();
    if (nIndexOfStrongestDirectional >= 0)
    {
        float vecZ = -rd->m_directional[nIndexOfStrongestDirectional].m_position.z;
        float angleFactor = (0.0f > vecZ) ? 0.0f : vecZ;
        dirLight = angleFactor * rd->m_directional[nIndexOfStrongestDirectional].m_color;
    }
    else
    {
        dirLight = EVec3(0.0f);
    }
}

void EvaluateFloorColors(EShader* shader,
                         const EVec3& ambLight,
                         const EVec3& dirLight,
                         EVec3& ambDirColor,
                         EVec3& pointMaterial)
{
    const EMaterial* mat = shader->GetMaterial();
    const EVec4* matAmb = &mat->vAmbientColor;

    ambDirColor.x = matAmb->x * ambLight.x;
    ambDirColor.y = matAmb->y * ambLight.y;
    ambDirColor.z = matAmb->z * ambLight.z;
    ambDirColor.x = ambDirColor.x + mat->vDiffuseColor.x * dirLight.x;
    ambDirColor.y = ambDirColor.y + mat->vDiffuseColor.y * dirLight.y;
    ambDirColor.z = ambDirColor.z + mat->vDiffuseColor.z * dirLight.z;
    ambDirColor *= 128.0f;

    pointMaterial.x = 128.0f * mat->vDiffuseColor.x;
    pointMaterial.y = 128.0f * mat->vDiffuseColor.y;
    pointMaterial.z = 128.0f * mat->vDiffuseColor.z;
}

void EvaluateLightAtVertices(int roomId,
                             const ELightGrid& lightGrid,
                             const ELightGrid::LightData* lights,
                             EFloorVertexSpan* spans,
                             int numSpans,
                             EVec3* outBuffer)
{
    int i;
    int row;
    for (i = 0; i < numSpans; i++)
    {
        row = spans[i].m_row;
        int begin = spans[i].m_start;
        int end = spans[i].m_end;
        int base = row * ELightGrid::kGridSize;

        EVec3 pos;
        pos.y = row;
        for (int x = begin; x <= end; x++)
        {
            pos.x = x;
            LightVertex(pos, roomId, lightGrid, lights, &outBuffer[x + base]);
        }
    }
}

void LightVertex(const EVec3& xyz,
                 int roomId,
                 const ELightGrid& lightGrid,
                 const ELightGrid::LightData* pLights,
                 EVec3* outColor)
{
    EVec3 totalColor(0.0f);
    const signed short* lightIds = lightGrid.GetLightsAtLocation(xyz, roomId);
    for (int l = 0; l < ELightGrid::VertexData::kMaxLightsPerRoom; l++)
    {
        int ix = lightIds[l];
        if (ix == -1)
        {
            break;
        }

        const ELightGrid::LightData* pLight = &pLights[ix];
        EVec3 pos(pLight->m_position);
        float radius = pLight->m_radius;
        EVec3 color(pLight->m_color);

        EVec3 v2l;
        v2l.x = pos.x - xyz[0];
        v2l.y = pos.y - xyz[1];
        v2l.z = pos.z;
        float dot = v2l * v2l;
        float inv_len = NGCFastInvSqrt(dot);

        float angleFactor = pos.z;
        angleFactor *= inv_len;
        angleFactor = (angleFactor > 0.0f) ? angleFactor : 0.0f;

        float distanceFactor = radius * inv_len;
        distanceFactor = distanceFactor * distanceFactor;
        distanceFactor = (distanceFactor < 1.0f) ? distanceFactor : 1.0f;

        float factor = angleFactor * distanceFactor;
        totalColor += factor * color;
    }

    *outColor = totalColor;
}

#if defined(EA_PLATFORM_PS2)
float NGCFastInvSqrt(float x)
{
    __asm__ __volatile__("rsqrt.s %0, %1, %0" : "=f"(x) : "f"(1.0f), "0"(x));
    return x;
}
#elif defined(EA_PLATFORM_REVOLUTION)
float NGCFastInvSqrt(register float x)
{
    asm {
        frsqrte x, x
    }
    return x;
}
#else
float NGCFastInvSqrt(float x) { return 1.0f / sqrtf(x); }
#endif

void EIFloor::DoLightingCalculation()
{
    EVec3 ambLight;
    EVec3 dirLight;
    const ELightGrid& lightGrid = m_pLevel->m_lightGrid;
    int lightRoomID = GetLightRoomID(m_roomID);
    EvaluateFloorLights(lightGrid, lightRoomID, ambLight, dirLight);

    const ELightGrid::LightData* pointLights = lightGrid.GetLights();
    EvaluateLightAtVertices(lightRoomID, lightGrid, pointLights, m_vertexSpans, m_numVertexSpans, _lightingBuffer);

    for (EFloorTileGroup* curr = m_tileGroups; curr != NULL; curr = curr->m_next)
    {
        EVec3 ambDirColor;
        EVec3 pointColor;
        EvaluateFloorColors(curr->m_shaderResource->GetShader(), ambLight, dirLight, ambDirColor, pointColor);

        for (int i = 0; i < curr->m_numStrips; i++)
        {
            const EFloorTileStrip* strip = &curr->m_strips[i];
            LightStripVertices(strip->m_strip, _lightingBuffer, ambDirColor, pointColor,
                               (unsigned int*)((char*)strip->m_vertexData +
                                               ((strip->m_numVertices * kFloorVertexSize + kVertexDataAlign - 1) &
                                                -kVertexDataAlign)));
#if defined(EA_PLATFORM_REVOLUTION)
            DCFlushRangeNoSync(strip->m_vertexData, strip->m_vertexDataSize);
#endif
        }
    }

#if defined(EA_PLATFORM_REVOLUTION)
    PPCSync();
#endif
}

void LightStripVertices(const EFloorStripInfo& strip,
                        const EVec3* lightBuffer,
                        const EVec3& ambDirColor,
                        const EVec3& inColor,
                        unsigned int* outColor)
{
    int row = strip.GetRow();
    int dt0 = strip.GetCol0();
    int dt1 = strip.GetCol1();
    int col0 = dt0 & ~kFloorStripDiagMask;
    int diag0 = dt0 & kFloorStripDiagMask;
    int diag1 = dt1 & kFloorStripDiagMask;

    int lower = col0 + row * ELightGrid::kGridSize;
    int upper = lower + ELightGrid::kGridSize;
    int nBlocks = (dt1 & kFloorStripColMask) - col0 + 2;
    if (diag0)
    {
        nBlocks--;
    }
    if (diag1)
    {
        nBlocks--;
    }

    if (diag0)
    {
        LightStripVertex(lightBuffer[diag0 == kFloorStripDiagLower ? lower : upper], ambDirColor, inColor, outColor);
        outColor++;
        lower++;
        upper++;
    }

    for (int k = 0; k < nBlocks; k++)
    {
        LightStripVertex(lightBuffer[lower], ambDirColor, inColor, outColor);
        lower++;
        LightStripVertex(lightBuffer[upper], ambDirColor, inColor, outColor + 1);
        outColor += 2;
        upper++;
    }

    if (diag1)
    {
        if (diag1 == kFloorStripDiagLower)
        {
            upper = lower;
        }
        LightStripVertex(lightBuffer[upper], ambDirColor, inColor, outColor);
    }
}

void LightStripVertex(const EVec3& a, const EVec3& b, const EVec3& c, unsigned int* out)
{
    unsigned char* comp = (unsigned char*)out;
    int x = b.x + a.x * c.x;
    int y = b.y + a.y * c.y;
    int z = b.z + a.z * c.z;
    comp[0] = x < 255 ? x : 255;
    comp[1] = y < 255 ? y : 255;
    comp[2] = z < 255 ? z : 255;
    comp[3] = 0x80;
}

void EFloorShdTblNode::EmptyTable()
{
    m_bTableInited = false;
    int iSize = _globals.GetFloorSet().size();
    int i;
    for (i = 0; i < iSize; i++)
    {
        _eFloorOrderTable[i].CleanUp();
    }
    for (i = 0; i < kNumStripLists; i++)
    {
        m_stripsForLighting[i].RemoveAll();
    }
}

EIFloor::EIFloor()
{
    m_instanceFlags = (m_instanceFlags & ~E_INSTANCE_UNKNOWN9) | E_INSTANCE_FLOOR;
    m_boundingBox = EVec3(0.0f, 0.0f, 0.0f);
    m_tileGroups = NULL;
    m_isCeilingDrawPass = false;
    m_numRoomID = 0;
    memset(m_roomIDList, 0, sizeof(m_roomIDList));
}

void EIFloor::Draw(ELevelDrawData& renderParam)
{
    ERC* prc = renderParam.prc;
    for (EFloorTileGroup* curr = m_tileGroups; curr != NULL; curr = curr->m_next)
    {
        EShader* shader;
        float alpha = 1.0f;
        EMat4 offsetMatrix;
        offsetMatrix.Id();
        if (m_isCeilingDrawPass)
        {
            shader = m_sCeilingShader->GetShader();
            if (curr->m_isCeiling)
            {
                alpha = m_ceilingOpacity;
                offsetMatrix.Translate(0.0f, 0.0f, 3.0f);
            }
            else
            {
                alpha = 0.0f;
            }
        }
        else
        {
            shader = curr->m_shaderResource->GetShader();
        }

        if (alpha > 0.05f)
        {
            shader->Select(prc, 0);
            prc->DisableGeometryModes(E_GEOMETRY_LIGHTING);

            if (_globals._pCurHouse && shader->GetShaderDef() &&
                E_BLEND_GET_A(shader->GetShaderDef()->rp[0].blendSettings) == E_BLEND_DST &&
                E_BLEND_GET_B(shader->GetShaderDef()->rp[0].blendSettings) == E_BLEND_SRC &&
                E_BLEND_GET_C(shader->GetShaderDef()->rp[0].blendSettings) == E_BLENDALPHA_SRC &&
                E_BLEND_GET_D(shader->GetShaderDef()->rp[0].blendSettings) == E_BLEND_SRC)
            {
                prc->SetAlpha(GetWeatherManager()->GetRainBlend());
            }
            else
            {
                prc->SetAlpha(alpha);
            }

            renderParam.ModelMatrix(&offsetMatrix);
            EDL* dl = curr->m_dl;
            prc->SetMipMap(0.2f, 0);
            prc->DisplayList(dl);
        }
    }
}

void EIFloor::DrawStencil(ELevelDrawData& renderParam, int stencilValue)
{
    renderParam.DirtyModelMatrix();
    ERC* prc = renderParam.prc;
    prc->ModelMatrixId();
    prc->Texture(NULL, 0);
    prc->Stencil(E_STENCILWRITE_ALPHA, E_STENCILTEST_NONE, stencilValue);

    for (EFloorTileGroup* curr = m_tileGroups; curr != NULL; curr = curr->m_next)
    {
        prc->DisplayList(curr->m_dl);
    }

    prc->Stencil(E_STENCILWRITE_COLOR_ALPHA, E_STENCILTEST_NONE, 0);
    renderParam.DirtyShader();
}

void EIFloor::DrawShadow(ELevelDrawData& renderParam)
{
    EFloorTileGroup* curr = m_tileGroups;
    ERC* prc = renderParam.prc;
    while (curr != NULL)
    {
        prc->DisplayList(curr->m_dl);
        curr = curr->m_next;
    }
}

unsigned int EIFloor::VisibilityTest(E3DWindow& win) { return win.Test(m_boundingBox); }

void* EIFloor::operator new(size_t)
{
    if (g_eIFloorAllocPool)
    {
        EIFloor* p = (EIFloor*)g_eIFloorAllocPool->Alloc();
        if (p)
        {
            m_nAlloced++;
        }
        return p;
    }
    return NULL;
}

void EIFloor::operator delete(void* p)
{
    if (!g_eIFloorAllocPool)
    {
        return;
    }
    if (p)
    {
        m_nAlloced--;
    }
    g_eIFloorAllocPool->Free(p);
}

void EIFloor::DestroyFloors()
{
    m_floors.SafeDeleteAll();
    SAFE_DELETE(g_eIFloorAllocPool);
    MainHeap()->Free(g_pFloorAllocPoolBuffer);
    g_pFloorAllocPoolBuffer = NULL;
}

void EIFloor::CreateFloors(EHouse* house) { EFloorShdTblNode::EmptyTable(); }

void EIFloor::LoadCeilingShader()
{
    if (m_sCeilingShader == NULL)
    {
        m_sCeilingShader = _shaderman.AddRef(kShader_ceiling, NULL, 0);
    }
}

void EIFloor::UnloadCeilingShader() { SAFE_DEL_REF(m_sCeilingShader); }

void EIFloor::Cleanup()
{
    if (GetLevel())
    {
        GetLevel()->RemoveInstance(this);
    }

    EFloorTileGroup* curr = m_tileGroups;
    while (curr)
    {
        EFloorTileGroup* temp = curr->m_next;
        delete curr;
        curr = temp;
    }

    m_tileGroups = NULL;
    m_numVertexSpans = 0;
    m_vertexSpans = NULL;
}

bool EIFloor::TestCreateFloors()
{
    if (EFloorShdTblNode::PreviewTable())
    {
        return true;
    }
    return false;
}

const char* EIFloor::GetInstName(EInstance::InstType& type)
{
    type = kInstTypeFloor;
    return "I'm an EIFloor obj";
}

bool EFloorShdTblNode::PreviewTable()
{
    int nstrips = 0;
    EFloorStripInfo curstrip;
    int xSize = Globs::pFixedWorld->GetXSize() - 1;
    int ySize = Globs::pFixedWorld->GetYSize() - 1;

    int x;
    unsigned char lastStyle;
    unsigned char curStyle;
    for (x = 1; x < xSize; x++)
    {
        lastStyle = kDummyFloor;
        curstrip.SetRow(x);
        curstrip.SetCol0(0);
        curstrip.SetCol1(0);
        CTilePt lastCol(x, 0, 1);
        unsigned short lastRoomId = Globs::pFixedWorld->GetRoom(lastCol);

        for (unsigned char y = 1; y < ySize; y++)
        {
            CTilePt pt(x, y, 1);
            FloorPattern floorpat = Globs::pFixedWorld->GetFloor(pt);
            if (CheckForObjectsInFloor(pt))
            {
                curStyle = kDummyFloor;
            }
            else
            {
                curStyle = floorpat;
            }

            unsigned short curRoomId = Globs::pFixedWorld->GetRoom(pt);
            if (curStyle != lastStyle || curRoomId != lastRoomId)
            {
                if (lastStyle != kDummyFloor)
                {
                    nstrips++;
                }
                lastRoomId = curRoomId;
                curstrip.SetCol0(y);
                curstrip.SetCol1(y);
                lastStyle = curStyle;
            }
            else
            {
                curstrip.SetCol1(y);
            }
        }

        if (lastStyle != kDummyFloor)
        {
            nstrips++;
        }
    }

    if (nstrips >= kMaxFloorStrips)
    {
        return false;
    }
    return true;
}

EFloorTileGroup::~EFloorTileGroup()
{
    for (int i = 0; i < m_numStrips; i++)
    {
        _pGfx->FreeVertexData(m_strips[i].m_vertexData);
    }
    _pGfx->Destroy(m_dl);
    m_shaderResource->DelRef();
}
