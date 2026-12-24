#ifndef COMMON_ENGINE_RESOURCE_REFFECTS_ATTACHMENT_H
#define COMMON_ENGINE_RESOURCE_REFFECTS_ATTACHMENT_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/effects_attachmentman.h"

class EFile;
class ETypeInfo;

struct AttachmentNode
{
    static const unsigned char kUseEmitterPosForAlphaSort;
    static const unsigned char kSendEmitterPosToForeground;

    signed char GetBoneId() const { return boneId; }
    signed char GetAttachmentType() const { return effectAttachmentTypeAndFlags & ~kUseEmitterPosForAlphaSort; }

    bool GetFlag(unsigned char flag) { return effectAttachmentTypeAndFlags & flag; }

    signed char effectAttachmentTypeAndFlags;
    signed char boneId;
    signed short sortOffset;
    unsigned int effectId;
};

class REffectsAttachment : public EResource
{
public:
    E_DECLARE_INSTANCE_TYPE(REffectsAttachment, EResource);
    virtual ~REffectsAttachment();
    virtual void Refresh(EFile* pFile);
    REffectsAttachment();
    void OldLoad(EFile* binaryFile);
    void Load(EFile* binaryFile);

    eastl::vector<AttachmentNode> m_attachmentNodes;
};

#endif
