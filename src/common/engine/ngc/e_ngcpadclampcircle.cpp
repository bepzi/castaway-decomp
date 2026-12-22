#include <revolution/PAD.h>
#include <math.h>
#include "common/base/core/e_math.h"
#include "common/engine/ngc/e_ngcctrlmanager.h"

static const float kStickRadius = 56.0f;
static const float kSubstickRadius = 44.0f;
static const int kStickMin = 15;
static const int kSubstickMin = 15;
static const int kTriggerMin = 30;
static const int kTriggerMax = 180;

static void ClampGenericStick(signed char* px, signed char* py, float, float, int min, int minSq);
static void ClampGenericTrigger(unsigned char* p, unsigned char lo, unsigned char hi);

extern "C" void PADClampCircle(PADStatus* status)
{
    for (unsigned int i = 0; i < kNumPads; i++, status++)
    {
        if (status->err != PAD_ERR_NONE)
        {
            continue;
        }

        ClampGenericStick(&status->stickX, &status->stickY, kStickRadius, kStickRadius * kStickRadius, kStickMin,
                          kStickMin * kStickMin);
        ClampGenericStick(&status->substickX, &status->substickY, kSubstickRadius, kSubstickRadius * kSubstickRadius,
                          kSubstickMin, kSubstickMin * kSubstickMin);
        ClampGenericTrigger(&status->triggerLeft, kTriggerMin, kTriggerMax);
        ClampGenericTrigger(&status->triggerRight, kTriggerMin, kTriggerMax);
    }
}

static void ClampGenericStick(signed char* px, signed char* py, float, float, int min, int minSq)
{
    int xStick = *px;
    int yStick = *py;
    float squaredLength = xStick * xStick + yStick * yStick;
    if (squaredLength < minSq)
    {
        xStick = 0;
        yStick = 0;
    }
    else
    {
        float length = fastsqrtf(squaredLength);
        float xFloatValue = xStick / length;
        float yFloatValue = yStick / length;
        length -= min;
        xFloatValue *= length;
        yFloatValue *= length;
        xStick = xFloatValue;
        yStick = yFloatValue;
    }

    *px = xStick;
    *py = yStick;
}

static void ClampGenericTrigger(unsigned char* p, unsigned char lo, unsigned char hi)
{
    if (*p <= lo)
    {
        *p = 0;
        return;
    }
    if (*p > hi)
        *p = hi;
    *p -= lo;
}
