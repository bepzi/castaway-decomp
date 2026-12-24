#include "common/engine/graphics/edlentry.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_dl.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_lights.h"
#include "common/engine/graphics/egevert.h"
#include "common/engine/graphics/egepackedparticle.h"
#include "common/base/core/e_vec2.h"

#if defined(EA_PLATFORM_REVOLUTION)
static const int kDLDataAlign = 32;
#else
static const int kDLDataAlign = 16;
#endif
static const int kNumBoxStripVerts = 10;

ERC::ERC()
{
    m_nSegs = 0;
    m_nOpen = 0;

    for (int i = 0; i < kNumMatrixIndices; i++)
    {
        m_matrixIndices[i] = E_MODELMATRIX_UNSET;
    }

    m_matrixIndicesChanged = false;
    m_matrixList = NULL;
    m_matrixListCount = 0;
    m_matrixListChanged = false;
    m_pCopyDataCB = NULL;
    m_pCopyDataCBUserData = NULL;
}

ERC::~ERC() {}

void ERC::Init(RCMode mode)
{
    m_mode = mode;
    SetVertexMorphingOnOrOff(true);
    m_pdl = _pGfx->AllocDL(mode);

    void* pNewSeg = AllocFlushable(kDLSegmentSize, kDLDataAlign);
    m_nSegs++;
    m_pdl->m_pStart = (EDLEntry*)pNewSeg;
    m_nEntriesLeftInSeg = kDLSegmentEntries;
    m_pEntry = (EDLEntry*)pNewSeg;

    m_anyCommands = false;
    m_closed = false;
    m_nOpen = 0;
    m_lastCommand = E_COMMANDCLASS_DEFAULT;
    m_highestReferencedMatrixIndex = -1;
}

void ERC::BeginCommand(int command, int)
{
    int lastCommand = m_lastCommand;
    m_lastCommand = command;
    if (lastCommand == E_COMMANDCLASS_MATRIX && command != E_COMMANDCLASS_MATRIX)
    {
        FlushQueuedMatrices();
    }
    if (command == E_COMMANDCLASS_GEOMETRY && lastCommand != E_COMMANDCLASS_GEOMETRY)
    {
        GeometrySetup();
    }
    if (command != E_COMMANDCLASS_MATRIX || lastCommand != command)
    {
        m_nOpen++;
    }
}

void ERC::Send()
{
    if (!m_anyCommands || m_closed)
    {
        return;
    }

    Terminate();
    EAllocGroup tag(kDLSegmentSize);
    tag.MoveContents(m_pdl->m_allocGroup);

    _pGfx->Execute(m_pdl, true);
    m_pdl = NULL;
    Init(RC_IMMEDIATE);
    m_pdl->m_allocGroup.MoveContents(tag);

    void* pNewSeg = AllocFlushable(kDLSegmentSize, kDLDataAlign);
    m_pdl->m_pStart = (EDLEntry*)pNewSeg;
    m_pEntry = (EDLEntry*)pNewSeg;
}

EDLEntry* ERC::NewEntry(int count)
{
    EDLEntry* pNewEntry;
    if (m_nEntriesLeftInSeg > count)
    {
        pNewEntry = m_pEntry;
        m_nEntriesLeftInSeg -= count;
        m_pEntry += count;
    }
    else
    {
        EDLEntry* pNewSeg = (EDLEntry*)AllocFlushable(kDLSegmentSize, kDLDataAlign);
        if (pNewSeg)
        {
            m_nSegs++;
            pNewEntry = pNewSeg;
            Connect(m_pEntry, pNewSeg);
            m_pEntry = pNewSeg + count;
            m_nEntriesLeftInSeg = kDLSegmentEntries - count;
        }
        else
        {
            m_pEntry = NULL;
            return NULL;
        }
    }

    return pNewEntry;
}

void ERC::Connect(EDLEntry* pFrom, EDLEntry* pTo)
{
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)pFrom;
    p->command = E_DL_GOTO;
    p->dw[0] = (unsigned int)pTo;
}

void ERC::TriStrip(const EGEVert* pVerts, int nVerts)
{
    if (nVerts == 0)
    {
        return;
    }

    EGEVert* vertsCopy = (EGEVert*)AllocAndCopy(pVerts, nVerts * sizeof(*vertsCopy));
    BeginCommand(E_COMMANDCLASS_GEOMETRY, 1);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* p = (EDLEntryCommandU16andU32*)NewEntry(1);
    p->command = E_DL_TRI_STRIP;
    p->dn[0] = nVerts;
    p->dw[0] = (unsigned int)vertsCopy;
    EndCommand();
}

static inline int GetTexCoordCount(bool dualTexcoords)
{ return dualTexcoords ? 2 * kFloatsPerTexCoord : kFloatsPerTexCoord; }

void ERC::TriStrip(int nVerts,
                   const float* xyzs,
                   const float* texcoords,
                   const unsigned char* colors,
                   const signed char* normals,
                   const unsigned char* weights,
                   short** pCallDL,
                   bool dualTexcoords)
{
    if (nVerts == 0)
    {
        return;
    }

    xyzs = (const float*)AllocAndCopy(xyzs, nVerts * (kFloatsPerPosition * sizeof(float)));
    texcoords = (const float*)AllocAndCopy(texcoords, GetTexCoordCount(dualTexcoords) * sizeof(float) * nVerts);
    colors = (const unsigned char*)AllocAndCopy(colors, nVerts * kBytesPerColor);
    normals = (const signed char*)AllocAndCopy(normals, nVerts * kBytesPerNormal);
    weights = (const unsigned char*)AllocAndCopy(weights, nVerts * kBytesPerWeights);

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 1);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_TRI_STRIP_PACKED;
    pCommand->dw[0] = nVerts;

    unsigned int* p32 = &pCommand->dw[1];
    *p32++ = (unsigned int)xyzs;
    *p32++ = (unsigned int)texcoords;
    *p32++ = (unsigned int)colors;
    *p32++ = (unsigned int)normals;
    *p32++ = (unsigned int)weights;
    EndCommand();
}

void ERC::TriStripRef(int nVerts,
                      const float* xyzs,
                      const float* texcoords,
                      const unsigned char* colors,
                      const signed char* normals,
                      const unsigned char* weights,
                      short** pCallDL,
                      bool dualTexcoords)
{ TriStrip(nVerts, xyzs, texcoords, colors, normals, weights, pCallDL, dualTexcoords); }

void ERC::TriStrip(int nVerts,
                   const short* xyzs,
                   const short* texcoords,
                   const unsigned char* colors,
                   const signed char* normals,
                   const unsigned char* weights,
                   short** pCallDL,
                   bool dualTexcoords)
{
    if (nVerts == 0)
    {
        return;
    }

    xyzs = (const short*)AllocAndCopy(xyzs, nVerts * 8);
    texcoords = (const short*)AllocAndCopy(texcoords, GetTexCoordCount(dualTexcoords) * sizeof(short) * nVerts);
    colors = (const unsigned char*)AllocAndCopy(colors, nVerts * kBytesPerColor);
    normals = (const signed char*)AllocAndCopy(normals, nVerts * kBytesPerNormal);
    weights = (const unsigned char*)AllocAndCopy(weights, nVerts * kBytesPerWeights);

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 1);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_TRI_STRIP_PACKED_INT;
    pCommand->dw[0] = nVerts;

    unsigned int* p32 = &pCommand->dw[1];
    *p32++ = (unsigned int)xyzs;
    *p32++ = (unsigned int)texcoords;
    *p32++ = (unsigned int)colors;
    *p32++ = (unsigned int)normals;
    *p32++ = (unsigned int)weights;
    *p32++ = 0;
    EndCommand();
}

void ERC::TriStripRef(int nVerts,
                      const short* xyzs,
                      const short* texcoords,
                      const unsigned char* colors,
                      const signed char* normals,
                      const unsigned char* weights,
                      short** pCallDL,
                      bool dualTexcoords)
{ TriStrip(nVerts, xyzs, texcoords, colors, normals, weights, pCallDL, dualTexcoords); }

void ERC::TriFan(const EGEVert*, int) {}

void ERC::TriList(const EGEVert*, int) {}

void ERC::QuadList(const EGEVert*, int) {}

void ERC::QuadList(int, const float*, const float*, const unsigned char*, const signed char*, const short* const*, bool)
{
}

void ERC::LineList(const EGEVert* pVerts, int nVerts)
{
    if (nVerts == 0)
    {
        return;
    }

    pVerts = (const EGEVert*)AllocAndCopy(pVerts, nVerts * sizeof(*pVerts));
    BeginCommand(E_COMMANDCLASS_GEOMETRY, 5);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* p = (EDLEntryCommandU16andU32*)NewEntry(1);
    p->command = E_DL_LINE_LIST;
    p->dn[0] = nVerts;
    p->dw[0] = (unsigned int)pVerts;
    EndCommand();
}

void ERC::LineStrip(const EGEVert* pVerts, int nVerts)
{
    if (nVerts == 0)
    {
        return;
    }

    pVerts = (const EGEVert*)AllocAndCopy(pVerts, nVerts * sizeof(*pVerts));
    BeginCommand(E_COMMANDCLASS_GEOMETRY, 4);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* p = (EDLEntryCommandU16andU32*)NewEntry(1);
    p->command = E_DL_LINE_STRIP;
    p->dn[0] = nVerts;
    p->dw[0] = (unsigned int)pVerts;
    EndCommand();
}

void ERC::PointList(const EGEVert*, int) {}

void ERC::PointList(int nVerts,
                    const float* xyzs,
                    const float* texcoords,
                    const unsigned char* colors,
                    const signed char* normals,
                    const unsigned char* weights)
{
    if (nVerts == 0)
    {
        return;
    }

    xyzs = (const float*)AllocAndCopy(xyzs, nVerts * (kFloatsPerPosition * sizeof(float)));
    texcoords = (const float*)AllocAndCopy(texcoords, nVerts * (kFloatsPerTexCoord * sizeof(float)));
    colors = (const unsigned char*)AllocAndCopy(colors, nVerts * kBytesPerColor);
    normals = (const signed char*)AllocAndCopy(normals, nVerts * kBytesPerNormal);
    weights = (const unsigned char*)AllocAndCopy(weights, nVerts * kBytesPerWeights);

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 7);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_POINT_LIST_PACKED;
    pCommand->dw[0] = nVerts;

    unsigned int* p32 = &pCommand->dw[1];
    *p32++ = (unsigned int)xyzs;
    *p32++ = (unsigned int)texcoords;
    *p32++ = (unsigned int)colors;
    *p32++ = (unsigned int)normals;
    *p32++ = (unsigned int)weights;
    EndCommand();
}

void ERC::SpriteList(const EGEVert* pVerts, int nVerts)
{
    if (nVerts == 0)
    {
        return;
    }

    pVerts = (const EGEVert*)AllocAndCopy(pVerts, nVerts * sizeof(*pVerts));
    BeginCommand(E_COMMANDCLASS_GEOMETRY, 6);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* p = (EDLEntryCommandU16andU32*)NewEntry(1);
    p->command = E_DL_SPRITE_LIST;
    p->dn[0] = nVerts;
    p->dw[0] = (unsigned int)pVerts;
    EndCommand();
}

void ERC::SpriteList(int nVerts,
                     const float* xyzs,
                     const float* texcoords,
                     const unsigned char* colors,
                     const signed char* normals,
                     const unsigned char* weights)
{
    if (nVerts == 0)
    {
        return;
    }

    xyzs = (const float*)AllocAndCopy(xyzs, nVerts * (kFloatsPerPosition * sizeof(float)));
    texcoords = (const float*)AllocAndCopy(texcoords, nVerts * (kFloatsPerTexCoord * sizeof(float)));
    colors = (const unsigned char*)AllocAndCopy(colors, nVerts * kBytesPerColor);
    normals = (const signed char*)AllocAndCopy(normals, nVerts * kBytesPerNormal);
    weights = (const unsigned char*)AllocAndCopy(weights, nVerts * kBytesPerWeights);

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 6);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_SPRITE_LIST_PACKED;
    pCommand->dw[0] = nVerts;

    unsigned int* p32 = &pCommand->dw[1];
    *p32++ = (unsigned int)xyzs;
    *p32++ = (unsigned int)texcoords;
    *p32++ = (unsigned int)colors;
    *p32++ = (unsigned int)normals;
    *p32++ = (unsigned int)weights;
    EndCommand();
}

void ERC::ParticleListInfo(EGEParticleListInfo*) {}

void* ERC::ParticleListBegin(unsigned int, unsigned int) { return NULL; }

void ERC::ParticleListEnd(unsigned int) {}

void ERC::ParticleList(int nParticles, const EGEPackedParticle* pParticles)
{
    if (nParticles == 0)
    {
        return;
    }

    pParticles = (const EGEPackedParticle*)AllocAndCopy(pParticles, nParticles * sizeof(EGEPackedParticle));
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0xC);
    m_pdl->m_nVerts += nParticles * 2;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(1);
    pCommand->command = E_DL_PARTICLE_LIST;
    pCommand->dn[0] = nParticles;
    pCommand->dw[0] = (unsigned int)pParticles;
    EndCommand();
}

void ERC::LineStreakList(int nStreaks, const EVec4& vStartColor, const EVec4& vEndColor, EGELineStreak* pStreaks)
{
    if (nStreaks == 0)
    {
        return;
    }

    pStreaks = (EGELineStreak*)AllocAndCopy(pStreaks, nStreaks * 32);
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0xD);
    m_pdl->m_nVerts += nStreaks * 2;
    EDLEntryCommandU32* pCommand1 = (EDLEntryCommandU32*)NewEntry(5);
    pCommand1->command = E_DL_LINE_STREAK_LIST;
    pCommand1->dw[0] = nStreaks;

    EVec4* pvColors = (EVec4*)(pCommand1 + 1);
    pvColors[0] = vStartColor;
    pvColors[1] = vEndColor;
    EndCommand();
}

void ERC::ParticleListRot(int nParticles, const EGEPackedParticle* pParticles)
{
    if (nParticles == 0)
    {
        return;
    }

    pParticles = (const EGEPackedParticle*)AllocAndCopy(pParticles, nParticles * sizeof(EGEPackedParticle));
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0xC);
    m_pdl->m_nVerts += nParticles * 2;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(1);
    pCommand->command = E_DL_PARTICLE_LIST_ROT;
    pCommand->dn[0] = nParticles;
    pCommand->dw[0] = (unsigned int)pParticles;
    EndCommand();
}

void ERC::AddDisplayListReference(EDL* pDL)
{
    m_pdl->m_dlRefs.AddTail(pDL);
    m_pdl->m_textureRefs.AddTail(NULL);
}

void ERC::DisplayList(EDL* pDL)
{
    if (!pDL)
    {
        return;
    }
    if (pDL->m_matricesUsed > m_matrixListCount)
    {
        return;
    }

    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    m_pdl->m_nVerts += pDL->m_nVerts;
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_DISPLAY_LIST;
    p->dw[0] = (unsigned int)pDL;

    if (!pDL->m_textureRefs.IsEmpty() || !pDL->m_dlRefs.IsEmpty())
    {
        AddDisplayListReference(pDL);
    }
    EndCommand();
}

void ERC::SendGSDisplayList(const void* pGSData, int nBytes)
{
    pGSData = AllocAndCopy(pGSData, nBytes);
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(2);
    p->command = E_DL_SEND_GS_DISPLAY_LIST;
    p->dw[0] = (unsigned int)pGSData;
    p->dw[1] = nBytes;
    EndCommand();
}

void ERC::Terminate()
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_END;

    m_closed = true;
    m_pdl->m_terminated = true;
    m_pdl->m_matricesUsed = m_highestReferencedMatrixIndex + 1;

    if (m_mode == RC_RETAINED && m_nSegs == 1 && m_nEntriesLeftInSeg)
    {
        void* pNew;
        int size = (char*)m_pEntry - (char*)m_pdl->m_pStart;
        pNew = m_pdl->m_allocGroup.m_allocHeap->MallocWrapper(size, 0);
        if (pNew)
        {
            memcpy(pNew, m_pdl->m_pStart, size);
            m_pdl->m_flushableAllocGroup.RemoveAllocExternal(m_pdl->m_pStart);
            m_pdl->m_allocGroup.m_allocHeap->Free(m_pdl->m_pStart);
            m_pdl->m_pStart = (EDLEntry*)pNew;
            AllocFlushableExternal(pNew, size);
        }
    }
    EndCommand();
}

void ERC::Viewport(EViewport* pViewport)
{
    pViewport = (EViewport*)AllocAndCopy(pViewport, sizeof(*pViewport));
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_VIEWPORT;
    p->dw[0] = (unsigned int)pViewport;
    EndCommand();
}

void ERC::ClipRect(const TRect<float>& rect)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(3);
    pCommand->command = E_DL_CLIP_RECT;
    float* pf = (float*)&pCommand->dw[1];
    *pf++ = rect.left;
    *pf++ = rect.top;
    *pf++ = rect.right;
    *pf++ = rect.bottom;
    EndCommand();
}

void ERC::Scissor(TRect<float>* pRect)
{
    pRect = (TRect<float>*)AllocAndCopy(pRect, sizeof(*pRect));
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_SCISSOR;
    p->dw[0] = (unsigned int)pRect;
    EndCommand();
}

void ERC::ModelMatrixList(const EMat4* matrixList, int matrixCount)
{
    BeginCommand(E_COMMANDCLASS_MATRIX, 0);
    m_matrixList = (EMat4*)Alloc(matrixCount * sizeof(*m_matrixList), kDLDataAlign);
    m_matrixListCount = matrixCount;
    memcpy(m_matrixList, matrixList, matrixCount * sizeof(*m_matrixList));
    for (int i = 0; i < kNumMatrixIndices; i++)
    {
        m_matrixIndices[i] = E_MODELMATRIX_UNSET;
    }
    m_matrixListChanged = true;
    m_matrixIndicesChanged = true;
}

void ERC::ModelMatrixIndex(int matrixNum, int listIndex)
{
    if (listIndex >= 0 && listIndex < E_MAX_MODEL_MATRICES && listIndex > m_highestReferencedMatrixIndex)
    {
        m_highestReferencedMatrixIndex = listIndex;
    }
    BeginCommand(E_COMMANDCLASS_MATRIX, 0);
    m_matrixIndices[matrixNum] = listIndex;
    m_matrixIndicesChanged = true;
}

void ERC::ModelMatrices(const EMat4* matrixList, int matrixCount)
{
    ModelMatrixList(matrixList, matrixCount);
    int maxNum = kNumMatrixIndices;
    if (matrixCount < maxNum)
    {
        maxNum = matrixCount;
    }

    for (int i = 0; i < maxNum; i++)
    {
        m_matrixIndices[i] = i;
    }

    if (matrixCount - 1 > m_highestReferencedMatrixIndex)
    {
        m_highestReferencedMatrixIndex = matrixCount - 1;
    }
    m_matrixIndicesChanged = true;
}

void ERC::ModelMatrixId() { ModelMatrixIndex(0, E_MODELMATRIX_IDENTITY); }

void ERC::FlushQueuedMatrices()
{
    if (m_matrixListChanged)
    {
        m_matrixListChanged = false;
        if (m_matrixList)
        {
            EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
            p->command = E_DL_MODEL_MATRICES;
            p->db[0] = m_matrixListCount;
            p->db[1] = p->db[2] = 0;
            p->dw[0] = (unsigned int)m_matrixList;
        }
    }

    if (m_matrixIndicesChanged)
    {
        m_matrixIndicesChanged = false;
        EDLEntryCommandU8* p = (EDLEntryCommandU8*)NewEntry(1);
        p->command = E_DL_MODEL_MATRIX_INDICES;
        p->db[0] = p->db[1] = p->db[2] = 0;
        for (int i = 0; i < kNumMatrixIndices; i++)
        {
            p->db2[i] = m_matrixIndices[i];
        }
    }
    EndCommand();
}

void ERC::ViewMatrix(const EMat4* pmView, int, float)
{
    pmView = (const EMat4*)AllocAndCopy(pmView, sizeof(*pmView));
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_VIEW_MATRIX;
    p->dw[0] = (unsigned int)pmView;
    EndCommand();
}

void ERC::ProjectionMatrix(const EMat4* pmProjection)
{
    pmProjection = (const EMat4*)AllocAndCopy(pmProjection, sizeof(*pmProjection));
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_PROJECTION_MATRIX;
    p->dw[0] = (unsigned int)pmProjection;
    EndCommand();
}

void ERC::WindowMatrix(const EMat4* pmWindow)
{
    pmWindow = (const EMat4*)AllocAndCopy(pmWindow, sizeof(*pmWindow));
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_WINDOW_MATRIX;
    p->dw[0] = (unsigned int)pmWindow;
    EndCommand();
}

void ERC::Texture(ETexture* pTexture, int renderPass)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_TEXTURE;
    p->db[0] = renderPass;
    p->dw[0] = (unsigned int)pTexture;
    if (pTexture)
    {
        m_pdl->m_textureRefs.AddTail(pTexture);
    }
    EndCommand();
}

void ERC::EnableGeometryModes(unsigned int modeFlags)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_ENABLE_GEOMETRY_MODES;
    p->dw[0] = modeFlags;
    EndCommand();
}

void ERC::DisableGeometryModes(unsigned int modeFlags)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_DISABLE_GEOMETRY_MODES;
    p->dw[0] = ~modeFlags;
    EndCommand();
}

void ERC::SetGeometryModes(unsigned int modeFlags)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_SET_GEOMETRY_MODES;
    p->dw[0] = modeFlags;
    EndCommand();
}

void ERC::EnableRasterModes(unsigned int modeFlags, int renderPass)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_ENABLE_RASTER_MODES;
    p->db[0] = renderPass;
    p->dw[0] = modeFlags;
    EndCommand();
}

void ERC::DisableRasterModes(unsigned int modeFlags, int renderPass)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_DISABLE_RASTER_MODES;
    p->db[0] = renderPass;
    p->dw[0] = ~modeFlags;
    EndCommand();
}

void ERC::SetRasterModes(unsigned int modeFlags, int renderPass)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_SET_RASTER_MODES;
    p->db[0] = renderPass;
    p->dw[0] = modeFlags;
    EndCommand();
}

void ERC::SaveState()
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_SAVE_STATE;
    EndCommand();
}

void ERC::RestoreState()
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_RESTORE_STATE;
    EndCommand();
}

void ERC::Lights(ELights* pLights)
{
    pLights = (ELights*)AllocAndCopy(pLights, sizeof(*pLights));
    int numDir = pLights ? pLights->numDir : 0;
    int numPoint = pLights ? pLights->numPoint : 0;

    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_LIGHTS;
    p->db[0] = numDir;
    p->db[1] = numPoint;
    p->db[2] = 0;
    p->dw[0] = (unsigned int)pLights;
    EndCommand();
}

void ERC::Material(EMaterial* pMaterial)
{
    pMaterial = (EMaterial*)AllocAndCopy(pMaterial, sizeof(*pMaterial));
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_MATERIAL;
    p->dw[0] = (unsigned int)pMaterial;
    EndCommand();
}

void ERC::VertexMorphWeightsList(float*) {}

void ERC::MipMapSetup(const EGEVert*, bool, bool) {}

void ERC::SetMipMap(float mipBias, int renderPass)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandF32* p = (EDLEntryCommandF32*)NewEntry(1);
    p->command = E_DL_SET_MIP_MAP;
    p->db[0] = renderPass;
    p->df[0] = mipBias;
    EndCommand();
}

void ERC::Callback(void (*pfnCallback)(unsigned int, unsigned short, unsigned char),
                   unsigned int param32,
                   unsigned short param16,
                   unsigned char param8)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU16andU32* p1 = (EDLEntryCommandU16andU32*)NewEntry(1);
    p1->command = E_DL_CALLBACK_PARAM;
    p1->dw[0] = param32;
    p1->dn[0] = param16;
    p1->db[0] = param8;

    EDLEntryCommandU32* p2 = (EDLEntryCommandU32*)NewEntry(1);
    p2->command = E_DL_CALLBACK;
    p2->dw[0] = (unsigned int)pfnCallback;
    EndCommand();
}

void ERC::RectList(int nRects, float* pRects, const EVec4& vColor, float depth)
{
    if (nRects == 0)
    {
        return;
    }

    pRects = (float*)AllocAndCopy(pRects, nRects * 32);
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_RECT_LIST;
    pCommand->db[0] = 0;
    pCommand->dn[0] = nRects;
    pCommand->dw[0] = (unsigned int)pRects;

    float* pf = (float*)&pCommand->dw[1];
    *pf++ = vColor.x;
    *pf++ = vColor.y;
    *pf++ = vColor.z;
    *pf++ = vColor.w;
    *pf++ = depth;
    EndCommand();
}

void ERC::RectListRot(int nRects, float* pRects, const EVec4& vColor, float depth)
{
    if (nRects == 0)
    {
        return;
    }

    pRects = (float*)AllocAndCopy(pRects, nRects * 64);
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_RECT_LIST_ROT;
    pCommand->dn[0] = nRects;
    pCommand->dw[0] = (unsigned int)pRects;

    float* pf = (float*)&pCommand->dw[1];
    *pf++ = vColor.x;
    *pf++ = vColor.y;
    *pf++ = vColor.z;
    *pf++ = vColor.w;
    *pf++ = depth;
    EndCommand();
}

void ERC::Rect(const EVec2& vUpperLeft,
               const EVec2& vLowerRight,
               const EVec2& vUpperLeftTC,
               const EVec2& vLowerRightTC,
               const EVec4& vColor,
               float depth)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(8);
    pCommand->command = E_DL_RECT;

    float* pf = (float*)&pCommand->dw[1];
    *pf++ = vUpperLeft.x;
    *pf++ = vUpperLeft.y;
    *pf++ = vLowerRight.x;
    *pf++ = vLowerRight.y;
    *pf++ = vUpperLeftTC.x;
    *pf++ = vUpperLeftTC.y;
    *pf++ = vLowerRightTC.x;
    *pf++ = vLowerRightTC.y;
    *pf++ = vColor.x;
    *pf++ = vColor.y;
    *pf++ = vColor.z;
    *pf++ = vColor.w;
    *pf++ = depth;
    EndCommand();
}

void ERC::Rect(const EVec2& vUpperLeft,
               const EVec2& vLowerRight,
               const EVec4* vColor,
               const EVec2& vUpperLeftTC,
               const EVec2& vLowerRightTC,
               float depth)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(8);
    pCommand->command = E_DL_RECT;

    float* pf = (float*)&pCommand->dw[1];
    *pf++ = vUpperLeft.x;
    *pf++ = vUpperLeft.y;
    *pf++ = vLowerRight.x;
    *pf++ = vLowerRight.y;
    *pf++ = vUpperLeftTC.x;
    *pf++ = vUpperLeftTC.y;
    *pf++ = vLowerRightTC.x;
    *pf++ = vLowerRightTC.y;
    *pf++ = vColor->x;
    *pf++ = vColor->y;
    *pf++ = vColor->z;
    *pf++ = vColor->w;
    *pf++ = depth;
    EndCommand();
}

void ERC::DirectRect(const EVec2& vPos, const EVec2& vScale, const EVec4& vColor, float depth)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(6);
    pCommand->command = E_DL_DIRECT_RECT;

    float* pf = (float*)&pCommand->dw[1];
    *pf++ = vPos.x;
    *pf++ = vPos.y;
    *pf++ = vScale.x;
    *pf++ = vScale.y;
    *pf++ = vColor.x;
    *pf++ = vColor.y;
    *pf++ = vColor.z;
    *pf++ = vColor.w;
    *pf++ = depth;
    EndCommand();
}

void ERC::EnvironmentMap(bool enable, bool reflect, int renderPass)
{
    if (enable)
    {
        TextureMatrix(&_pGfx->m_mNormalMap, reflect ? E_TCSRC_REFLECT : E_TCSRC_NORMAL, true, false, renderPass);
    }
    else
    {
        DisableGeometryModes(renderPass ? E_GEOMETRY_TEXTUREMATRIX1 : E_GEOMETRY_TEXTUREMATRIX0);
    }
}

void ERC::TextureMatrix(const EMat4* pmTexture,
                        ETCTransformSource source,
                        bool useLookAt,
                        bool perspectiveDivide,
                        int renderPass)
{
    if (pmTexture)
    {
        BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
        pmTexture = (const EMat4*)AllocAndCopy(pmTexture, sizeof(*pmTexture));
        EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
        p->command = E_DL_TEXTURE_MATRIX;
        p->dw[0] = (unsigned int)pmTexture;
        p->db[0] = source;

        unsigned int flags = renderPass == 1 ? E_GEOMETRY_TEXTUREMATRIX1 : E_GEOMETRY_TEXTUREMATRIX0;
        if (useLookAt)
        {
            flags |= E_GEOMETRY_TEXTURELOOKAT;
        }
        if (perspectiveDivide)
        {
            flags |= E_GEOMETRY_TEXTUREPERSPECTIVE;
        }

        p->db[1] = flags >> 7;
        EndCommand();
    }
    else
    {
        DisableGeometryModes(renderPass ? E_GEOMETRY_TEXTUREMATRIX1 : E_GEOMETRY_TEXTUREMATRIX0);
    }
}

void ERC::RecalcMatrices(int pos, int count)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_RECALC_MATRICES;
    p->db[0] = pos;
    p->db[1] = count;
    EndCommand();
}

void ERC::Debug(unsigned int val1, unsigned int val2)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_DEBUG;
    p->dw[0] = val1;
    p->db[0] = val2;
    EndCommand();
}

void ERC::GeometrySetup()
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_GEOMETRY_SETUP;
    EndCommand();
}

void ERC::ZTest(bool enable, int method, int write, int renderPass)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU8andU32* p = (EDLEntryCommandU8andU32*)NewEntry(1);
    p->command = E_DL_Z_TEST;
    p->db[0] = enable;
    p->db[1] = method;
    p->db[2] = write;
    p->dw[0] = renderPass;
    EndCommand();
}

void ERC::AlphaTest(bool enable, int method, float threshold, int renderPass)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU8andU32* p = (EDLEntryCommandU8andU32*)NewEntry(1);
    p->command = E_DL_ALPHA_TEST;
    p->db[0] = enable;
    p->db[1] = method;
    p->db[2] = kAlphaScale * threshold;
    p->dw[0] = renderPass;
    EndCommand();
}

void ERC::Stencil(int write, int test, int value)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU8andU32* p = (EDLEntryCommandU8andU32*)NewEntry(1);
    p->command = E_DL_STENCIL;
    p->db[0] = write;
    p->db[1] = test;
    p->db[2] = value;
    EndCommand();
}

void ERC::SetColorModulation(int, EVec4) {}

void ERC::EnableColorModulation(bool) {}

void ERC::SetBlendMode(int a, int b, int c, int d, float alpha, int pass)
{
    int k = (unsigned char)(kAlphaScale * alpha);
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(1);
    pCommand->command = E_DL_SET_BLEND_MODE;
    pCommand->dn[0] = pass;
    pCommand->dw[0] = E_BLEND_SETTINGS(a, b, c, d) | (k << E_BLEND_FIX_SHIFT);
    EndCommand();
}

void ERC::SetBlendModePass3(int, int, int, int, int) {}

void ERC::SetTextureAlphaValue(unsigned char, unsigned char, unsigned char) {}

void ERC::SetCombineMode(int mode, int pass)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(1);
    pCommand->command = E_DL_SET_COMBINE_MODE;
    pCommand->dn[0] = pass;
    pCommand->dw[0] = mode;
    EndCommand();
}

void ERC::RenderSurface(ERenderSurface* pSurface, int which)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_RENDER_SURFACE;
    p->db[0] = which;
    p->dw[0] = (unsigned int)pSurface;
    EndCommand();
}

void ERC::SaveImageData(ERenderSurface* pSurface)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)NewEntry(1);
    p->command = E_DL_SAVE_IMAGE_DATA;
    p->dw[0] = (unsigned int)pSurface;
    EndCommand();
}

void ERC::Vertex(int nVerts,
                 int pos,
                 const float* xyzs,
                 const float* texcoords,
                 const unsigned char* colors,
                 const signed char* normals,
                 const unsigned char* weights)
{
    if (nVerts == 0)
    {
        return;
    }

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 0);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_VERTEX;
    pCommand->dw[0] = nVerts;

    unsigned int* p32 = &pCommand->dw[1];
    *p32++ = (unsigned int)xyzs;
    *p32++ = (unsigned int)texcoords;
    *p32++ = (unsigned int)colors;
    *p32++ = (unsigned int)normals;
    *p32++ = (unsigned int)weights;
    *p32++ = pos;
    EndCommand();
}

void ERC::TriIndexed(int nTris, const unsigned char* ids)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(1);
    pCommand->command = E_DL_TRI_INDEXED;
    pCommand->dn[0] = nTris;
    pCommand->dw[0] = (unsigned int)ids;
    EndCommand();
}

void ERC::DrawBox(const EVec3& minPt, const EVec3& maxPt)
{
    Texture(NULL, 0);
    SetAlpha(0.25f);
    ZTest(true, E_ZTEST_LEQUAL, 1, 0);

    EGEVert* v = (EGEVert*)Alloc(kNumBoxStripVerts * sizeof(*v), kDLDataAlign);
    v[0].color[0] = 0x80;
    v[0].color[1] = 0x80;
    v[0].color[2] = 0x80;
    v[0].color[3] = 0x80;
    v[0].normal[0] = 0;
    v[0].normal[1] = 0;
    v[0].normal[2] = 0x7F;
    v[0].normal[3] = 0;
    v[0].tc = EVec2(1.0f, 1.0f);
    v[0].vModel.Set(maxPt.x, maxPt.y, maxPt.z, 1.0f);

    v[1] = v[0];
    v[1].vModel.Set(minPt.x, maxPt.y, maxPt.z, 1.0f);
    v[2] = v[0];
    v[2].vModel.Set(maxPt.x, minPt.y, maxPt.z, 1.0f);
    v[3] = v[0];
    v[3].vModel.Set(minPt.x, minPt.y, maxPt.z, 1.0f);
    v[4] = v[0];
    v[4].vModel.Set(maxPt.x, minPt.y, minPt.z, 1.0f);
    v[5] = v[0];
    v[5].vModel.Set(minPt.x, minPt.y, minPt.z, 1.0f);
    v[6] = v[0];
    v[6].vModel.Set(maxPt.x, maxPt.y, minPt.z, 1.0f);
    v[7] = v[0];
    v[7].vModel.Set(minPt.x, maxPt.y, minPt.z, 1.0f);
    v[8] = v[0];
    v[9] = v[1];
    TriStrip(v, kNumBoxStripVerts);

    v[0].vModel.Set(maxPt.x, maxPt.y, maxPt.z, 1.0f);
    v[1] = v[0];
    v[1].vModel.Set(maxPt.x, minPt.y, maxPt.z, 1.0f);
    v[2] = v[0];
    v[2].vModel.Set(maxPt.x, maxPt.y, minPt.z, 1.0f);
    v[3] = v[0];
    v[3].vModel.Set(maxPt.x, minPt.y, minPt.z, 1.0f);
    TriStrip(v, 4);

    v[0].vModel.Set(minPt.x, minPt.y, maxPt.z, 1.0f);
    v[1] = v[0];
    v[1].vModel.Set(minPt.x, maxPt.y, maxPt.z, 1.0f);
    v[2] = v[0];
    v[2].vModel.Set(minPt.x, minPt.y, minPt.z, 1.0f);
    v[3] = v[0];
    v[3].vModel.Set(minPt.x, maxPt.y, minPt.z, 1.0f);
    TriStrip(v, 4);

    ZTest(true, E_ZTEST_LEQUAL, 0, 0);
    SetAlpha(1.0f);
}

void ERC::Noop()
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(1);
    pCommand->command = E_DL_NO_OP;
    EndCommand();
}

void ERC::ZClear(float xUpperLeft, float yUpperLeft, float xLowerRight, float yLowerRight, float zval)
{
    AlphaTest(true, E_ALPHATEST_ALWAYS, 0.5f, 0);
    ZTest(true, E_ZTEST_ALWAYS, 0, 0);
    SetRasterModes(E_RASTER_ALPHABLEND, 0);
    SetBlendMode(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_FIX, E_BLEND_DST, 0.0f, 0);
    SetCombineMode(E_COMBINE_MODULATE, 0);
    Texture(NULL, 0);
    DisableGeometryModes(E_GEOMETRY_SECONDPASS);
    Rect(EVec2(xUpperLeft, yUpperLeft), EVec2(xLowerRight, yLowerRight), EVec2(0.0f), EVec2(1.0f), EVec4(1.0f), zval);
    AlphaTest(true, E_ALPHATEST_GEQUAL, 0.5f, 0);
    ZTest(true, E_ZTEST_LEQUAL, 0, 0);
}

void ERC::StencilClear(float xUpperLeft, float yUpperLeft, float xLowerRight, float yLowerRight, int value)
{
    ZTest(true, E_ZTEST_ALWAYS, 1, 0);
    AlphaTest(false, E_ALPHATEST_GEQUAL, 0.5f, 0);
    SetRasterModes(E_RASTER_ALPHABLEND, 0);
    Stencil(E_STENCILWRITE_ALPHA, E_STENCILTEST_NONE, value);
    Rect(EVec2(xUpperLeft, yUpperLeft), EVec2(xLowerRight, yLowerRight), EVec2(0.0f), EVec2(0.0f),
         EVec4(1.0f, 0.0f, 0.0f, 0.0f), 1.0f);
    Stencil(E_STENCILWRITE_COLOR_ALPHA, E_STENCILTEST_NONE, 0);
    AlphaTest(true, E_ALPHATEST_GEQUAL, 0.5f, 0);
    ZTest(true, E_ZTEST_LEQUAL, 0, 0);
}

void ERC::SetDebugMarker(int) {}

void ERC::MovieFrame(EMovie* pMovie)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(1);
    pCommand->command = E_DL_MOVIE_FRAME;
    pCommand->dw[0] = (unsigned int)pMovie;
    EndCommand();
}

void ERC::SetAlpha(float alpha)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandF32* pCommand = (EDLEntryCommandF32*)NewEntry(1);
    pCommand->command = E_DL_SET_ALPHA;
    pCommand->df[0] = alpha;
    EndCommand();
}

void ERC::SetAlphaPlane(float, EVec4, float, float) {}

void ERC::SetFogValues(float, const EVec4&) {}

void ERC::CopyScreenToTexture(ETexture* pTexture, const EVec4& rect, const EVec2& p)
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* pCommand = (EDLEntryCommandU32*)NewEntry(4);
    pCommand->command = E_DL_COPY_SCREEN_TO_TEXTURE;
    pCommand->dw[0] = (unsigned int)pTexture;

    unsigned int* p32 = &pCommand->dw[1];
    *p32++ = (int)rect[2];
    *p32++ = (int)rect[1];
    *p32++ = (int)rect[3];
    *p32++ = (int)rect[0];
    *p32++ = (int)p.x;
    *p32++ = (int)p.y;
    EndCommand();
}

void* ERC::Alloc(size_t size, int alignment) { return m_pdl->m_allocGroup.Alloc(size, alignment); }

void ERC::AllocExternal(void* pData, int) { m_pdl->m_allocGroup.m_allocList.AddHead(pData); }

void* ERC::AllocFlushable(size_t size, int alignment) { return m_pdl->m_flushableAllocGroup.Alloc(size, alignment); }

void ERC::AllocFlushableExternal(void* pData, int) { m_pdl->m_flushableAllocGroup.m_allocList.AddHead(pData); }

void* ERC::AllocAndCopy(const void* data, int bytes)
{
    if (!data)
    {
        return NULL;
    }
    void* pNew = m_pdl->m_allocGroup.Alloc(bytes, kDLDataAlign);
    memcpy(pNew, data, bytes);
    return pNew;
}

void ERC::RemoveAllocExternal(void* pData) { m_pdl->m_allocGroup.RemoveAllocExternal(pData); }
