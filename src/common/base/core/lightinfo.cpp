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

void SimsLightInfo::Write(EFile* s) const
{
    short type = m_type;
    s->Write(&type, sizeof(type));
    s->Write(&m_flags, sizeof(m_flags));
    s->Write(&m_nodeIndex, sizeof(m_nodeIndex));
    s->Write(&m_color, sizeof(m_color));
    s->Write(&m_intensity, sizeof(m_intensity));
    s->Write(&m_attenuationStart, sizeof(m_attenuationStart));
}
