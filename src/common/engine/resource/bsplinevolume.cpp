#include <EASTL/vector.h>
#include "common/base/core/e_array.h"
#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/tarraymodelallocator.h"
#include "common/base/core/e_nlattice.h"
#include "common/base/core/e_ndummy.h"
#include "common/base/core/e_ncamera.h"
#include "common/base/core/lightinfo.h"

class ESubModel;
class BSplineVolume;

typedef TArray<ESubModel, TArrayERModelAllocator> ESubModelArray;
typedef TArray<SimsLightInfo, TArrayERModelAllocator> SimsLightInfoArray;
typedef TArray<BSplineVolume, TArrayERModelAllocator> BSplineVolumeArray;
typedef TArray<ENLattice, TArrayERModelAllocator> ENLatticeArray;
typedef TArray<ENDummy, TArrayERModelAllocator> ENDummyArray;
typedef TArray<ENCamera, TArrayERModelAllocator> ENCameraArray;
#include "common/engine/graphics/e_texture.h"
#include "common/engine/resource/shaderinterpolationparams.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/resource/e_rcharacter.h"
#include "common/engine/resource/e_ranim.h"
#include "common/engine/resource/bsplinevolume.h"
#include "common/base/core/e_vec3.h"
#include "common/engine/manager/e_modelman.h"
#include "common/base/core/e_buffercopy.h"
#include "common/base/core/e_file.h"
#include "common/base/core/e_storage.h"
#include <string.h>

static const int kVolumeVersion = 0;
static const int kNumKnots = 4;

#if defined(EA_PLATFORM_PS2)
#define ALLOC_VOLUME_MEMORY(size) MainHeap()->MallocAlignedWrapper(size, 16, 0, 0)
#define FREE_VOLUME_MEMORY(p) MainHeap()->Free(p)
#else
#define ALLOC_VOLUME_MEMORY(size) _modelman.Alloc(size, 16)
#define FREE_VOLUME_MEMORY(p) _modelman.Free(p)
#endif

void BSplineBasis(float t, float* basis)
{
    basis[0] = 0.5f * (1.0f - t) * (1.0f - t);
    basis[1] = 0.5f * (1.0f + 2.0f * t - 2.0f * t * t);
    basis[2] = 0.5f * t * t;
}

float BSplineClamp(float t) { return t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t; }

inline BSplineVolume::BSplineVolume()
{
    m_storedDeltas = false;
    m_morphDirty = true;
    memset(&m_header, 0, sizeof(m_header));
    m_weightList = NULL;
    m_ctrlPntNodeList = NULL;
    m_aaakCtrlPointDeltas = NULL;

    float scale = 0.5f;
    float tension = 0.0f;
    float continuity = 2.0f - tension;
    m_tens = scale * tension;
    m_cont = scale * continuity;
    m_tenscont = m_tens - m_cont;
    m_conttens = m_cont - m_tens;
}

BSplineVolume::~BSplineVolume() { Free(); }

void BSplineVolume::Free()
{
    if (m_ctrlPntNodeList)
    {
        for (int i = 0; i < m_header.numTotalKeys; i++)
        {
            if (!m_ctrlPntNodeList[i].aaakCtrlPoint)
            {
                continue;
            }

            for (int i0 = 0; i0 < m_header.numUCtrlPnt; i0++)
            {
                if (!m_ctrlPntNodeList[i].aaakCtrlPoint[i0])
                {
                    continue;
                }

                for (int i1 = 0; i1 < m_header.numVCtrlPnt; i1++)
                {
                    if (m_ctrlPntNodeList[i].aaakCtrlPoint[i0][i1])
                    {
                        FREE_VOLUME_MEMORY(m_ctrlPntNodeList[i].aaakCtrlPoint[i0][i1]);
                        m_ctrlPntNodeList[i].aaakCtrlPoint[i0][i1] = NULL;
                    }
                }

                FREE_VOLUME_MEMORY(m_ctrlPntNodeList[i].aaakCtrlPoint[i0]);
                m_ctrlPntNodeList[i].aaakCtrlPoint[i0] = NULL;
            }

            FREE_VOLUME_MEMORY(m_ctrlPntNodeList[i].aaakCtrlPoint);
            m_ctrlPntNodeList[i].aaakCtrlPoint = NULL;
        }

        FREE_VOLUME_MEMORY(m_ctrlPntNodeList);
        m_ctrlPntNodeList = NULL;
    }

    if (m_aaakCtrlPointDeltas)
    {
        for (int i0 = 0; i0 < m_header.numUCtrlPnt; i0++)
        {
            for (int i1 = 0; i1 < m_header.numVCtrlPnt; i1++)
            {
                FREE_VOLUME_MEMORY(m_aaakCtrlPointDeltas[i0][i1]);
            }
            FREE_VOLUME_MEMORY(m_aaakCtrlPointDeltas[i0]);
        }

        FREE_VOLUME_MEMORY(m_aaakCtrlPointDeltas);
        m_aaakCtrlPointDeltas = NULL;
    }

    if (m_weightList)
    {
        FREE_VOLUME_MEMORY(m_weightList);
        m_weightList = NULL;
    }
}

void BSplineVolume::Read(EStream& s)
{
    int nVersion;
    s >> nVersion;
    switch (nVersion)
    {
        case kVolumeVersion:
            s.Read(m_header.name, sizeof(m_header.name));
            s >> m_header.id;
            s >> m_header.numUCtrlPnt;
            s >> m_header.numVCtrlPnt;
            s >> m_header.numWCtrlPnt;
            s >> m_header.numTotalKeys;

            if (m_header.numTotalKeys <= 1)
            {
                return;
            }

            m_ctrlPntNodeList =
                (_LatticeCtrlPntNode*)ALLOC_VOLUME_MEMORY(m_header.numTotalKeys * sizeof(*m_ctrlPntNodeList));
            memset(m_ctrlPntNodeList, 0, m_header.numTotalKeys * sizeof(*m_ctrlPntNodeList));

            for (int i = 0; i < m_header.numTotalKeys; i++)
            {
                m_ctrlPntNodeList[i].aaakCtrlPoint = (_IntVec3***)AllocateControlPoints(
                    m_header.numUCtrlPnt, m_header.numVCtrlPnt, m_header.numWCtrlPnt, sizeof(_IntVec3));
            }

            m_weightList = (float*)ALLOC_VOLUME_MEMORY((m_header.numTotalKeys - 1) * sizeof(*m_weightList));
            memset(m_weightList, 0, (m_header.numTotalKeys - 1) * sizeof(*m_weightList));

            for (int i = 0; i < m_header.numTotalKeys; i++)
            {
                for (int j = 0; j < m_header.numUCtrlPnt; j++)
                {
                    for (int k = 0; k < m_header.numVCtrlPnt; k++)
                    {
                        for (int l = 0; l < m_header.numWCtrlPnt; l++)
                        {
                            EVec3 temp;
                            s >> temp;
                            m_ctrlPntNodeList[i].aaakCtrlPoint[j][k][l].x = kModelFloatToFixed * temp.x;
                            m_ctrlPntNodeList[i].aaakCtrlPoint[j][k][l].y = kModelFloatToFixed * temp.y;
                            m_ctrlPntNodeList[i].aaakCtrlPoint[j][k][l].z = kModelFloatToFixed * temp.z;
                        }
                    }
                }
            }

            m_aaakCtrlPointDeltas = (_IntVec3***)AllocateControlPoints(m_header.numUCtrlPnt, m_header.numVCtrlPnt,
                                                                       m_header.numWCtrlPnt, sizeof(_IntVec3));

            ParameterizeControlPoints();
            GenerateControlPointDeltas();
            break;
    }
}

void BSplineVolume::Read(EFile* s)
{
    int nVersion;
    s->Read(&nVersion, sizeof(nVersion));
    switch (nVersion)
    {
        case kVolumeVersion:
            s->Read(m_header.name, sizeof(m_header.name));
            s->Read(&m_header.id, sizeof(m_header.id));
            s->Read(&m_header.numUCtrlPnt, sizeof(m_header.numUCtrlPnt));
            s->Read(&m_header.numVCtrlPnt, sizeof(m_header.numVCtrlPnt));
            s->Read(&m_header.numWCtrlPnt, sizeof(m_header.numWCtrlPnt));
            s->Read(&m_header.numTotalKeys, sizeof(m_header.numTotalKeys));

            if (m_header.numTotalKeys <= 1)
            {
                return;
            }

            m_ctrlPntNodeList =
                (_LatticeCtrlPntNode*)ALLOC_VOLUME_MEMORY(m_header.numTotalKeys * sizeof(*m_ctrlPntNodeList));
            memset(m_ctrlPntNodeList, 0, m_header.numTotalKeys * sizeof(*m_ctrlPntNodeList));

            for (int i = 0; i < m_header.numTotalKeys; i++)
            {
                m_ctrlPntNodeList[i].aaakCtrlPoint = (_IntVec3***)AllocateControlPoints(
                    m_header.numUCtrlPnt, m_header.numVCtrlPnt, m_header.numWCtrlPnt, sizeof(_IntVec3));
            }

            // POTENTIAL RETAIL BUG: -1 is bytes, not keys
            m_weightList = (float*)ALLOC_VOLUME_MEMORY(m_header.numTotalKeys * sizeof(*m_weightList) - 1);
            memset(m_weightList, 0, m_header.numTotalKeys * sizeof(*m_weightList) - 1);

            for (int i = 0; i < m_header.numTotalKeys; i++)
            {
                for (int j = 0; j < m_header.numUCtrlPnt; j++)
                {
                    for (int k = 0; k < m_header.numVCtrlPnt; k++)
                    {
                        for (int l = 0; l < m_header.numWCtrlPnt; l++)
                        {
                            EVec3 temp;
                            s->Read(&temp, sizeof(temp));
                            m_ctrlPntNodeList[i].aaakCtrlPoint[j][k][l].x = kModelFloatToFixed * temp.x;
                            m_ctrlPntNodeList[i].aaakCtrlPoint[j][k][l].y = kModelFloatToFixed * temp.y;
                            m_ctrlPntNodeList[i].aaakCtrlPoint[j][k][l].z = kModelFloatToFixed * temp.z;
                        }
                    }
                }
            }

            m_aaakCtrlPointDeltas = (_IntVec3***)AllocateControlPoints(m_header.numUCtrlPnt, m_header.numVCtrlPnt,
                                                                       m_header.numWCtrlPnt, sizeof(_IntVec3));

            ParameterizeControlPoints();
            GenerateControlPointDeltas();
            break;
    }
}

unsigned int BSplineVolume::Read(unsigned char* buff)
{
    unsigned char* start = buff;
    int nVersion;
    buff += CopyFromBuffer(nVersion, buff);
    switch (nVersion)
    {
        case kVolumeVersion:
            buff += CopyFromBuffer(m_header.name, buff);
            buff += CopyFromBuffer(m_header.id, buff);
            buff += CopyFromBuffer(m_header.numUCtrlPnt, buff);
            buff += CopyFromBuffer(m_header.numVCtrlPnt, buff);
            buff += CopyFromBuffer(m_header.numWCtrlPnt, buff);
            buff += CopyFromBuffer(m_header.numTotalKeys, buff);

            if (m_header.numTotalKeys <= 1)
            {
                return buff - start;
            }

            m_ctrlPntNodeList =
                (_LatticeCtrlPntNode*)ALLOC_VOLUME_MEMORY(m_header.numTotalKeys * sizeof(*m_ctrlPntNodeList));
            memset(m_ctrlPntNodeList, 0, m_header.numTotalKeys * sizeof(*m_ctrlPntNodeList));

            for (int i = 0; i < m_header.numTotalKeys; i++)
            {
                m_ctrlPntNodeList[i].aaakCtrlPoint = (_IntVec3***)AllocateControlPoints(
                    m_header.numUCtrlPnt, m_header.numVCtrlPnt, m_header.numWCtrlPnt, sizeof(_IntVec3));
            }

            // POTENTIAL RETAIL BUG: -1 is bytes, not keys
            m_weightList = (float*)ALLOC_VOLUME_MEMORY(m_header.numTotalKeys * sizeof(*m_weightList) - 1);
            memset(m_weightList, 0, m_header.numTotalKeys * sizeof(*m_weightList) - 1);

            for (int i = 0; i < m_header.numTotalKeys; i++)
            {
                for (int j = 0; j < m_header.numUCtrlPnt; j++)
                {
                    for (int k = 0; k < m_header.numVCtrlPnt; k++)
                    {
                        for (int l = 0; l < m_header.numWCtrlPnt; l++)
                        {
                            EVec3 temp;
                            buff += CopyFromBuffer(temp, buff);
                            m_ctrlPntNodeList[i].aaakCtrlPoint[j][k][l].x = kModelFloatToFixed * temp.x;
                            m_ctrlPntNodeList[i].aaakCtrlPoint[j][k][l].y = kModelFloatToFixed * temp.y;
                            m_ctrlPntNodeList[i].aaakCtrlPoint[j][k][l].z = kModelFloatToFixed * temp.z;
                        }
                    }
                }
            }

            m_aaakCtrlPointDeltas = (_IntVec3***)AllocateControlPoints(m_header.numUCtrlPnt, m_header.numVCtrlPnt,
                                                                       m_header.numWCtrlPnt, sizeof(_IntVec3));

            ParameterizeControlPoints();
            GenerateControlPointDeltas();
            break;
    }

    return buff - start;
}

void BSplineVolume::Write(EStream&) {}

int BSplineVolume::GetNumKeyframes() const
{
    if (!m_ctrlPntNodeList || m_header.numTotalKeys <= 1)
    {
        return 0;
    }
    return m_header.numTotalKeys - 1;
}

bool BSplineVolume::SetWeight(int key, float weight)
{
    if (m_weightList[key] != weight)
    {
        m_weightList[key] = weight;
        m_morphDirty = true;
        return true;
    }
    return m_morphDirty;
}

void* BSplineVolume::AllocateControlPoints(int iNumUCtrlPoints, int iNumVCtrlPoints, int iNumWCtrlPoints, int size)
{
    void* CtrlPoint = ALLOC_VOLUME_MEMORY(iNumUCtrlPoints * sizeof(void*));
    memset(CtrlPoint, 0, iNumUCtrlPoints * sizeof(void*));

    for (int i0 = 0; i0 < iNumUCtrlPoints; i0++)
    {
        void* temp_outer = ALLOC_VOLUME_MEMORY(iNumVCtrlPoints * sizeof(void*));
        if (!temp_outer)
        {
            temp_outer = ALLOC_VOLUME_MEMORY(iNumVCtrlPoints * sizeof(void*));
        }
        ((void**)CtrlPoint)[i0] = temp_outer;
        memset(((void**)CtrlPoint)[i0], 0, iNumVCtrlPoints * sizeof(void*));

        for (int i1 = 0; i1 < iNumVCtrlPoints; i1++)
        {
            void* temp_inner = ALLOC_VOLUME_MEMORY(iNumWCtrlPoints * size);
            if (!temp_inner)
            {
                temp_inner = ALLOC_VOLUME_MEMORY(iNumWCtrlPoints * size);
            }
            ((void***)CtrlPoint)[i0][i1] = temp_inner;
            memset(((void***)CtrlPoint)[i0][i1], 0, iNumWCtrlPoints * size);
        }
    }

    return CtrlPoint;
}

void BSplineVolume::ParameterizeControlPoints()
{
    bool init = true;
    for (int x = 1; x < m_header.numUCtrlPnt - 1; x++)
    {
        for (int y = 1; y < m_header.numVCtrlPnt - 1; y++)
        {
            for (int z = 1; z < m_header.numWCtrlPnt - 1; z++)
            {
                if (init)
                {
                    init = false;
                    m_min.x = kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].x;
                    m_min.y = kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].y;
                    m_min.z = kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].z;
                    m_max.x = kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].x;
                    m_max.y = kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].y;
                    m_max.z = kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].z;
                    continue;
                }

                if (m_min.x > kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].x)
                {
                    m_min.x = kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].x;
                }
                if (m_min.y > kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].y)
                {
                    m_min.y = kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].y;
                }
                if (m_min.z > kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].z)
                {
                    m_min.z = kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].z;
                }

                if (m_max.x < kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].x)
                {
                    m_max.x = kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].x;
                }
                if (m_max.y < kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].y)
                {
                    m_max.y = kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].y;
                }
                if (m_max.z < kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].z)
                {
                    m_max.z = kModelFixedToFloat * m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].z;
                }
            }
        }
    }

    m_invNormalizeVec.x = 1.0f / (m_max.x - m_min.x);
    m_invNormalizeVec.y = 1.0f / (m_max.y - m_min.y);
    m_invNormalizeVec.z = 1.0f / (m_max.z - m_min.z);
}

EVec3 BSplineVolume::ParameterizeVert(EVec3 vert, int& index)
{
    EVec3 result;
    result.x = (vert.x - m_min.x) * m_invNormalizeVec.x;
    result.y = (vert.y - m_min.y) * m_invNormalizeVec.y;
    result.z = (vert.z - m_min.z) * m_invNormalizeVec.z;

    if (result.x > 1.0f)
    {
        result.x = 1.0f;
    }
    if (result.x < 0.0f)
    {
        result.x = 0.0f;
    }
    if (result.y > 1.0f)
    {
        result.y = 1.0f;
    }
    if (result.y < 0.0f)
    {
        result.y = 0.0f;
    }
    if (result.z > 1.0f)
    {
        result.z = 1.0f;
    }
    if (result.z < 0.0f)
    {
        result.z = 0.0f;
    }

    int numWCtrlPnts;
    int numVCtrlPnts;
    int numUCtrlPnts;
    numUCtrlPnts = m_header.numUCtrlPnt;
    numVCtrlPnts = m_header.numVCtrlPnt;
    numWCtrlPnts = m_header.numWCtrlPnt;

    result.x *= numUCtrlPnts - (kNumKnots - 1);
    result.y *= numVCtrlPnts - (kNumKnots - 1);
    result.z *= numWCtrlPnts - (kNumKnots - 1);
    int i = result.x;
    int j = result.y;
    int k = result.z;

    if (i < 0)
    {
        i = 0;
    }
    if (i > numUCtrlPnts - kNumKnots)
    {
        i = numUCtrlPnts - kNumKnots;
    }
    if (j < 0)
    {
        j = 0;
    }
    if (j > numVCtrlPnts - kNumKnots)
    {
        j = numVCtrlPnts - kNumKnots;
    }
    if (k < 0)
    {
        k = 0;
    }
    if (k > numWCtrlPnts - kNumKnots)
    {
        k = numWCtrlPnts - kNumKnots;
    }

    result.x -= i;
    result.y -= j;
    result.z -= k;
    index = (i << kIndexShiftU) | (j << kIndexShiftV) | k;
    return result;
}

void BSplineVolume::GenerateControlPointDeltas()
{
    if (m_storedDeltas)
    {
        return;
    }

    for (int x = 0; x < m_header.numUCtrlPnt; x++)
    {
        for (int y = 0; y < m_header.numVCtrlPnt; y++)
        {
            for (int z = 0; z < m_header.numWCtrlPnt; z++)
            {
                for (int i = 1; i < m_header.numTotalKeys; i++)
                {
                    m_ctrlPntNodeList[i].aaakCtrlPoint[x][y][z].x =
                        m_ctrlPntNodeList[i].aaakCtrlPoint[x][y][z].x - m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].x;
                    m_ctrlPntNodeList[i].aaakCtrlPoint[x][y][z].y =
                        m_ctrlPntNodeList[i].aaakCtrlPoint[x][y][z].y - m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].y;
                    m_ctrlPntNodeList[i].aaakCtrlPoint[x][y][z].z =
                        m_ctrlPntNodeList[i].aaakCtrlPoint[x][y][z].z - m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z].z;
                }
            }
        }
    }

    m_storedDeltas = true;
}

void BSplineVolume::BlendVolumes()
{
    if (!m_aaakCtrlPointDeltas)
    {
        return;
    }
    if (!m_morphDirty)
    {
        return;
    }

    for (int x = 0; x < m_header.numUCtrlPnt; x++)
    {
        for (int y = 0; y < m_header.numVCtrlPnt; y++)
        {
            for (int z = 0; z < m_header.numWCtrlPnt; z++)
            {
                m_aaakCtrlPointDeltas[x][y][z] = m_ctrlPntNodeList[0].aaakCtrlPoint[x][y][z];
                for (int i = 1; i < m_header.numTotalKeys; i++)
                {
                    if (m_weightList[i - 1] == 0.0f)
                    {
                        continue;
                    }

                    EVec3 ctrlDelta(kModelFixedToFloat * m_aaakCtrlPointDeltas[x][y][z].x,
                                    kModelFixedToFloat * m_aaakCtrlPointDeltas[x][y][z].y,
                                    kModelFixedToFloat * m_aaakCtrlPointDeltas[x][y][z].z);
                    EVec3 ctrlPoint(kModelFixedToFloat * m_ctrlPntNodeList[i].aaakCtrlPoint[x][y][z].x,
                                    kModelFixedToFloat * m_ctrlPntNodeList[i].aaakCtrlPoint[x][y][z].y,
                                    kModelFixedToFloat * m_ctrlPntNodeList[i].aaakCtrlPoint[x][y][z].z);

                    ctrlDelta += ctrlPoint * (const float&)m_weightList[i - 1];
                    m_aaakCtrlPointDeltas[x][y][z].x = kModelFloatToFixed * ctrlDelta.x;
                    m_aaakCtrlPointDeltas[x][y][z].y = kModelFloatToFixed * ctrlDelta.y;
                    m_aaakCtrlPointDeltas[x][y][z].z = kModelFloatToFixed * ctrlDelta.z;
                }
            }
        }
    }

    m_morphDirty = false;
}

static EVec3 SplineInterp(const EVec3* p, float t, float tens, float cont, float tenscont, float conttens)
{
    float t2 = t * t;
    float t3 = t2 * t;
    float s = 2.0f * t3 - 3.0f * t2;

    float h[kNumKnots];
    h[0] = 1.0f + s;
    h[1] = -s;
    h[2] = t - 2.0f * t2 + t3;
    h[3] = -t2 + t3;

    EVec3 result;
    float c[kNumKnots];
    c[0] = -h[2] * cont;
    c[1] = (h[0] + h[2] * conttens) - h[3] * tens;
    c[2] = (h[1] + h[2] * tens) + h[3] * tenscont;
    c[3] = h[3] * cont;

    result = p[0] * c[0] + p[1] * c[1] + p[2] * c[2] + p[3] * c[3];
    return result;
}

EVec3 BSplineVolume::GetPosition(EVec3* pos, int idx) const
{
    EVec3 result(0.0f, 0.0f, 0.0f);
    if (!m_aaakCtrlPointDeltas)
    {
        return result;
    }

    EVec3 tempPoint = *pos;
    EVec3 pt[kNumKnots][kNumKnots];
    int ioffset = GetIndexU(idx);
    int joffset = GetIndexV(idx);
    int koffset = GetIndexW(idx);
    EVec3 knots[kNumKnots];

    for (int ix = 0; ix < kNumKnots; ix++)
    {
        for (int jx = 0; jx < kNumKnots; jx++)
        {
            int x = ix + ioffset;
            int y = jx + joffset;
            for (int i = 0; i < kNumKnots; i++)
            {
                knots[i] = EVec3(kModelFixedToFloat * m_aaakCtrlPointDeltas[x][y][i + koffset].x,
                                 kModelFixedToFloat * m_aaakCtrlPointDeltas[x][y][i + koffset].y,
                                 kModelFixedToFloat * m_aaakCtrlPointDeltas[x][y][i + koffset].z);
            }
            pt[ix][jx] = SplineInterp(knots, tempPoint.z, m_tens, m_cont, m_tenscont, m_conttens);
        }
    }

    for (int ix = 0; ix < kNumKnots; ix++)
    {
        knots[ix] = SplineInterp(pt[ix], tempPoint.y, m_tens, m_cont, m_tenscont, m_conttens);
    }

    result = SplineInterp(knots, tempPoint.x, m_tens, m_cont, m_tenscont, m_conttens);
    return result;
}
