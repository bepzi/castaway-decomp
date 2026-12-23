#ifndef COMMON_ENGINE_MANAGER_EFFECTS_ATTACHMENTMAN_H
#define COMMON_ENGINE_MANAGER_EFFECTS_ATTACHMENTMAN_H

#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/reffects_attachment.h"

class EAHeap;
class EFile;
class EResource;

class EffectsAttachmentManager : public EResourceManager
{
public:
    REffectsAttachment* AddRef(const char* name, EFile* pFile, int length)
    { return (REffectsAttachment*)EResourceManager::AddRef(name, pFile, length); }
    REffectsAttachment* AddRef(unsigned int id, EFile* pFile, int length)
    { return (REffectsAttachment*)EResourceManager::AddRef(id, pFile, length); }
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id);
};
extern EffectsAttachmentManager g_effectsAttachmentMan;

#endif
