#include "common/engine/graphics/edlentry.h"
#include "common/engine/ngc/e_ngcrc.h"
#include "common/engine/ngc/e_ngcgraphics.h"
#include "common/engine/ngc/e_ngcrenderer.h"

#include "common/base/core/e_rect.h"
#include "common/engine/graphics/e_graphics_enums.h"
#include "common/engine/graphics/e_rc_enums.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_lights.h"
#include "common/engine/graphics/e_dl.h"
#include "common/engine/graphics/e_graphics.h"
#include <revolution/BASE/PPCArch.h>

int _ngcPerf0StatCount = kNumPerf0Stats;
bool _ngcPerfStatsEnabled;
static int currentPerf0Stat;
static bool _ngcUseGXDisplayList = true;

ENgcRC::ENgcRC() {}

ENgcRC::~ENgcRC() {}

void ENgcRC::Init(RCMode mode) { ERC::Init(mode); }

void ENgcRC::EndCommand()
{
    m_anyCommands = true;
    m_nOpen--;
    if (m_mode == RC_IMMEDIATE && !m_pdl->m_terminated)
    {
        Send();
    }
}

void ENgcRC::TriStrip(const EGEVert* verts, int nVerts)
{
    if (nVerts == 0)
    {
        return;
    }
    if (m_mode == RC_IMMEDIATE)
    {
        m_pdl->m_nVerts += nVerts;
        _ngcRenderer.TriStrip(verts, nVerts);
        return;
    }
    ERC::TriStrip(verts, nVerts);
}

void ENgcRC::TriStrip(int nVerts,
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
    if (m_mode == RC_IMMEDIATE)
    {
        m_pdl->m_nVerts += nVerts;
        _ngcRenderer.TriStripPacked(nVerts, xyzs, texcoords, colors, normals, weights, NULL, dualTexcoords);
        return;
    }

    int xyzsSize = nVerts * (kFloatsPerPosition * sizeof(float));
    int texcoordsSize = 0;
    if (texcoords)
    {
        texcoordsSize = nVerts * ((dualTexcoords ? 4 : 2) * 4);
    }
    int normalsSize = 0;
    if (normals)
    {
        normalsSize = nVerts * kBytesPerNormal;
    }
    int weightsSize = 0;
    if (weights)
    {
        weightsSize = nVerts * kBytesPerWeights;
    }
    int colorsSize = 0;
    if (colors)
    {
        colorsSize = nVerts * kBytesPerColor;
    }

    int memNeeded = ROUND_UP(xyzsSize, kVertexDataAlign);
    memNeeded += texcoordsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);
    memNeeded += normalsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);
    memNeeded += weightsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);
    memNeeded += colorsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);

    char* p = (char*)Alloc(memNeeded, kVertexDataAlign);
    float* xyzsDL = (float*)p;
    p += xyzsSize;
    p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);

    float* texcoordsDL = NULL;
    if (texcoords)
    {
        texcoordsDL = (float*)p;
        p += texcoordsSize;
        p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);
    }

    signed char* normalsDL = NULL;
    if (normals)
    {
        normalsDL = (signed char*)p;
        p += normalsSize;
        p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);
    }

    unsigned char* weightsDL = NULL;
    if (weights)
    {
        weightsDL = (unsigned char*)p;
        p += weightsSize;
        p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);
    }

    unsigned char* colorsDL = NULL;
    if (colors)
    {
        colorsDL = (unsigned char*)p;
    }

    memcpy(xyzsDL, xyzs, xyzsSize);
    memcpy(texcoordsDL, texcoords, texcoordsSize);
    memcpy(normalsDL, normals, normalsSize);
    memcpy(weightsDL, weights, weightsSize);
    memcpy(colorsDL, colors, colorsSize);

    void* gxDL = NULL;
    DCStoreRangeNoSync(xyzsDL, xyzsSize);
    if (texcoordsDL)
    {
        DCStoreRangeNoSync(texcoordsDL, texcoordsSize);
    }
    if (colorsDL)
    {
        DCStoreRangeNoSync(colorsDL, colorsSize);
    }
    if (normalsDL)
    {
        DCStoreRangeNoSync(normalsDL, normalsSize);
    }
    if (weightsDL)
    {
        DCStoreRangeNoSync(weightsDL, weightsSize);
    }
    PPCSync();

    if (_ngcUseGXDisplayList && !weights)
    {
        unsigned int byteCount;
        gxDL = _ngcRenderer.CreateGXDisplayList(m_pdl, GX_TRIANGLESTRIP, nVerts, xyzsDL, texcoordsDL, colorsDL,
                                                normalsDL, byteCount, dualTexcoords);
        weightsDL = (unsigned char*)byteCount;
    }

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 0);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_TRI_STRIP_PACKED;
    pCommand->dw[0] = nVerts;
    pCommand->db[0] = dualTexcoords;

    unsigned int* p32 = &pCommand->dw[1];
    p32[0] = (unsigned int)xyzsDL;
    p32[1] = (unsigned int)texcoordsDL;
    p32[2] = (unsigned int)colorsDL;
    p32[3] = (unsigned int)normalsDL;
    p32[4] = (unsigned int)weightsDL;
    p32[5] = (unsigned int)gxDL;
    EndCommand();
}

void ENgcRC::TriStripRef(int nVerts,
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

    int xyzsSize = nVerts * (kFloatsPerPosition * sizeof(float));
    int texcoordsSize = 0;
    if (texcoords)
    {
        texcoordsSize = nVerts * ((dualTexcoords ? 4 : 2) * 4);
    }
    int normalsSize = 0;
    if (normals)
    {
        normalsSize = nVerts * kBytesPerNormal;
    }
    int weightsSize = 0;
    if (weights)
    {
        weightsSize = nVerts * kBytesPerWeights;
    }
    int colorsSize = 0;
    if (colors)
    {
        colorsSize = nVerts * kBytesPerColor;
    }

    void* gxDL = NULL;
    DCStoreRangeNoSync(xyzs, xyzsSize);
    if (texcoords)
    {
        DCStoreRangeNoSync(texcoords, texcoordsSize);
    }
    if (colors)
    {
        DCStoreRangeNoSync(colors, colorsSize);
    }
    if (normals)
    {
        DCStoreRangeNoSync(normals, normalsSize);
    }
    if (weights)
    {
        DCStoreRangeNoSync(weights, weightsSize);
    }
    PPCSync();

    if (_ngcUseGXDisplayList && !weights)
    {
        unsigned int byteCount;
        gxDL = _ngcRenderer.CreateGXDisplayList(m_pdl, GX_TRIANGLESTRIP, nVerts, xyzs, texcoords, colors, normals,
                                                byteCount, dualTexcoords);
        weights = (const unsigned char*)byteCount;
    }

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 0);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_TRI_STRIP_PACKED;
    pCommand->dw[0] = nVerts;
    pCommand->db[0] = dualTexcoords;

    unsigned int* p32 = &pCommand->dw[1];
    p32[0] = (unsigned int)xyzs;
    p32[1] = (unsigned int)texcoords;
    p32[2] = (unsigned int)colors;
    p32[3] = (unsigned int)normals;
    p32[4] = (unsigned int)weights;
    p32[5] = (unsigned int)gxDL;
    EndCommand();
}

void ENgcRC::TriStrip(int nIndices,
                      int nVerts,
                      const unsigned short* indices,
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

    int xyzsSize = nVerts * (kFloatsPerPosition * sizeof(float));
    int texcoordsSize = 0;
    if (texcoords)
    {
        texcoordsSize = nVerts * (kFloatsPerTexCoord * sizeof(float));
    }
    int normalsSize = 0;
    if (normals)
    {
        normalsSize = nVerts * kBytesPerNormal;
    }
    int weightsSize = 0;
    if (weights)
    {
        weightsSize = nVerts * kBytesPerWeights;
    }
    int colorsSize = 0;
    if (colors)
    {
        colorsSize = nVerts * kBytesPerColor;
    }

    int memNeeded = ROUND_UP(xyzsSize, kVertexDataAlign);
    memNeeded += texcoordsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);
    memNeeded += normalsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);
    memNeeded += weightsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);
    memNeeded += colorsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);

    char* p = (char*)Alloc(memNeeded, kVertexDataAlign);
    float* xyzsDL = (float*)p;
    p += xyzsSize;
    p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);

    float* texcoordsDL = NULL;
    if (texcoords)
    {
        texcoordsDL = (float*)p;
        p += texcoordsSize;
        p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);
    }

    signed char* normalsDL = NULL;
    if (normals)
    {
        normalsDL = (signed char*)p;
        p += normalsSize;
        p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);
    }

    unsigned char* weightsDL = NULL;
    if (weights)
    {
        weightsDL = (unsigned char*)p;
        p += weightsSize;
        p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);
    }

    unsigned char* colorsDL = NULL;
    if (colors)
    {
        colorsDL = (unsigned char*)p;
    }

    memcpy(xyzsDL, xyzs, xyzsSize);
    memcpy(texcoordsDL, texcoords, texcoordsSize);
    memcpy(normalsDL, normals, normalsSize);
    memcpy(weightsDL, weights, weightsSize);
    memcpy(colorsDL, colors, colorsSize);

    void* gxDL = NULL;
    // POTENTIAL RETAIL BUG: flushes the wrong buffer
    DCStoreRangeNoSync(xyzs, xyzsSize);
    DCStoreRangeNoSync(indices, nIndices * 2);
    if (texcoordsDL)
    {
        DCStoreRangeNoSync(texcoordsDL, texcoordsSize);
    }
    if (colorsDL)
    {
        DCStoreRangeNoSync(colorsDL, colorsSize);
    }
    if (normalsDL)
    {
        DCStoreRangeNoSync(normalsDL, normalsSize);
    }
    if (weightsDL)
    {
        DCStoreRangeNoSync(weightsDL, weightsSize);
    }
    PPCSync();

    if (_ngcUseGXDisplayList && !weights && m_mode == RC_RETAINED)
    {
        unsigned int byteCount;
        gxDL = _ngcRenderer.CreateGXDisplayList(m_pdl, GX_TRIANGLESTRIP, nIndices, indices, nVerts, xyzsDL, texcoordsDL,
                                                colorsDL, normalsDL, byteCount, false);
        weightsDL = (unsigned char*)byteCount;
    }

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 0);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_TRI_STRIP_PACKED;
    pCommand->dw[0] = nVerts;

    unsigned int* p32 = &pCommand->dw[1];
    p32[0] = (unsigned int)xyzsDL;
    p32[1] = (unsigned int)texcoordsDL;
    p32[2] = (unsigned int)colorsDL;
    p32[3] = (unsigned int)normalsDL;
    p32[4] = (unsigned int)weightsDL;
    p32[5] = (unsigned int)gxDL;
    EndCommand();
}

void ENgcRC::TriStripRef(int nIndices,
                         int nVerts,
                         const unsigned short* indices,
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

    int xyzsSize = nVerts * (kFloatsPerPosition * sizeof(float));
    int texcoordsSize = 0;
    if (texcoords)
    {
        texcoordsSize = nVerts * (kFloatsPerTexCoord * sizeof(float));
    }
    int normalsSize = 0;
    if (normals)
    {
        normalsSize = nVerts * kBytesPerNormal;
    }
    int weightsSize = 0;
    if (weights)
    {
        weightsSize = nVerts * kBytesPerWeights;
    }
    int colorsSize = 0;
    if (colors)
    {
        colorsSize = nVerts * kBytesPerColor;
    }

    void* gxDL = NULL;
    DCStoreRangeNoSync(xyzs, xyzsSize);
    DCStoreRangeNoSync(indices, nIndices * 2);
    if (texcoords)
    {
        DCStoreRangeNoSync(texcoords, texcoordsSize);
    }
    if (colors)
    {
        DCStoreRangeNoSync(colors, colorsSize);
    }
    if (normals)
    {
        DCStoreRangeNoSync(normals, normalsSize);
    }
    if (weights)
    {
        DCStoreRangeNoSync(weights, weightsSize);
    }
    PPCSync();

    if (_ngcUseGXDisplayList && !weights)
    {
        unsigned int byteCount;
        gxDL = _ngcRenderer.CreateGXDisplayList(m_pdl, GX_TRIANGLESTRIP, nIndices, indices, nVerts, xyzs, texcoords,
                                                colors, normals, byteCount, false);
        weights = (const unsigned char*)byteCount;
    }

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 0);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_TRI_STRIP_PACKED;
    pCommand->dw[0] = nVerts;

    unsigned int* p32 = &pCommand->dw[1];
    p32[0] = (unsigned int)xyzs;
    p32[1] = (unsigned int)texcoords;
    p32[2] = (unsigned int)colors;
    p32[3] = (unsigned int)normals;
    p32[4] = (unsigned int)weights;
    p32[5] = (unsigned int)gxDL;
    EndCommand();
}

void ENgcRC::TriStripRefNumWeights(int nVerts,
                                   const short* xyzs,
                                   const short* texcoords,
                                   const unsigned char* colors,
                                   const signed char* normals,
                                   unsigned char numWeightMatrices,
                                   const unsigned char* weights,
                                   short** pCallDL,
                                   bool dualTexcoords)
{
    if (nVerts == 0)
    {
        return;
    }

    int xyzsSize = nVerts * 8;
    int texcoordsSize = 0;
    if (texcoords)
    {
        texcoordsSize = nVerts * ((dualTexcoords ? 4 : 2) * 2);
    }
    int normalsSize = 0;
    if (normals)
    {
        normalsSize = nVerts * kBytesPerNormal;
    }
    int weightsSize = 0;
    if (weights)
    {
        weightsSize = nVerts * kBytesPerWeights;
    }
    int colorsSize = 0;
    if (colors)
    {
        colorsSize = nVerts * kBytesPerColor;
    }

    void* gxDL = NULL;
    unsigned int dlSize = 0;
    DCStoreRangeNoSync(xyzs, xyzsSize);
    if (texcoords)
    {
        DCStoreRangeNoSync(texcoords, texcoordsSize);
    }
    if (colors)
    {
        DCStoreRangeNoSync(colors, colorsSize);
    }
    if (normals)
    {
        DCStoreRangeNoSync(normals, normalsSize);
    }
    if (weights)
    {
        DCStoreRangeNoSync(weights, weightsSize);
    }
    PPCSync();

    bool skinned = weights != NULL;
    if (_ngcUseGXDisplayList)
    {
        gxDL = _ngcRenderer.CreateGXDisplayList(m_pdl, GX_TRIANGLESTRIP, nVerts, xyzs, texcoords, colors, normals,
                                                dlSize, dualTexcoords, skinned);
    }

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 0);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(5);
    pCommand->command = E_DL_TRI_STRIP_PACKED_INT;
    pCommand->dn[0] = nVerts;
    pCommand->dw[0] = dlSize;
    pCommand->db[0] = dualTexcoords | (skinned ? E_DL_SKINNED : 0);

    unsigned int* p32 = &pCommand->dw[1];
    p32[0] = (unsigned int)xyzs;
    p32[1] = (unsigned int)texcoords;
    p32[2] = (unsigned int)colors;
    p32[3] = (unsigned int)normals;
    p32[4] = (unsigned int)weights;
    p32[5] = numWeightMatrices;
    p32[6] = (unsigned int)gxDL;
    p32[7] = 0;
    EndCommand();
}

void ENgcRC::TriStrip(int nIndices,
                      int nVerts,
                      const unsigned short* indices,
                      const short* xyzs,
                      const short* texcoords,
                      const unsigned char* colors,
                      const signed char* normals,
                      unsigned char numWeightMatrices,
                      const unsigned char* weights,
                      short** pCallDL)
{
    if (nVerts == 0)
    {
        return;
    }

    int xyzsSize = nVerts * 8;
    int texcoordsSize = 0;
    if (texcoords)
    {
        texcoordsSize = nVerts * 4;
    }
    int normalsSize = 0;
    if (normals)
    {
        normalsSize = nVerts * kBytesPerNormal;
    }
    int weightsSize = 0;
    if (weights)
    {
        weightsSize = nVerts * kBytesPerWeights;
    }
    int colorsSize = 0;
    if (colors)
    {
        colorsSize = nVerts * kBytesPerColor;
    }

    int memNeeded = ROUND_UP(xyzsSize, kVertexDataAlign);
    memNeeded += texcoordsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);
    memNeeded += normalsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);
    memNeeded += weightsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);
    memNeeded += colorsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);

    char* p = (char*)Alloc(memNeeded, kVertexDataAlign);
    short* xyzsDL = (short*)p;
    p += xyzsSize;
    p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);

    short* texcoordsDL = NULL;
    if (texcoords)
    {
        texcoordsDL = (short*)p;
        p += texcoordsSize;
        p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);
    }

    signed char* normalsDL = NULL;
    if (normals)
    {
        normalsDL = (signed char*)p;
        p += normalsSize;
        p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);
    }

    unsigned char* weightsDL = NULL;
    if (weights)
    {
        weightsDL = (unsigned char*)p;
        p += weightsSize;
        p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);
    }

    unsigned char* colorsDL = NULL;
    if (colors)
    {
        colorsDL = (unsigned char*)p;
    }

    memcpy(xyzsDL, xyzs, xyzsSize);
    memcpy(texcoordsDL, texcoords, texcoordsSize);
    memcpy(normalsDL, normals, normalsSize);
    memcpy(weightsDL, weights, weightsSize);
    memcpy(colorsDL, colors, colorsSize);

    void* gxDL = NULL;
    unsigned int dlSize = 0;
    DCStoreRangeNoSync(xyzsDL, xyzsSize);
    DCStoreRangeNoSync(indices, nIndices * 2);
    if (texcoordsDL)
    {
        DCStoreRangeNoSync(texcoordsDL, texcoordsSize);
    }
    if (colorsDL)
    {
        DCStoreRangeNoSync(colorsDL, colorsSize);
    }
    if (normalsDL)
    {
        DCStoreRangeNoSync(normalsDL, normalsSize);
    }
    if (weightsDL)
    {
        DCStoreRangeNoSync(weightsDL, weightsSize);
    }
    PPCSync();

    if (_ngcUseGXDisplayList && !weights)
    {
        gxDL = _ngcRenderer.CreateGXDisplayList(m_pdl, GX_TRIANGLESTRIP, nIndices, indices, nVerts, xyzsDL, texcoordsDL,
                                                colorsDL, normalsDL, dlSize, false);
    }

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 0);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(5);
    pCommand->command = E_DL_TRI_STRIP_PACKED_INT;
    pCommand->dn[0] = nVerts;
    pCommand->dw[0] = dlSize;

    unsigned int* p32 = &pCommand->dw[1];
    p32[0] = (unsigned int)xyzsDL;
    p32[1] = (unsigned int)texcoordsDL;
    p32[2] = (unsigned int)colorsDL;
    p32[3] = (unsigned int)normalsDL;
    p32[4] = (unsigned int)weightsDL;
    p32[5] = numWeightMatrices;
    p32[6] = (unsigned int)gxDL;
    p32[7] = 0;
    EndCommand();
}

void ENgcRC::TriStripRef(int nIndices,
                         int nVerts,
                         const unsigned short* indices,
                         const short* xyzs,
                         const short* texcoords,
                         const unsigned char* colors,
                         const signed char* normals,
                         unsigned char numWeightMatrices,
                         const unsigned char* weights,
                         short** pCallDL)
{
    if (nVerts == 0)
    {
        return;
    }

    int xyzsSize = nVerts * 8;
    int texcoordsSize = 0;
    if (texcoords)
    {
        texcoordsSize = nVerts * 4;
    }
    int normalsSize = 0;
    if (normals)
    {
        normalsSize = nVerts * kBytesPerNormal;
    }
    int weightsSize = 0;
    if (weights)
    {
        weightsSize = nVerts * kBytesPerWeights;
    }
    int colorsSize = 0;
    if (colors)
    {
        colorsSize = nVerts * kBytesPerColor;
    }

    void* gxDL = NULL;
    unsigned int dlSize = 0;
    DCStoreRangeNoSync(xyzs, xyzsSize);
    DCStoreRangeNoSync(indices, nIndices * 2);
    if (texcoords)
    {
        DCStoreRangeNoSync(texcoords, texcoordsSize);
    }
    if (colors)
    {
        DCStoreRangeNoSync(colors, colorsSize);
    }
    if (normals)
    {
        DCStoreRangeNoSync(normals, normalsSize);
    }
    if (weights)
    {
        DCStoreRangeNoSync(weights, weightsSize);
    }
    PPCSync();

    if (_ngcUseGXDisplayList && !weights)
    {
        gxDL = _ngcRenderer.CreateGXDisplayList(m_pdl, GX_TRIANGLESTRIP, nIndices, indices, nVerts, xyzs, texcoords,
                                                colors, normals, dlSize, false);
    }

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 0);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(5);
    pCommand->command = E_DL_TRI_STRIP_PACKED_INT;
    pCommand->dn[0] = nVerts;
    pCommand->dw[0] = dlSize;

    unsigned int* p32 = &pCommand->dw[1];
    p32[0] = (unsigned int)xyzs;
    p32[1] = (unsigned int)texcoords;
    p32[2] = (unsigned int)colors;
    p32[3] = (unsigned int)normals;
    p32[4] = (unsigned int)weights;
    p32[5] = numWeightMatrices;
    p32[6] = (unsigned int)gxDL;
    p32[7] = 0;
    EndCommand();
}

void ENgcRC::TextureCacheInvalidate()
{
    ERC::BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandF32* p = (EDLEntryCommandF32*)ERC::NewEntry(1);
    p->command = E_DL_NGC_TEX_INVALIDATE_ALL;
    m_anyCommands = true;
    m_nOpen--;
}

void ENgcRC::TriStripDL(const unsigned char* dl,
                        int size,
                        int nVerts,
                        const float* xyzs,
                        const float* texcoords,
                        const unsigned char* colors,
                        const signed char* normals)
{
    if (size < 0)
    {
        return;
    }

    int xyzsSize = nVerts * (kFloatsPerPosition * sizeof(float));
    int texcoordsSize = 0;
    if (texcoords)
    {
        texcoordsSize = nVerts * (kFloatsPerTexCoord * sizeof(float));
    }
    int colorsSize = 0;
    if (colors)
    {
        colorsSize = nVerts * kBytesPerColor;
    }
    int normalsSize = 0;
    if (normals)
    {
        normalsSize = nVerts * kBytesPerNormal;
    }

    int memNeeded = ROUND_UP(xyzsSize, kVertexDataAlign);
    memNeeded += texcoordsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);
    memNeeded += colorsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);
    memNeeded += normalsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);

    char* p = (char*)Alloc(memNeeded, kVertexDataAlign);
    void* xyzsDL = p;
    p += xyzsSize;
    p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);

    void* texcoordsDL = NULL;
    if (texcoords)
    {
        texcoordsDL = p;
        p += texcoordsSize;
        p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);
    }

    void* colorsDL = NULL;
    if (colors)
    {
        colorsDL = p;
        p += colorsSize;
        p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);
    }

    void* normalsDL = NULL;
    if (normals)
    {
        normalsDL = p;
    }

    memcpy(xyzsDL, xyzs, xyzsSize);
    memcpy(texcoordsDL, texcoords, texcoordsSize);
    memcpy(colorsDL, colors, colorsSize);
    memcpy(normalsDL, normals, normalsSize);

    DCStoreRangeNoSync(xyzsDL, nVerts * kFloatsPerPosition * sizeof(float));
    DCStoreRangeNoSync(dl, size);
    if (texcoordsDL)
    {
        DCStoreRangeNoSync(texcoordsDL, nVerts * (kFloatsPerTexCoord * sizeof(float)));
    }
    if (colorsDL)
    {
        DCStoreRangeNoSync(colorsDL, nVerts * kBytesPerColor);
    }
    if (normalsDL)
    {
        DCStoreRangeNoSync(normalsDL, nVerts * kBytesPerNormal);
    }
    PPCSync();

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 0);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_NGC_GX_DISPLAY_LIST;
    pCommand->dw[0] = nVerts;

    unsigned int* p32 = &pCommand->dw[1];
    p32[0] = (unsigned int)xyzsDL;
    p32[1] = (unsigned int)texcoordsDL;
    p32[2] = (unsigned int)colorsDL;
    p32[3] = (unsigned int)normalsDL;
    p32[4] = (unsigned int)dl;
    p32[5] = size;
    EndCommand();
}

void ENgcRC::TriStripDLRef(const unsigned char* dl,
                           int size,
                           int nVerts,
                           const float* xyzs,
                           const float* texcoords,
                           const unsigned char* colors,
                           const signed char* normals,
                           bool dualTexCoords)
{
    if (size < 0)
    {
        return;
    }

    DCStoreRangeNoSync(xyzs, nVerts * (kFloatsPerPosition * sizeof(float)));
    DCStoreRangeNoSync(dl, size);
    if (texcoords)
    {
        DCStoreRangeNoSync(texcoords, nVerts * (kFloatsPerTexCoord * sizeof(float)));
    }
    if (colors)
    {
        DCStoreRangeNoSync(colors, nVerts * kBytesPerColor);
    }
    if (normals)
    {
        DCStoreRangeNoSync(normals, nVerts * kBytesPerNormal);
    }
    PPCSync();

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 0);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_NGC_GX_DISPLAY_LIST;
    pCommand->dw[0] = nVerts;
    pCommand->db[0] = dualTexCoords;

    unsigned int* p32 = &pCommand->dw[1];
    p32[0] = (unsigned int)xyzs;
    p32[1] = (unsigned int)texcoords;
    p32[2] = (unsigned int)colors;
    p32[3] = (unsigned int)normals;
    p32[4] = (unsigned int)dl;
    p32[5] = size;
    EndCommand();
}

void ENgcRC::TriStripDL(const unsigned char* dl,
                        int size,
                        int nVerts,
                        const short* xyzs,
                        const short* texcoords,
                        const unsigned char* colors,
                        const signed char* normals)
{
    if (size < 0)
    {
        return;
    }

    xyzs = (const short*)AllocAndCopy(xyzs, nVerts * sizeof(short) * 4);
    texcoords = (const short*)AllocAndCopy(texcoords, nVerts * 4);
    colors = (const unsigned char*)AllocAndCopy(colors, nVerts * 4);
    normals = (const signed char*)AllocAndCopy(normals, nVerts * 4);

    DCStoreRangeNoSync(xyzs, nVerts * 8);
    DCStoreRangeNoSync(dl, size);
    if (texcoords)
    {
        DCStoreRangeNoSync(texcoords, nVerts * 4);
    }
    if (colors)
    {
        DCStoreRangeNoSync(colors, nVerts * 4);
    }
    if (normals)
    {
        DCStoreRangeNoSync(normals, nVerts * 4);
    }
    PPCSync();

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 0);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_NGC_GX_DISPLAY_LIST_INT;
    pCommand->dw[0] = nVerts;

    unsigned int* p32 = &pCommand->dw[1];
    p32[0] = (unsigned int)xyzs;
    p32[1] = (unsigned int)texcoords;
    p32[2] = (unsigned int)colors;
    p32[3] = (unsigned int)normals;
    p32[4] = (unsigned int)dl;
    p32[5] = size;
    EndCommand();
}

void ENgcRC::TriStripDLRef(const unsigned char* dl,
                           int size,
                           int nVerts,
                           const short* xyzs,
                           const short* texcoords,
                           const unsigned char* colors,
                           const signed char* normals,
                           bool dualTexCoords,
                           bool vertexIntensity)
{
    if (size < 0)
    {
        return;
    }

    int attrSize = nVerts * 4;
    DCStoreRangeNoSync(xyzs, nVerts * 8);
    DCStoreRangeNoSync(dl, size);
    if (texcoords)
    {
        DCStoreRangeNoSync(texcoords, nVerts * (dualTexCoords ? 4 : 2) * 2);
    }
    if (colors)
    {
        DCStoreRangeNoSync(colors, attrSize);
    }
    if (normals)
    {
        DCStoreRangeNoSync(normals, attrSize);
    }
    PPCSync();

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 0);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_NGC_GX_DISPLAY_LIST_INT;
    pCommand->dw[0] = nVerts;
    pCommand->db[0] = dualTexCoords | (vertexIntensity ? E_DL_VERTEX_INTENSITY : 0);

    unsigned int* p32 = &pCommand->dw[1];
    p32[0] = (unsigned int)xyzs;
    p32[1] = (unsigned int)texcoords;
    p32[2] = (unsigned int)colors;
    p32[3] = (unsigned int)normals;
    p32[4] = (unsigned int)dl;
    p32[5] = size;
    EndCommand();
}

void ENgcRC::TriList(int nVerts,
                     const short* xyzs,
                     const short* texcoords,
                     const unsigned char* colors,
                     const signed char* normals,
                     const unsigned char* weights,
                     bool dualTexCoords)
{
    if (nVerts == 0)
    {
        return;
    }

    xyzs = (const short*)AllocAndCopy(xyzs, nVerts * sizeof(short) * 4);
    texcoords = (const short*)AllocAndCopy(texcoords, nVerts * ((dualTexCoords ? 4 : 2) * 2));
    colors = (const unsigned char*)AllocAndCopy(colors, nVerts * kBytesPerColor);
    normals = (const signed char*)AllocAndCopy(normals, nVerts * kBytesPerNormal);
    weights = (const unsigned char*)AllocAndCopy(weights, nVerts * kBytesPerWeights);

    void* gxDL = NULL;
    DCStoreRangeNoSync(xyzs, nVerts * 8);
    if (texcoords)
    {
        DCStoreRangeNoSync(texcoords, nVerts * (dualTexCoords ? 4 : 2) * 2);
    }
    if (colors)
    {
        DCStoreRangeNoSync(colors, nVerts * kBytesPerColor);
    }
    if (normals)
    {
        DCStoreRangeNoSync(normals, nVerts * kBytesPerNormal);
    }
    if (weights)
    {
        DCStoreRangeNoSync(weights, nVerts * kBytesPerWeights);
    }
    PPCSync();

    if (_ngcUseGXDisplayList && !weights)
    {
        unsigned int byteCount;
        gxDL = _ngcRenderer.CreateGXDisplayList(m_pdl, GX_TRIANGLES, nVerts, xyzs, texcoords, colors, normals,
                                                byteCount, dualTexCoords, false);
        weights = (const unsigned char*)byteCount;
    }

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 0);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_NGC_TRI_LIST_INT;
    pCommand->dw[0] = nVerts;
    pCommand->db[0] = dualTexCoords;

    unsigned int* p32 = &pCommand->dw[1];
    p32[0] = (unsigned int)xyzs;
    p32[1] = (unsigned int)texcoords;
    p32[2] = (unsigned int)colors;
    p32[3] = (unsigned int)normals;
    p32[4] = (unsigned int)weights;
    p32[5] = (unsigned int)gxDL;
    EndCommand();
}

void ENgcRC::TriList(int,
                     const float*,
                     const float*,
                     const unsigned char*,
                     const signed char*,
                     const unsigned char*,
                     bool)
{
}

void ENgcRC::ScreenTriList(int, const float*, const float*, const unsigned char*) {}

void ENgcRC::ReadMetrics()
{
    ERC::BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)ERC::NewEntry(1);
    p->command = E_DL_READ_METRICS;
    m_anyCommands = true;
    m_nOpen--;
}

void ENgcRC::Shader(ENgcShader* pShader, unsigned int overrideColor)
{
    if (pShader->m_validsig == kLiveObjectSig)
    {
        _ngcRenderer.SetShader(pShader, overrideColor);
    }
}

void ENgcRC::SetVertexMorphingOnOrOff(bool on) { _ngcRenderer.m_vertexMorphingOnOff = on; }

void ENgcRC::ScrambleRect(const EVec2& ul, const EVec2& lr, float z) { _ngcRenderer.ScrambleRect(ul, lr, z); }

void ENgcRC::ModelMatrixList(const EMat4* matrixList, int matrixCount)
{
    m_matrixListCount = matrixCount;
    _ngcRenderer.ModelMatrices(matrixList, matrixCount);
}

void ENgcRC::ModelMatrixIndex(int matrixNum, int listIndex)
{
    if (m_mode == RC_RETAINED)
    {
        ERC::ModelMatrixIndex(matrixNum, listIndex);
        return;
    }

    if (listIndex >= 0 && listIndex < E_MAX_MODEL_MATRICES && listIndex > m_highestReferencedMatrixIndex)
    {
        m_highestReferencedMatrixIndex = listIndex;
    }
    _ngcRenderer.ModelMatrixIndex(matrixNum, listIndex);
}

void ENgcRC::ModelMatrices(const EMat4* matrices, int matrixCount)
{
    ModelMatrixList(matrices, matrixCount);
    int maxNum = matrixCount < E_NGCRS_NUM_MODEL_MATRICES ? matrixCount : E_NGCRS_NUM_MODEL_MATRICES;
    for (int i = 0; i < maxNum; i++)
    {
        ModelMatrixIndex(i, i);
    }

    if (matrixCount - 1 > m_highestReferencedMatrixIndex)
    {
        m_highestReferencedMatrixIndex = matrixCount - 1;
    }
}

void ENgcRC::DisplayList(EDL* pDL)
{
    if (!pDL)
    {
        return;
    }
    if (pDL->m_matricesUsed > m_matrixListCount)
    {
        return;
    }

    m_pdl->m_nVerts += pDL->m_nVerts;
    if (pDL->m_textureRefs.Head() || pDL->m_dlRefs.Head())
    {
        AddDisplayListReference(pDL);
    }
    _ngcRenderer.Execute(pDL->m_pStart);
}

void ENgcRC::Texture(ETexture* pTexture, int stage)
{
    if (pTexture && pTexture->m_validsig != kLiveObjectSig)
    {
        return;
    }
    _ngcRenderer.SetTexture((ENgcTexture*)pTexture, stage);
}

void ENgcRC::SetMipMap(float, int) {}

void ENgcRC::EnableGeometryModes(unsigned int modeFlags)
{
    EDLEntryCommandU32 p;
    p.command = E_DL_ENABLE_GEOMETRY_MODES;
    p.dw[0] = modeFlags;
    _ngcRenderer.EnableGeometryModes((EDLEntry*)&p);
}

void ENgcRC::DisableGeometryModes(unsigned int modeFlags)
{
    EDLEntryCommandU32 p;
    p.command = E_DL_DISABLE_GEOMETRY_MODES;
    p.dw[0] = ~modeFlags;
    _ngcRenderer.DisableGeometryModes((EDLEntry*)&p);
}

void ENgcRC::SetGeometryModes(unsigned int modeFlags)
{
    EDLEntryCommandU32 p;
    p.command = E_DL_SET_GEOMETRY_MODES;
    p.dw[0] = modeFlags;
    _ngcRenderer.SetGeometryModes((EDLEntry*)&p);
}

void ENgcRC::EnableRasterModes(unsigned int modeFlags, int renderPass)
{
    EDLEntryCommandU32 p;
    p.command = E_DL_ENABLE_RASTER_MODES;
    p.db[0] = renderPass;
    p.dw[0] = modeFlags;
    _ngcRenderer.EnableRasterModes((EDLEntry*)&p);
}

void ENgcRC::DisableRasterModes(unsigned int modeFlags, int renderPass)
{
    EDLEntryCommandU32 p;
    p.command = E_DL_DISABLE_RASTER_MODES;
    p.db[0] = renderPass;
    p.dw[0] = ~modeFlags;
    _ngcRenderer.DisableRasterModes((EDLEntry*)&p);
}

void ENgcRC::SetRasterModes(unsigned int modeFlags, int renderPass)
{
    EDLEntryCommandU32 p;
    p.command = E_DL_SET_RASTER_MODES;
    p.db[0] = renderPass;
    p.dw[0] = modeFlags;
    _ngcRenderer.SetRasterModes((EDLEntry*)&p);
}

void ENgcRC::Viewport(EViewport* pViewport)
{
    EDLEntryCommandU32 p;
    p.command = E_DL_VIEWPORT;
    p.dw[0] = (unsigned int)pViewport;
    _ngcRenderer.Viewport((EDLEntry*)&p);
}

void ENgcRC::ClipRect(const TRect<float>& rect)
{
    EDLEntryCommandU16andU32 pCommand[4];
    pCommand[0].command = E_DL_CLIP_RECT;
    float* pf = (float*)&pCommand[1];
    pf[0] = rect.left;
    pf[1] = rect.top;
    pf[2] = rect.right;
    pf[3] = rect.bottom;
    _ngcRenderer.ClipRect((EDLEntry*)pCommand);
}

void ENgcRC::Scissor(TRect<float>* pRect)
{
    EDLEntryCommandU32 p;
    p.command = E_DL_SCISSOR;
    p.dw[0] = (unsigned int)pRect;
    _ngcRenderer.Scissor((EDLEntry*)&p);
}

void ENgcRC::ViewMatrix(const EMat4* pMatrix, int, float)
{
    EDLEntryCommandU32 p;
    p.command = E_DL_VIEW_MATRIX;
    p.dw[0] = (unsigned int)pMatrix;
    _ngcRenderer.ViewMatrix((EDLEntry*)&p);
}

void ENgcRC::ProjectionMatrix(const EMat4* pMatrix)
{
    EDLEntryCommandU32 p;
    p.command = E_DL_PROJECTION_MATRIX;
    p.dw[0] = (unsigned int)pMatrix;
    _ngcRenderer.ProjectionMatrix((EDLEntry*)&p);
}

void ENgcRC::WindowMatrix(const EMat4* pMatrix)
{
    EDLEntryCommandU32 p;
    p.command = E_DL_WINDOW_MATRIX;
    p.dw[0] = (unsigned int)pMatrix;
    _ngcRenderer.WindowMatrix((EDLEntry*)&p);
}

void ENgcRC::SaveState()
{
    EDLEntryCommandU32 p;
    p.command = E_DL_SAVE_STATE;
    _ngcRenderer.SaveState((EDLEntry*)&p);
}

void ENgcRC::RestoreState()
{
    EDLEntryCommandU32 p;
    p.command = E_DL_RESTORE_STATE;
    _ngcRenderer.RestoreState((EDLEntry*)&p);
}

void ENgcRC::Lights(ELights* pLights)
{
    EDLEntryCommandU32 p;
    int numDir = pLights ? pLights->numDir : 0;
    int numPoint = pLights ? pLights->numPoint : 0;
    p.command = E_DL_LIGHTS;
    p.dw[0] = (unsigned int)pLights;
    p.db[0] = numDir;
    p.db[1] = numPoint;
    _ngcRenderer.Lights((EDLEntry*)&p);
}

void ENgcRC::Material(EMaterial* pMaterial)
{
    EDLEntryCommandU32 p;
    p.command = E_DL_MATERIAL;
    p.dw[0] = (unsigned int)pMaterial;
    _ngcRenderer.Material((EDLEntry*)&p);
}

void ENgcRC::SetFogValues(float density, const EVec4& color) { _ngcRenderer.SetFogValues(density, color); }

void ENgcRC::Rect(const EVec2& v0, const EVec2& v1, const EVec2& v2, const EVec2& v3, const EVec4& color, float z)
{
    EDLEntryCommandU16andU32 p[9];
    p[0].command = E_DL_RECT;
    float* pf = (float*)&p[1];
    pf[0] = v0.x;
    pf[1] = v0.y;
    pf[2] = v1.x;
    pf[3] = v1.y;
    pf[4] = v2.x;
    pf[5] = v2.y;
    pf[6] = v3.x;
    pf[7] = v3.y;
    pf[8] = color.x;
    pf[9] = color.y;
    pf[10] = color.z;
    pf[11] = color.w;
    pf[12] = z;
    _ngcRenderer.Rect((EDLEntry*)p);
}

void ENgcRC::RectList(int count, float* rects, const EVec4& color, float z)
{
    if (count == 0)
    {
        return;
    }

    EDLEntryCommandU16andU32 pCommand[5];
    pCommand[0].command = E_DL_RECT_LIST;
    pCommand[0].dn[0] = count;
    pCommand[0].dw[0] = (unsigned int)rects;
    float* pf = (float*)&pCommand[1];
    pf[0] = color.x;
    pf[1] = color.y;
    pf[2] = color.z;
    pf[3] = color.w;
    pf[4] = z;
    _ngcRenderer.RectList((EDLEntry*)pCommand);
}

void ENgcRC::RectListRot(int count, float* rects, const EVec4& color, float z)
{
    if (count == 0)
    {
        return;
    }

    EDLEntryCommandU16andU32 pCommand[5];
    pCommand[0].command = E_DL_RECT_LIST_ROT;
    pCommand[0].dn[0] = count;
    pCommand[0].dw[0] = (unsigned int)rects;
    float* pf = (float*)&pCommand[1];
    pf[0] = color.x;
    pf[1] = color.y;
    pf[2] = color.z;
    pf[3] = color.w;
    pf[4] = z;
    _ngcRenderer.RectListRot((EDLEntry*)pCommand);
}

void ENgcRC::DirectRect(const EVec2& vPos, const EVec2& vScale, const EVec4& vColor, float depth)
{
    EDLEntryCommandU16andU32 p[7];
    p[0].command = E_DL_DIRECT_RECT;
    float* pf = (float*)&p[0].dw[1];
    pf[0] = vPos.x;
    pf[1] = vPos.y;
    pf[2] = vScale.x;
    pf[3] = vScale.y;
    pf[4] = vColor.x;
    pf[5] = vColor.y;
    pf[6] = vColor.z;
    pf[7] = vColor.w;
    pf[8] = depth;
    _ngcRenderer.DirectRect((EDLEntry*)p);
}

void ENgcRC::EnvironmentMap(bool enable, bool useNormals, int renderPass)
{
    if (enable)
    {
        TextureMatrix(&_pGfx->m_mNormalMap, useNormals ? E_TCSRC_REFLECT : E_TCSRC_NORMAL, true, false, renderPass);
        return;
    }
    DisableGeometryModes(renderPass ? E_GEOMETRY_TEXTUREMATRIX1 : E_GEOMETRY_TEXTUREMATRIX0);
}

void ENgcRC::TextureMatrix(const EMat4* pmTexture,
                           ETCTransformSource source,
                           bool useLookAt,
                           bool perspectiveDivide,
                           int renderPass)
{
    if (pmTexture)
    {
        EDLEntryCommandU32 p;
        p.command = E_DL_TEXTURE_MATRIX;
        p.dw[0] = (unsigned int)pmTexture;
        p.db[0] = source;

        unsigned int flags = renderPass ? E_GEOMETRY_TEXTUREMATRIX1 : E_GEOMETRY_TEXTUREMATRIX0;
        if (useLookAt)
        {
            flags |= E_GEOMETRY_TEXTURELOOKAT;
        }
        if (perspectiveDivide)
        {
            flags |= E_GEOMETRY_TEXTUREPERSPECTIVE;
        }

        p.db[1] = flags >> 7;
        _ngcRenderer.TextureMatrix((EDLEntry*)&p);
        return;
    }

    DisableGeometryModes(renderPass ? E_GEOMETRY_TEXTUREMATRIX1 : E_GEOMETRY_TEXTUREMATRIX0);
}

void ENgcRC::RecalcMatrices(int pos, int count)
{
    EDLEntryCommandU32 p;
    p.command = E_DL_RECALC_MATRICES;
    p.db[0] = pos;
    p.db[1] = count;
    _ngcRenderer.RecalcMatrices((EDLEntry*)&p);
}

void ENgcRC::GeometrySetup() {}

void ENgcRC::ZTest(bool enable, int method, int write, int renderPass)
{
    EDLEntryCommandU8andU32 p;
    p.command = E_DL_Z_TEST;
    p.db[0] = enable;
    p.db[1] = method;
    p.db[2] = write;
    p.dw[0] = renderPass;
    _ngcRenderer.ZTest((EDLEntry*)&p);
}

void ENgcRC::ZClear(float xUpperLeft, float yUpperLeft, float xLowerRight, float yLowerRight, float zval)
{
    _ngcGfx.m_pClearZShader->Select(this, 0);
    AlphaTest(true, E_ALPHATEST_ALWAYS, 0.5f, 0);
    ZTest(true, E_ZTEST_ALWAYS, 0, 0);
    SetRasterModes(E_RASTER_ALPHABLEND, 0);
    SetBlendMode(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_DST, 0.0f, 0);
    SetCombineMode(E_COMBINE_MODULATE, 0);
    Texture(NULL, 0);
    Texture(NULL, 1);
    Rect(EVec2(xUpperLeft, yUpperLeft), EVec2(xLowerRight, yLowerRight), EVec2(0.0f), EVec2(1.0f), EVec4(1.0f), zval);
    AlphaTest(true, E_ALPHATEST_GEQUAL, 0.5f, 0);
    ZTest(true, E_ZTEST_LEQUAL, 0, 0);
}

void ENgcRC::AlphaTest(bool enable, int method, float threshold, int renderPass)
{
    EDLEntryCommandU8andU32 p;
    threshold = E_RC_ALPHA_SCALE * threshold;
    threshold = threshold < 0.0f ? 0.0f : threshold > E_RC_ALPHA_SCALE ? E_RC_ALPHA_SCALE : threshold;
    p.command = E_DL_ALPHA_TEST;
    p.db[0] = enable;
    p.db[1] = method;
    p.db[2] = threshold;
    p.dw[0] = renderPass;
    _ngcRenderer.AlphaTest((EDLEntry*)&p);
}

void ENgcRC::Stencil(int write, int test, int value)
{
    EDLEntryCommandU8andU32 p;
    p.command = E_DL_STENCIL;
    p.db[0] = write;
    p.db[1] = test;
    p.db[2] = value;
    _ngcRenderer.Stencil((EDLEntry*)&p);
}

void ENgcRC::SetBlendMode(int a, int b, int c, int d, float fix, int pass)
{
    int k = (unsigned char)(E_RC_ALPHA_SCALE * fix);
    EDLEntryCommandU16andU32 p;
    p.command = E_DL_SET_BLEND_MODE;
    p.dn[0] = pass;
    p.dw[0] = E_BLEND_SETTINGS(a, b, c, d) | (k << 8);
    _ngcRenderer.SetBlendMode((EDLEntry*)&p);
}

void ENgcRC::SetCombineMode(int mode, int pass)
{
    EDLEntryCommandU16andU32 p;
    p.command = E_DL_SET_COMBINE_MODE;
    p.dw[0] = mode;
    p.dn[0] = pass;
    _ngcRenderer.SetCombineMode((EDLEntry*)&p);
}

void ENgcRC::SetAlpha(float alpha) { _ngcRenderer.SetAlpha(alpha); }

void ENgcRC::RenderSurface(ERenderSurface* pSurface, int which)
{
    EDLEntryCommandU32 p;
    p.command = E_DL_RENDER_SURFACE;
    p.db[0] = which;
    p.dw[0] = (unsigned int)pSurface;
    _ngcRenderer.RenderSurface((EDLEntry*)&p);
}

void ENgcRC::QuadList(int nVerts,
                      const float* xyzs,
                      const float* texcoords,
                      const unsigned char* colors,
                      const signed char* normals,
                      const short* const* pCallDL,
                      bool dualTexcoords)
{
    if (nVerts == 0)
    {
        return;
    }
    if (m_mode == RC_IMMEDIATE)
    {
        m_pdl->m_nVerts += nVerts;
        _ngcRenderer.QuadList(nVerts, xyzs, texcoords, colors, normals, NULL, NULL, dualTexcoords);
        return;
    }

    int xyzsSize = nVerts * (kFloatsPerPosition * sizeof(float));
    int texcoordsSize = 0;
    if (texcoords)
    {
        texcoordsSize = nVerts * ((dualTexcoords ? 4 : 2) * 4);
    }
    int normalsSize = 0;
    if (normals)
    {
        normalsSize = nVerts * kBytesPerNormal;
    }
    int colorsSize = 0;
    if (colors)
    {
        colorsSize = nVerts * kBytesPerColor;
    }

    int memNeeded = ROUND_UP(xyzsSize, kVertexDataAlign);
    memNeeded += texcoordsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);
    memNeeded += normalsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);
    memNeeded += colorsSize;
    memNeeded = ROUND_UP(memNeeded, kVertexDataAlign);

    char* p = (char*)Alloc(memNeeded, kVertexDataAlign);
    float* xyzsDL = (float*)p;
    p += xyzsSize;
    p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);

    float* texcoordsDL = NULL;
    if (texcoords)
    {
        texcoordsDL = (float*)p;
        p += texcoordsSize;
        p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);
    }

    signed char* normalsDL = NULL;
    if (normals)
    {
        normalsDL = (signed char*)p;
        p += normalsSize;
        p = (char*)ROUND_UP((unsigned int)p, kVertexDataAlign);
    }

    unsigned char* colorsDL = NULL;
    if (colors)
    {
        colorsDL = (unsigned char*)p;
    }
    unsigned char* weightsDL = NULL;

    memcpy(xyzsDL, xyzs, xyzsSize);
    memcpy(texcoordsDL, texcoords, texcoordsSize);
    memcpy(normalsDL, normals, normalsSize);
    memcpy(colorsDL, colors, colorsSize);

    void* gxDL = NULL;
    DCStoreRangeNoSync(xyzsDL, xyzsSize);
    if (texcoordsDL)
    {
        DCStoreRangeNoSync(texcoordsDL, texcoordsSize);
    }
    if (colorsDL)
    {
        DCStoreRangeNoSync(colorsDL, colorsSize);
    }
    if (normalsDL)
    {
        DCStoreRangeNoSync(normalsDL, normalsSize);
    }
    PPCSync();

    if (_ngcUseGXDisplayList)
    {
        unsigned int byteCount;
        gxDL = _ngcRenderer.CreateGXDisplayList(m_pdl, GX_QUADS, nVerts, xyzsDL, texcoordsDL, colorsDL, normalsDL,
                                                byteCount, dualTexcoords);
        weightsDL = (unsigned char*)byteCount;
    }

    BeginCommand(E_COMMANDCLASS_GEOMETRY, 8);
    m_pdl->m_nVerts += nVerts;
    EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
    pCommand->command = E_DL_QUAD_LIST;
    pCommand->dw[0] = nVerts;
    pCommand->db[0] = dualTexcoords;

    unsigned int* p32 = &pCommand->dw[1];
    p32[0] = (unsigned int)xyzsDL;
    p32[1] = (unsigned int)texcoordsDL;
    p32[2] = (unsigned int)colorsDL;
    p32[3] = (unsigned int)normalsDL;
    p32[4] = (unsigned int)weightsDL;
    p32[5] = (unsigned int)gxDL;
    EndCommand();
}

void ENgcRC::SpriteList(int nVerts,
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
    m_pdl->m_nVerts += nVerts;
    _ngcRenderer.SpriteListPacked(nVerts, xyzs, texcoords, colors, normals, weights);
}

void ENgcRC::LineList(const EGEVert* verts, int nVerts)
{
    if (nVerts == 0)
    {
        return;
    }
    if (m_mode == RC_IMMEDIATE)
    {
        m_pdl->m_nVerts += nVerts;
        _ngcRenderer.LineList(verts, nVerts);
        return;
    }
    ERC::LineList(verts, nVerts);
}

void ENgcRC::Debug(unsigned int, unsigned int) {}

void ENgcRC::ParticleListInfo(EGEParticleListInfo*) {}

void* ENgcRC::ParticleListBegin(unsigned int iParticles, unsigned int iParticleType)
{ return _ngcRenderer.ParticleListBegin(iParticles, iParticleType); }

void ENgcRC::ParticleListEnd(unsigned int iParticles) { _ngcRenderer.ParticleListEnd(iParticles); }

void ENgcRC::VertexMorphWeightsList(float* weights) { _ngcRenderer.VertexMorphWeightsList(weights); }

void ENgcRC::VertexMorphAndSyncCache(int nVerts, const short* xyzs, short** morphDeltas)
{
    if (nVerts == 0)
    {
        return;
    }

    if (morphDeltas && morphDeltas[0] && morphDeltas[1] && morphDeltas[2] && morphDeltas[3])
    {
        memcpy(morphDeltas[3], xyzs, nVerts * 8);
        BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
        EDLEntryCommandU16andU32* pCommand = (EDLEntryCommandU16andU32*)NewEntry(4);
        pCommand->command = E_DL_VERTEX_MORPH;
        pCommand->dn[0] = nVerts;
        unsigned int* p32 = &pCommand->dw[1];
        p32[0] = (unsigned int)xyzs;
        p32[1] = (unsigned int)morphDeltas[0];
        p32[2] = (unsigned int)morphDeltas[1];
        p32[3] = (unsigned int)morphDeltas[2];
        p32[4] = (unsigned int)morphDeltas[3];
        EndCommand();
    }
}

void ENgcRC::VertexMorphAndSyncCacheEnd()
{
    BeginCommand(E_COMMANDCLASS_DEFAULT, 0);
    EDLEntryCommandU32* pCommand = (EDLEntryCommandU32*)NewEntry(1);
    pCommand->command = E_DL_VERTEX_MORPH_END;
    EndCommand();
}
