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
    void SetValues(const EStringRedBlackTree& s, bool bAllowDuplicates);
    ~EStringRedBlackTree() { RemoveAll(); }
    void RotateLeft(EStringRedBlackTreeNode* x);
    void RotateRight(EStringRedBlackTreeNode* x);
    void InsertFixup(EStringRedBlackTreeNode* x);
    unsigned int& operator[](const char* key);
    SRBIteratorPtrType* SetValue(const char* key, unsigned int value);
    SRBIteratorPtrType* Insert(const char* key, unsigned int value, bool bAllowDuplicates);
    SRBIteratorPtrType* InsertAt(EStringRedBlackTreeNode* pParent, const char* key, unsigned int value);
    void RemoveFixup(EStringRedBlackTreeNode* x);
    bool Remove(const char* key);
    void Remove(SRBIteratorPtrType* i);
    SRBIteratorPtrType* Find(const char* key, unsigned int* pValue) const;
    void RemoveAll();
    EStringRedBlackTree& operator=(const EStringRedBlackTree& s);
    EStringRedBlackTreeNode* Head() const { return m_list.Head(); }
    static SRBIteratorPtrType* Next(SRBIteratorPtrType* i)
    { return (SRBIteratorPtrType*)((EStringRedBlackTreeNode*)i)->pNext; }
    static const char* GetKey(SRBIteratorPtrType* i) { return ((EStringRedBlackTreeNode*)i)->key; }

    static EStringRedBlackTreeSentinel m_sentinel;

protected:
    TLinkedList<EStringRedBlackTreeNode,
                offsetof(EStringRedBlackTreeNode, pLast),
                offsetof(EStringRedBlackTreeNode, pNext)>
        m_list;
    EStringRedBlackTreeNode* m_pRoot;
};

#endif
