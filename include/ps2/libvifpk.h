#ifndef PS2_LIBVIFPK_H
#define PS2_LIBVIFPK_H

/* Codes of the VU interface. */
#define SCE_VIF1_SET(cmd, num, imm) ((unsigned int)(imm) | ((unsigned int)(num) << 16) | ((unsigned int)(cmd) << 24))

#define SCE_VIF1_SET_NOP() SCE_VIF1_SET(0x00, 0, 0)
#define SCE_VIF1_SET_STCYCL(wl, cl) SCE_VIF1_SET(0x01, 0, (cl) | ((wl) << 8))
#define SCE_VIF1_SET_OFFSET(offset) SCE_VIF1_SET(0x02, 0, (unsigned short)(offset))
#define SCE_VIF1_SET_BASE(base) SCE_VIF1_SET(0x03, 0, (unsigned short)(base))
#define SCE_VIF1_SET_STMOD(mode) SCE_VIF1_SET(0x05, 0, mode)
#define SCE_VIF1_SET_MSKPATH3(mask) SCE_VIF1_SET(0x06, 0, mask)
#define SCE_VIF1_SET_FLUSHE() SCE_VIF1_SET(0x10, 0, 0)
#define SCE_VIF1_SET_FLUSH() SCE_VIF1_SET(0x11, 0, 0)
#define SCE_VIF1_SET_FLUSHA() SCE_VIF1_SET(0x13, 0, 0)
#define SCE_VIF1_SET_MSCAL(vuaddr) SCE_VIF1_SET(0x14, 0, vuaddr)
#define SCE_VIF1_SET_MSCALF(vuaddr) SCE_VIF1_SET(0x15, 0, vuaddr)
#define SCE_VIF1_SET_MSCNT() SCE_VIF1_SET(0x17, 0, 0)
#define SCE_VIF1_SET_STMASK() SCE_VIF1_SET(0x20, 0, 0)
#define SCE_VIF1_SET_STROW() SCE_VIF1_SET(0x30, 0, 0)
#define SCE_VIF1_SET_STCOL() SCE_VIF1_SET(0x31, 0, 0)
#define SCE_VIF1_SET_DIRECT(count) SCE_VIF1_SET(0x50, 0, count)
#define SCE_VIF1_SET_UNPACK(vuaddr, num, type) SCE_VIF1_SET(0x60 | (type), num, vuaddr)

/* Types of UNPACK. */
#define SCE_VIF1_S_32 0x00
#define SCE_VIF1_S_16 0x01
#define SCE_VIF1_V2_32 0x04
#define SCE_VIF1_V2_16 0x05
#define SCE_VIF1_V4_32 0x0c
#define SCE_VIF1_V4_16 0x0d
#define SCE_VIF1_V4_8 0x0e
#define SCE_VIF1_V4_5 0x0f

/* Flags of UNPACK's address: relative to the current double buffer, unsigned. */
#define SCE_VIF1_UNPACK_TOPS 0x8000
#define SCE_VIF1_UNPACK_UNSIGNED 0x4000

#endif
