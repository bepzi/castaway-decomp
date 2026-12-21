#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTHASHITEM_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTHASHITEM_H

#include "target/external/apt/source/Apt/string/EAString.h"

class AptValue;

struct AptHashItem
{
    EAStringC Key;
    AptValue* mValue;
};

#endif
