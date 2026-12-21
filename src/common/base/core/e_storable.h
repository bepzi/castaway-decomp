#ifndef COMMON_BASE_CORE_E_STORABLE_H
#define COMMON_BASE_CORE_E_STORABLE_H

#include <new>
#include "common/base/core/e_typeinfo.h"

class EFile;
class EStream;
class ETypeInfo;
class EVec3;

#define E_DECLARE_TYPE_MEMBERS(TYPE, BASE_TYPE_INFO, PLACEMENT_NEW)                                                    \
public:                                                                                                                \
    virtual void SafeDelete() { delete this; }                                                                         \
    virtual ETypeInfo* GetTypeInfo() const { return &m_typeInfo; }                                                     \
    virtual const char* GetTypeName() const { return m_typeInfo.m_name; }                                              \
    virtual unsigned int GetTypeKey() const { return m_typeInfo.m_key; }                                               \
    virtual unsigned short GetTypeVersion() const { return m_typeInfo.m_version; }                                     \
    static unsigned short GetReadVersion() { return m_typeInfo.m_readVersion; }                                        \
    static ETypeInfo* RegisterType(unsigned short version)                                                             \
    {                                                                                                                  \
        return m_typeInfo.Register((EStorable * (*)(void)) New, (void (*)(void*))Construct, (void (*)(void*))Destruct, \
                                   version, #TYPE, BASE_TYPE_INFO);                                                    \
    }                                                                                                                  \
    static void Destruct(TYPE* p) { p->TYPE::~TYPE(); }                                                                \
    static void Construct(TYPE* p) { PLACEMENT_NEW(p) TYPE; }                                                          \
    static TYPE* New() { return new TYPE; }                                                                            \
    static ETypeInfo m_typeInfo

#define E_DECLARE_ROOT_TYPE(TYPE) E_DECLARE_TYPE_MEMBERS(TYPE, NULL, new)
#define E_DECLARE_TYPE(TYPE, BASE) E_DECLARE_TYPE_MEMBERS(TYPE, &BASE::m_typeInfo, new)
#define E_DECLARE_RESOURCE_TYPE(TYPE, BASE) E_DECLARE_TYPE_MEMBERS(TYPE, &BASE::m_typeInfo, ::new)

#define E_DECLARE_ALIGNED_TYPE(TYPE, BASE)                                                       \
    E_DECLARE_TYPE(TYPE, BASE);                                                                  \
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); } \
    void* operator new(size_t, void* p) { return p; }                                            \
    void operator delete(void* p) { MainHeap()->Free(p); }

#define E_IMPLEMENT_TYPE(TYPE, VERSION) \
    ETypeInfo TYPE::m_typeInfo;         \
    ETypeInfo* gpTypeInfo_##TYPE = TYPE::RegisterType(VERSION)

#define E_IMPLEMENT_TYPE_STREAMING(TYPE)                                      \
    EStream& operator<<(EStream& s, TYPE* pD) { return s << (EStorable*)pD; } \
    EStream& operator>>(EStream& s, TYPE*& pD)                                \
    {                                                                         \
        EStorable* pStorable;                                                 \
        s >> pStorable;                                                       \
        pD = (TYPE*)pStorable;                                                \
        return s;                                                             \
    }                                                                         \
    EFile& operator>>(EFile& s, TYPE*& pD)                                    \
    {                                                                         \
        EStorable* pStorable;                                                 \
        s >> pStorable;                                                       \
        pD = (TYPE*)pStorable;                                                \
        return s;                                                             \
    }

class EStorable
{
public:
    E_DECLARE_ROOT_TYPE(EStorable);
    virtual ~EStorable() {}
    virtual void Read(EStream&) {}
    virtual void Write(EStream&) {}
    virtual void Load(EFile&) {}
    EStorable* CreateCopy() const;
    bool IsExactType(ETypeInfo* pType) const;
    EStorable* DynamicCast(ETypeInfo* pType);
};

extern EVec3 _X_AXIS;
extern EVec3 _Y_AXIS;

#endif
