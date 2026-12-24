#ifndef COMMON_ENGINE_RESOURCE_E_RSOCIALANIMATIONSET_H
#define COMMON_ENGINE_RESOURCE_E_RSOCIALANIMATIONSET_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_socialanimationsetman.h"
#include "target/game/simulator/qdata/animref.h"

class EFile;
class ETypeInfo;

struct AnimSetIndex
{
    unsigned char m_index;
    AnimRef m_animID;
};

class ERSocialAnimationSet : public EResource
{
public:
    E_DECLARE_INSTANCE_TYPE(ERSocialAnimationSet, EResource);
    virtual ~ERSocialAnimationSet();
    ERSocialAnimationSet();
    void Load(EFile* pFile);

    eastl::vector<AnimSetIndex, eastl::allocator> m_animSetIndex;
};

#endif
