#ifndef PS2_LIBGRAPH_H
#define PS2_LIBGRAPH_H

#include <EABase/eabase.h>
#include <eeregs.h>
#include <eestruct.h>
#include <eetypes.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SCE_GS_INTERLACE 1
#define SCE_GS_FIELD 0
#define SCE_GS_NTSC 2
#define SCE_GS_PAL 3

typedef struct {
    tGS_PMODE pmode;
    tGS_SMODE2 smode2;
    tGS_DISPFB2 dispfb;
    tGS_DISPLAY2 display;
    tGS_BGCOLOR bgcolor;
} sceGsDispEnv;

typedef struct {
    uint64_t giftag[2];
    uint64_t bitbltbuf;
    uint64_t bitbltbufaddr;
    uint64_t trxpos;
    uint64_t trxposaddr;
    uint64_t trxreg;
    uint64_t trxregaddr;
    uint64_t trxdir;
    uint64_t trxdiraddr;
    uint64_t giftag1[2];
} sceGsLoadImage __attribute__((aligned(16)));

typedef struct {
    unsigned int vifcode[4];
    uint64_t giftag[2];
    uint64_t bitbltbuf;
    uint64_t bitbltbufaddr;
    uint64_t trxpos;
    uint64_t trxposaddr;
    uint64_t trxreg;
    uint64_t trxregaddr;
    uint64_t finish;
    uint64_t finishaddr;
    uint64_t trxdir;
    uint64_t trxdiraddr;
} sceGsStoreImage __attribute__((aligned(16)));

typedef struct {
    uint64_t frame1;
    uint64_t frame1addr;
    uint64_t zbuf1;
    uint64_t zbuf1addr;
    uint64_t xyoffset1;
    uint64_t xyoffset1addr;
    uint64_t scissor1;
    uint64_t scissor1addr;
    uint64_t prmodecont;
    uint64_t prmodecontaddr;
    uint64_t colclamp;
    uint64_t colclampaddr;
    uint64_t dthe;
    uint64_t dtheaddr;
    uint64_t test1;
    uint64_t test1addr;
} sceGsDrawEnv1 __attribute__((aligned(16)));

typedef struct {
    uint64_t testa;
    uint64_t testaaddr;
    uint64_t prim;
    uint64_t primaddr;
    uint64_t rgbaq;
    uint64_t rgbaqaddr;
    uint64_t xyz2a;
    uint64_t xyz2aaddr;
    uint64_t xyz2b;
    uint64_t xyz2baddr;
    uint64_t testb;
    uint64_t testbaddr;
} sceGsClear __attribute__((aligned(16)));

typedef struct {
    sceGsDispEnv disp[2];
    uint64_t giftag0[2];
    sceGsDrawEnv1 draw0;
    sceGsClear clear0;
    uint64_t giftag1[2];
    sceGsDrawEnv1 draw1;
    sceGsClear clear1;
} sceGsDBuff __attribute__((aligned(16)));

void sceGsResetPath(void);
int sceGsSyncPath(int mode, unsigned short timeout);
void sceGsResetGraph(short mode, short inter, short omode, short ffmode);
void sceGsSetDefDispEnv(sceGsDispEnv* disp, short psm, short w, short h, short dx, short dy);
void sceGsSetDefDBuff(sceGsDBuff* dp, short psm, short w, short h, short ztest, short zpsm, short clear);
int sceGsSwapDBuff(sceGsDBuff* db, int id);
int sceGsSyncV(int mode);
int sceGsSetDefLoadImage(sceGsLoadImage* lp, short dbp, short dbw, short dpsm, short dsax, short dsay, short rrw,
                         short rrh);
int sceGsSetDefStoreImage(sceGsStoreImage* sp, short sbp, short sbw, short spsm, short ssax, short ssay, short rrw,
                          short rrh);
int sceGsExecLoadImage(sceGsLoadImage* lp, u_long128* srcaddr);
unsigned long sceGsPutIMR(unsigned long imr);
unsigned long sceGsGetIMR(void);

#ifdef __cplusplus
}
#endif

#endif
