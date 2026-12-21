#ifndef RVL_SDK_TPL_H
#define RVL_SDK_TPL_H
#include <revolution/GX.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

/**
 * Documentation from:
 * https://github.com/soopercool101/BrawlCrate/blob/master/BrawlLib/SSBB/Types/TPL.cs
 * https://wiki.tockdom.com/wiki/TPL_(File_Format)
 * DWARF debugging info
 */

typedef struct TPLHeader {
    u16 height;
    u16 width;
    u32 format;
    char* data;
    GXTexWrapMode wrapS;
    GXTexWrapMode wrapT;
    GXTexFilter minFilter;
    GXTexFilter magFilter;
    f32 LODBias;
    u8 edgeLODEnable;
    u8 minLOD;
    u8 maxLOD;
    u8 unpacked;
} TPLHeader;

typedef struct TPLClutHeader {
    u16 numEntries;
    u8 unpacked;
    u8 pad8;
    GXTlutFmt format;
    char* data;
} TPLClutHeader;

typedef struct TPLDescriptor {
    TPLHeader* textureHeader;
    TPLClutHeader* CLUTHeader;
} TPLDescriptor;

typedef struct TPLPalette {
    u32 versionNumber;
    u32 numDescriptors;
    TPLDescriptor* descriptorArray;
} TPLPalette;

void TPLBind(TPLPalette* pal);
void TPLGetGXTexObjFromPalette(TPLPalette* pal, GXTexObj* obj, u32 id);

#ifdef __cplusplus
}
#endif
#endif
