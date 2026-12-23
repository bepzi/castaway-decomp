#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTMOVIECLIP_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTMOVIECLIP_H

#include "target/external/apt/source/Apt/AptObject/AptObject.h"

class AptMovieClip : public AptObject
{
public:
    virtual ~AptMovieClip() {}
    AptMovieClip() : AptObject(AptVFT_MovieClip, AptNativeHash::DEFAULT_SIZE) {}
};

#endif
