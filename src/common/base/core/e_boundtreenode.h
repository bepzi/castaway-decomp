#ifndef COMMON_BASE_CORE_E_BOUNDTREENODE_H
#define COMMON_BASE_CORE_E_BOUNDTREENODE_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/base/core/e_bound3.h"
#include "common/base/core/e_storable.h"

class EBoundTreeNode;
class EFile;
class EStorable;
class EStream;
class ETypeInfo;

class EBoundTreeNode : public EStorable
{
public:
    static const int kNumChildren = 2;

public:
    E_DECLARE_TYPE(EBoundTreeNode, EStorable);
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    void DeleteTree();
    void CreateLeaves();
    static bool IsBoundTreeNode(EStorable* p) { return p->IsExactType(&m_typeInfo); }
    EBoundTreeNode() : m_pParent(NULL)
    {
        m_pChildren[1] = NULL;
        m_pChildren[0] = NULL;
    }

    EBound3 m_b;
    EBoundTreeNode* m_pParent;
    EStorable* m_pChildren[kNumChildren];
};

EStream& operator<<(EStream& s, EBoundTreeNode* pD);
EStream& operator>>(EStream& s, EBoundTreeNode*& pD);
EFile& operator>>(EFile& s, EBoundTreeNode*& pD);
extern ETypeInfo* gpTypeInfo_EBoundTreeNode;
extern ETypeInfo* gpTypeInfo_EStorable;

#endif
