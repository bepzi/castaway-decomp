#include "common/base/core/e_nodelist.h"

void ENodeList::Remove(NLIteratorPtrType* i)
{
    m_l.Remove((ENodeListNode*)i);
    delete (ENodeListNode*)i;
}

NLIteratorPtrType* ENodeList::AddHead(unsigned int data)
{
    ENodeListNode* i = new ENodeListNode;
    if (i)
    {
        i->data = data;
        m_l.AddHead(i);
    }
    return (NLIteratorPtrType*)i;
}

NLIteratorPtrType* ENodeList::AddTail(unsigned int data)
{
    ENodeListNode* i = new ENodeListNode;
    if (i)
    {
        i->data = data;
        m_l.AddTail(i);
    }
    return (NLIteratorPtrType*)i;
}

void ENodeList::AddHead(const ENodeList& list)
{
    NLIteratorPtrType* i = list.Tail();
    while (IsValid(i))
    {
        NLIteratorPtrType* last = Last(i);
        AddHead(GetData(i));
        i = last;
    }
}

void ENodeList::AddTail(const ENodeList& list)
{
    NLIteratorPtrType* i = list.Head();
    while (IsValid(i))
    {
        NLIteratorPtrType* next = Next(i);
        AddTail(GetData(i));
        i = next;
    }
}

NLIteratorPtrType* ENodeList::InsertAfter(NLIteratorPtrType* target, const ENodeList& list)
{
    NLIteratorPtrType* i = list.Tail();
    while (IsValid(i))
    {
        NLIteratorPtrType* last = Last(i);
        InsertAfter(target, GetData(i));
        i = last;
    }
    return Next(target);
}

NLIteratorPtrType* ENodeList::InsertAfter(NLIteratorPtrType* target, unsigned int data)
{
    ENodeListNode* i = new ENodeListNode;
    if (i)
    {
        i->data = data;
        m_l.InsertAfter((ENodeListNode*)target, i);
    }
    return (NLIteratorPtrType*)i;
}

void ENodeList::RemoveAll()
{
    NLIteratorPtrType* i = Tail();
    while (IsValid(i))
    {
        NLIteratorPtrType* last = Last(i);
        delete (ENodeListNode*)i;
        i = last;
    }
    m_l.RemoveAll();
}

int ENodeList::GetSize() const
{
    int count = 0;
    for (NLIteratorPtrType* i = Head(); IsValid(i); i = Next(i))
    {
        count++;
    }
    return count;
}

NLIteratorPtrType* ENodeList::Search(unsigned int data) const
{
    for (NLIteratorPtrType* i = Head(); IsValid(i); i = Next(i))
    {
        if (GetData(i) == data)
        {
            return i;
        }
    }
    return NULL;
}

void ENodeList::MoveContents(ENodeList& source)
{
    RemoveAll();
    m_l.Set(source.m_l.Head(), source.m_l.Tail());
    source.m_l.Set(NULL, NULL);
}
