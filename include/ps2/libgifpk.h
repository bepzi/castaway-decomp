#ifndef PS2_LIBGIFPK_H
#define PS2_LIBGIFPK_H

#include <eetypes.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    unsigned int* pCurrent;
    u_long128* pBase;
    unsigned int* pDmaTag;
    u_long128* pGifTag;
} sceGifPacket;

void sceGifPkInit(sceGifPacket* pPacket, u_long128* pBase);
void sceGifPkReset(sceGifPacket* pPacket);
void sceGifPkTerminate(sceGifPacket* pPacket);
void sceGifPkCnt(sceGifPacket* pPacket, unsigned int opt1, unsigned int opt2, unsigned int flag);
void sceGifPkRef(sceGifPacket* pPacket,
                 const u_long128* pMadr,
                 unsigned int qwc,
                 unsigned int opt1,
                 unsigned int opt2,
                 unsigned int flag);
void sceGifPkEnd(sceGifPacket* pPacket, unsigned int opt1, unsigned int opt2, unsigned int flag);
void sceGifPkAddGsData(sceGifPacket* pPacket, unsigned long data);
void sceGifPkAddGsAD(sceGifPacket* pPacket, unsigned int reg, unsigned long data);

#ifdef __cplusplus
}
#endif

#endif
