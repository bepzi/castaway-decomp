#include "common/base/core/e_dataheader.h"
#include "common/base/core/e_debug.h"
#include "common/engine/resource/e_rsocialanimationset.h"
#include "common/base/core/e_typeinfo.h"

E_IMPLEMENT_TYPE(ERSocialAnimationSet, 0);
E_IMPLEMENT_TYPE_STREAMING(ERSocialAnimationSet)

ERSocialAnimationSet::ERSocialAnimationSet() {}

ERSocialAnimationSet::~ERSocialAnimationSet() {}

static const int kSocialAnimSetVersion = 2;

void ERSocialAnimationSet::Load(EFile* pFile)
{
    if (!pFile)
    {
        return;
    }

    EDataHeader resourceHeader;
    if (!resourceHeader.Read(*pFile, 'SASS', kSocialAnimSetVersion, kSocialAnimSetVersion))
    {
        return;
    }

    E_ASSERT(resourceHeader.GetName());
    SetResSize(resourceHeader.m_nSize);

    int count = 0;
    pFile->Read(&count, sizeof(count));
    for (int i = 0; i < count; i++)
    {
        AnimSetIndex tempIndex;
        pFile->Read(&tempIndex.m_index, 1);
        pFile->Read(&tempIndex.m_animID, sizeof(tempIndex.m_animID));
        m_animSetIndex.push_back(tempIndex);
    }
}
