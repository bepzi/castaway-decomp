#ifndef RVL_SDK_MTX_MTX44_H
#define RVL_SDK_MTX_MTX44_H
#include <revolution/MTX/mtx.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

void C_MTXOrtho(Mtx44, f32, f32, f32, f32, f32, f32);

void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
#ifdef __cplusplus
}
#endif
#endif
