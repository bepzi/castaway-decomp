#ifndef COMMON_ENGINE_GRAPHICS_E_GRAPHICS_ENUMS_H
#define COMMON_ENGINE_GRAPHICS_E_GRAPHICS_ENUMS_H

enum RCMode
{
    RC_IMMEDIATE = 0,
    RC_RETAINED = 1
};

static const unsigned int kLiveObjectSig = 0x900DBEEF;
static const unsigned int kDeadObjectSig = 0xDEADBEEF;

#endif
