#include "common/base/core/lightinfo.h"
#include "common/base/core/e_vec3.h"

void SimsLightInfo::Read(EFile* s)
{
    s->Read(&m_type, sizeof(m_type));
    s->Read(&m_flags, sizeof(m_flags));
    s->Read(&m_nodeIndex, sizeof(m_nodeIndex));
    s->Read(&m_color, sizeof(m_color));
    s->Read(&m_intensity, sizeof(m_intensity));
    s->Read(&m_attenuationStart, sizeof(m_attenuationStart));
}
