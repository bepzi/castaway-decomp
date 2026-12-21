#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTEVENTACTIONBLOCK_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTEVENTACTIONBLOCK_H


#include "target/external/apt/source/Apt/aptactionblock.h"

struct AptEventActionBlock
{
    int nTriggers;
    int nKeyCode;
    AptActionBlock actions;
};

#endif
