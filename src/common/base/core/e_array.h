#ifndef COMMON_BASE_CORE_E_ARRAY_H
#define COMMON_BASE_CORE_E_ARRAY_H

#include "common/base/e_standard_heap.h"
#include <new>

class TArrayDefaultAllocator
{
public:
    static void* Alloc(unsigned long n) { return MainHeap()->MallocWrapper(n, 0); }
    static void* AllocAligned(unsigned long n, unsigned long a) { return MainHeap()->MallocAlignedWrapper(n, a, 0, 0); }
    static void Free(void* ptr) { MainHeap()->Free(ptr); }
};

template <class T, class T2>
class TArray
{
public:
    TArray();
    ~TArray();

    TArray& operator=(const TArray& src);

    void SetSize(int size, int allocSize);
    int Search(const T& t) const;
    void Add(const T& t);
    void Insert(const T* elements, int pos, int count);
    void RemoveAll() { Deallocate(); }
    void FreeAll();
    void SafeDeleteAll();
    void DeleteAll();
    void Init();
    void Deallocate();
    static void Construct(T* p, int count);
    static void Destruct(T* p, int count);
    static void Copy(T* pDest, const T* pSrc, int count);
    static void CopyReverse(T* pDest, const T* pSrc, int count);
    int GetSize() const { return m_size; }
    operator T*() { return m_p; }
    T& operator[](int i)
    {
        T* p = m_p;
        return p[i];
    }
    const T& operator[](int i) const { return m_p[i]; }
    T& operator[](unsigned int i) { return m_p[i]; }
    const T& operator[](unsigned int i) const { return m_p[i]; }

protected:
    T* m_p;
    int m_size;
    int m_allocSize;
};

template <class T, class T2>
TArray<T, T2>::TArray()
{ Init(); }

template <class T, class T2>
TArray<T, T2>::~TArray()
{ Deallocate(); }

template <class T, class T2>
void TArray<T, T2>::DeleteAll()
{
    T* p = m_p;
    int cn = m_size;
    while (cn--)
    {
        delete *p++;
    }
    RemoveAll();
}

template <class T, class T2>
void TArray<T, T2>::SafeDeleteAll()
{
    T* p = m_p;
    int cn = m_size;
    while (cn--)
    {
        (*p++)->SafeDelete();
    }
    Deallocate();
}

template <class T, class T2>
void TArray<T, T2>::FreeAll()
{
    T* p = m_p;
    int cn = m_size;
    while (cn--)
    {
        MainHeap()->Free(*p++);
    }
    Deallocate();
}

template <class T, class T2>
void TArray<T, T2>::Destruct(T* p, int count)
{
    while (count--)
    {
        (p++)->~T();
    }
}

template <class T, class T2>
void TArray<T, T2>::Deallocate()
{
    Destruct(m_p, m_size);
    T2::Free(m_p);
    Init();
}

template <class T, class T2>
int TArray<T, T2>::Search(const T& t) const
{
    for (int i = 0; i < m_size; i++)
    {
        if (m_p[i] == t)
        {
            return i;
        }
    }
    return -1;
}

template <class T, class T2>
TArray<T, T2>& TArray<T, T2>::operator=(const TArray<T, T2>& src)
{
    SetSize(src.m_size, 0);
    Copy(m_p, src.m_p, src.m_size);
    return *this;
}

template <class T, class T2>
void TArray<T, T2>::SetSize(int size, int allocSize)
{
    if (!allocSize)
    {
        allocSize = size;
    }

    int oldSize = m_size;
    if (size < oldSize)
    {
        Destruct(m_p + size, oldSize - size);
    }

    if (!allocSize)
    {
        T2::Free(m_p);
        Init();
    }
    else if (m_allocSize == allocSize)
    {
        m_size = size;
    }
    else
    {
        T* pNew = (T*)(sizeof(T) >= 16 ? T2::AllocAligned(allocSize * sizeof(*pNew), 16) :
                                         T2::Alloc(allocSize * sizeof(*pNew)));
        if (pNew)
        {
            if (((const TArray*)this)->m_p)
            {
                int n = m_size < size ? m_size : size;
                Construct(pNew, n);
                Copy(pNew, m_p, n);
                Destruct(m_p, m_size);
                T2::Free(m_p);
            }

            m_p = pNew;
            m_size = size;
            m_allocSize = allocSize;
        }
    }

    // POTENTIAL RETAIL BUG: overflows if the allocation failed
    if (size > oldSize)
    {
        Construct(m_p + oldSize, size - oldSize);
    }
}

template <class T, class T2>
void TArray<T, T2>::Construct(T* p, int count)
{
    while (count--)
    {
        new (p++) T;
    }
}

template <class T, class T2>
void TArray<T, T2>::CopyReverse(T* pDest, const T* pSrc, int count)
{
    pSrc += count - 1;
    pDest += count - 1;
    while (count--)
    {
        *pDest-- = *pSrc--;
    }
}

template <class T, class T2>
void TArray<T, T2>::Copy(T* pDest, const T* pSrc, int count)
{
    while (count--)
    {
        *pDest++ = *pSrc++;
    }
}

template <class T, class T2>
void TArray<T, T2>::Add(const T& t)
{ Insert(&t, m_size, 1); }

template <class T, class T2>
void TArray<T, T2>::Insert(const T* elements, int pos, int count)
{
    int oldSize = m_size;
    int newSize = oldSize + count;
    if (newSize > m_allocSize)
    {
        int allocSize = 1;
        while (allocSize < newSize)
        {
            allocSize <<= 1;
        }
        SetSize(newSize, allocSize);
    }
    else
    {
        m_size = newSize;
        Construct(m_p + oldSize, newSize - oldSize);
    }

    if (pos != oldSize)
    {
        CopyReverse(m_p + pos + count, m_p + pos, oldSize - pos);
    }
    Copy(m_p + pos, elements, count);
}

template <class T, class T2>
void TArray<T, T2>::Init()
{
    m_p = 0;
    m_allocSize = 0;
    m_size = 0;
}

#endif
