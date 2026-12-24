#ifndef COMMON_BASE_CORE_E_REDBLACKTREE_H
#define COMMON_BASE_CORE_E_REDBLACKTREE_H

#include "common/base/e_standard_macros.h"

#include <stddef.h>
#include "common/base/core/e_linkedlist.h"

class RBIteratorPtrType;

enum RBNodeColor
{
    RB_BLACK = 0,
    RB_RED = 1
};

struct ERedBlackTreeNode
{
    ERedBlackTreeNode* pLeft;
    ERedBlackTreeNode* pRight;
    ERedBlackTreeNode* pParent;
    ERedBlackTreeNode* pLast;
    ERedBlackTreeNode* pNext;
    RBNodeColor color;
    unsigned int key;
    unsigned int value;
};

class ERedBlackTree
{
public:
    ~ERedBlackTree() { RemoveAll(); }
    static RBIteratorPtrType* Next(RBIteratorPtrType* i);
    static unsigned int GetValue(RBIteratorPtrType* i);
    RBIteratorPtrType* Head() const { return (RBIteratorPtrType*)m_list.Head(); }
    static bool IsValid(RBIteratorPtrType* i) { return i != NULL; }
    static unsigned int GetKey(RBIteratorPtrType* i);
    ERedBlackTree();
    void RotateLeft(ERedBlackTreeNode* x);
    void RotateRight(ERedBlackTreeNode* x);
    void InsertFixup(ERedBlackTreeNode* x);
    unsigned int& operator[](unsigned int key);
    ERedBlackTreeNode* FindKeyOrParent(unsigned int key) const;
    RBIteratorPtrType* SetValue(unsigned int key, unsigned int value);
    RBIteratorPtrType* Insert(unsigned int key, unsigned int value, bool bAllowDuplicates);
    RBIteratorPtrType* InsertAt(ERedBlackTreeNode* pParent, unsigned int key, unsigned int value);
    void RemoveFixup(ERedBlackTreeNode* x);
    bool Remove(unsigned int key);
    void Remove(RBIteratorPtrType* i);
    RBIteratorPtrType* Find(unsigned int key, unsigned int* pValue) const;
    RBIteratorPtrType* FindEntry(unsigned int key, unsigned int value) const;
    void RemoveAll();
    void RemoveValue(unsigned int value);
    int GetSize() const;

    ERedBlackTree& operator=(const ERedBlackTree& s);

    void SetValues(const ERedBlackTree& s, bool allowDuplicates);

    bool operator==(const ERedBlackTree& s) const;

    static ERedBlackTreeNode m_sentinel;

protected:
    TLinkedList<ERedBlackTreeNode, offsetof(ERedBlackTreeNode, pLast), offsetof(ERedBlackTreeNode, pNext)> m_list;
    ERedBlackTreeNode* m_pRoot;
};

template <typename K, typename V>
class TRedBlackTree : public ERedBlackTree
{
public:
    static V GetValue(RBIteratorPtrType* i) { return (V)ERedBlackTree::GetValue(i); }
    static K GetKey(RBIteratorPtrType* i) { return (K)ERedBlackTree::GetKey(i); }
    RBIteratorPtrType* Find(K key, V* pValue) const
    { return ERedBlackTree::Find((unsigned int)key, (unsigned int*)pValue); }
    RBIteratorPtrType* Insert(K key, V value, bool b)
    { return ERedBlackTree::Insert((unsigned int)key, *(unsigned int*)&value, b); }
    void Remove(RBIteratorPtrType* i) { ERedBlackTree::Remove(i); }
    bool Remove(K key) { return ERedBlackTree::Remove((unsigned int)key); }
    V& operator[](K key) { return (V&)ERedBlackTree::operator[]((unsigned int)key); }
    void DeleteAll()
    {
        RBIteratorPtrType* i = Head();
        while (IsValid(i))
        {
            RBIteratorPtrType* next = Next(i);
            V v = GetValue(i);
            SAFE_DELETE(v);
            i = next;
        }
        RemoveAll();
    }
    void SafeDeleteAll()
    {
        RBIteratorPtrType* i = Head();
        while (IsValid(i))
        {
            RBIteratorPtrType* next = Next(i);
            V v = GetValue(i);
            v->SafeDelete();
            i = next;
        }
        RemoveAll();
    }
};

inline RBIteratorPtrType* ERedBlackTree::Next(RBIteratorPtrType* i)
{
    return (RBIteratorPtrType*)
        TLinkedList<ERedBlackTreeNode, offsetof(ERedBlackTreeNode, pLast), offsetof(ERedBlackTreeNode, pNext)>::Next(i);
}
inline unsigned int ERedBlackTree::GetValue(RBIteratorPtrType* i) { return ((ERedBlackTreeNode*)i)->value; }
inline unsigned int ERedBlackTree::GetKey(RBIteratorPtrType* i) { return ((ERedBlackTreeNode*)i)->key; }

#endif
