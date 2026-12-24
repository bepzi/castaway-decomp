#ifndef COMMON_BASE_CORE_E_STORAGE_H
#define COMMON_BASE_CORE_E_STORAGE_H

class EBound3;
class EBoundSphere;
class EFile;
class EStorable;
class EStream;
class EVec2;
class EVec3;
class EVec4;

#include <EABase/eabase.h>
#include "common/base/core/e_debug.h"
#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_redblacktree.h"
#include "common/base/core/e_array.h"

class EStream
{
public:
    EStream() : m_streamingStructure(false) {}
    virtual ~EStream() {}
    virtual int ReadString(char* szBuffer, int bufferSize);
    virtual int WriteString(const char* sz);
    virtual EFile* GetFile();
    void CopyFrom(EStream& s, int size);
    virtual int GetPos() const = 0;
    virtual int Read(void*, int) = 0;
    virtual int Write(const void*, int) = 0;
    int WriteStructure(EStorable& Root);
    EStorable* ReadStructure(unsigned int FirstWord);

    friend EStream& operator>>(EStream& s, EStorable*& pD);
    friend EStream& operator<<(EStream& s, EStorable* pD);

protected:
    bool m_streamingStructure;
    TNodeList<int>* m_pPointerOffsets;
    TNodeList<EStorable*>* m_pObjectsToStore;
    NLIteratorPtrType* m_iObjectsToStoreInsertBefore;
    TRedBlackTree<EStorable*, int>* m_pStoredObjectsToIndices;
    EStorable** m_pObjectsToLoad;
};

inline EStream& operator<<(EStream& s, const bool& d)
{
    unsigned char v = d ? 1 : 0;
    s.Write(&v, 1);
    return s;
}
class EInstance;
inline EStream& operator<<(EStream& s, int d);
inline EStream& operator>>(EStream& s, int& d);
inline EStream& operator<<(EStream& s, char d)
{
    s.Write(&d, 1);
    return s;
}
inline EStream& operator<<(EStream& s, unsigned char d)
{
    s.Write(&d, 1);
    return s;
}
inline EStream& operator<<(EStream& s, unsigned short d)
{
    s.Write(&d, sizeof(d));
    return s;
}
inline EStream& operator<<(EStream& s, unsigned int d)
{
    s.Write(&d, sizeof(d));
    return s;
}
inline EStream& operator<<(EStream& s, int d)
{
    s.Write(&d, sizeof(d));
    return s;
}
#ifdef FORCE_WII_MATCH
inline EStream& operator<<(EStream& s, EA_ALIGNED(float, d, 4))
#else
inline EStream& operator<<(EStream& s, float d)
#endif
{
    s.Write(&d, sizeof(d));
    return s;
}
inline EStream& operator>>(EStream& s, bool& d)
{
    unsigned char v;
    s.Read(&v, 1);
    d = v != 0;
    return s;
}
inline EStream& operator>>(EStream& s, unsigned char& d)
{
    s.Read(&d, 1);
    return s;
}
inline EStream& operator>>(EStream& s, unsigned short& d)
{
    s.Read(&d, sizeof(d));
    return s;
}
inline EStream& operator>>(EStream& s, unsigned int& d)
{
    s.Read(&d, sizeof(d));
    return s;
}
inline EStream& operator>>(EStream& s, int& d)
{
    s.Read(&d, sizeof(d));
    return s;
}
inline EStream& operator>>(EStream& s, float& d)
{
    s.Read(&d, sizeof(d));
    return s;
}
EStream& operator<<(EStream& s, EStorable* pD);
EStream& operator>>(EStream& s, EStorable*& pD);
EStream& operator<<(EStream& s, const EVec4& v);
EStream& operator<<(EStream& s, const EVec3& v);
EStream& operator<<(EStream& s, const EVec2& v);
EStream& operator<<(EStream& s, const EBound3& b);
EStream& operator<<(EStream& s, const EBoundSphere& b);
EStream& operator>>(EStream& s, EVec4& v);
EStream& operator>>(EStream& s, EVec3& v);
EStream& operator>>(EStream& s, EVec2& v);
EStream& operator>>(EStream& s, EBound3& b);
EStream& operator>>(EStream& s, EBoundSphere& b);

template <class T>
EStream& operator<<(EStream& s, const TNodeList<T>& d)
{
    int count = d.GetSize();
    s << count;
    for (NLIteratorPtrType* i = d.Head(); i; i = d.Next(i))
    {
        s << d.GetData(i);
    }
    return s;
}

template <class T>
EStream& operator>>(EStream& s, TNodeList<T>& d)
{
    int count;
    T p;
    d.RemoveAll();
    s >> count;
    while (count--)
    {
        s >> p;
        d.AddTail(p);
    }
    return s;
}

template <class K, class V>
EStream& operator<<(EStream& s, const TRedBlackTree<K, V>& d)
{
    int count = d.GetSize();
    s << count;
    for (RBIteratorPtrType* i = d.Head(); d.IsValid(i); i = d.Next(i))
    {
        s << d.GetKey(i) << d.GetValue(i);
        count--;
    }
    E_ASSERT(count == 0);
    return s;
}

template <class K, class V>
EStream& operator>>(EStream& s, TRedBlackTree<K, V>& d)
{
    int count;
    K key;
    V val;
    d.RemoveAll();
    s >> count;
    while (count--)
    {
        s >> key >> val;
        d[key] = val;
    }
    return s;
}

template <class T, class A>
EStream& operator<<(EStream& s, const TArray<T, A>& d)
{
    unsigned int size = d.GetSize();
    s << size;
    for (int i = 0; i < (int)size; i++)
    {
        s << d[i];
    }
    return s;
}

template <class T, class A>
EStream& operator>>(EStream& s, TArray<T, A>& d)
{
    unsigned int size;
    s >> size;
    d.SetSize(size, 0);
    for (int i = 0; i < (int)size; i++)
    {
        s >> d[i];
    }
    return s;
}

#endif
