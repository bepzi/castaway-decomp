#ifndef PS2_LIBDMA_H
#define PS2_LIBDMA_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    volatile unsigned int chcr;
    unsigned int p0[3];
    volatile void* madr;
    unsigned int p1[3];
    volatile unsigned int qwc;
    unsigned int p2[3];
    volatile void* tadr;
} sceDmaChan;

#define SCE_DMA_GIF 2

int sceDmaReset(int mode);
sceDmaChan* sceDmaGetChan(int id);
void sceDmaSend(sceDmaChan* pChannel, void* pTag);

#ifdef __cplusplus
}
#endif

#endif
