#ifndef RVL_SDK_GX_LIGHT_H
#define RVL_SDK_GX_LIGHT_H
#include <revolution/GX/GXInternal.h>
#include <revolution/GX/GXTypes.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

GX_DECL_PUBLIC_STRUCT(GXLightObj, 64);

void GXInitLightAttnA(GXLightObj* light, f32 a, f32 b, f32 c);
void GXInitLightAttnK(GXLightObj* light, f32 a, f32 b, f32 c);
void GXInitLightSpot(GXLightObj* light, f32 angle, GXSpotFn fn);
void GXInitLightDistAttn(GXLightObj* light, f32 distance, f32 brightness,
                         GXDistAttnFn fn);
#ifdef __cplusplus
// The game's code stores these fields itself, each call one statement: the position and the colour as
// whole words, the direction negated component by component.
#define GXInitLightPos(light, x, y, z)                                                                       \
    (*(u32*)&((GXLightObjImpl*)(light))->posX = *(u32*)&(x), *(u32*)&((GXLightObjImpl*)(light))->posY = *(u32*)&(y), \
     *(u32*)&((GXLightObjImpl*)(light))->posZ = *(u32*)&(z))
#define GXInitLightDir(light, x, y, z)                                                               \
    (((GXLightObjImpl*)(light))->dirX = -(x), ((GXLightObjImpl*)(light))->dirY = -(y), \
     ((GXLightObjImpl*)(light))->dirZ = -(z))
#define GXInitLightColor(light, clr) (*(u32*)&((GXLightObjImpl*)(light))->color = *(u32*)&(clr))
#else
void GXInitLightPos(GXLightObj* light, f32 x, f32 y, f32 z);
void GXInitLightDir(GXLightObj* light, f32 x, f32 y, f32 z);
void GXInitLightColor(GXLightObj* light, GXColor color);
#endif
void GXLoadLightObjImm(const GXLightObj* light, GXLightID id);
void GXSetChanAmbColor(GXChannelID chan, GXColor color);
void GXSetChanMatColor(GXChannelID chan, GXColor color);
void GXSetNumChans(u8 num);
void GXSetChanCtrl(GXChannelID chan, GXBool enable, GXColorSrc ambSrc,
                   GXColorSrc matSrc, GXLightID lightMask, GXDiffuseFn diffFn,
                   GXAttnFn attnFn);

#ifdef __cplusplus
}
#endif
#endif
