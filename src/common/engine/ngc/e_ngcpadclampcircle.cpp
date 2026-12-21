#include <revolution/PAD.h>
#include <math.h>
#include "common/base/core/e_math.h"

static void ClampGenericStick(signed char* px, signed char* py, float, float, int min, int minSq);
static void ClampGenericTrigger(unsigned char* p, unsigned char lo, unsigned char hi);

extern "C" void PADClampCircle(PADStatus* status)
{
    for (unsigned int i = 0; i < 4; i++, status++)
    {
        if (status->err == 0)
        {
            ClampGenericStick(&status->stickX, &status->stickY, 56.0f, 3136.0f, 15, 225);
            ClampGenericStick(&status->substickX, &status->substickY, 44.0f, 1936.0f, 15, 225);
            ClampGenericTrigger(&status->triggerLeft, 30, 180);
            ClampGenericTrigger(&status->triggerRight, 30, 180);
        }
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
