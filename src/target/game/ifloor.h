#ifndef TARGET_GAME_IFLOOR_H
#define TARGET_GAME_IFLOOR_H

#include <stddef.h>
#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_redblacktree.h"
#include "common/base/core/e_bound3.h"
#include "target/game/level/e_instance.h"
#include "target/game/level/e_lightgrid.h"
#include "common/base/core/e_typeinfo.h"
#include <new>

class CTilePt;
class E3DWindow;
class EDL;
class EFloorStripInfo;
class EFloorTileGroup;
struct EFloorTileStrip;
struct EFloorVertexSpan;
class EHouse;
struct ELevelDrawData;
class ELightGrid;
class ERShader;
class EShader;
class ETypeInfo;
class EVec3;
class EVec4;
class FastAllocPool;

class EFloorShdTblNode
{
public:
    static const int kNumStripLists = 40;
    static const int kMaxFloorTiles = 72;

public:
    EFloorShdTblNode();
    ~EFloorShdTblNode();
    void CleanUp();
    static bool CheckForObjectsInFloor(const CTilePt& pt);
    static void EmptyTable();
    static bool PreviewTable();

    static bool m_bTableInited;
    static EFloorShdTblNode _eFloorOrderTable[kMaxFloorTiles];
    static int _m_nStrips;
    static unsigned int m_grassShaderId;
    static TNodeList<EFloorStripInfo> m_stripsForLighting[kNumStripLists];

protected:
    ERShader* m_pShader;
    TNodeList<EFloorStripInfo> m_stripList;
};

class EFloorStripInfo
{
public:
    ~EFloorStripInfo();
    unsigned char GetCol1() const;
    unsigned char GetCol0() const;
    unsigned char GetRow() const;
    EFloorStripInfo();
    void SetCol1(unsigned char v);
    void SetCol0(unsigned char v);
    void SetRow(unsigned char v);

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

class EFloorTileGroup
{
public:
    ~EFloorTileGroup();

    EFloorTileGroup* m_next;
    EDL* m_dl;
    int m_numStrips;
    EFloorTileStrip* m_strips;
    ERShader* m_shaderResource;
    bool m_isCeiling;
};

class EIFloor : public EInstance
{
public:
    void* operator new(size_t, void* p) { return p; }
    E_DECLARE_TYPE(EIFloor, EInstance);
    virtual ~EIFloor() { Cleanup(); }
    virtual void Update() {}
    virtual void DoLightingCalculation();
    virtual unsigned int VisibilityTest(E3DWindow& win);
    virtual void Draw(ELevelDrawData& renderParam);
    virtual void DrawShadow(ELevelDrawData& renderParam);
    virtual const char* GetInstName(EInstance::InstType& type);
    virtual unsigned short GetNumRoomID() { return m_numRoomID; }
    EIFloor();
    void DrawStencil(ELevelDrawData& renderParam, int stencilValue);
    void* operator new(size_t);
    void operator delete(void* p);
    static void DestroyFloors();
    static void CreateFloors(EHouse* house);
    static void LoadCeilingShader();
    static void UnloadCeilingShader();
    void Cleanup();
    static bool TestCreateFloors();

protected:
    unsigned int m_roomID;
    int m_numRoomID;
    unsigned short m_roomIDList[64];
    EFloorTileGroup* m_tileGroups;
    int m_numVertexSpans;
    EFloorVertexSpan* m_vertexSpans;
    EBound3 m_boundingBox;

public:
    float m_occludeHeight;
    bool m_isCulled;
    float m_ceilingOpacity;
    bool m_isCeilingDrawPass;

    static bool m_bRebuildFloors;
    static unsigned int m_nAlloced;
    static TRedBlackTree<unsigned int, EIFloor*> m_floors;
    static ERShader* m_sCeilingShader;
};

void EvaluateFloorLights(const ELightGrid& lightGrid, int roomId, EVec3& ambLight, EVec3& dirLight);
#if defined(EA_PLATFORM_REVOLUTION)
void EvaluateFloorColors(EShader* shader,
                         const EVec3& ambLight,
                         const EVec3& dirLight,
                         EVec3& ambDirColor,
                         EVec3& pointMaterial);
void EvaluateLightAtVertices(int roomId,
                             const ELightGrid& lightGrid,
                             const ELightGrid::LightData* lights,
                             EFloorVertexSpan* spans,
                             int numSpans,
                             EVec3* outBuffer);
void LightVertex(const EVec3& xyz,
                 int roomId,
                 const ELightGrid& lightGrid,
                 const ELightGrid::LightData* pLights,
                 EVec3* outColor);
float NGCFastInvSqrt(float x);
void LightStripVertices(const EFloorStripInfo& strip,
                        const EVec3* lightBuffer,
                        const EVec3& ambDirColor,
                        const EVec3& inColor,
                        unsigned int* outColor);
void LightStripVertex(const EVec3& a, const EVec3& b, const EVec3& c, unsigned int* out);
#else
void EvaluateLightAtVertices(int roomId,
                             const ELightGrid& lightGrid,
                             const ELightGrid::LightData* lights,
                             EFloorVertexSpan* spans,
                             int numSpans,
                             EVec4* outBuffer);
#endif
extern EVec3 _mFloorVecZero;
extern EVec3 _hlcolor;
extern FastAllocPool* g_eIFloorAllocPool;
extern void* g_pFloorAllocPoolBuffer;

#endif
