#ifndef TARGET_GAME_SIMULATOR_CORE_RECONVECTOR_H
#define TARGET_GAME_SIMULATOR_CORE_RECONVECTOR_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/core/recon.h"

template <class T>
class ReconStreamVector
{
public:
    ReconStreamVector(eastl::vector<T, eastl::allocator>& vec, int type) : fVec(vec), fType(type) {}
    void DoStream(ReconBuffer* r, int version);

private:
    eastl::vector<T, eastl::allocator>& fVec;
    int fType;
};

template <class T>
void DoPtrVectorStream(eastl::vector<T*, eastl::allocator>& cont, ReconBuffer* r, int version);

template <class T>
class ReconStreamPtrVector
{
public:
    ReconStreamPtrVector(eastl::vector<T*, eastl::allocator>& vec, int type) : fVec(vec), fType(type) {}
    void DoStream(ReconBuffer* r, int version) { DoPtrVectorStream(fVec, r, version); }

private:
    eastl::vector<T*, eastl::allocator>& fVec;
    int fType;
};

template <class T>
void DoPtrVectorStream(eastl::vector<T*, eastl::allocator>& cont, ReconBuffer* r, int version)
{
    size_t size = cont.size();
    T** i;
    r->Recon32((int*)&size, 1);

    if (cont.size() < size)
    {
        i = cont.end();
        cont.insert(i, size - cont.size(), 0);
        E_ASSERT(cont.size() == size);
    }
    while (cont.size() > size)
    {
        i = cont.end() - 1;
        if (*i)
        {
            delete *i;
        }
        cont.erase(i, i + 1);
    }

    for (i = cont.begin(); i != cont.end(); i++)
    {
        int ptrSet = *i != 0;
        r->ReconInt(&ptrSet, 1);
        if (ptrSet && !*i)
        {
            *i = new T;
        }
        else if (!ptrSet && *i)
        {
            delete *i;
            *i = 0;
        }

        if (ptrSet)
        {
            (*i)->DoStream(r, version);
        }
    }
}

template <class T>
int ReconLoadVector(eastl::vector<T, eastl::allocator>& vec, iResFile* file, int type, short id, int* version);
template <class T>
int ReconSaveVector(eastl::vector<T, eastl::allocator>& vec, iResFile* file, int type, short id, int version);

template <class C, class T>
void DoContainerStream(C& cont, T* first, ReconBuffer* r, int version);

template <class C, class T>
void DoContainerStream(C& cont, T*, ReconBuffer* r, int version)
{
    int size = cont.size();
    T* i;
    r->Recon32(&size, 1);

    int sizeDiff = cont.size() - size;
    if (sizeDiff < 0)
    {
        cont.insert(cont.end(), size - cont.size(), T());
    }
    else if (sizeDiff > 0)
    {
        cont.erase(cont.end() - sizeDiff, cont.end());
    }

    for (i = cont.begin(); i != cont.end(); i++)
    {
        i->DoStream(r, version);
    }
}

template <class T>
inline void ReconStreamVector<T>::DoStream(ReconBuffer* r, int version)
{ DoContainerStream(fVec, fVec.begin(), r, version); }

template <class T>
int ReconLoadVector(eastl::vector<T, eastl::allocator>& vec, iResFile* file, int type, short id, int* version)
{
    ReconStreamVector<T> recon(vec, type);
    return ReconLoadObject(&recon, file, type, id, version);
}

template <class T>
int ReconSaveVector(eastl::vector<T, eastl::allocator>& vec, iResFile* file, int type, short id, int version)
{
    ReconStreamVector<T> recon(vec, type);
    return ReconSaveObject(&recon, file, type, id, version);
}

template <class T>
int ReconLoadPtrVector(eastl::vector<T*, eastl::allocator>& vec, iResFile* file, int type, short id, int* version)
{
    ReconStreamPtrVector<T> recon(vec, type);
    return ReconLoadObject(&recon, file, type, id, version);
}

template <class T>
int ReconSavePtrVector(eastl::vector<T*, eastl::allocator>& vec, iResFile* file, int type, short id, int version)
{
    ReconStreamPtrVector<T> recon(vec, type);
    return ReconSaveObject(&recon, file, type, id, version);
}

#endif
