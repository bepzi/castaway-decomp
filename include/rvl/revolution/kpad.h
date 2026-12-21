#ifndef RVL_SDK_KPAD_H
#define RVL_SDK_KPAD_H
#include <revolution/types.h>
#include <revolution/MTX/mtx.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct Vec2 {
    float x;
    float y;
} Vec2;

typedef union KPADEXStatus {
    struct {
        Vec2 stick;
        Vec acc;
        float acc_value;
        float acc_speed;
    } fs;
    struct {
        unsigned long hold;
        unsigned long trig;
        unsigned long release;
        Vec2 lstick;
        Vec2 rstick;
        float ltrigger;
        float rtrigger;
    } cl;
} KPADEXStatus;

#define KPAD_BUTTON_HOME 0x8000

typedef struct KPADStatus {
    unsigned long hold;
    unsigned long trig;
    unsigned long release;
    Vec acc;
    float acc_value;
    float acc_speed;
    Vec2 pos;
    Vec2 vec;
    float speed;
    Vec2 horizon;
    Vec2 hori_vec;
    float hori_speed;
    float dist;
    float dist_vec;
    float dist_speed;
    Vec2 acc_vertical;
    unsigned char dev_type;
    signed char wpad_err;
    signed char dpd_valid_fg;
    unsigned char data_format;
    KPADEXStatus ex_status;
} KPADStatus;

void KPADInit(void);
s32 KPADRead(s32 chan, KPADStatus* samplingBufs, u32 length);
void KPADSetPosParam(s32 chan, f32 radius, f32 sensitivity);
void KPADEnableDPD(s32 chan);
void KPADDisableDPD(s32 chan);
void KPADSetAccParam(s32 chan, f32 radius, f32 sensitivity);

#ifdef __cplusplus
}
#endif
#endif
