#ifndef RVL_SDK_PUBLIC_THP_H
#define RVL_SDK_PUBLIC_THP_H
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

BOOL THPInit(void);
s32 THPVideoDecode(void* file, void* tileY, void* tileU, void* tileV, void* work);
u32 THPAudioDecode(unsigned char* audioBuffer, unsigned char* ptr, int flag);

#ifdef __cplusplus
}
#endif
#endif
