#ifndef RVL_SDK_NAND_CORE_H
#define RVL_SDK_NAND_CORE_H
#include <revolution/NAND/nand.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

NANDResult NANDInit(void);
NANDResult NANDGetType(const char* path, u8* type);

#ifdef __cplusplus
}
#endif
#endif
