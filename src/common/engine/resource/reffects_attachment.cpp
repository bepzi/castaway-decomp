#include "common/base/core/e_dataheader.h"
#include "common/base/core/e_debug.h"
#include "common/engine/resource/reffects_attachment.h"

E_IMPLEMENT_TYPE(REffectsAttachment, 1);
const unsigned char AttachmentNode::kUseEmitterPosForAlphaSort = 128;
const unsigned char AttachmentNode::kSendEmitterPosToForeground = 64;

struct AttachmentNodeV1
{
    EVec3 pos;
    signed char effectAttachmentType;
    signed char boneId;
    signed char pad[2];
    EVec3 dir;
    unsigned int effectId;

    AttachmentNodeV1() {}
};
REffectsAttachment::REffectsAttachment() {}

REffectsAttachment::~REffectsAttachment() {}

static const int kAttachmentVersionV1 = 1;
static const int kAttachmentVersion = 2;

void REffectsAttachment::OldLoad(EFile* binaryFile)
{
    if (!binaryFile)
    {
        return;
    }

    EDataHeader resourceHeader;
    if (!resourceHeader.Read(*binaryFile, 'EATC', kAttachmentVersionV1, kAttachmentVersionV1))
    {
        return;
    }

    E_ASSERT(resourceHeader.GetName());
    SetResSize(resourceHeader.m_nSize);
    if (resourceHeader.m_nSize)
    {
        eastl::vector<AttachmentNodeV1> temp;
        temp.resize(resourceHeader.m_nSize / sizeof(AttachmentNodeV1));
        binaryFile->Read(temp.begin(), resourceHeader.m_nSize);

        m_attachmentNodes.resize(temp.size());
        for (int i = 0; i < (int)temp.size(); i++)
        {
            m_attachmentNodes[i].boneId = temp[i].boneId;
            m_attachmentNodes[i].effectId = temp[i].effectId;
            m_attachmentNodes[i].effectAttachmentTypeAndFlags = temp[i].effectAttachmentType;
            m_attachmentNodes[i].sortOffset = 0;
        }
    }
}

#pragma auto_inline off
void REffectsAttachment::Load(EFile* binaryFile)
{
    if (!binaryFile)
    {
        return;
    }

    EDataHeader resourceHeader;
    if (!resourceHeader.Read(*binaryFile, 'EATC', kAttachmentVersion, kAttachmentVersion))
    {
        OldLoad(binaryFile);
        return;
    }

    E_ASSERT(resourceHeader.GetName());
    SetResSize(resourceHeader.m_nSize);
    if (resourceHeader.m_nSize)
    {
        m_attachmentNodes.resize(resourceHeader.m_nSize / sizeof(AttachmentNode));
        binaryFile->Read(m_attachmentNodes.begin(), resourceHeader.m_nSize);
    }
}
#pragma auto_inline reset

void REffectsAttachment::Refresh(EFile* pFile)
{
    if (pFile)
    {
        {
            eastl::vector<AttachmentNode> temp;
            temp.swap(m_attachmentNodes);
        }
        Load(pFile);
    }
}
