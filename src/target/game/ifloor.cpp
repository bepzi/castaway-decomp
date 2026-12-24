#include <stddef.h>
#include <string.h>
#include "common/engine/resource/e_rshader.h"
#include "common/engine/graphics/e_graphics.h"
#include "target/game/ifloor.h"
#include "common/base/core/e_typeinfo.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec4.h"
#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_redblacktree.h"
#include "target/game/level/e_lightgrid.h"
#include "target/game/level/e_rleveltuning.h"
#include "target/game/level/e_ilight.h"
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
#include "common/engine/graphics/e_lights.h"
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

static const float kFloorColorScale = 128.0f;
static const int kMaxFloorColor = 255;
static const int kFloorVertexAlpha = 0x80;

static const float kCeilingHeight = 3.0f;
static const float kMinFloorAlpha = 0.05f;
static const float kFloorMipMapBias = 0.2f;

enum FloorStripColBits
{
    kFloorStripDiagLower = 0x40,
    kFloorStripDiagUpper = 0x80,
    kFloorStripDiagMask = kFloorStripDiagLower | kFloorStripDiagUpper
};

class EFloorStripInfo
{
public:
    EFloorStripInfo()
    {
        m_data.m_mask = 0;
        m_data.m_bitf.m_room = 0xff;
    }
    ~EFloorStripInfo() {}
    unsigned char GetCol0() const { return m_data.m_bitf.m_col0; }
    unsigned char GetCol1() const { return m_data.m_bitf.m_col1; }
    unsigned char GetRow() const { return m_data.m_bitf.m_row; }
    void SetCol0(unsigned char v) { m_data.m_bitf.m_col0 = v; }
    void SetCol1(unsigned char v) { m_data.m_bitf.m_col1 = v; }
    void SetRow(unsigned char v) { m_data.m_bitf.m_row = v; }
    unsigned int GetMask() const { return m_data.m_mask; }
    void SetMask(unsigned int v) { m_data.m_mask = v; }

protected:
    union
    {
        struct
        {
            unsigned char m_room;
            unsigned char m_row;
            unsigned char m_col0;
            unsigned char m_col1;
        } m_bitf;
        unsigned int m_mask;
    } m_data;
};

struct EFloorTileStrip
{
    EFloorStripInfo m_strip;
    int m_numVertices;
    void* m_vertexData;
    int m_vertexDataSize;
};

EVec3 _mFloorVecZero;
FastAllocPool* g_eIFloorAllocPool = NULL;
void* g_pFloorAllocPoolBuffer = NULL;
unsigned int EIFloor::m_nAlloced = 0;
TRedBlackTree<unsigned int, EIFloor*> EIFloor::m_floors;
ERShader* EIFloor::m_sCeilingShader = NULL;
EFloorShdTblNode EFloorShdTblNode::_eFloorOrderTable[kMaxFloorTiles];
bool EFloorShdTblNode::m_bTableInited = false;
bool _bHighlightFloors = false;
int _highlightRoomID = 0;
float _highlightTime = 0.0f;
TNodeList<EFloorStripInfo> EFloorShdTblNode::m_stripsForLighting[kNumStripLists];
#if defined(EA_PLATFORM_REVOLUTION)
static EVec3 _lightingBuffer[ELightGrid::kGridSize * ELightGrid::kGridSize];
#else
static EVec4 _lightingBuffer[ELightGrid::kGridSize * ELightGrid::kGridSize];
#endif
bool EIFloor::m_bRebuildFloors = false;
E_IMPLEMENT_TYPE(EIFloor, 0);

EFloorShdTblNode::EFloorShdTblNode() : m_stripList(true) { m_pShader = NULL; }

EFloorShdTblNode::~EFloorShdTblNode() {}

void EFloorShdTblNode::LoadShader(unsigned int shaderId)
{
    if (!m_pShader)
    {
        m_pShader = _shaderman.AddRef(shaderId, NULL, 0);
    }
}

void EFloorShdTblNode::CleanUp()
{
    m_stripList.RemoveAll();
    SAFE_DEL_REF(m_pShader);
}

bool EFloorShdTblNode::ContainsTile(const CTilePt& pt) const
{
    for (NLIteratorPtrType* i = m_stripList.Head(); i; i = ENodeList::Next(i))
    {
        EFloorStripInfo strip;
        strip.SetMask(ENodeList::GetData(i));
        if (strip.GetRow() == pt.GetX() && pt.GetY() >= (strip.GetCol0() & ~kFloorStripDiagMask) &&
            pt.GetY() <= (strip.GetCol1() & ~kFloorStripDiagMask))
        {
            return true;
        }
    }

    return false;
}

void EFloorShdTblNode::AddStrip(const EFloorStripInfo& strip) { m_stripList.ENodeList::AddTail(strip.GetMask()); }

void EFloorShdTblNode::InitTable()
{
    if (m_bTableInited)
    {
        return;
    }

    bool styleUsed[kMaxFloorTiles];
    for (int i = 0; i < kMaxFloorTiles; i++)
    {
        styleUsed[i] = false;
    }

    int xSize = Globs::pFixedWorld->GetXSize() - 1;
    int ySize = Globs::pFixedWorld->GetYSize() - 1;
    for (int x = 1; x < xSize; x++)
    {
        EFloorStripInfo curstrip;
        curstrip.SetRow(x);
        curstrip.SetCol0(0);
        curstrip.SetCol1(0);
        CTilePt lastCol(x, 0, 1);
        unsigned char lastStyle = kDummyFloor;
        unsigned short lastRoomId = Globs::pFixedWorld->GetRoom(lastCol);

        for (int y = 1; y < ySize; y++)
        {
            CTilePt pt(x, y, 1);
            unsigned char curStyle = CheckForObjectsInFloor(pt) ? kDummyFloor : Globs::pFixedWorld->GetFloor(pt);
            unsigned short curRoomId = Globs::pFixedWorld->GetRoom(pt);
            if (curStyle == lastStyle && curRoomId == lastRoomId)
            {
                curstrip.SetCol1(y);
                continue;
            }

            if (lastStyle != kDummyFloor)
            {
                _eFloorOrderTable[lastStyle].AddStrip(curstrip);
                m_stripsForLighting[lastRoomId].ENodeList::AddTail(curstrip.GetMask());
                styleUsed[lastStyle] = true;
            }

            curstrip.SetCol0(y);
            curstrip.SetCol1(y);
            lastStyle = curStyle;
            lastRoomId = curRoomId;
        }

        if (lastStyle != kDummyFloor)
        {
            _eFloorOrderTable[lastStyle].AddStrip(curstrip);
            m_stripsForLighting[lastRoomId].ENodeList::AddTail(curstrip.GetMask());
            styleUsed[lastStyle] = true;
        }
    }

    int iSize = _globals.GetFloorSet().size();
    for (int i = 0; i < iSize; i++)
    {
        if (styleUsed[i])
        {
            _eFloorOrderTable[i].LoadShader(_globals.GetFloorSet()[i]->shaderID);
        }
    }

    m_bTableInited = true;
}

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

#if !defined(EA_PLATFORM_REVOLUTION)
    rd = lightGrid.GetRoomData(Room::kOutsideRoomID);
#endif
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

#if defined(EA_PLATFORM_REVOLUTION)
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
    ambDirColor *= kFloorColorScale;

    pointMaterial.x = kFloorColorScale * mat->vDiffuseColor.x;
    pointMaterial.y = kFloorColorScale * mat->vDiffuseColor.y;
    pointMaterial.z = kFloorColorScale * mat->vDiffuseColor.z;
}

void EvaluateLightAtVertices(int roomId,
                             const ELightGrid& lightGrid,
                             const ELightGrid::LightData* lights,
                             EFloorVertexSpan* spans,
                             int numSpans,
                             EVec3* outBuffer)
{
    for (int i = 0; i < numSpans; i++)
    {
        int row = spans[i].m_row;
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

float NGCFastInvSqrt(register float x)
{
    asm {
        frsqrte x, x
    }
    return x;
}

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
            DCFlushRangeNoSync(strip->m_vertexData, strip->m_vertexDataSize);
        }
    }

    PPCSync();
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
    int col1 = dt1 & ~kFloorStripDiagMask;
    int diag0 = dt0 & kFloorStripDiagMask;
    int diag1 = dt1 & kFloorStripDiagMask;

    int lower = col0 + row * ELightGrid::kGridSize;
    int upper = lower + ELightGrid::kGridSize;
    int nBlocks = col1 - col0 + 2;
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
        LightStripVertex(lightBuffer[diag1 == kFloorStripDiagLower ? lower : upper], ambDirColor, inColor, outColor);
    }
}

void LightStripVertex(const EVec3& a, const EVec3& b, const EVec3& c, unsigned int* out)
{
    unsigned char* comp = (unsigned char*)out;
    int x = b.x + a.x * c.x;
    int y = b.y + a.y * c.y;
    int z = b.z + a.z * c.z;
    comp[0] = x < kMaxFloorColor ? x : kMaxFloorColor;
    comp[1] = y < kMaxFloorColor ? y : kMaxFloorColor;
    comp[2] = z < kMaxFloorColor ? z : kMaxFloorColor;
    comp[3] = kFloorVertexAlpha;
}
#else
static inline void LightVertex(const EVec3& xyz,
                               int roomId,
                               const ELightGrid& lightGrid,
                               const ELightGrid::LightData* pLights,
                               EVec4* outColor)
{
    EVec4 totalColor(0.0f);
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
        EVec4 color(pLight->m_color);
        color.w = 0.0f;

        EVec3 v2l;
        v2l.x = pos.x - xyz[0];
        v2l.y = pos.y - xyz[1];
        v2l.z = pos.z;
        float dot = v2l * v2l;
        float inv_len = fastinvsqrtf(dot);

        float angleFactor = pos.z * inv_len;
        angleFactor = EFABS(angleFactor);

        float distanceFactor = radius * inv_len;
        distanceFactor = distanceFactor * distanceFactor;
        distanceFactor = (distanceFactor < 1.0f) ? distanceFactor : 1.0f;

        float factor = angleFactor * distanceFactor;
        if (roomId != Room::kOutsideRoomID)
        {
            EILight* light = pLight->m_light;
            if (light->GetLightType() == ePortalLight)
            {
                short otherRoom;
                short otherLightRoom;
                light->GetOtherSide(otherRoom, otherLightRoom);
                if (otherLightRoom == Room::kOutsideRoomID)
                {
                    color.x = color.y = color.z = 0.0f;
                    color.w = light->GetIntensity();
                }
            }
        }
        totalColor += factor * color;
    }

    totalColor.w += lightGrid.GetRoomData(roomId)->m_diffuseIntensity;
    *outColor = totalColor;
}

static inline bool HasUpperWall(const CTilePt& pt)
{
    TileWalls walls = Globs::pFixedWorld->GetWall(pt);
    for (TileWallsSegment seg = walls.First(); seg != kNoWalls; seg = walls.Next(seg))
    {
        if (seg & (kTopLeft | kTopRight | kVertDiag))
        {
            return true;
        }
    }
    return false;
}

static inline void DarkenCorners(const EVec3& pos, EVec4* outBuffer, int index)
{
    CTilePt pt(pos.y, pos.x, 1);
    TileWalls walls = Globs::pFixedWorld->GetWall(pt);
    float scaler = g_levelLightingTuning.m_dirtyCornerScaler;
    for (TileWallsSegment seg = walls.First(); seg != kNoWalls; seg = walls.Next(seg))
    {
        if (seg & (kTopLeft | kVertDiag))
        {
            outBuffer[index] *= scaler;
        }
        else if (seg & kTopRight)
        {
            outBuffer[index] *= scaler;
            CTilePt nextRow(pos.y + 1.0f, pos.x, 1);
            bool isOpen = !HasUpperWall(nextRow);
            if (isOpen)
            {
                index += ELightGrid::kGridSize;
                outBuffer[index] *= scaler;
            }
        }
        else if (seg & kHorizDiag)
        {
            CTilePt nextRow(pos.y + 1.0f, pos.x, 1);
            bool isOpen = !HasUpperWall(nextRow);
            if (isOpen)
            {
                index += ELightGrid::kGridSize;
                outBuffer[index] *= scaler;
            }
        }
    }
}

void EvaluateLightAtVertices(int roomId,
                             const ELightGrid& lightGrid,
                             const ELightGrid::LightData* lights,
                             EFloorVertexSpan* spans,
                             int numSpans,
                             EVec4* outBuffer)
{
    for (int i = 0; i < numSpans; i++)
    {
        const EFloorVertexSpan& span = spans[i];
        int row = span.m_row;
        int begin = span.m_start;
        int end = span.m_end;
        int base = row * ELightGrid::kGridSize;

        EVec3 pos;
        pos.y = row;
        for (int x = begin; x <= end; x++)
        {
            pos.x = x;
            LightVertex(pos, roomId, lightGrid, lights, &outBuffer[x + base]);
        }
    }

    for (int i = 0; i < numSpans; i++)
    {
        const EFloorVertexSpan& span = spans[i];
        int row = span.m_row;
        int begin = span.m_start;
        int end = span.m_end;
        int base = row * ELightGrid::kGridSize;

        EVec3 pos;
        pos.y = row;
        for (int x = begin; x <= end; x++)
        {
            pos.x = x;
            int index = x + base;
            if (roomId != Room::kOutsideRoomID)
            {
                DarkenCorners(pos, outBuffer, index);
            }
        }
    }
}

static inline void LightStripVertex(const EVec4& color, unsigned int* outColor)
{
    unsigned char* out = (unsigned char*)outColor;
    int components[4];
    components[0] = color.x * kFloorColorScale;
    components[1] = color.y * kFloorColorScale;
    components[2] = color.z * kFloorColorScale;
    components[3] = color.w * kFloorColorScale;
    out[0] = components[0] <= kMaxFloorColor ? components[0] : kMaxFloorColor;
    out[1] = components[1] <= kMaxFloorColor ? components[1] : kMaxFloorColor;
    out[2] = components[2] <= kMaxFloorColor ? components[2] : kMaxFloorColor;
    out[3] = components[3] <= kMaxFloorColor ? components[3] : kMaxFloorColor;
}

static inline void LightStripVertices(const EFloorStripInfo& strip, const EVec4* lightBuffer, unsigned int* outColor)
{
    int row = strip.GetRow();
    int dt0 = strip.GetCol0();
    int dt1 = strip.GetCol1();
    int col0 = dt0 & ~kFloorStripDiagMask;
    int col1 = dt1 & ~kFloorStripDiagMask;
    int diag0 = dt0 & kFloorStripDiagMask;
    int diag1 = dt1 & kFloorStripDiagMask;

    int lower = row * ELightGrid::kGridSize + col0;
    int upper = lower + ELightGrid::kGridSize;
    int nBlocks = col1 - col0 + 2;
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
        int index = diag0 == kFloorStripDiagLower ? lower : upper;
        LightStripVertex(lightBuffer[index], outColor);
        outColor++;
        lower++;
        upper++;
    }

    for (int k = 0; k < nBlocks; k++)
    {
        LightStripVertex(lightBuffer[lower], outColor);
        lower++;
        outColor++;
        LightStripVertex(lightBuffer[upper], outColor);
        upper++;
        outColor++;
    }

    if (diag1)
    {
        int index = diag1 == kFloorStripDiagLower ? lower : upper;
        LightStripVertex(lightBuffer[index], outColor);
    }
}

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
        for (int i = 0; i < curr->m_numStrips; i++)
        {
            const EFloorTileStrip* strip = &curr->m_strips[i];
            LightStripVertices(strip->m_strip, _lightingBuffer,
                               (unsigned int*)((char*)strip->m_vertexData +
                                               ((strip->m_numVertices * kFloorVertexSize + kVertexDataAlign - 1) &
                                                -kVertexDataAlign)));
        }
    }
}
#endif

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

E_IMPLEMENT_TYPE_STREAMING(EIFloor)

void EIFloor::DrawHighlight(ERC* prc)
{
    if (!_bHighlightFloors || m_roomID != _highlightRoomID)
    {
        return;
    }

    _highlightTime += _dt;
    float intensity = 0.5f + 0.5f * sinf(TWO_PI * _highlightTime);

    ELights lights;
    lights.amb.vColor = _hlcolor;
    lights.amb.vColor *= intensity;
    prc->Lights(&lights);
    prc->ModelMatrixId();
    prc->Texture(NULL, 0);

    for (EFloorTileGroup* curr = m_tileGroups; curr != NULL; curr = curr->m_next)
    {
        prc->DisplayList(curr->m_dl);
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
#if !defined(EA_PLATFORM_REVOLUTION)
    Room* room = GetRoomManager()->GetRoom(m_roomID);
    const ELightGrid& lightGrid = m_pLevel->m_lightGrid;
    EVec3 ambLight;
    EVec3 dirLight;
    EvaluateFloorLights(lightGrid, GetLightRoomID(m_roomID), ambLight, dirLight);
    prc->LightsRadiosity(ambLight, dirLight, room->GetPointLightDimmer());
    renderParam.DirtyLights();
#endif

    for (EFloorTileGroup* curr = m_tileGroups; curr != NULL; curr = curr->m_next)
    {
        EShader* shader = NULL;
        float alpha = 1.0f;
        EMat4 offsetMatrix;
        offsetMatrix.Id();
        if (m_isCeilingDrawPass)
        {
            shader = m_sCeilingShader->GetShader();
            if (curr->m_isCeiling)
            {
                alpha = m_ceilingOpacity;
                offsetMatrix.Translate(0.0f, 0.0f, kCeilingHeight);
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

#if !defined(EA_PLATFORM_REVOLUTION)
        shader->Select(prc, 0);
#endif
        if (alpha > kMinFloorAlpha)
        {
#if defined(EA_PLATFORM_REVOLUTION)
            shader->Select(prc, 0);
            prc->DisableGeometryModes(E_GEOMETRY_LIGHTING);
#endif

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
#if defined(EA_PLATFORM_REVOLUTION)
            EDL* dl = curr->m_dl;
            prc->SetMipMap(kFloorMipMapBias, 0);
            prc->DisplayList(dl);
#else
            prc->SetMipMap(kFloorMipMapBias, 0);
            prc->DisplayList(curr->m_dl);
#endif
        }
    }

#if !defined(EA_PLATFORM_REVOLUTION)
    renderParam.DirtyShader();
#endif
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
    EIFloor* p;
    if (g_eIFloorAllocPool)
    {
        p = (EIFloor*)g_eIFloorAllocPool->Alloc();
        if (p)
        {
            m_nAlloced++;
        }
    }
    else
    {
        p = NULL;
    }
    return p;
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

bool EIFloor::HasFloor(unsigned int roomId)
{
    EIFloor* pFloor;
    return m_floors.Find(roomId, &pFloor) != NULL;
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

EFloorTileGroup::EFloorTileGroup(unsigned int shaderId) : m_next(NULL), m_dl(NULL), m_numStrips(0), m_strips(NULL)
{ m_shaderResource = _shaderman.AddRef(shaderId, NULL, 0); }

EFloorTileGroup::~EFloorTileGroup()
{
#if !defined(EA_PLATFORM_PS2)
    for (int i = 0; i < m_numStrips; i++)
    {
        _pGfx->FreeVertexData(m_strips[i].m_vertexData);
    }
#endif
    _pGfx->Destroy(m_dl);
    m_shaderResource->DelRef();
}
