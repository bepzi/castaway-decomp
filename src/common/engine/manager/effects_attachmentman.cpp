#include "common/engine/manager/effects_attachmentman.h"
#include "common/base/e_standard_heap.h"
#include "common/engine/resource/reffects_attachment.h"

EffectsAttachmentManager g_effectsAttachmentMan;

EAHeap* EffectsAttachmentManager::GetHeap() { return ResourceHeap(); }

EResource* EffectsAttachmentManager::AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id)
{
    REffectsAttachment* pAttachment = new REffectsAttachment;
    pAttachment->SetResId(id);
    pAttachment->Load(pFile);
    return pAttachment;
}
