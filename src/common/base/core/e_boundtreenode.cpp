#include "common/base/core/e_boundtreenode.h"
#include "common/base/core/e_storable.h"
#include "common/base/core/e_file.h"
#include "common/base/core/e_storage.h"

E_IMPLEMENT_TYPE(EBoundTreeNode, 0);

E_IMPLEMENT_TYPE_STREAMING(EBoundTreeNode)

EBoundTreeNode::EBoundTreeNode() : m_pParent(NULL)
{
    m_pChildren[1] = NULL;
    m_pChildren[0] = NULL;
}

void EBoundTreeNode::Write(EStream& s) { s << m_b << m_pParent << m_pChildren[0] << m_pChildren[1]; }

void EBoundTreeNode::Read(EStream& s)
{
    switch (m_typeInfo.m_readVersion)
    {
        case 0:
            s >> m_b >> m_pParent >> m_pChildren[0] >> m_pChildren[1];
            break;
    }
}

void EBoundTreeNode::DeleteTree()
{
    if (m_pParent)
    {
        m_pParent->SafeDelete();
        m_pParent = NULL;
    }

    for (int i = 0; i < kNumChildren; i++)
    {
        if (m_pChildren[i])
        {
            m_pChildren[i]->SafeDelete();
            m_pChildren[i] = NULL;
        }
    }
}

void EBoundTreeNode::SetChild(int i, EStorable* pChild)
{
    m_pChildren[i] = pChild;
    if (pChild && IsBoundTreeNode(pChild))
    {
        ((EBoundTreeNode*)pChild)->m_pParent = this;
    }
}
