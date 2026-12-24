#ifndef COMMON_ENGINE_GRAPHICS_E_SUBMODELSHADER_H
#define COMMON_ENGINE_GRAPHICS_E_SUBMODELSHADER_H

#include "common/base/core/e_debug.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_array.h"
#include "common/engine/manager/tarraymodelallocator.h"
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_vec2.h"
#include "common/engine/resource/bsplinevolume.h"
#include "common/engine/graphics/e_rc.h"
#include <float.h>

class EDL;
class EFile;
class ERC;
class ERLevel;
class ERShader;
struct ESMBuildDisplayListData;
struct ESMSStrip;
class ESubModel;
class EVec2;
class EVec3;
class RaycastLastHit;
struct _LatticeNode;
class BSplineVolume;

struct _UVWNode
{
    enum
    {
        kStripIndexShift = 16,
        kVertIndexMask = 0xFFFF
    };

    EVec3 uvw;
    int vertIdx;
    int cell;
};

struct _LatticeNode
{
    BSplineVolume* lattice;
    int numVerts;
    _UVWNode* vertList;
};

class RaycastLastHit
{
public:
    static const int kNumTriangleVerts = 3;

    enum PolyTerrain
    {
        kPolyTerrainDefault = 0,
        kPolyTerrainDirt = 1,
        kPolyTerrainUnknown2 = 2,
        kPolyTerrainGrass = 3,
        kPolyTerrainLeaves = 4,
        kPolyTerrainMud = 5,
        kPolyTerrainPebbles = 6,
        kPolyTerrainSand = 7,
        kPolyTerrainStone = 8,
        kPolyTerrainWood = 9,
        kPolyTerrainShallowWater = 10,
        kPolyTerrainDeepWater = 11,
        kPolyTerrainShallowToDeepWater = 12,
    };
    enum PolyFlag
    {
        kPolyFlagRoutable = 1 << 4,
        kPolyFlagUnknown5 = 1 << 5,
        kPolyFlagUnknown6 = 1 << 6,
        kPolyFlagUnknown9 = 1 << 9,
        kPolyFlagUnknown10 = 1 << 10,
        kPolyFlagUnknown11 = 1 << 11,
    };
    enum PolyCameraZone
    {
        kPolyCameraZoneNear = 1 << 13,
        kPolyCameraZoneMid = 2 << 13,
        kPolyCameraZoneFar = 3 << 13,
    };

    static const int kPolyTerrainMask = 0xF;
    static const int kPolyCameraZoneMask = 7 << 13;

public:
    RaycastLastHit() { Reset(); }
    void Invalidate() { bReallyHit = false; }
    void Reset()
    {
        rModelId = -1;
        iCollision = -1;
        iSubModel = -1;
        iSubModelShader = -1;
        iStrip = -1;
        iVert = 0;
        lastFrame = 0;
        lastPos.Set(0.0f, 0.0f, FLT_MAX);
        bReallyHit = true;
    }
    static void ExtractVertexData(RaycastLastHit first,
                                  RaycastLastHit second,
                                  EVec3* firstVerts,
                                  EVec3* secondVerts,
                                  ERLevel* level);
    static int CoincidenceTest(RaycastLastHit first, RaycastLastHit second, EVec3* shared, ERLevel* level);

    unsigned int rModelId;
    int iCollision;
    int iSubModel;
    int iSubModelShader;
    int iStrip;
    int iVert;
    int lastFrame;
    unsigned int polyFlags;
    EVec3 lastPos;
    bool bReallyHit;
};

struct ESMSStrip
{
    static const int kNumMorphTargets = 4;
    static const int kNumMatrixIndices = ERC::kNumMatrixIndices;

    ESMSStrip()
    {
        vertPositions = NULL;
        vertTcs = NULL;
        vertNormals = NULL;
        vertColors = NULL;
        vertWeights = NULL;
        vertIndices = NULL;
        vertFlags = NULL;
        vertMorphDeltas[0] = NULL;
        vertMorphDeltas[1] = NULL;
        vertMorphDeltas[2] = NULL;
        vertMorphDeltas[3] = NULL;
        nVerts = 0;
        nIndices = 0;
        pOther = NULL;
        mIndices[0] = E_MODELMATRIX_UNSET;
        mIndices[1] = E_MODELMATRIX_UNSET;
        mIndices[2] = E_MODELMATRIX_UNSET;
        mIndices[3] = E_MODELMATRIX_UNSET;
        stripLength = 0;
        cMatrices = 0;
        weighted = 0;
        matricesDL = false;
        stripId = 0;
    }

    short** GetMorphDeltas(bool morph) { return morph ? vertMorphDeltas : NULL; }

    void SetNormal(unsigned int vertex, const signed char* pNormal)
    {
        E_ASSERT(vertNormals && vertex < nVerts);
        vertNormals[vertex * kBytesPerNormal + 0] = pNormal[0];
        vertNormals[vertex * kBytesPerNormal + 1] = pNormal[1];
        vertNormals[vertex * kBytesPerNormal + 2] = pNormal[2];
        vertNormals[vertex * kBytesPerNormal + 3] = pNormal[3];
    }

    void* vertPositions;
    void* vertTcs;
    signed char* vertNormals;
    unsigned char* vertColors;
    unsigned char* vertWeights;
    unsigned short* vertIndices;
    unsigned short* vertFlags;
    signed short* vertMorphDeltas[kNumMorphTargets];
    unsigned int nVerts;
    unsigned int nIndices;
    unsigned int dlsize;
    unsigned int indexStride;
    unsigned char* pOther;
    unsigned char mIndices[kNumMatrixIndices];
    unsigned short stripLength;
    unsigned char weighted;
    unsigned char cMatrices;
    bool matricesDL;
    unsigned char stripId;
};

enum ESubModelShaderFlags
{
    E_SMS_SINGLE_MATRIX = 1 << 0,
    E_SMS_TEXCOORDS = 1 << 1,
    E_SMS_COLORS = 1 << 2,
    E_SMS_NORMALS = 1 << 3,
    E_SMS_FIXED_POINT = 1 << 4,
    E_SMS_INDEXED = 1 << 5,
    E_SMS_DUAL_TEXCOORDS = 1 << 6,
    E_SMS_MORPH_DELTAS = 1 << 8,
    E_SMS_VERTEX_INTENSITY = 1 << 9
};

static const float kModelFixedToFloat = 1.0f / 4096.0f;
static const float kModelFloatToFixed = 4096.0f;
static const int kMinIndex16Verts = 255;

class ESubModelShader
{
public:
    static const unsigned int kDefaultModifiableColor = 0xffffff;

    bool HasNormals() const
    {
        if (m_flags & E_SMS_NORMALS)
        {
            return true;
        }
        return false;
    }
    EDL* GetDisplayList() const { return m_pDL; }
    TArray<ESMSStrip, TArrayERModelAllocator>& GetStrips() { return m_strips; }
    void Draw(ERC* prc);
    void DrawGeometry(ERC* prc)
    {
        prc->SetMipMap(m_textureDensity, 0);
        prc->DisplayList(m_pDL);
    }
    void DrawAsShadow(ERC* prc);
    ESubModelShader();
    ~ESubModelShader();
    void DelRefSubResources();
    void AddRefSubResources();
    bool TryIncrementSubResources();
    void DeallocateStripData(ESMSStrip* pStrip, bool bNotPositions);
    void Deallocate();
    void DeallocateDisplayList(bool bFlush);
    void FreeStripResource(bool bNotPositions);
    void FreeMorphStripResource();
    void FreeLatticeResource();
    unsigned int CreateRCPrimitive(unsigned int stripLength,
                                   ERC* prc,
                                   ESMSStrip* pStrip,
                                   bool,
                                   bool wallMode,
                                   bool morph);
    void CreateVertexMorphRCPrimitive(unsigned int stripLength, ERC* prc, ESMSStrip* pStrip);
    void ReadPositions(EFile* s, ESMSStrip* pStrip, bool weighting);
    void ReadTexCoords(EFile* s, ESMSStrip* pStrip);
    void ReadColors(EFile* s, ESMSStrip* pStrip);
    void ReadNormalsOld(EFile* s, ESMSStrip* pStrip);
    void ReadNormals(EFile* s, ESMSStrip* pStrip);
    void ReadWeights(EFile* s, ESMSStrip* pStrip, bool weighting);
    void ReadMorphDeltas(EFile* s, ESMSStrip* pStrip);
    void OptimizeStripsForMemory(ESubModelShader* pShader, ESMSStrip* pStrip, int stripLength, bool dualUVs);
    void RebuildGXDisplayList(ESMSStrip* pStrip, unsigned int dlIndexOffset);
    unsigned int ReadIndices(EFile* s, ESMSStrip* pStrip, int modelVersion);
    void Read(EFile* s, int modelVersion);
#if defined(EA_PLATFORM_PS2)
    int ReadPositions(const unsigned char* pData, ESMSStrip* pStrip, bool weighting);
    int ReadTexCoords(const unsigned char* pData, ESMSStrip* pStrip);
    int ReadColors(const unsigned char* pData, ESMSStrip* pStrip);
    int ReadNormalsOld(const unsigned char* pData, ESMSStrip* pStrip);
    int ReadNormals(const unsigned char* pData, ESMSStrip* pStrip);
    int ReadWeights(const unsigned char* pData, ESMSStrip* pStrip, bool weighting);
    int ReadMorphDeltas(const unsigned char* pData, ESMSStrip* pStrip);
    unsigned int ReadIndices(const unsigned char* pData, ESMSStrip* pStrip, int modelVersion, int* pSize);
    int Read(const unsigned char* pData, int modelVersion);
    void RemoveEmptyStrips();
#endif
    static const char* GetComponentName(unsigned int component);
    void DrawWireFrame(ERC*);
    void AllocateStripsMorph();
    void AllocateMorphTargetArray(unsigned int numCurrentBrowseMorphTargets, unsigned int numMorphRegions);
    bool RegisterCurrentBrowseMorphTarget(ESubModelShader* pMorphTarget, int currentBrowseMorphTargetIndex);
    void UnregisterCurrentBrowseMorphTarget(int currentBrowseMorphTargetIndex);
    void UnregisterUserSelectedMorphTarget(int userSelectedMorphTargetIndex);
    void PromoteCurrentBrowseMorphTarget(int* pCurrentBrowseMorphTargetIndices, int morphRegion);
    void ResetStripsMorph();
    bool BuildDisplayListStripsMorph();
    bool ApplyMorphTargetsToStripsMorph(float* currentBrowseMorphTargetWeightArray,
                                        float* userSelectedMorphTargetWeightArray);
    bool CreateLatticeList(TArray<BSplineVolume, TArrayERModelAllocator>* volumeList);
    void AllocateLatticeParameterVerts();
    void CreateLatticeParameterVerts(TArray<BSplineVolume, TArrayERModelAllocator>* volumeList);
    void ApplyLatticesToStripsMorph();
    void BuildDisplayList(ESMBuildDisplayListData* pD);
    void BuildDisplayList(bool, const char* owner, bool wallMode, float minX, float maxX);
    void GetMinMaxX(float* pMin, float* pMax);
    bool CanColorBeModified();
    void ModifyColor(unsigned int color);
    unsigned int GetModifiableColor();
    void TransformModelUV(const EVec2& scale,
                          const EVec2& translate,
                          unsigned int shaderId,
                          const EVec2& scale2,
                          const EVec2& translate2,
                          bool bRebuild,
                          bool bTranslate);
    bool RaycastIntersectionStripLast(ESMSStrip* pStrip,
                                      const EVec3& ray_pos,
                                      const EVec3& ray_dir,
                                      EVec3& hit_pos,
                                      float& hit_dist,
                                      RaycastLastHit* lastHit);
    bool RaycastIntersectionStrip(ESMSStrip* pStrip,
                                  const EVec3& ray_pos,
                                  const EVec3& ray_dir,
                                  EVec3& hit_pos,
                                  float& hit_dist,
                                  bool bFirst,
                                  RaycastLastHit* lastHit);
    bool RaycastIntersection(const EVec3& ray_pos,
                             const EVec3& ray_dir,
                             EVec3& hit_pos,
                             float& hit_dist,
                             bool bFirst,
                             bool bIgnoreLast,
                             RaycastLastHit* lastHit);

private:
    EDL* m_pDL;

    friend class ESubModel;

    bool m_bMainHeapAlloc;

public:
    ERShader* m_pRShader;
    unsigned int m_shaderId;
    unsigned int m_flags;
    TArray<ESMSStrip, TArrayERModelAllocator> m_strips;
    ESubModel* m_pParent;
    float m_textureDensity;
    bool m_storeDeltas;
    TArray<ESMSStrip, TArrayERModelAllocator> m_stripsMorph;
    ESubModelShader** m_userSelectedMorphTargetArray;
    unsigned char m_userSelectedMorphTargetArraySize;
    ESubModelShader** m_currentBrowseMorphTargetArray;
    unsigned char m_currentBrowseMorphTargetArraySize;
    _LatticeNode* m_latticeList;
    int m_numVolumes;
    EBound3 m_treeAABB;
    unsigned int m_depth;
    int m_quadrant;
    float m_xscale;
    float m_yscale;
    EVec2 m_offset;
    int m_subModelShaderId;
};

#include "common/engine/resource/e_rshader.h"

inline void ESubModelShader::Draw(ERC* prc)
{
    m_pRShader->Select(prc, 0);
    prc->SetMipMap(m_textureDensity, 0);
    prc->DisplayList(m_pDL);
}

inline void ESubModelShader::DrawAsShadow(ERC* prc)
{
    m_pRShader->SelectForShadowMask(prc);
    prc->SetMipMap(m_textureDensity, 0);
    prc->DisplayList(m_pDL);
}

#endif
