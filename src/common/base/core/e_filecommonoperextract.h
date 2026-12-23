#ifndef COMMON_BASE_CORE_E_FILECOMMONOPEREXTRACT_H
#define COMMON_BASE_CORE_E_FILECOMMONOPEREXTRACT_H

#include "common/base/core/e_hashtable.h"
#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_file.h"
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_boundsphere.h"

inline EFile& operator>>(EFile& f, unsigned int& d)
{
    f.Read(&d, sizeof(d));
    return f;
}
inline EFile& operator>>(EFile& f, int& d)
{
    f.Read(&d, sizeof(d));
    return f;
}
inline EFile& operator>>(EFile& f, float& d)
{
    f.Read(&d, sizeof(d));
    return f;
}
inline EFile& operator>>(EFile& f, EVec3& v)
{
    f.Read(&v, sizeof(v));
    return f;
}
inline EFile& operator>>(EFile& s, EBoundSphere& b) { return s >> b.vCenter >> b.radius; }
inline EFile& operator>>(EFile& s, EBound3& b) { return s >> b.vMin >> b.vMax; }
class EInstance;
template <class K, class V>
inline EFile& operator>>(EFile& s, TRedBlackTree<K, V>& d)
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

template <class T>
inline EFile& operator>>(EFile& s, TNodeList<T>& d)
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

template <class T, class T2>
class TArray;
template <class T, class A>
inline EFile& operator>>(EFile& s, TArray<T, A>& a)
{
    int n;
    s >> n;
    a.SetSize(n, 0);
    for (int i = 0; i < n; i++)
    {
        s >> a[i];
    }
    return s;
}

template <class V>
inline void ReadHashValue(EFile& s, V& v)
{ s >> v; }
template <class V>
inline void ReadHashValue(EFile& s, V*& v)
{
    EStorable* p;
    s >> p;
    v = (V*)p;
}

template <class K, class V>
EFile& operator>>(EFile& s, THashTable<K, V>& d)
{
    d.RemoveAll();
    int tableSize;
    s >> tableSize;
    d.SetTableSize(tableSize);

    int count;
    s >> count;
    while (count--)
    {
        K key;
        V val;
        s >> key;
        ReadHashValue(s, val);
        d.Insert(key, val, true);
    }
    return s;
}

#endif
