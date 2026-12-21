#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTLOOKUP_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTLOOKUP_H

#include "target/external/apt/include/apt/AptValue/AptValue.h"

class AptLookup : public AptValueNoGC
{
public:
    virtual ~AptLookup() {}
    AptLookup(int _nLookup) : AptValueNoGC(AptVFT_Lookup) { nLookup = _nLookup; }

    int nLookup;
};

#endif
