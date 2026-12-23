#ifndef COMMON_ENGINE_PS2_E_PS2PACKET_H
#define COMMON_ENGINE_PS2_E_PS2PACKET_H

#include <EABase/eabase.h>
#include <eeregs.h>
#include <eestruct.h>
#include "common/base/ps2/e_ps2memory.h"

enum EPs2DmaTag
{
    kDmaTagRefe = 0,
    kDmaTagCnt = 1 << 28,
    kDmaTagNext = 2 << 28,
    kDmaTagRef = 3 << 28,
    kDmaTagCall = 5 << 28,
    kDmaTagRet = 6 << 28,
    kDmaTagEnd = 7 << 28
};

static inline uint64_t DmaCnt(int nQuadwords) { return kDmaTagCnt | nQuadwords; }

static inline uint64_t DmaRef(const void* pData, int nQuadwords)
{ return ((uint64_t)(int)pData << 32) | kDmaTagRef | nQuadwords; }

static inline uint64_t DmaEnd(int nQuadwords) { return kDmaTagEnd | nQuadwords; }

static inline uint64_t VifCodes(unsigned int first, unsigned int second) { return first | ((uint64_t)second << 32); }

static const unsigned int kPath3Masked = 0x8000;

static const unsigned int kStartGifChain = D_CHCR_DIR_M | (1 << D_CHCR_MOD_O) | D_CHCR_STR_M;
static const unsigned int kStartVif1Chain = kStartGifChain | D_CHCR_TTE_M;

static const uint64_t kUseTextureAlpha = SCE_GS_SET_TEX0(0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0);
static const uint64_t kVertexRegisters = SCE_GS_ST | (SCE_GS_RGBAQ << 4) | (SCE_GS_XYZF2 << 8);
static const unsigned int kFloatOne = 0x3f800000;

#endif
