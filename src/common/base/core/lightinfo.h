#ifndef COMMON_BASE_CORE_LIGHTINFO_H
#define COMMON_BASE_CORE_LIGHTINFO_H

#include "common/base/core/e_vec3.h"

class EFile;

class SimsLightInfo
{
public:
    void Read(EFile* s);
    void Write(EFile* s) const;

    signed short m_type;
    unsigned short m_flags;
    int m_nodeIndex;
    EVec3 m_color;
    float m_intensity;
    float m_attenuationStart;
};

#endif
