#ifndef COMMON_BASE_CORE_E_FLOATTREE_H
#define COMMON_BASE_CORE_E_FLOATTREE_H

#include <stddef.h>
#include "common/base/core/e_linkedlist.h"

class FTIteratorPtrType;

enum FTNodeColor
{
    FT_BLACK = 0,
    FT_RED = 1
};

struct EFloatTreeNode
{
    EFloatTreeNode* pLeft;
    EFloatTreeNode* pRight;
    EFloatTreeNode* pParent;
    EFloatTreeNode* pLast;
    EFloatTreeNode* pNext;
    FTNodeColor color;
    unsigned int value;
    float key;
};

struct EFloatTreeSentinel
{
    EFloatTreeNode* pLeft;
    EFloatTreeNode* pRight;
    EFloatTreeNode* pParent;
    EFloatTreeNode* pLast;
    EFloatTreeNode* pNext;
    FTNodeColor color;
    unsigned int value;
    unsigned char key[4];
};

class EFloatTree
{
public:
    EFloatTree();
    EFloatTree(const EFloatTree& s);
    ~EFloatTree() { RemoveAll(); }
    void RotateLeft(EFloatTreeNode* x);
    void RotateRight(EFloatTreeNode* x);
    void InsertFixup(EFloatTreeNode* x);
    unsigned int& operator[](float key);
    FTIteratorPtrType* SetValue(float key, unsigned int value);
    FTIteratorPtrType* Insert(float key, unsigned int value, bool bAllowDuplicates);
    FTIteratorPtrType* InsertAt(EFloatTreeNode* pParent, float key, unsigned int value);
    void RemoveFixup(EFloatTreeNode* x);
    bool Remove(float key);
    void Remove(FTIteratorPtrType* i);
    FTIteratorPtrType* Find(float key, unsigned int* pValue) const;
    void RemoveAll();
    static FTIteratorPtrType* Last(FTIteratorPtrType* i) { return (FTIteratorPtrType*)((EFloatTreeNode*)i)->pLast; }
    static FTIteratorPtrType* Next(FTIteratorPtrType* i) { return (FTIteratorPtrType*)((EFloatTreeNode*)i)->pNext; }
    static float GetKey(FTIteratorPtrType* i) { return ((EFloatTreeNode*)i)->key; }
    FTIteratorPtrType* Tail() const { return (FTIteratorPtrType*)m_list.Tail(); }

    static EFloatTreeSentinel m_sentinel;

protected:
    TLinkedList<EFloatTreeNode, offsetof(EFloatTreeNode, pLast), offsetof(EFloatTreeNode, pNext)> m_list;
    EFloatTreeNode* m_pRoot;
};

template <class T>
class TFloatTree : public EFloatTree
{
public:
    FTIteratorPtrType* Insert(float key, T value, bool bAllowDuplicates)
    { return EFloatTree::Insert(key, (unsigned int)value, bAllowDuplicates); }
    void Remove(FTIteratorPtrType* i) { EFloatTree::Remove(i); }
    static T GetValue(FTIteratorPtrType* i) { return (T)((EFloatTreeNode*)i)->value; }
};

#endif
