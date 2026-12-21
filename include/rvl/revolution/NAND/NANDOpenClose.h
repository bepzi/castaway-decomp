#ifndef RVL_SDK_NAND_OPEN_CLOSE_H
#define RVL_SDK_NAND_OPEN_CLOSE_H
#include <revolution/NAND/nand.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

NANDResult NANDOpen(const char* path, NANDFileInfo* info, u8 mode);

NANDResult NANDClose(NANDFileInfo* info);

#ifdef __cplusplus
}
#endif
#endif
