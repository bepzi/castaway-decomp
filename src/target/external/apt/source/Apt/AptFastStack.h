#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTFASTSTACK_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTFASTSTACK_H

class AptFastStack
{
public:
    static void Begin(unsigned int, unsigned int) {}
    static void End() {}
    static bool IsActive() { return false; }
};

#endif
