#ifndef COMMON_BASE_CORE_E_NODELIST_H
#define COMMON_BASE_CORE_E_NODELIST_H

#include <stddef.h>
#include "common/base/core/e_linkedlist.h"

class NLIteratorPtrType;

struct ENodeListNode
{
    unsigned int data;
    ENodeListNode* pLast;
    ENodeListNode* pNext;
};

class ENodeList
{
public:
    ~ENodeList() { RemoveAll(); }
    static bool IsValid(NLIteratorPtrType* i);
    static NLIteratorPtrType* Last(NLIteratorPtrType* i)
    {
        return (NLIteratorPtrType*)
            TLinkedList<ENodeListNode, offsetof(ENodeListNode, pLast), offsetof(ENodeListNode, pNext)>::Last(
                (ENodeListNode*)i);
    }
    static unsigned int GetData(NLIteratorPtrType* i) { return ((ENodeListNode*)i)->data; }
    static NLIteratorPtrType* Next(NLIteratorPtrType* i);
    NLIteratorPtrType* Head() const { return (NLIteratorPtrType*)m_l.Head(); }
    NLIteratorPtrType* Tail() const { return (NLIteratorPtrType*)m_l.Tail(); }
    bool IsEmpty() { return m_l.IsEmpty(); }
    int GetCount() const { return GetSize(); }
    void Remove(NLIteratorPtrType* i);
    NLIteratorPtrType* AddHead(unsigned int data);
    NLIteratorPtrType* AddTail(unsigned int data);
    void AddHead(const ENodeList& list);
    void AddTail(const ENodeList& list);
    NLIteratorPtrType* InsertAfter(NLIteratorPtrType* target, const ENodeList& list);
    NLIteratorPtrType* InsertAfter(NLIteratorPtrType* target, unsigned int data);
    NLIteratorPtrType* InsertBefore(NLIteratorPtrType* target, unsigned int data)
    {
        ENodeListNode* node = new ENodeListNode;
        if (node)
        {
            node->data = data;
            m_l.InsertBefore((ENodeListNode*)target, node);
        }
        return (NLIteratorPtrType*)node;
    }
    void RemoveAll();
    int GetSize() const;
    NLIteratorPtrType* Search(unsigned int data) const;
    void MoveContents(ENodeList& source);

protected:
    TLinkedList<ENodeListNode, offsetof(ENodeListNode, pLast), offsetof(ENodeListNode, pNext)> m_l;
};

template <class T>
class TNodeList : public ENodeList
{
public:
    TNodeList(bool bDeleteData = true) { m_bDeleteData = bDeleteData; }
    void AddTail(const TNodeList& o) { ENodeList::AddTail(o); }
    T RemoveHead()
    {
        NLIteratorPtrType* i = Head();
        T data = (T)ENodeList::GetData(i);
        ENodeList::Remove(i);
        return data;
    }
    NLIteratorPtrType* AddTail(T data) { return ENodeList::AddTail((unsigned int)data); }
    NLIteratorPtrType* InsertBefore(NLIteratorPtrType* target, T data)
    { return ENodeList::InsertBefore(target, (unsigned int)data); }
    NLIteratorPtrType* InsertAfter(NLIteratorPtrType* target, T data)
    { return ENodeList::InsertAfter(target, (unsigned int)data); }
    void Remove(NLIteratorPtrType* i) { ENodeList::Remove(i); }
    NLIteratorPtrType* Search(T data) const { return ENodeList::Search((unsigned int)data); }
    static T GetData(NLIteratorPtrType* i) { return (T)ENodeList::GetData(i); }
    NLIteratorPtrType* AddHead(T data) { return ENodeList::AddHead((unsigned int)data); }
    NLIteratorPtrType* AddHead(unsigned int data) { return ENodeList::AddHead(data); }

    void Delete(NLIteratorPtrType* i)
    {
        T data = GetData(i);
        if (m_bDeleteData)
        {
            delete data;
        }
        Remove(i);
    }
    void DeleteAll()
    {
        NLIteratorPtrType* i = Tail();
        while (IsValid(i))
        {
            NLIteratorPtrType* last = Last(i);
            T data = GetData(i);
            if (m_bDeleteData)
            {
                delete data;
            }
            i = last;
        }
        RemoveAll();
    }
    void SafeDeleteAll()
    {
        NLIteratorPtrType* i = Tail();
        while (IsValid(i))
        {
            NLIteratorPtrType* last = Last(i);
            T data = GetData(i);
            if (m_bDeleteData)
            {
                data->SafeDelete();
            }
            i = last;
        }
        RemoveAll();
    }

    TNodeList& operator=(const TNodeList& src)
    {
        RemoveAll();
        AddTail(src);
        return *this;
    }

protected:
    bool m_bDeleteData;
};

inline NLIteratorPtrType* ENodeList::Next(NLIteratorPtrType* i)
{
    return (NLIteratorPtrType*)
        TLinkedList<ENodeListNode, offsetof(ENodeListNode, pLast), offsetof(ENodeListNode, pNext)>::Next(i);
}
inline bool ENodeList::IsValid(NLIteratorPtrType* i) { return i != NULL; }

class EGameState;
template <>
inline EGameState* TNodeList<EGameState*>::GetData(NLIteratorPtrType* i)
{ return (EGameState*)ENodeList::GetData(i); }

#endif
