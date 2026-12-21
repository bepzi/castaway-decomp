#include "common/base/e_standard_heap.h"
#include "common/engine/resource/e_rsocialanimationset.h"
#include "common/engine/manager/e_socialanimationsetman.h"

ESocialAnimationSetManager g_socialanimationsetman;

EAHeap* ESocialAnimationSetManager::GetHeap() { return AnimationHeap(); }

EResource* ESocialAnimationSetManager::AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id)
{
    ERSocialAnimationSet* pSet =
        ::new (MainHeap()->MallocWrapper(sizeof(ERSocialAnimationSet), 0)) ERSocialAnimationSet;
    pSet->SetResId(id);
    pSet->Load(pFile);
    return pSet;
}
