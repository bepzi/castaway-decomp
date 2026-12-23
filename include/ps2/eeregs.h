#ifndef PS2_EEREGS_H
#define PS2_EEREGS_H

#include <eetypes.h>

/* Hardware registers of the Emotion Engine. */
#define T0_COUNT ((volatile unsigned int*)0x10000000)
#define T0_MODE ((volatile unsigned int*)0x10000010)

#define T_MODE_CLKS_O 0
#define T_MODE_CLKS_HBLNK 3
#define T_MODE_CUE_M (0x01 << 7)

#define GIF_CTRL ((volatile unsigned int*)0x10003000)
#define GIF_MODE ((volatile unsigned int*)0x10003010)
#define GIF_STAT ((volatile unsigned int*)0x10003020)
#define GIF_FIFO ((volatile u_long128*)0x10006000)

#define GIF_CTRL_RST_M (0x01 << 0)

#define GIF_MODE_M3R_M (0x01 << 0)
#define GIF_MODE_IMT_M (0x01 << 2)

#define GIF_STAT_APATH_M (0x03 << 10)

#define VIF1_STAT ((volatile unsigned int*)0x10003c00)
#define VIF1_FBRST ((volatile unsigned int*)0x10003c10)
#define VIF1_FIFO ((volatile u_long128*)0x10005000)

#define VIF1_STAT_VPS_M (0x03 << 0)
#define VIF1_STAT_FDR_M (0x01 << 23)
#define VIF1_STAT_FQC_M (0x1f << 24)

#define VIF1_FBRST_RST_M (0x01 << 0)

#define D1_CHCR ((volatile unsigned int*)0x10009000)
#define D1_MADR ((volatile unsigned int*)0x10009010)
#define D1_QWC ((volatile unsigned int*)0x10009020)
#define D1_TADR ((volatile unsigned int*)0x10009030)

#define D2_CHCR ((volatile unsigned int*)0x1000a000)
#define D2_QWC ((volatile unsigned int*)0x1000a020)
#define D2_TADR ((volatile unsigned int*)0x1000a030)

#define D3_CHCR ((volatile unsigned int*)0x1000b000)
#define D3_QWC ((volatile unsigned int*)0x1000b020)

#define D4_CHCR ((volatile unsigned int*)0x1000b400)
#define D4_MADR ((volatile unsigned int*)0x1000b410)
#define D4_QWC ((volatile unsigned int*)0x1000b420)

#define D8_CHCR ((volatile unsigned int*)0x1000d000)
#define D8_MADR ((volatile unsigned int*)0x1000d010)
#define D8_QWC ((volatile unsigned int*)0x1000d020)
#define D8_SADR ((volatile unsigned int*)0x1000d080)

#define D_CTRL ((volatile unsigned int*)0x1000e000)
#define D_STAT ((volatile unsigned int*)0x1000e010)

#define D_ENABLER ((volatile unsigned int*)0x1000f520)
#define D_ENABLEW ((volatile unsigned int*)0x1000f590)

#define D_CHCR_DIR_M (0x01 << 0)
#define D_CHCR_MOD_O 2
#define D_CHCR_TTE_M (0x01 << 6)
#define D_CHCR_STR_M (0x01 << 8)

#define D_CTRL_DMAE_M (0x01 << 0)
#define D_CTRL_RELE_M (0x01 << 1)

#define D_ENABLE_CPND_M (0x01 << 16)

#define D_STAT_CIS1_M (0x01 << 1)
#define D_STAT_CIS2_M (0x01 << 2)

/* Control register VI29 of VU0: the state of both vector units. */
#define VPU_STAT_VBS1_M (0x01 << 8)

/* Registers of the Graphics Synthesizer. */
#define GS_PMODE ((volatile unsigned long*)0x12000000)
#define GS_SMODE2 ((volatile unsigned long*)0x12000020)
#define GS_DISPFB1 ((volatile unsigned long*)0x12000070)
#define GS_DISPLAY1 ((volatile unsigned long*)0x12000080)
#define GS_DISPFB2 ((volatile unsigned long*)0x12000090)
#define GS_DISPLAY2 ((volatile unsigned long*)0x120000a0)
#define GS_CSR ((volatile unsigned long*)0x12001000)
#define GS_BUSDIR ((volatile unsigned long*)0x12001040)

#define GS_CSR_FINISH_M (0x01 << 1)
#define GS_CSR_RESET_M (0x01 << 8)
#define GS_CSR_FIELD_O 13
#define GS_CSR_FIELD_M (0x01 << 13)

#define GS_IMR_FINISHMSK_M (0x01 << 9)

typedef struct {
    unsigned EN1 : 1;
    unsigned EN2 : 1;
    unsigned CRTMD : 3;
    unsigned MMOD : 1;
    unsigned AMOD : 1;
    unsigned SLBG : 1;
    unsigned ALP : 8;
    unsigned p0 : 16;
    unsigned p1 : 32;
} tGS_PMODE;

typedef struct {
    unsigned INT : 1;
    unsigned FFMD : 1;
    unsigned DPMS : 2;
    unsigned p0 : 28;
    unsigned p1 : 32;
} tGS_SMODE2;

typedef struct {
    unsigned FBP : 9;
    unsigned FBW : 6;
    unsigned PSM : 5;
    unsigned p0 : 12;
    unsigned DBX : 11;
    unsigned DBY : 11;
    unsigned p1 : 10;
} tGS_DISPFB1, tGS_DISPFB2;

typedef struct {
    unsigned DX : 12;
    unsigned DY : 11;
    unsigned MAGH : 4;
    unsigned MAGV : 2;
    unsigned p0 : 3;
    unsigned DW : 12;
    unsigned DH : 11;
    unsigned p1 : 9;
} tGS_DISPLAY1, tGS_DISPLAY2;

typedef struct {
    unsigned R : 8;
    unsigned G : 8;
    unsigned B : 8;
    unsigned p0 : 8;
    unsigned p1 : 32;
} tGS_BGCOLOR;

#endif
