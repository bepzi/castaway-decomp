#ifndef COMMON_ENGINE_NGC_GX_MISSING_H
#define COMMON_ENGINE_NGC_GX_MISSING_H

#include <revolution/GX.h>

extern "C"
{
    void GXDrawDone(void);
    void GXPixModeSync(void);
    void GXPokeBlendMode(GXBlendMode type, GXBlendFactor src_factor, GXBlendFactor dst_factor, GXLogicOp op);
    void GXPokeAlphaMode(GXCompare func, u8 threshold);
    void GXPeekARGB(u16 x, u16 y, u32* color);
    void GXPokeARGB(u16 x, u16 y, u32 color);
    void GXPeekZ(u16 x, u16 y, u32* z);
    void GXPokeZ(u16 x, u16 y, u32 z);
}

#endif
