#ifndef COMMON_BASE_CORE_E_STRINGREDBLACKTREE_H
#define COMMON_BASE_CORE_E_STRINGREDBLACKTREE_H

#include <stddef.h>
#include "common/base/core/e_linkedlist.h"
#include "common/base/core/e_string.h"

class SRBIteratorPtrType;

enum SRBNodeColor
{
    SRB_BLACK = 0,
    SRB_RED = 1
};

struct EStringRedBlackTreeNode
{
    EStringRedBlackTreeNode* pLeft;
    EStringRedBlackTreeNode* pRight;
    EStringRedBlackTreeNode* pParent;
    EStringRedBlackTreeNode* pLast;
    EStringRedBlackTreeNode* pNext;
    SRBNodeColor color;
    unsigned int value;
    EString key;
};

struct EStringRedBlackTreeSentinel
{
    EStringRedBlackTreeNode* pLeft;
    EStringRedBlackTreeNode* pRight;
    EStringRedBlackTreeNode* pParent;
    EStringRedBlackTreeNode* pLast;
    EStringRedBlackTreeNode* pNext;
    SRBNodeColor color;
    unsigned int value;
    unsigned char key[4];
};

class EStringRedBlackTree
{
public:
    EStringRedBlackTree();
    ~EStringRedBlackTree() { RemoveAll(); }
    void RotateLeft(EStringRedBlackTreeNode* x);
    void RotateRight(EStringRedBlackTreeNode* x);
    void InsertFixup(EStringRedBlackTreeNode* x);
    SRBIteratorPtrType* Insert(const char* key, unsigned int value, bool bAllowDuplicates);
    SRBIteratorPtrType* InsertAt(EStringRedBlackTreeNode* pParent, const char* key, unsigned int value);
    SRBIteratorPtrType* Find(const char* key, unsigned int* pValue) const;
    void RemoveAll();
    EStringRedBlackTreeNode* Head() const { return m_list.Head(); }

    static EStringRedBlackTreeSentinel m_sentinel;

protected:
    TLinkedList<EStringRedBlackTreeNode,
                offsetof(EStringRedBlackTreeNode, pLast),
                offsetof(EStringRedBlackTreeNode, pNext)>
        m_list;
    EStringRedBlackTreeNode* m_pRoot;
};

#endif
