#include "common/base/core/mdfdata.h"
#include "common/engine/graphics/esmbuilddisplaylistdata.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcrc.h"
#endif
#include "common/engine/graphics/e_shader.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/graphics/e_submodelshader.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/manager/e_modelman.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcgraphics.h"
#endif
#include "target/game/level/e_rlevel.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include <revolution/GX.h>
#include <revolution/GD.h>
#endif
#include "target/game/level/e_istaticsubmodel.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/graphics/e_submodel.h"
#include "common/base/e_standard_macros.h"

enum ESubModelShaderCommand
{
    E_SMS_COMMAND_STRIP = 0,
    E_SMS_COMMAND_MATRIX = 1,
    E_SMS_COMMAND_BEGIN_WEIGHTED = 2,
    E_SMS_COMMAND_END_WEIGHTED = 3,
    E_SMS_COMMAND_BEGIN_WEIGHTS = 4,
    E_SMS_COMMAND_END_WEIGHTS = 5,
    E_SMS_COMMAND_END = 6,
};

static const float kRayTriEpsilon = 0.00001f;

void RaycastLastHit::ExtractVertexData(RaycastLastHit first,
                                       RaycastLastHit second,
                                       EVec3* firstVerts,
                                       EVec3* secondVerts,
                                       ERLevel* level)
{
    if (first.iCollision == -1 || second.iCollision == -1)
    {
        return;
    }

    EIStaticSubModel* pLevelModel = (EIStaticSubModel*)level->m_instances[level->m_numSkySubModels];

    if (!pLevelModel->GetInstanceData()->m_pModel)
    {
        return;
    }

    unsigned short* pIndicies = NULL;
    unsigned int indexStride = 0;
    signed short* pPositions = NULL;
    ESubModelShader* pSms1 = &pLevelModel->GetInstanceData()
                                  ->m_pModel->m_subModels[first.iSubModel]
                                  .m_subModelShaders[first.iSubModelShader];
    ESubModelShader* pSms2 = &pLevelModel->GetInstanceData()
                                  ->m_pModel->m_subModels[second.iSubModel]
                                  .m_subModelShaders[second.iSubModelShader];
    unsigned int offset = 0;
    unsigned short idx[kNumTriangleVerts];

    pIndicies = pSms1->m_strips[first.iStrip].vertIndices;
    // POTENTIAL RETAIL BUG: extra * 4
    offset = (first.iVert - 2) * 4;
    indexStride = pSms1->m_strips[first.iStrip].indexStride;
    pPositions = (signed short*)pSms1->m_strips[first.iStrip].vertPositions;
    idx[0] = pIndicies[offset * indexStride];
    idx[1] = pIndicies[(offset + 1) * indexStride];
    idx[2] = pIndicies[(offset + 2) * indexStride];

    firstVerts[0].x = kModelFixedToFloat * pPositions[idx[0] * 4 + 0];
    firstVerts[0].y = kModelFixedToFloat * pPositions[idx[0] * 4 + 1];
    firstVerts[0].z = kModelFixedToFloat * pPositions[idx[0] * 4 + 2];
    firstVerts[1].x = kModelFixedToFloat * pPositions[idx[1] * 4 + 0];
    firstVerts[1].y = kModelFixedToFloat * pPositions[idx[1] * 4 + 1];
    firstVerts[1].z = kModelFixedToFloat * pPositions[idx[1] * 4 + 2];
    firstVerts[2].x = kModelFixedToFloat * pPositions[idx[2] * 4 + 0];
    firstVerts[2].y = kModelFixedToFloat * pPositions[idx[2] * 4 + 1];
    firstVerts[2].z = kModelFixedToFloat * pPositions[idx[2] * 4 + 2];

    pIndicies = pSms2->m_strips[second.iStrip].vertIndices;
    offset = second.iVert - 2;
    // RETAIL BUG: the second triangle's index stride is read from the second shader's strip number
    // first.iStrip, the first hit's strip, not second.iStrip. Nothing is known to show.
    indexStride = pSms2->m_strips[first.iStrip].indexStride;
    pPositions = (signed short*)pSms2->m_strips[second.iStrip].vertPositions;
    idx[0] = pIndicies[offset * indexStride];
    idx[1] = pIndicies[(offset + 1) * indexStride];
    idx[2] = pIndicies[(offset + 2) * indexStride];

    secondVerts[0].x = kModelFixedToFloat * pPositions[idx[0] * 4 + 0];
    secondVerts[0].y = kModelFixedToFloat * pPositions[idx[0] * 4 + 1];
    secondVerts[0].z = kModelFixedToFloat * pPositions[idx[0] * 4 + 2];
    secondVerts[1].x = kModelFixedToFloat * pPositions[idx[1] * 4 + 0];
    secondVerts[1].y = kModelFixedToFloat * pPositions[idx[1] * 4 + 1];
    secondVerts[1].z = kModelFixedToFloat * pPositions[idx[1] * 4 + 2];
    secondVerts[2].x = kModelFixedToFloat * pPositions[idx[2] * 4 + 0];
    secondVerts[2].y = kModelFixedToFloat * pPositions[idx[2] * 4 + 1];
    secondVerts[2].z = kModelFixedToFloat * pPositions[idx[2] * 4 + 2];
}

int RaycastLastHit::CoincidenceTest(RaycastLastHit first, RaycastLastHit second, EVec3* shared, ERLevel* level)
{
    int coincidence = 0;
    EVec3 firstVerts[kNumTriangleVerts];
    EVec3 secondVerts[kNumTriangleVerts];

    if (first.bReallyHit && second.bReallyHit)
    {
        ExtractVertexData(first, second, firstVerts, secondVerts, level);
        for (int i = 0; i < kNumTriangleVerts; i++)
        {
            for (int j = 0; j < kNumTriangleVerts; j++)
            {
                if (firstVerts[i] == secondVerts[j])
                {
                    shared->x = firstVerts[i].x;
                    shared->y = firstVerts[i].y;
                    shared->z = firstVerts[i].z;
                    shared++;
                    coincidence++;
                }
            }
        }
    }

    return coincidence;
}

ESubModelShader::ESubModelShader()
{
    m_pDL = NULL;
    m_pRShader = NULL;
    m_flags = 0;
    m_shaderId = 0;
    m_textureDensity = 1.0f;
    m_storeDeltas = false;
    m_userSelectedMorphTargetArray = NULL;
    m_userSelectedMorphTargetArraySize = 0;
    m_currentBrowseMorphTargetArray = NULL;
    m_currentBrowseMorphTargetArraySize = 0;
    m_latticeList = NULL;
    m_numVolumes = 0;
    m_bMainHeapAlloc = false;
    m_depth = 0;
    m_quadrant = -1;
    m_xscale = 0.0f;
    m_yscale = 0.0f;
    m_offset = EVec2(0.0f);
    m_subModelShaderId = -1;
}

ESubModelShader::~ESubModelShader() { Deallocate(); }

void ESubModelShader::DelRefSubResources() { SAFE_DEL_REF(m_pRShader); }

void ESubModelShader::AddRefSubResources()
{
    if (m_shaderId)
    {
        m_pRShader = _shaderman.AddRef(m_shaderId, NULL, 0);
    }
}

bool ESubModelShader::TryIncrementSubResources()
{
    if (m_shaderId && !_shaderman.TryIncrementResource(m_shaderId, (EResource**)&m_pRShader))
    {
        return false;
    }
    return true;
}

void ESubModelShader::DeallocateStripData(ESMSStrip* pStrip, bool bNotPositions)
{
    if (pStrip->pOther)
    {
        pStrip->vertIndices = NULL;
    }
    if (pStrip->pOther)
    {
        _pGfx->FreeVertexData(pStrip->pOther);
    }
    pStrip->pOther = NULL;

    if (pStrip->vertTcs)
    {
        _pGfx->FreeVertexData(pStrip->vertTcs);
    }
    if (pStrip->vertNormals)
    {
        _pGfx->FreeVertexData(pStrip->vertNormals);
    }
    if (pStrip->vertColors)
    {
        _pGfx->FreeVertexData(pStrip->vertColors);
    }
    if (pStrip->vertWeights)
    {
        _pGfx->FreeVertexData(pStrip->vertWeights);
    }

    if (!bNotPositions)
    {
        if (pStrip->vertIndices)
        {
            _pGfx->FreeVertexData(pStrip->vertIndices);
        }
        pStrip->vertIndices = NULL;

        if (pStrip->vertFlags)
        {
            _pGfx->FreeVertexData(pStrip->vertFlags);
        }
        pStrip->vertFlags = NULL;

        if (pStrip->vertPositions)
        {
            _pGfx->FreeVertexData(pStrip->vertPositions);
        }
        pStrip->vertPositions = NULL;
    }

    for (int i = 0; i < ESMSStrip::kNumMorphTargets; i++)
    {
        if (pStrip->vertMorphDeltas[i])
        {
            _pGfx->FreeVertexData(pStrip->vertMorphDeltas[i]);
        }
        pStrip->vertMorphDeltas[i] = NULL;
    }

    pStrip->vertTcs = NULL;
    pStrip->vertNormals = NULL;
    pStrip->vertColors = NULL;
    pStrip->vertWeights = NULL;
}

void ESubModelShader::Deallocate()
{
    DeallocateDisplayList(true);
    SAFE_DEL_REF(m_pRShader);
    FreeStripResource(false);
    FreeMorphStripResource();
    FreeLatticeResource();
}

void ESubModelShader::DeallocateDisplayList(bool bFlush)
{
    if (!m_pDL)
    {
        return;
    }
    if (bFlush && _pGfx->NeedFlushToDestroy(m_pDL))
    {
        _pGfx->Flush();
    }
    _pGfx->Destroy(m_pDL);
    m_pDL = NULL;
}

void ESubModelShader::FreeStripResource(bool bNotPositions)
{
    for (int i = 0; i < m_strips.GetSize(); i++)
    {
        DeallocateStripData(&m_strips[i], bNotPositions);
    }
    if (!bNotPositions)
    {
        m_strips.Deallocate();
    }
}

void ESubModelShader::FreeMorphStripResource()
{
    for (int i = 0; i < m_stripsMorph.GetSize(); i++)
    {
        ESMSStrip* pStrip = &m_stripsMorph[i];
        pStrip->vertColors = NULL;
        pStrip->vertIndices = NULL;
        pStrip->vertTcs = NULL;
        pStrip->vertWeights = NULL;
        pStrip->vertNormals = NULL;
        pStrip->vertMorphDeltas[0] = NULL;
        pStrip->vertMorphDeltas[1] = NULL;
        pStrip->vertMorphDeltas[2] = NULL;
        pStrip->vertMorphDeltas[3] = NULL;
        DeallocateStripData(pStrip, false);
    }
    m_stripsMorph.Deallocate();

    MainHeap()->Free(m_userSelectedMorphTargetArray);
    m_userSelectedMorphTargetArray = NULL;
    m_userSelectedMorphTargetArraySize = 0;

    MainHeap()->Free(m_currentBrowseMorphTargetArray);
    m_currentBrowseMorphTargetArray = NULL;
    m_currentBrowseMorphTargetArraySize = 0;
}

void ESubModelShader::FreeLatticeResource()
{
    if (m_latticeList)
    {
        for (int i = 0; i < m_numVolumes; i++)
        {
            if (m_latticeList[i].vertList)
            {
                _modelman.Free(m_latticeList[i].vertList);
                m_latticeList[i].vertList = NULL;
            }
        }

        _modelman.Free(m_latticeList);
        m_latticeList = NULL;
    }
    m_numVolumes = 0;
}

#pragma push
#pragma auto_inline off
unsigned int ESubModelShader::CreateRCPrimitive(unsigned int stripLength, ERC* prc, ESMSStrip* pStrip, bool, bool, bool)
{
    bool dualTexCoords = (m_flags & E_SMS_DUAL_TEXCOORDS) ? true : false;
    bool vertexIntensity = (m_flags & E_SMS_VERTEX_INTENSITY) ? true : false;

    if (stripLength >= 3)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        if (m_flags & E_SMS_INDEXED)
        {
            if (m_flags & E_SMS_FIXED_POINT)
            {
                ((ENgcRC*)prc)
                    ->TriStripDLRef(pStrip->pOther, pStrip->dlsize, pStrip->nVerts, (const short*)pStrip->vertPositions,
                                    (const short*)pStrip->vertTcs, pStrip->vertColors, pStrip->vertNormals,
                                    dualTexCoords, vertexIntensity);
            }
            else
            {
                ((ENgcRC*)prc)
                    ->TriStripDLRef(pStrip->pOther, pStrip->dlsize, pStrip->nVerts, (const float*)pStrip->vertPositions,
                                    (const float*)pStrip->vertTcs, pStrip->vertColors, pStrip->vertNormals,
                                    dualTexCoords);
            }
        }
        else if (m_flags & E_SMS_FIXED_POINT)
        {
            ((ENgcRC*)prc)
                ->TriStripRefNumWeights(pStrip->nVerts, (const short*)pStrip->vertPositions,
                                        (const short*)pStrip->vertTcs, pStrip->vertColors, pStrip->vertNormals,
                                        m_pParent->m_pParent->m_shouldFullyAnimate ? pStrip->cMatrices : 1,
                                        pStrip->vertWeights, pStrip->vertMorphDeltas, dualTexCoords);
        }
        else
#endif
        {
            prc->TriStripRef(pStrip->nVerts, (const float*)pStrip->vertPositions, (const float*)pStrip->vertTcs,
                             pStrip->vertColors, pStrip->vertNormals, pStrip->vertWeights, pStrip->vertMorphDeltas,
                             dualTexCoords);
        }

        return pStrip->nVerts - 2;
    }
    return 0;
}

void ESubModelShader::CreateVertexMorphRCPrimitive(unsigned int stripLength, ERC* prc, ESMSStrip* pStrip)
{
#if defined(EA_PLATFORM_REVOLUTION)
    if (stripLength >= 3 && pStrip->vertMorphDeltas && pStrip->vertMorphDeltas[0] && pStrip->vertMorphDeltas[1] &&
        pStrip->vertMorphDeltas[2] && pStrip->vertMorphDeltas[3])
    {
        if (!(m_flags & E_SMS_INDEXED) && (m_flags & E_SMS_FIXED_POINT))
        {
            ((ENgcRC*)prc)
                ->VertexMorphAndSyncCache(pStrip->nVerts, (short*)pStrip->vertPositions, pStrip->vertMorphDeltas);
        }
    }
#endif
}
#pragma pop

#pragma push
#pragma auto_inline off
void ESubModelShader::ReadPositions(EFile* s, ESMSStrip* pStrip, bool)
{
    if (m_flags & E_SMS_FIXED_POINT)
    {
        pStrip->vertPositions = _pGfx->AllocVertexData(pStrip->nVerts << 3);
        s->Read(pStrip->vertPositions, pStrip->nVerts << 3);
#if defined(EA_PLATFORM_REVOLUTION)
        DCStoreRange(pStrip->vertPositions, pStrip->nVerts << 3);
#endif
        return;
    }

    pStrip->vertPositions = _pGfx->AllocVertexData(pStrip->nVerts * (kFloatsPerPosition * sizeof(float)));
    s->Read(pStrip->vertPositions, pStrip->nVerts * (kFloatsPerPosition * sizeof(float)));
    // POTENTIAL RETAIL BUG: stores half the positions
#if defined(EA_PLATFORM_REVOLUTION)
    DCStoreRange(pStrip->vertPositions, pStrip->nVerts << 3);
#endif
}

void ESubModelShader::ReadNormalsOld(EFile* s, ESMSStrip* pStrip)
{
    if (!(m_flags & E_SMS_NORMALS))
    {
        return;
    }

    pStrip->vertNormals = (signed char*)_pGfx->AllocVertexData(pStrip->nVerts * kBytesPerNormal);
    for (unsigned int i = 0; i < pStrip->nVerts; i++)
    {
        signed char n[4];
        s->Read(n, 3);
        n[3] = 127;
        pStrip->vertNormals[i * 4 + 0] = n[0];
        pStrip->vertNormals[i * 4 + 1] = n[1];
        pStrip->vertNormals[i * 4 + 2] = n[2];
        pStrip->vertNormals[i * 4 + 3] = n[3];
    }

#if defined(EA_PLATFORM_REVOLUTION)
    DCStoreRange(pStrip->vertNormals, pStrip->nVerts * kBytesPerNormal);
#endif
}

void ESubModelShader::ReadWeights(EFile* s, ESMSStrip* pStrip, bool weighting)
{
    if (!weighting)
    {
        return;
    }

    pStrip->vertWeights = (unsigned char*)_pGfx->AllocVertexData(pStrip->nVerts * kBytesPerWeights);
    s->Read(pStrip->vertWeights, pStrip->nVerts * kBytesPerWeights);
    if (pStrip->cMatrices)
    {
        return;
    }

    bool matrixUsed[ESMSStrip::kNumMatrixIndices] = { false };
    unsigned int c = 0;
    if (pStrip->nVerts)
    {
        for (; c < pStrip->nVerts; c++)
        {
            matrixUsed[0] = (bool)(matrixUsed[0] | (pStrip->vertWeights[c * 4 + 0] != 0));
            matrixUsed[1] = (bool)(matrixUsed[1] | (pStrip->vertWeights[c * 4 + 1] != 0));
            matrixUsed[2] = (bool)(matrixUsed[2] | (pStrip->vertWeights[c * 4 + 2] != 0));
            matrixUsed[3] = (bool)(matrixUsed[3] | (pStrip->vertWeights[c * 4 + 3] != 0));
        }
    }

    for (int d = 0; d < ESMSStrip::kNumMatrixIndices; d++)
    {
        if (matrixUsed[d])
        {
            pStrip->mIndices[pStrip->cMatrices] = d;
            pStrip->cMatrices++;
        }
    }
}

void ESubModelShader::ReadMorphDeltas(EFile* s, ESMSStrip* pStrip)
{
    int numMorphDeltas = pStrip->nVerts << 2;
    int arraySize = pStrip->nVerts << 3;
    for (int i = 0; i < ESMSStrip::kNumMorphTargets; i++)
    {
        pStrip->vertMorphDeltas[i] = (signed short*)_pGfx->AllocVertexData(arraySize);
        s->Read(pStrip->vertMorphDeltas[i], arraySize);
    }

    for (int i = 0; i < numMorphDeltas; i += 4)
    {
        signed short temp = pStrip->vertMorphDeltas[0][i + 1];
        pStrip->vertMorphDeltas[0][i + 1] = pStrip->vertMorphDeltas[1][i + 0];
        pStrip->vertMorphDeltas[1][i + 0] = temp;

        temp = pStrip->vertMorphDeltas[0][i + 2];
        pStrip->vertMorphDeltas[0][i + 2] = pStrip->vertMorphDeltas[2][i + 0];
        pStrip->vertMorphDeltas[2][i + 0] = temp;

        temp = pStrip->vertMorphDeltas[0][i + 3];
        pStrip->vertMorphDeltas[0][i + 3] = pStrip->vertMorphDeltas[3][i + 0];
        pStrip->vertMorphDeltas[3][i + 0] = temp;

        temp = pStrip->vertMorphDeltas[1][i + 2];
        pStrip->vertMorphDeltas[1][i + 2] = pStrip->vertMorphDeltas[2][i + 1];
        pStrip->vertMorphDeltas[2][i + 1] = temp;

        temp = pStrip->vertMorphDeltas[1][i + 3];
        pStrip->vertMorphDeltas[1][i + 3] = pStrip->vertMorphDeltas[3][i + 1];
        pStrip->vertMorphDeltas[3][i + 1] = temp;

        temp = pStrip->vertMorphDeltas[2][i + 3];
        pStrip->vertMorphDeltas[2][i + 3] = pStrip->vertMorphDeltas[3][i + 2];
        pStrip->vertMorphDeltas[3][i + 2] = temp;
    }
}

void ESubModelShader::OptimizeStripsForMemory(ESubModelShader* pShader,
                                              ESMSStrip* pStrip,
                                              int stripLength,
                                              bool dualUVs)
{
    static int _ngcStatNumStrips8bit;
    static int _ngcStatSavingsFrom8bitIndices;
    static int _ngcStatNumStripsTotal;
    static int _ngcStatNumStripsFixedPoint;
    static int _ngcStatSavingsFromCollapsingArrays;

    int numVerts = pStrip->nVerts;
    _ngcStatNumStripsTotal++;

    int numComponents = 1;
    if (pStrip->vertTcs)
    {
        numComponents = 2;
        if (dualUVs)
        {
            numComponents = 3;
        }
    }

    if (pStrip->vertNormals)
    {
        numComponents++;
    }
    if (pStrip->vertColors)
    {
        numComponents++;
    }

    if (pShader->m_flags & E_SMS_FIXED_POINT)
    {
        _ngcStatNumStripsFixedPoint++;
        if (pStrip->vertPositions)
        {
            unsigned short* pos = (unsigned short*)MainHeap()->MallocWrapper(numVerts * 8, 0);
            unsigned short* remapping = (unsigned short*)MainHeap()->MallocWrapper(numVerts * sizeof(*remapping), 0);
            unsigned short* orgPos = (unsigned short*)pStrip->vertPositions;

            int numUnique = 0;
            for (int orgIx = 0; orgIx < numVerts; orgIx++)
            {
                bool found = false;
                int uniqueIx;
                for (uniqueIx = 0; uniqueIx < numUnique; uniqueIx++)
                {
                    bool isDifferent = false;
                    for (int i = 0; i < 4; i++)
                    {
                        if (pos[uniqueIx * 4 + i] != orgPos[orgIx * 4 + i])
                        {
                            isDifferent = true;
                            break;
                        }
                    }
                    if (!isDifferent)
                    {
                        found = true;
                        break;
                    }
                }

                if (!found)
                {
                    for (int i = 0; i < 4; i++)
                    {
                        pos[numUnique * 4 + i] = orgPos[orgIx * 4 + i];
                    }
                    numUnique++;
                }
                remapping[orgIx] = uniqueIx;
            }

            unsigned short* posIx = pStrip->vertIndices;
            for (int i = 0; i < stripLength; i++)
            {
                *posIx = remapping[*posIx];
                posIx += numComponents;
            }

            if (pStrip->vertPositions)
            {
                _pGfx->FreeVertexData(pStrip->vertPositions);
            }
            pStrip->vertPositions = _pGfx->AllocVertexData(numUnique * 8);
            memcpy(pStrip->vertPositions, pos, numUnique * 8);

            MainHeap()->Free(remapping);
            MainHeap()->Free(pos);
            _ngcStatSavingsFromCollapsingArrays += (pStrip->nVerts - numUnique) * 8;
        }

        if (pStrip->vertTcs)
        {
            int uvSize = 2;
            if (dualUVs)
            {
                uvSize = 4;
            }

            unsigned short* uvs = (unsigned short*)MainHeap()->MallocWrapper(uvSize * 2 * numVerts, 0);
            unsigned short* remapping = (unsigned short*)MainHeap()->MallocWrapper(numVerts * sizeof(*remapping), 0);
            unsigned short* orgUVs = (unsigned short*)pStrip->vertTcs;

            int numUnique = 0;
            for (int orgIx = 0; orgIx < numVerts; orgIx++)
            {
                bool found = false;
                int uniqueIx;
                for (uniqueIx = 0; uniqueIx < numUnique; uniqueIx++)
                {
                    bool isDifferent = false;
                    for (int i = 0; i < uvSize; i++)
                    {
                        if (uvs[uniqueIx * uvSize + i] != orgUVs[orgIx * uvSize + i])
                        {
                            isDifferent = true;
                            break;
                        }
                    }
                    if (!isDifferent)
                    {
                        found = true;
                        break;
                    }
                }

                if (!found)
                {
                    for (int i = 0; i < uvSize; i++)
                    {
                        uvs[numUnique * uvSize + i] = orgUVs[orgIx * uvSize + i];
                    }
                    numUnique++;
                }
                remapping[orgIx] = uniqueIx;
            }

            unsigned short* uvIx = pStrip->vertIndices;
            uvIx++;
            if (pStrip->vertNormals)
            {
                uvIx++;
            }
            if (pStrip->vertColors)
            {
                uvIx++;
            }

            for (int i = 0; i < stripLength; i++)
            {
                uvIx[0] = remapping[uvIx[0]];
                if (dualUVs)
                {
                    uvIx[1] = remapping[uvIx[1]];
                }
                uvIx += numComponents;
            }

            if (pStrip->vertTcs)
            {
                _pGfx->FreeVertexData(pStrip->vertTcs);
            }
            pStrip->vertTcs = _pGfx->AllocVertexData(numUnique * uvSize * 2);
            memcpy(pStrip->vertTcs, uvs, numUnique * uvSize * 2);

            MainHeap()->Free(remapping);
            MainHeap()->Free(uvs);
            _ngcStatSavingsFromCollapsingArrays += uvSize * 2 * (pStrip->nVerts - numUnique);
        }

        if (pStrip->vertNormals)
        {
            unsigned char* normals = (unsigned char*)MainHeap()->MallocWrapper(numVerts * kBytesPerNormal, 0);
            unsigned short* remapping = (unsigned short*)MainHeap()->MallocWrapper(numVerts * sizeof(*remapping), 0);
            unsigned char* orgNormals = (unsigned char*)pStrip->vertNormals;

            int numUnique = 0;
            for (int orgIx = 0; orgIx < numVerts; orgIx++)
            {
                bool found = false;
                int uniqueIx;
                for (uniqueIx = 0; uniqueIx < numUnique; uniqueIx++)
                {
                    bool isDifferent = false;
                    for (int i = 0; i < 4; i++)
                    {
                        if (normals[uniqueIx * 4 + i] != orgNormals[orgIx * 4 + i])
                        {
                            isDifferent = true;
                            break;
                        }
                    }
                    if (!isDifferent)
                    {
                        found = true;
                        break;
                    }
                }

                if (!found)
                {
                    for (int i = 0; i < 4; i++)
                    {
                        normals[numUnique * 4 + i] = orgNormals[orgIx * 4 + i];
                    }
                    numUnique++;
                }
                remapping[orgIx] = uniqueIx;
            }

            unsigned short* nrmIx = pStrip->vertIndices + 1;
            for (int i = 0; i < stripLength; i++)
            {
                *nrmIx = remapping[*nrmIx];
                nrmIx += numComponents;
            }

            if (pStrip->vertNormals)
            {
                _pGfx->FreeVertexData(pStrip->vertNormals);
            }
            pStrip->vertNormals = (signed char*)_pGfx->AllocVertexData(numUnique * kBytesPerNormal);
            memcpy(pStrip->vertNormals, normals, numUnique * kBytesPerNormal);

            MainHeap()->Free(remapping);
            MainHeap()->Free(normals);
            _ngcStatSavingsFromCollapsingArrays += (pStrip->nVerts - numUnique) * kBytesPerNormal;
        }
    }

    if (numVerts < kMinIndex16Verts)
    {
        _ngcStatNumStrips8bit++;
        _ngcStatSavingsFrom8bitIndices += stripLength * numComponents;
    }
}

#if defined(EA_PLATFORM_REVOLUTION)
void ESubModelShader::RebuildGXDisplayList(ESMSStrip* pStrip, unsigned int dlIndexOffset)
{
    int newdlsize;
    GDLObj dlObj;
    GXVtxFmt format;
    if (!(m_flags & E_SMS_INDEXED))
    {
        return;
    }
    if (!(m_flags & E_SMS_VERTEX_INTENSITY))
    {
        return;
    }

    newdlsize = pStrip->dlsize + pStrip->nIndices * 8;
    unsigned char* buffer = (unsigned char*)_pGfx->AllocVertexData(newdlsize);
    GDInitGDLObj(&dlObj, buffer, newdlsize);
    GDSetCurrent(&dlObj);

    format = GX_VTXFMT7;
    if (m_flags & E_SMS_FIXED_POINT)
    {
        format = GX_VTXFMT6;
    }
    GDBegin(GX_TRIANGLESTRIP, format, pStrip->nIndices);

    for (int i = 0; i < (int)pStrip->nIndices; i++)
    {
        unsigned short index = pStrip->vertIndices[i * pStrip->indexStride];
        GDWrite_u16(index);
        if (m_flags & E_SMS_NORMALS)
        {
            GDWrite_u16(index);
        }
        if (m_flags & (E_SMS_COLORS | E_SMS_VERTEX_INTENSITY))
        {
            GDWrite_u16(index);
        }
        if (m_flags & E_SMS_TEXCOORDS)
        {
            GDWrite_u16(index);
        }
        if (m_flags & E_SMS_DUAL_TEXCOORDS)
        {
            GDWrite_u16(index);
        }
    }

    GDPadCurr32();
    GDFlushCurrToMem();

    unsigned int stride = 1;
    if (m_flags & E_SMS_TEXCOORDS)
    {
        stride = 2;
    }
    if (m_flags & (E_SMS_COLORS | E_SMS_VERTEX_INTENSITY))
    {
        stride++;
    }
    if (m_flags & E_SMS_NORMALS)
    {
        stride++;
    }
    if (m_flags & E_SMS_DUAL_TEXCOORDS)
    {
        stride++;
    }

    _pGfx->FreeVertexData(pStrip->pOther);
    newdlsize = GDGetCurrent()->ptr - GDGetCurrent()->start;
    pStrip->indexStride = stride;
    pStrip->dlsize = newdlsize;

    pStrip->pOther = (unsigned char*)_pGfx->AllocVertexData(pStrip->dlsize);
    memcpy(pStrip->pOther, buffer, pStrip->dlsize);
    _pGfx->FreeVertexData(buffer);
    DCStoreRange(pStrip->pOther, pStrip->dlsize);
    pStrip->vertIndices = (unsigned short*)(pStrip->pOther + dlIndexOffset);
}
#endif

unsigned int ESubModelShader::ReadIndices(EFile* s, ESMSStrip* pStrip, int modelVersion)
{
    unsigned int stripLength = pStrip->nVerts;
    if (m_flags & E_SMS_INDEXED)
    {
        unsigned char indexStride;
        unsigned int dlsize = 0;
        unsigned int dlIndexOffset = 0;

        s->Read(&stripLength, sizeof(stripLength));
        s->Read(&indexStride, 1);
        s->Read(&dlsize, sizeof(dlsize));
        s->Read(&dlIndexOffset, sizeof(dlIndexOffset));

        pStrip->nIndices = stripLength;
        pStrip->dlsize = dlsize;
        pStrip->indexStride = indexStride;

        pStrip->pOther = (unsigned char*)_pGfx->AllocVertexData(dlsize);
        s->Read(pStrip->pOther, dlsize);
#if defined(EA_PLATFORM_REVOLUTION)
        DCStoreRange(pStrip->pOther, dlsize);
#endif

        pStrip->vertIndices = (unsigned short*)&pStrip->pOther[dlIndexOffset];
#if defined(EA_PLATFORM_REVOLUTION)
        RebuildGXDisplayList(pStrip, dlIndexOffset);
#endif
        OptimizeStripsForMemory(this, pStrip, stripLength, (m_flags & E_SMS_DUAL_TEXCOORDS) != 0);

        if (modelVersion >= 63)
        {
            pStrip->vertFlags = (unsigned short*)_pGfx->AllocVertexData(stripLength << 1);
            s->Read(pStrip->vertFlags, stripLength << 1);
        }
    }
    else
    {
        pStrip->nIndices = 0;
    }

    return stripLength;
}
#pragma pop

inline void ESubModelShader::ReadTexCoords(EFile* s, ESMSStrip* pStrip)
{
    if (!(m_flags & E_SMS_TEXCOORDS))
    {
        return;
    }

    int compSize = (m_flags & E_SMS_DUAL_TEXCOORDS) ? 4 : 2;
    int nComps = (m_flags & E_SMS_FIXED_POINT) ? 2 : 4;
    unsigned int size = nComps * (pStrip->nVerts * compSize);

    pStrip->vertTcs = _pGfx->AllocVertexData(size);
    s->Read(pStrip->vertTcs, size);
#if defined(EA_PLATFORM_REVOLUTION)
    DCStoreRange(pStrip->vertTcs, size);
#endif
}

inline void ESubModelShader::ReadColors(EFile* s, ESMSStrip* pStrip)
{
    if (!(m_flags & E_SMS_COLORS))
    {
        return;
    }

    pStrip->vertColors = (unsigned char*)_pGfx->AllocVertexData(pStrip->nVerts * kBytesPerColor);
    s->Read(pStrip->vertColors, pStrip->nVerts * kBytesPerColor);

    unsigned char* c = pStrip->vertColors;
    for (int i = 0; i < (int)pStrip->nVerts; i++)
    {
        c[3] = 0xFF;
        c += 4;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    DCStoreRange(pStrip->vertColors, pStrip->nVerts * kBytesPerColor);
#endif
}

inline void ESubModelShader::ReadNormals(EFile* s, ESMSStrip* pStrip)
{
    if (!(m_flags & E_SMS_NORMALS))
    {
        return;
    }

    pStrip->vertNormals = (signed char*)_pGfx->AllocVertexData(pStrip->nVerts * kBytesPerNormal);
    for (unsigned int i = 0; i < pStrip->nVerts; i++)
    {
        s->Read(&pStrip->vertNormals[i * kBytesPerNormal], kBytesPerNormal);
    }
#if defined(EA_PLATFORM_REVOLUTION)
    DCStoreRange(pStrip->vertNormals, pStrip->nVerts * kBytesPerNormal);
#endif
}

void ESubModelShader::Read(EFile* s, int modelVersion)
{
    Deallocate();
    s->Read(&m_flags, sizeof(m_flags));
    unsigned int shaderId;
    s->Read(&shaderId, sizeof(shaderId));
    m_pRShader = _shaderman.AddRef(shaderId, NULL, 0);
    m_shaderId = shaderId;

    unsigned int nStrips;
    s->Read(&nStrips, sizeof(nStrips));
    m_strips.SetSize(nStrips, 0);
    memset(m_strips, 0, nStrips * sizeof(ESMSStrip));

    for (unsigned int cStrip = 0; cStrip < nStrips; cStrip++)
    {
        bool present = false;
        s->Read(&present, 1);
    }

    s->Read(&m_textureDensity, sizeof(m_textureDensity));
    if (modelVersion > 65)
    {
        s->Read(&m_treeAABB.vMin, sizeof(m_treeAABB.vMin));
        s->Read(&m_treeAABB.vMax, sizeof(m_treeAABB.vMax));
        s->Read(&m_depth, sizeof(m_depth));
        s->Read(&m_quadrant, sizeof(m_quadrant));
        s->Read(&m_xscale, sizeof(m_xscale));
        s->Read(&m_yscale, sizeof(m_yscale));
    }
    if (modelVersion > 67)
    {
        s->Read(&m_offset, sizeof(m_offset));
    }

    bool done = false;
    int nMatrices = 0;
    int nModeChanges = 0;
    bool weighting = false;
    unsigned char setWeighted = 0;
    ESMSStrip* pStrip = nStrips ? &m_strips[0] : NULL;
    unsigned int currentStrip = 0;
    // POTENTIAL RETAIL BUG: NULL without strips
    pStrip->weighted = 0;

    do
    {
        unsigned char command;
        s->Read(&command, 1);
        switch (command)
        {
            case E_SMS_COMMAND_STRIP:
            {
                s->Read(&pStrip->nVerts, sizeof(pStrip->nVerts));
                ReadPositions(s, pStrip, weighting);
                ReadTexCoords(s, pStrip);
                ReadColors(s, pStrip);

                if (modelVersion <= 57)
                {
                    ReadNormalsOld(s, pStrip);
                }
                else
                {
                    ReadNormals(s, pStrip);
                }

                if (!pStrip->vertColors && pStrip->vertNormals)
                {
                    pStrip->vertColors = (unsigned char*)_pGfx->AllocVertexData(pStrip->nVerts * kBytesPerColor);
                    memcpy(pStrip->vertColors, pStrip->vertNormals, pStrip->nVerts * kBytesPerColor);
#if defined(EA_PLATFORM_REVOLUTION)
                    DCStoreRange(pStrip->vertColors, pStrip->nVerts * kBytesPerColor);
#endif
                    m_flags |= E_SMS_VERTEX_INTENSITY;
                }

                ReadWeights(s, pStrip, weighting);
                if (modelVersion > 59 && (m_flags & E_SMS_MORPH_DELTAS))
                {
                    ReadMorphDeltas(s, pStrip);
                }

                pStrip->stripLength = ReadIndices(s, pStrip, modelVersion);
                currentStrip++;
                pStrip++;
                if (currentStrip >= nStrips)
                {
                    pStrip = NULL;
                }
                if (pStrip)
                {
                    pStrip->weighted = setWeighted;
                }
                break;
            }

            case E_SMS_COMMAND_MATRIX:
            {
                unsigned short sourcePos;
                unsigned char bufferPos;
                s->Read(&sourcePos, sizeof(sourcePos));
                s->Read(&bufferPos, 1);

                nMatrices++;
                pStrip->mIndices[bufferPos] = sourcePos;
                pStrip->cMatrices++;
                pStrip->matricesDL = true;
                break;
            }

            case E_SMS_COMMAND_BEGIN_WEIGHTED:
                setWeighted = 1;
                nModeChanges++;
                if (pStrip)
                {
                    pStrip->weighted = 1;
                }
            case E_SMS_COMMAND_BEGIN_WEIGHTS:
                weighting = true;
                break;

            case E_SMS_COMMAND_END_WEIGHTED:
                setWeighted = 0;
                nModeChanges++;
                if (pStrip)
                {
                    pStrip->weighted = 0;
                }
            case E_SMS_COMMAND_END_WEIGHTS:
                weighting = false;
                break;

            case E_SMS_COMMAND_END:
                done = true;
                break;
        }
    } while (!done);

    if (nStrips == 1 && nMatrices == 0 && nModeChanges == 0)
    {
        m_flags |= E_SMS_SINGLE_MATRIX;
    }
    if (m_flags & E_SMS_VERTEX_INTENSITY)
    {
        m_flags |= E_SMS_COLORS;
    }
}

void ESubModelShader::DrawWireFrame(ERC*) {}

static inline void* GfxAllocVertexData(size_t size) { return _pGfx->AllocVertexData(size); }

#pragma push
#pragma auto_inline off
void ESubModelShader::AllocateStripsMorph()
{
    int numVerts;
    int numStrips = m_strips.GetSize();
    if (numStrips == 0)
    {
        return;
    }

    m_stripsMorph.SetSize(numStrips, 0);
    memcpy(m_stripsMorph, m_strips, numStrips * sizeof(ESMSStrip));
    for (int i = 0; i < numStrips; i++)
    {
        numVerts = m_strips[i].nVerts;
        m_stripsMorph[i].vertPositions = NULL;
        if (m_flags & E_SMS_FIXED_POINT)
        {
            m_stripsMorph[i].vertPositions = GfxAllocVertexData(numVerts << 3);
        }
        else
        {
            m_stripsMorph[i].vertPositions = GfxAllocVertexData(numVerts * (kFloatsPerPosition * sizeof(float)));
        }
    }
}

void ESubModelShader::AllocateMorphTargetArray(unsigned int numCurrentBrowseMorphTargets, unsigned int numMorphRegions)
{
    if (m_userSelectedMorphTargetArray)
    {
        MainHeap()->Free(m_userSelectedMorphTargetArray);
        m_userSelectedMorphTargetArray = NULL;
    }

    m_userSelectedMorphTargetArraySize = numMorphRegions * ERModel::kMorphTargetsPerRegion;
    m_userSelectedMorphTargetArray = (ESubModelShader**)MainHeap()->MallocWrapper(
        m_userSelectedMorphTargetArraySize * sizeof(*m_userSelectedMorphTargetArray), 0);
    for (int i = 0; i < m_userSelectedMorphTargetArraySize; i++)
    {
        m_userSelectedMorphTargetArray[i] = NULL;
    }

    if (m_currentBrowseMorphTargetArray)
    {
        MainHeap()->Free(m_currentBrowseMorphTargetArray);
        m_currentBrowseMorphTargetArray = NULL;
    }

    m_currentBrowseMorphTargetArraySize = numCurrentBrowseMorphTargets;
    m_currentBrowseMorphTargetArray = (ESubModelShader**)MainHeap()->MallocWrapper(
        m_currentBrowseMorphTargetArraySize * sizeof(*m_currentBrowseMorphTargetArray), 0);
    for (int i = 0; i < m_currentBrowseMorphTargetArraySize; i++)
    {
        m_currentBrowseMorphTargetArray[i] = NULL;
    }
}

bool ESubModelShader::RegisterCurrentBrowseMorphTarget(ESubModelShader* pMorphTarget, int currentBrowseMorphTargetIndex)
{
    if (m_strips.GetSize() != pMorphTarget->m_strips.GetSize())
    {
        return false;
    }

    for (int i = 0; i < m_strips.GetSize(); i++)
    {
        if (m_strips[i].nVerts != pMorphTarget->m_strips[i].nVerts)
        {
            return false;
        }
    }

    if (m_stripsMorph.GetSize() == 0)
    {
        AllocateStripsMorph();
        ResetStripsMorph();
    }

    m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex] = pMorphTarget;
    return true;
}

void ESubModelShader::UnregisterCurrentBrowseMorphTarget(int currentBrowseMorphTargetIndex)
{ m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex] = NULL; }

void ESubModelShader::UnregisterUserSelectedMorphTarget(int userSelectedMorphTargetIndex)
{
    if (userSelectedMorphTargetIndex < m_userSelectedMorphTargetArraySize)
    {
        m_userSelectedMorphTargetArray[userSelectedMorphTargetIndex] = NULL;
    }
}

void ESubModelShader::PromoteCurrentBrowseMorphTarget(int* pCurrentBrowseMorphTargetIndices, int morphRegion)
{
    for (int i = 0; i < ERModel::kMorphTargetsPerRegion; i++)
    {
        int idx = morphRegion * ERModel::kMorphTargetsPerRegion + i;
        int currentBrowseMorphTargetIndex = pCurrentBrowseMorphTargetIndices[i];
        if (currentBrowseMorphTargetIndex != -1 && m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex] &&
            !m_userSelectedMorphTargetArray[idx])
        {
            m_userSelectedMorphTargetArray[idx] = m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex];
            m_currentBrowseMorphTargetArray[currentBrowseMorphTargetIndex] = NULL;
        }
    }
}

#pragma pop

void ESubModelShader::ResetStripsMorph()
{
    int numVerts;
    int numStrips = m_stripsMorph.GetSize();
    if (numStrips == 0)
    {
        return;
    }
    for (int i = 0; i < numStrips; i++)
    {
        numVerts = m_stripsMorph[i].nVerts;
        if (m_flags & E_SMS_FIXED_POINT)
        {
            memset(m_stripsMorph[i].vertPositions, 0, numVerts << 3);
        }
        else
        {
            memset(m_stripsMorph[i].vertPositions, 0, numVerts * (kFloatsPerPosition * sizeof(float)));
        }
    }
}

bool ESubModelShader::BuildDisplayListStripsMorph()
{
    EVec3 vertSrc;
    EVec3 vertDelta;
    EVec3 vertDst;
    int c;

    for (int i = 0; i < m_stripsMorph.GetSize(); i++)
    {
        for (int j = 0; j < (int)m_stripsMorph[i].nVerts; j++)
        {
            if (m_flags & E_SMS_FIXED_POINT)
            {
                signed short* srcVertList = &((signed short*)m_strips[i].vertPositions)[j * 4];
                signed short* dstVertList = &((signed short*)m_stripsMorph[i].vertPositions)[j * 4];
                vertSrc = EVec3(kModelFixedToFloat * srcVertList[0], kModelFixedToFloat * srcVertList[1],
                                kModelFixedToFloat * srcVertList[2]);
                vertDelta = EVec3(kModelFixedToFloat * dstVertList[0], kModelFixedToFloat * dstVertList[1],
                                  kModelFixedToFloat * dstVertList[2]);

                vertDst = vertSrc + vertDelta;
                dstVertList[0] = (signed short)(kModelFloatToFixed * vertDst[0]);
                dstVertList[1] = (signed short)(kModelFloatToFixed * vertDst[1]);
                dstVertList[2] = kModelFloatToFixed * vertDst[2];
                dstVertList[3] = srcVertList[3];
            }
            else
            {
                float* srcVertList = &((float*)m_strips[i].vertPositions)[j * 4];
                float* dstVertList = &((float*)m_stripsMorph[i].vertPositions)[j * 4];
                vertSrc = EVec3(srcVertList[0], srcVertList[1], srcVertList[2]);
                vertDelta = EVec3(dstVertList[0], dstVertList[1], dstVertList[2]);

                vertDst = vertSrc + vertDelta;
                dstVertList[0] = vertDst[0];
                dstVertList[1] = vertDst[1];
                dstVertList[2] = vertDst[2];
                dstVertList[3] = srcVertList[3];
            }
        }
    }

    if (m_stripsMorph.GetSize())
    {
        if (m_pDL)
        {
            _pGfx->Destroy(m_pDL);
            m_pDL = NULL;
        }

        int nTris = 0;
        ERC* prc = _pGfx->Open(RC_RETAINED);
        prc->m_rcName = "ESubModelShader::BuildDisplayListStripsMorph";
        for (c = 0; c < m_stripsMorph.GetSize(); c++)
        {
            CreateVertexMorphRCPrimitive(m_stripsMorph[c].stripLength, prc, &m_stripsMorph[c]);
        }

#if defined(EA_PLATFORM_REVOLUTION)
        ((ENgcRC*)prc)->VertexMorphAndSyncCacheEnd();
#endif
        for (c = 0; c < m_stripsMorph.GetSize(); c++)
        {
            if (m_stripsMorph[c].matricesDL)
            {
                for (unsigned int d = 0; d < m_stripsMorph[c].cMatrices; d++)
                {
                    prc->ModelMatrixIndex(d, m_stripsMorph[c].mIndices[d]);
                }
            }
            nTris += CreateRCPrimitive(m_stripsMorph[c].stripLength, prc, &m_stripsMorph[c], true, false, true);
        }

        m_pDL = _pGfx->Close(prc);
        return true;
    }

    return false;
}

static inline EVec3 Weighted(const EVec3& vDelta, const float& weight) { return vDelta * weight; }

bool ESubModelShader::ApplyMorphTargetsToStripsMorph(float* currentBrowseMorphTargetWeightArray,
                                                     float* userSelectedMorphTargetWeightArray)
{
    EVec3 vertDelta(0.0f, 0.0f, 0.0f);
    EVec3 vertDst(0.0f, 0.0f, 0.0f);

    int i;
    int j;
    int k;
    for (i = 0; i < m_stripsMorph.GetSize(); i++)
    {
        for (j = 0; j < (int)m_stripsMorph[i].nVerts; j++)
        {
            if (m_flags & E_SMS_FIXED_POINT)
            {
                signed short* dstVertList = &((signed short*)m_stripsMorph[i].vertPositions)[j * 4];
                vertDst[0] = kModelFixedToFloat * dstVertList[0];
                vertDst[1] = kModelFixedToFloat * dstVertList[1];
                vertDst[2] = kModelFixedToFloat * dstVertList[2];

                for (k = 0; k < m_currentBrowseMorphTargetArraySize; k++)
                {
                    if (currentBrowseMorphTargetWeightArray[k] == 0.0f || !m_currentBrowseMorphTargetArray[k])
                    {
                        continue;
                    }

                    signed short* targetVertList =
                        &((signed short*)m_currentBrowseMorphTargetArray[k]->m_strips[i].vertPositions)[j * 4];
                    vertDelta = EVec3(kModelFixedToFloat * targetVertList[0], kModelFixedToFloat * targetVertList[1],
                                      kModelFixedToFloat * targetVertList[2]);
                    vertDst += Weighted(vertDelta, currentBrowseMorphTargetWeightArray[k]);
                }

                for (k = 0; k < m_userSelectedMorphTargetArraySize; k++)
                {
                    if (userSelectedMorphTargetWeightArray[k] == 0.0f || !m_userSelectedMorphTargetArray[k])
                    {
                        continue;
                    }

                    signed short* targetVertList =
                        &((signed short*)m_userSelectedMorphTargetArray[k]->m_strips[i].vertPositions)[j * 4];
                    vertDelta = EVec3(kModelFixedToFloat * targetVertList[0], kModelFixedToFloat * targetVertList[1],
                                      kModelFixedToFloat * targetVertList[2]);
                    vertDst += Weighted(vertDelta, userSelectedMorphTargetWeightArray[k]);
                }

                dstVertList[0] = (signed short)(kModelFloatToFixed * vertDst[0]);
                dstVertList[1] = (signed short)(kModelFloatToFixed * vertDst[1]);
                dstVertList[2] = kModelFloatToFixed * vertDst[2];
            }
            else
            {
                float* dstVertList = &((float*)m_stripsMorph[i].vertPositions)[j * 4];
                vertDst[0] = dstVertList[0];
                vertDst[1] = dstVertList[1];
                vertDst[2] = dstVertList[2];

                for (k = 0; k < m_currentBrowseMorphTargetArraySize; k++)
                {
                    if (currentBrowseMorphTargetWeightArray[k] == 0.0f || !m_currentBrowseMorphTargetArray[k])
                    {
                        continue;
                    }

                    float* targetVertList =
                        &((float*)m_currentBrowseMorphTargetArray[k]->m_strips[i].vertPositions)[j * 4];
                    vertDelta = EVec3(targetVertList[0], targetVertList[1], targetVertList[2]);
                    vertDst += Weighted(vertDelta, currentBrowseMorphTargetWeightArray[k]);
                }

                for (k = 0; k < m_userSelectedMorphTargetArraySize; k++)
                {
                    if (userSelectedMorphTargetWeightArray[k] == 0.0f || !m_userSelectedMorphTargetArray[k])
                    {
                        continue;
                    }

                    float* targetVertList =
                        &((float*)m_userSelectedMorphTargetArray[k]->m_strips[i].vertPositions)[j * 4];
                    vertDelta = EVec3(targetVertList[0], targetVertList[1], targetVertList[2]);
                    vertDst += Weighted(vertDelta, userSelectedMorphTargetWeightArray[k]);
                }

                dstVertList[0] = vertDst[0];
                dstVertList[1] = vertDst[1];
                dstVertList[2] = vertDst[2];
            }
        }
    }

    return true;
}

bool ESubModelShader::CreateLatticeList(TArray<BSplineVolume, TArrayERModelAllocator>* volumeList)
{
    if (volumeList->GetSize() == 0)
    {
        return false;
    }

    int* idList = (int*)_modelman.Alloc(volumeList->GetSize() * sizeof(*idList), 16);
    if (m_latticeList)
    {
        for (int i = 0; i < m_numVolumes; i++)
        {
            if (m_latticeList[i].vertList)
            {
                _modelman.Free(m_latticeList[i].vertList);
                m_latticeList[i].vertList = NULL;
            }
        }
        _modelman.Free(m_latticeList);
    }

    m_numVolumes = 0;
    bool found;
    for (int h = 0; h < volumeList->GetSize(); h++)
    {
        found = false;
        for (int i = 0; i < m_strips.GetSize(); i++)
        {
            if (!m_strips[i].vertColors)
            {
                continue;
            }
            for (int j = 0; j < (int)m_strips[i].nVerts; j++)
            {
                if (m_strips[i].vertColors[j * 4] &&
                    (unsigned char)(*volumeList)[h].GetId() == m_strips[i].vertColors[j * 4] * 2)
                {
                    found = true;
                    break;
                }
            }

            if (found)
            {
                idList[m_numVolumes] = h;
                m_numVolumes++;
                break;
            }
        }
    }

    if (m_numVolumes == 0)
    {
        _modelman.Free(idList);
        return false;
    }

    m_latticeList = (_LatticeNode*)_modelman.Alloc(m_numVolumes * sizeof(*m_latticeList), 16);
    memset(m_latticeList, 0, m_numVolumes * sizeof(*m_latticeList));

    for (int i = 0; i < m_numVolumes; i++)
    {
        m_latticeList[i].lattice = &(*volumeList)[idList[i]];
    }
    _modelman.Free(idList);
    return true;
}

void ESubModelShader::AllocateLatticeParameterVerts()
{
    int i;
    for (i = 0; i < m_strips.GetSize(); i++)
    {
        if (!m_strips[i].vertColors)
        {
            continue;
        }

        for (int j = 0; j < (int)m_strips[i].nVerts; j++)
        {
            if (!m_strips[i].vertColors[j * 4])
            {
                continue;
            }

            for (int k = 0; k < m_numVolumes; k++)
            {
                if ((unsigned char)m_latticeList[k].lattice->GetId() == m_strips[i].vertColors[j * 4] * 2)
                {
                    m_latticeList[k].numVerts++;
                    break;
                }
            }
        }
    }

    for (int i = 0; i < m_numVolumes; i++)
    {
        if (m_latticeList[i].vertList)
        {
            _modelman.Free(m_latticeList[i].vertList);
            m_latticeList[i].vertList = NULL;
        }
        if (m_latticeList[i].numVerts)
        {
            m_latticeList[i].vertList =
                (_UVWNode*)_modelman.Alloc(m_latticeList[i].numVerts * sizeof(*m_latticeList[i].vertList), 16);
            memset(m_latticeList[i].vertList, 0, m_latticeList[i].numVerts * sizeof(*m_latticeList[i].vertList));
            m_latticeList[i].numVerts = 0;
        }
    }
}

void ESubModelShader::CreateLatticeParameterVerts(TArray<BSplineVolume, TArrayERModelAllocator>* volumeList)
{
    EVec3 vert;
    if (!CreateLatticeList(volumeList))
    {
        return;
    }

    AllocateLatticeParameterVerts();
    for (int i = 0; i < m_strips.GetSize(); i++)
    {
        if (!m_strips[i].vertColors)
        {
            continue;
        }

        for (int j = 0; j < (int)m_strips[i].nVerts; j++)
        {
            if (!m_strips[i].vertColors[j * 4])
            {
                continue;
            }

            for (int k = 0; k < m_numVolumes; k++)
            {
                if ((unsigned char)m_latticeList[k].lattice->GetId() != m_strips[i].vertColors[j * 4] * 2)
                {
                    continue;
                }

                if (m_flags & E_SMS_FIXED_POINT)
                {
                    signed short* vertList = &((signed short*)m_strips[i].vertPositions)[j * 4];
                    m_latticeList[k].vertList[m_latticeList[k].numVerts].vertIdx =
                        (i << _UVWNode::kStripIndexShift) | j;
                    vert = EVec3(kModelFixedToFloat * vertList[0], kModelFixedToFloat * vertList[1],
                                 kModelFixedToFloat * vertList[2]);
                }
                else
                {
                    float* vertList = &((float*)m_strips[i].vertPositions)[j * 4];
                    m_latticeList[k].vertList[m_latticeList[k].numVerts].vertIdx =
                        (i << _UVWNode::kStripIndexShift) | j;
                    vert = EVec3(vertList[0], vertList[1], vertList[2]);
                }

                m_latticeList[k].vertList[m_latticeList[k].numVerts].uvw = m_latticeList[k].lattice->ParameterizeVert(
                    vert, m_latticeList[k].vertList[m_latticeList[k].numVerts].cell);
                m_latticeList[k].numVerts++;
                break;
            }
        }
    }

    if (m_stripsMorph.GetSize() == 0)
    {
        AllocateStripsMorph();
        ResetStripsMorph();
    }

    for (int i = 0; i < m_strips.GetSize(); i++)
    {
        m_stripsMorph[i].vertColors = NULL;
    }
}

void ESubModelShader::ApplyLatticesToStripsMorph()
{
    EVec3 vertDelta;
    EVec3 vertSrc;
    EVec3 vertNew;

    for (int i = 0; i < m_numVolumes; i++)
    {
        for (int j = 0; j < m_latticeList[i].numVerts; j++)
        {
            vertNew = m_latticeList[i].lattice->GetPosition(&m_latticeList[i].vertList[j].uvw,
                                                            m_latticeList[i].vertList[j].cell);
            int stripIdx = m_latticeList[i].vertList[j].vertIdx >> _UVWNode::kStripIndexShift;
            int vertIdx = m_latticeList[i].vertList[j].vertIdx & _UVWNode::kVertIndexMask;

            if (m_flags & E_SMS_FIXED_POINT)
            {
                signed short* vertDstList = &((signed short*)m_stripsMorph[stripIdx].vertPositions)[vertIdx * 4];
                signed short* vertSrcList = &((signed short*)m_strips[stripIdx].vertPositions)[vertIdx * 4];
                vertSrc = EVec3(kModelFixedToFloat * vertSrcList[0], kModelFixedToFloat * vertSrcList[1],
                                kModelFixedToFloat * vertSrcList[2]);
                vertDelta = EVec3(kModelFixedToFloat * vertDstList[0], kModelFixedToFloat * vertDstList[1],
                                  kModelFixedToFloat * vertDstList[2]);

                vertDelta = vertDelta + (vertNew - vertSrc);
                vertDstList[0] = kModelFloatToFixed * vertDelta[0];
                vertDstList[1] = kModelFloatToFixed * vertDelta[1];
                vertDstList[2] = kModelFloatToFixed * vertDelta[2];
            }
            else
            {
                float* vertDstList = &((float*)m_stripsMorph[stripIdx].vertPositions)[vertIdx * 4];
                float* vertSrcList = &((float*)m_strips[stripIdx].vertPositions)[vertIdx * 4];
                vertSrc = EVec3(vertSrcList[0], vertSrcList[1], vertSrcList[2]);
                vertDelta = EVec3(vertDstList[0], vertDstList[1], vertDstList[2]);

                vertDelta = vertDelta + (vertNew - vertSrc);
                vertDstList[0] = vertDelta[0];
                vertDstList[1] = vertDelta[1];
                vertDstList[2] = vertDelta[2];
            }
        }
    }
}

void ESubModelShader::BuildDisplayList(ESMBuildDisplayListData* pD)
{
    bool wallMode = pD->pMdfData->isWall;
    float minX = pD->minX;
    float maxX = pD->maxX;
    int c;

    if (m_pDL)
    {
        _pGfx->Destroy(m_pDL);
        m_pDL = NULL;
    }
    int nTris = 0;
    ERC* prc = _pGfx->Open(RC_RETAINED);
    prc->m_rcName = pD->pOwner;

    bool useUnoptimizedFlexRenderer = false;
    if (m_pRShader->GetShader())
    {
        useUnoptimizedFlexRenderer = m_pRShader->GetShader()->m_sd.rp[0].textureGen != E_TEXGEN_UV0 &&
                                     m_pRShader->GetShader()->m_sd.rp[0].textureGen != E_TEXGEN_UNKNOWN2 &&
                                     m_pRShader->GetShader()->m_sd.rp[0].textureGen != E_TEXGEN_REFLECTION;
    }

    prc->EnableColorModulation(useUnoptimizedFlexRenderer);
    for (c = 0; c < m_strips.GetSize(); c++)
    {
        CreateVertexMorphRCPrimitive(m_strips[c].stripLength, prc, &m_strips[c]);
    }
#if defined(EA_PLATFORM_REVOLUTION)
    ((ENgcRC*)prc)->VertexMorphAndSyncCacheEnd();
#endif

    for (c = 0; c < m_strips.GetSize(); c++)
    {
        if (m_strips[c].matricesDL)
        {
            for (unsigned int d = 0; d < m_strips[c].cMatrices; d++)
            {
                prc->ModelMatrixIndex(d, m_strips[c].mIndices[d]);
            }
        }

        if (wallMode)
        {
            unsigned char* vertWeights = (unsigned char*)_pGfx->AllocVertexData(m_strips[c].nVerts * kBytesPerWeights);
            for (unsigned int i = 0; i < m_strips[c].nVerts; i++)
            {
                float x = ((const short*)m_strips[c].vertPositions)[i * 4];
                x = (x - minX) * (1.0f / (maxX - minX));
                if (x <= 0.0f)
                {
                    x = 0.0f;
                }
                else if (x >= 1.0f)
                {
                    x = 1.0f;
                }

                unsigned char weight = 255.0f * x;
                unsigned char invWeight = 255 - weight;
                vertWeights[i * 4 + 0] = weight;
                vertWeights[i * 4 + 1] = weight;
                vertWeights[i * 4 + 2] = invWeight;
                vertWeights[i * 4 + 3] = invWeight;
            }

            if (m_strips[c].vertWeights)
            {
                _pGfx->FreeVertexData(m_strips[c].vertWeights);
            }
            m_strips[c].vertWeights = vertWeights;
        }

        nTris += CreateRCPrimitive(m_strips[c].stripLength, prc, &m_strips[c], true, wallMode, true);
    }

    prc->EnableColorModulation(false);
    m_pDL = _pGfx->Close(prc);

    EShader* pShader = m_pRShader->GetShader();
    if (pShader)
    {
        pD->blHasAlphaShader_out |= pShader->IsAlphaShader();
    }
}

void ESubModelShader::BuildDisplayList(bool, const char* owner, bool wallMode, float minX, float maxX)
{
    int nTris;
    if (m_pDL)
    {
        _pGfx->Destroy(m_pDL);
        m_pDL = NULL;
    }
    nTris = 0;
    ERC* prc = _pGfx->Open(RC_RETAINED);
    prc->m_rcName = owner;

    bool useUnoptimizedFlexRenderer = false;
    if (m_pRShader->GetShader())
    {
        useUnoptimizedFlexRenderer = m_pRShader->GetShader()->m_sd.rp[0].textureGen != E_TEXGEN_UV0 &&
                                     m_pRShader->GetShader()->m_sd.rp[0].textureGen != E_TEXGEN_UNKNOWN2 &&
                                     m_pRShader->GetShader()->m_sd.rp[0].textureGen != E_TEXGEN_REFLECTION;
    }

    prc->EnableColorModulation(useUnoptimizedFlexRenderer);
    for (int c = 0; c < m_strips.GetSize(); c++)
    {
        if (m_strips[c].matricesDL)
        {
            for (unsigned int d = 0; d < m_strips[c].cMatrices; d++)
            {
                prc->ModelMatrixIndex(d, m_strips[c].mIndices[d]);
            }
        }

        if (wallMode)
        {
            unsigned char* vertWeights = (unsigned char*)_pGfx->AllocVertexData(m_strips[c].nVerts * kBytesPerWeights);
            for (unsigned int i = 0; i < m_strips[c].nVerts; i++)
            {
                float x = ((const short*)m_strips[c].vertPositions)[i * 4];
                x = (x - minX) * (1.0f / (maxX - minX));
                if (x <= 0.0f)
                {
                    x = 0.0f;
                }
                else if (x >= 1.0f)
                {
                    x = 1.0f;
                }

                unsigned char weight = 255.0f * x;
                unsigned char invWeight = 255 - weight;
                vertWeights[i * 4 + 0] = weight;
                vertWeights[i * 4 + 1] = weight;
                vertWeights[i * 4 + 2] = invWeight;
                vertWeights[i * 4 + 3] = invWeight;
            }

            if (m_strips[c].vertWeights)
            {
                _pGfx->FreeVertexData(m_strips[c].vertWeights);
            }
            m_strips[c].vertWeights = vertWeights;
        }

        nTris += CreateRCPrimitive(m_strips[c].stripLength, prc, &m_strips[c], true, wallMode, true);
    }

    prc->EnableColorModulation(false);
    m_pDL = _pGfx->Close(prc);
}

void ESubModelShader::GetMinMaxX(float* pMin, float* pMax)
{
    int c;
    signed short* pos;
    for (c = 0; c < m_strips.GetSize(); c++)
    {
        pos = (signed short*)m_strips[c].vertPositions;
        for (unsigned int v = 0; v < m_strips[c].nVerts; v++)
        {
            float x = pos[v * 4];
            if (x <= *pMin)
            {
                *pMin = x;
            }
            if (x >= *pMax)
            {
                *pMax = x;
            }
        }
    }
}

bool ESubModelShader::CanColorBeModified() { return false; }

void ESubModelShader::TransformModelUV(const EVec2& scale,
                                       const EVec2& translate,
                                       unsigned int shaderId,
                                       const EVec2& scale2,
                                       const EVec2& translate2,
                                       bool bRebuild,
                                       bool bTranslate)
{
    float scale_x = scale.x;
    float scale_y = scale.y;
    float translate_x = translate.x;
    float translate_y = translate.y;
    bool dualUVs;

    if (m_shaderId == shaderId)
    {
        scale_x = scale2.x;
        scale_y = scale2.y;
        translate_x = translate2.x;
        translate_y = translate2.y;
    }
    if (1.0f == scale_x && 1.0f == scale_y && 0.0f == translate_x && 0.0f == translate_y)
    {
        return;
    }

    dualUVs = (m_flags & E_SMS_DUAL_TEXCOORDS) != 0;
    int uvSize = 2;
    if (dualUVs)
    {
        uvSize = 4;
    }

    if (m_flags & E_SMS_FIXED_POINT)
    {
        for (int stripIdx = 0; stripIdx < m_strips.GetSize(); stripIdx++)
        {
            signed short* tcs = (signed short*)m_strips[stripIdx].vertTcs;
            if (!tcs)
            {
                continue;
            }

            float u;
            float v;
            for (unsigned int vertIdx = 0; vertIdx < m_strips[stripIdx].nVerts; vertIdx++)
            {
                if (bTranslate)
                {
                    u = tcs[vertIdx * uvSize] * kModelFixedToFloat;
                    u = translate_x + scale_x * u;
                    tcs[vertIdx * uvSize] = kModelFloatToFixed * u;

                    v = tcs[vertIdx * uvSize + 1] * kModelFixedToFloat;
                    v = translate_y + scale_y * v;
                    tcs[vertIdx * uvSize + 1] = kModelFloatToFixed * v;
                }
                else
                {
                    u = tcs[vertIdx * uvSize] * kModelFixedToFloat;
                    u = scale_x * u;
                    tcs[vertIdx * uvSize] = kModelFloatToFixed * u;

                    v = tcs[vertIdx * uvSize + 1] * kModelFixedToFloat;
                    v = scale_y * v;
                    tcs[vertIdx * uvSize + 1] = kModelFloatToFixed * v;
                }

                if (dualUVs)
                {
                    float u2 = tcs[vertIdx * uvSize + 2] * kModelFixedToFloat;
                    u2 = translate_x + scale_x * u2;
                    tcs[vertIdx * uvSize + 2] = kModelFloatToFixed * u2;

                    float v2 = tcs[vertIdx * uvSize + 3] * kModelFixedToFloat;
                    v2 = translate_y + scale_y * v2;
                    tcs[vertIdx * uvSize + 3] = kModelFloatToFixed * v2;
                }
            }
        }
    }
    else
    {
        for (int stripIdx = 0; stripIdx < m_strips.GetSize(); stripIdx++)
        {
            float* tcs = (float*)m_strips[stripIdx].vertTcs;
            if (!tcs)
            {
                continue;
            }

            float u;
            float v;
            for (unsigned int vertIdx = 0; vertIdx < m_strips[stripIdx].nVerts; vertIdx++)
            {
                if (bTranslate)
                {
                    u = tcs[vertIdx * uvSize];
                    u = translate_x + scale_x * u;
                    tcs[vertIdx * uvSize] = u;

                    v = tcs[vertIdx * uvSize + 1];
                    v = translate_y + scale_y * v;
                    tcs[vertIdx * uvSize + 1] = v;
                }
                else
                {
                    u = tcs[vertIdx * uvSize];
                    u = scale_x * u;
                    tcs[vertIdx * uvSize] = u;

                    v = tcs[vertIdx * uvSize + 1];
                    v = scale_y * v;
                    tcs[vertIdx * uvSize + 1] = v;
                }

                if (dualUVs)
                {
                    float u2 = tcs[vertIdx * uvSize + 2];
                    u2 = translate_x + scale_x * u2;
                    tcs[vertIdx * uvSize + 2] = u2;

                    float v2 = tcs[vertIdx * uvSize + 3];
                    v2 = translate_y + scale_y * v2;
                    tcs[vertIdx * uvSize + 3] = v2;
                }
            }
        }
    }

    if (m_pParent && m_pParent->m_pParent && !m_pParent->m_pParent->m_mdfData.morphTarget)
    {
        BuildDisplayList(bRebuild, "", false, 0.0f, 0.0f);
    }
}

static bool _RayTriIntersection(const EVec3& ray_pos,
                                const EVec3& ray_dir,
                                const EVec3& V0,
                                const EVec3& V1,
                                const EVec3& V2,
                                float& hit_dist,
                                EVec3& hit_pos,
                                bool bBackfaces)
{
    EVec3 v0v1;
    EVec3 v0v2;
    EVec3 normal;
    EVec3 P;

    bool inter = false;
    v0v1 = V1 - V0;
    v0v2 = V2 - V0;
    normal = v0v1 / v0v2;

    float d = -(V0 * normal);
    float NdD = normal * ray_dir;
    if (fabsf(NdD) < kRayTriEpsilon)
    {
        return false;
    }
    if (!bBackfaces && NdD > 0.0f)
    {
        return false;
    }

    float t = -(d + normal * ray_pos) / NdD;
    if (t <= 0.0f)
    {
        return false;
    }
    if (t > hit_dist)
    {
        return false;
    }

    P.x = ray_pos.x + ray_dir.x * t;
    P.y = ray_pos.y + ray_dir.y * t;
    P.z = ray_pos.z + ray_dir.z * t;

    int i1;
    int i2;
    if (fabsf(normal[0]) >= fabsf(normal[1]) && fabsf(normal[0]) >= fabsf(normal[2]))
    {
        i1 = 1;
        i2 = 2;
    }
    else if (fabsf(normal[1]) >= fabsf(normal[0]) && fabsf(normal[1]) >= fabsf(normal[2]))
    {
        i1 = 0;
        i2 = 2;
    }
    else
    {
        i1 = 0;
        i2 = 1;
    }

    float u0, u1, u2, v0;
    u0 = P[i1] - V0[i1];
    v0 = P[i2] - V0[i2];
    u1 = V1[i1] - V0[i1];
    u2 = V2[i1] - V0[i1];
    float v1 = V1[i2] - V0[i2];
    float v2 = V2[i2] - V0[i2];

    float alpha;
    float beta;
    if (fabsf(u1) < kRayTriEpsilon)
    {
        beta = u0 / u2;
        if (beta >= 0.0f && beta <= 1.0f)
        {
            alpha = (v0 - beta * v2) / v1;
            inter = alpha >= 0.0f && alpha + beta <= 1.0f;
        }
    }
    else
    {
        beta = (v0 * u1 - u0 * v1) / (v2 * u1 - u2 * v1);
        if (beta >= 0.0f && beta <= 1.0f)
        {
            alpha = (u0 - beta * u2) / u1;
            inter = alpha >= 0.0f && alpha + beta <= 1.0f;
        }
    }

    if (inter)
    {
        hit_dist = t;
        hit_pos = P;
    }

    return inter;
}

bool ESubModelShader::RaycastIntersectionStripLast(ESMSStrip* pStrip,
                                                   const EVec3& ray_pos,
                                                   const EVec3& ray_dir,
                                                   EVec3& hit_pos,
                                                   float& hit_dist,
                                                   RaycastLastHit* lastHit)
{
    if (!lastHit || !lastHit->bReallyHit || !lastHit->iVert)
    {
        return false;
    }

    bool bIndexed = (m_flags & E_SMS_INDEXED) != 0;
    if ((m_flags & E_SMS_FIXED_POINT) && bIndexed)
    {
        unsigned short* pIndicies = pStrip->vertIndices;
        signed short* pPositions = (signed short*)pStrip->vertPositions;
        unsigned int indexStride = pStrip->indexStride;
        unsigned int offset = lastHit->iVert - 2;

        unsigned short idx[RaycastLastHit::kNumTriangleVerts];
        idx[0] = pIndicies[offset * indexStride];
        idx[1] = pIndicies[(offset + 1) * indexStride];
        idx[2] = pIndicies[(offset + 2) * indexStride];

        EVec3 Vs[RaycastLastHit::kNumTriangleVerts];
        Vs[0].x = kModelFixedToFloat * pPositions[idx[0] * 4];
        Vs[0].y = kModelFixedToFloat * pPositions[idx[0] * 4 + 1];
        Vs[0].z = kModelFixedToFloat * pPositions[idx[0] * 4 + 2];
        Vs[1].x = kModelFixedToFloat * pPositions[idx[1] * 4];
        Vs[1].y = kModelFixedToFloat * pPositions[idx[1] * 4 + 1];
        Vs[1].z = kModelFixedToFloat * pPositions[idx[1] * 4 + 2];
        Vs[2].x = kModelFixedToFloat * pPositions[idx[2] * 4];
        Vs[2].y = kModelFixedToFloat * pPositions[idx[2] * 4 + 1];
        Vs[2].z = kModelFixedToFloat * pPositions[idx[2] * 4 + 2];

        if (_RayTriIntersection(ray_pos, ray_dir, Vs[0], Vs[1], Vs[2], hit_dist, hit_pos, true))
        {
            return true;
        }
    }

    return false;
}

bool ESubModelShader::RaycastIntersectionStrip(ESMSStrip* pStrip,
                                               const EVec3& ray_pos,
                                               const EVec3& ray_dir,
                                               EVec3& hit_pos,
                                               float& hit_dist,
                                               bool bFirst,
                                               RaycastLastHit* lastHit)
{
    bool bHit = false;
    bool bIndexed = (m_flags & E_SMS_INDEXED) != 0;
    if ((m_flags & E_SMS_FIXED_POINT) && bIndexed)
    {
        unsigned short* pIndicies = pStrip->vertIndices;
        signed short* pPositions = (signed short*)pStrip->vertPositions;
        unsigned short* pFlags = pStrip->vertFlags;
        unsigned int nIndicies = pStrip->nIndices;
        unsigned int indexStride = pStrip->indexStride;

        EVec3 Verts[RaycastLastHit::kNumTriangleVerts];
        Verts[0].x = kModelFixedToFloat * pPositions[pIndicies[0] * 4];
        Verts[0].y = kModelFixedToFloat * pPositions[pIndicies[0] * 4 + 1];
        Verts[0].z = kModelFixedToFloat * pPositions[pIndicies[0] * 4 + 2];
        Verts[1].x = kModelFixedToFloat * pPositions[pIndicies[indexStride] * 4];
        Verts[1].y = kModelFixedToFloat * pPositions[pIndicies[indexStride] * 4 + 1];
        Verts[1].z = kModelFixedToFloat * pPositions[pIndicies[indexStride] * 4 + 2];

        for (unsigned int iVert = 2; iVert < nIndicies; iVert++)
        {
            unsigned short idx = pIndicies[iVert * indexStride];
            Verts[iVert % RaycastLastHit::kNumTriangleVerts].x = kModelFixedToFloat * pPositions[idx * 4];
            Verts[iVert % RaycastLastHit::kNumTriangleVerts].y = kModelFixedToFloat * pPositions[idx * 4 + 1];
            Verts[iVert % RaycastLastHit::kNumTriangleVerts].z = kModelFixedToFloat * pPositions[idx * 4 + 2];

            if (!_RayTriIntersection(ray_pos, ray_dir, Verts[(iVert - 2) % RaycastLastHit::kNumTriangleVerts],
                                     Verts[(iVert - 1) % RaycastLastHit::kNumTriangleVerts],
                                     Verts[iVert % RaycastLastHit::kNumTriangleVerts], hit_dist, hit_pos, true))
            {
                continue;
            }

            bHit = true;
            if (lastHit)
            {
                lastHit->iVert = iVert;
                if (pFlags)
                {
                    lastHit->polyFlags = pFlags[iVert];
                }
            }

            if (bFirst)
            {
                return true;
            }
        }
    }

    return bHit;
}

bool ESubModelShader::RaycastIntersection(const EVec3& ray_pos,
                                          const EVec3& ray_dir,
                                          EVec3& hit_pos,
                                          float& hit_dist,
                                          bool bFirst,
                                          bool bIgnoreLast,
                                          RaycastLastHit* lastHit)
{
    bool bHit = false;
    if (lastHit && lastHit->iStrip != -1 && !bIgnoreLast)
    {
        if (RaycastIntersectionStripLast(&m_strips[lastHit->iStrip], ray_pos, ray_dir, hit_pos, hit_dist, lastHit))
        {
            return true;
        }
        if (RaycastIntersectionStrip(&m_strips[lastHit->iStrip], ray_pos, ray_dir, hit_pos, hit_dist, bFirst, lastHit))
        {
            return true;
        }
    }

    for (int iStrip = 0; iStrip < m_strips.GetSize(); iStrip++)
    {
        if (lastHit && lastHit->iStrip == iStrip && !bIgnoreLast)
        {
            continue;
        }
        if (!RaycastIntersectionStrip(&m_strips[iStrip], ray_pos, ray_dir, hit_pos, hit_dist, bFirst, lastHit))
        {
            continue;
        }

        bHit = true;
        if (lastHit)
        {
            lastHit->iStrip = iStrip;
        }

        if (bFirst)
        {
            return true;
        }
    }

    return bHit;
}
