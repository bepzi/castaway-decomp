#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTFASTSTACK_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTFASTSTACK_H

#include <stddef.h>

static const unsigned int kScratchpadAddress = 0x70000000;
static const unsigned int kScratchpadSize = 0x4000;

// Moves the stack into the PS2's scratchpad while Apt runs
class AptFastStack
{
public:
#if defined(EA_PLATFORM_PS2)
    static void Begin(unsigned int nQuadWords, unsigned int nStackOffset);
    static void End();
    static bool IsActive() { return spOldStack != NULL; }

private:
    static void* spOldStack;
    static unsigned int snQuadWords;
#else
    static void Begin(unsigned int, unsigned int) {}
    static void End() {}
    static bool IsActive() { return false; }
#endif
};

#endif
