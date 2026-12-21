#ifndef RVL_SDK_GX_TEXTURE_H
#define RVL_SDK_GX_TEXTURE_H
#include <revolution/GX/GXInit.h>
#include <revolution/GX/GXTypes.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

u32 GXGetTexBufferSize(u16 width, u16 height, u32 format, GXBool mipmap,
                       u8 maxLod);
void GXInitTexObj(GXTexObj* obj, void* image, u16 width, u16 height, u32 format,
                  GXTexWrapMode wrapS, GXTexWrapMode wrapT, GXBool mipmap);
void GXInitTexObjCI(GXTexObj* obj, void* image, u16 width, u16 height,
                    u32 format, GXTexWrapMode wrapS, GXTexWrapMode wrapT,
                    GXBool mipmap, u32 tlutName);
void GXInitTexObjLOD(GXTexObj* obj, GXTexFilter minFilter,
                     GXTexFilter magFilter, f32 minLod, f32 maxLod, f32 lodBias,
                     GXBool biasClamp, GXBool edgeLod, GXAnisotropy maxAniso);
void GXInitTexObjTlut(GXTexObj* obj, u32 tlutName);
void GXLoadTexObj(const GXTexObj* obj, GXTexMapID map);
void GXInitTlutObj(GXTlutObj* obj, void* lut, GXTlutFmt format, u16 numEntries);
void GXLoadTlut(const GXTlutObj* obj, u32 tlutName);
void GXInvalidateTexAll(void);

#ifdef __cplusplus
}
#endif
#endif
