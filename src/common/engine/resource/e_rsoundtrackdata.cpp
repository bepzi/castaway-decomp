#include "common/base/core/e_dataheader.h"
#include "common/base/core/e_debug.h"
#include "common/engine/resource/e_rsoundtrackdata.h"
#include "common/base/core/e_typeinfo.h"

E_IMPLEMENT_TYPE(ERSoundTrackData, 1);

ERSoundTrackData::ERSoundTrackData() {}

ERSoundTrackData::~ERSoundTrackData() {}

void ERSoundTrackData::Load(EFile* s)
{
    if (!s)
    {
        return;
    }
    EDataHeader resourceHeader;
    if (!resourceHeader.Read(*s, 'STRD', 1, 1))
    {
        return;
    }
    E_ASSERT(resourceHeader.GetName());
    SetResSize(resourceHeader.m_nSize);
    int progSize = resourceHeader.m_nSize >> 2;
    m_prog.resize(progSize);
    s->Read(m_prog.begin(), resourceHeader.m_nSize);
}
