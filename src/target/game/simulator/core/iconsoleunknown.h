#ifndef TARGET_GAME_SIMULATOR_CORE_ICONSOLEUNKNOWN_H
#define TARGET_GAME_SIMULATOR_CORE_ICONSOLEUNKNOWN_H

static const unsigned int kIID_IConsoleUnknown = 1;

class IConsoleUnknown
{
public:
    virtual bool QueryInterface(unsigned int, void**) = 0;
    virtual unsigned int AddRef() = 0;
    virtual unsigned int Release() = 0;
};

#define IMPLEMENT_CONSOLE_UNKNOWN(TYPE, IID)                      \
    bool TYPE::QueryInterface(unsigned int iid, void** ppvObject) \
    {                                                             \
        if (ppvObject == NULL)                                    \
        {                                                         \
            return false;                                         \
        }                                                         \
        switch (iid)                                              \
        {                                                         \
            case IID:                                             \
                AddRef();                                         \
                *ppvObject = this;                                \
                return true;                                      \
            case kIID_IConsoleUnknown:                            \
                AddRef();                                         \
                *ppvObject = this;                                \
                return true;                                      \
        }                                                         \
        return false;                                             \
    }                                                             \
    unsigned int TYPE::AddRef() { return ++mRefCount; }           \
    unsigned int TYPE::Release()                                  \
    {                                                             \
        if (--mRefCount != 0)                                     \
            return mRefCount;                                     \
        delete this;                                              \
        return 0;                                                 \
    }

#endif
