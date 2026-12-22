#ifndef COMMON_BASE_CORE_E_LINKEDLIST_H
#define COMMON_BASE_CORE_E_LINKEDLIST_H

template <class T, int PrevOffset, int NextOffset>
class TLinkedList
{
public:
    TLinkedList() { Init(); }
    static T*& Last(T* p) { return *(T**)((char*)p + PrevOffset); }
    void Init() { RemoveAll(); }
    void RemoveAll() { m_pHead = m_pTail = 0; }
    void Set(T* pHead, T* pTail)
    {
        m_pHead = pHead;
        m_pTail = pTail;
    }
    void AddTail(T* p)
    {
        Prev(p) = m_pTail;
        if (m_pTail)
        {
            Next(m_pTail) = p;
        }
        else
        {
            m_pHead = p;
        }
        Next(p) = 0;
        m_pTail = p;
    }
    void AddHead(T* p)
    {
        Next(p) = m_pHead;
        if (m_pHead)
        {
            Prev(m_pHead) = p;
        }
        else
        {
            m_pTail = p;
        }
        Prev(p) = 0;
        m_pHead = p;
    }
    void InsertBefore(T* target, T* p)
    {
        if (Prev(target))
        {
            Next(Prev(target)) = p;
            Prev(p) = Prev(target);
            Prev(target) = p;
            Next(p) = target;
        }
        else
        {
            AddHead(p);
        }
    }
    void InsertAfter(T* target, T* p)
    {
        if (Next(target))
        {
            Prev(Next(target)) = p;
            Next(p) = Next(target);
            Next(target) = p;
            Prev(p) = target;
        }
        else
        {
            AddTail(p);
        }
    }
    void Remove(T* p)
    {
        if (m_pHead == p)
        {
            m_pHead = Next(p);
        }
        else
        {
            Next(Prev(p)) = Next(p);
        }

        if (m_pTail == p)
        {
            m_pTail = Prev(p);
        }
        else
        {
            Prev(Next(p)) = Prev(p);
        }
    }
    void DeleteAll()
    {
        T* p = m_pTail;
        while (p)
        {
            T* pLast = Last(p);
            delete p;
            p = pLast;
        }
        RemoveAll();
    }
    int GetSize() const
    {
        int count = 0;
        for (T* p = m_pHead; p; p = Next(p))
        {
            count++;
        }
        return count;
    }
    T* Head() const { return m_pHead; }
    T* Tail() const { return m_pTail; }
    static T*& Prev(T* p) { return *(T**)((char*)p + PrevOffset); }
    static T*& Next(void* p);
    bool IsEmpty() const { return m_pHead == 0; }

protected:
    T* m_pHead;
    T* m_pTail;
};

template <class T, int PrevOffset, int NextOffset>
inline T*& TLinkedList<T, PrevOffset, NextOffset>::Next(void* p)
{ return *(T**)((char*)p + NextOffset); }

#endif
