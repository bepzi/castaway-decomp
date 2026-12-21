#ifndef COMMON_BASE_CORE_ICONSOLEUNKNOWN_H
#define COMMON_BASE_CORE_ICONSOLEUNKNOWN_H

template <class T>
class ConsoleAutoRefCount
{
public:
    ConsoleAutoRefCount(T* p = 0) : mpData(p)
    {
        if (p)
        {
            p->AddRef();
        }
    }
    ConsoleAutoRefCount(const ConsoleAutoRefCount& other) : mpData(other.mpData)
    {
        if (mpData)
        {
            mpData->AddRef();
        }
    }
    ~ConsoleAutoRefCount()
    {
        if (mpData)
        {
            mpData->Release();
        }
    }

    ConsoleAutoRefCount& operator=(T* pData)
    {
        if (pData != mpData)
        {
            if (pData)
            {
                pData->AddRef();
            }
            if (mpData)
            {
                mpData->Release();
            }
            mpData = pData;
        }
        return *this;
    }
    ConsoleAutoRefCount& operator=(const ConsoleAutoRefCount& other)
    {
        if (&other != this)
        {
            operator=(other.mpData);
        }
        return *this;
    }

    T* operator->() const { return mpData; }
    operator T*() const { return mpData; }
    void** AsPPVoidParam()
    {
        if (mpData)
        {
            mpData->Release();
            mpData = 0;
        }
        return (void**)&mpData;
    }
    T** AsPPTypeParam() { return (T**)AsPPVoidParam(); }

    T* mpData;
};

#endif
