#ifndef COMMON_BASE_CORE_E_STORABLE_H
#define COMMON_BASE_CORE_E_STORABLE_H

#include <new>
#include "common/base/core/e_typeinfo.h"

class EFile;
class EStream;
class ETypeInfo;
class EVec3;

#define E_DECLARE_TYPE_OPERATIONS(TYPE, PLACEMENT_NEW)                    \
public:                                                                   \
    static TYPE* New() { return new TYPE; }                               \
    static void Construct(TYPE* p) { PLACEMENT_NEW(p) TYPE; }             \
    static void Destruct(TYPE* p) { p->TYPE::~TYPE(); }                   \
    virtual void SafeDelete() { delete this; }                            \
    virtual ETypeInfo* GetTypeInfo() const { return &m_typeInfo; }        \
    virtual const char* GetTypeName() const { return m_typeInfo.m_name; } \
    virtual unsigned int GetTypeKey() const { return m_typeInfo.m_key; }  \
    virtual unsigned short GetTypeVersion() const { return m_typeInfo.m_version; }

#define E_DECLARE_TYPE_REGISTRATION(TYPE, BASE_TYPE_INFO)                                                              \
    static unsigned short GetReadVersion() { return m_typeInfo.m_readVersion; }                                        \
    static ETypeInfo* RegisterType(unsigned short version)                                                             \
    {                                                                                                                  \
        return m_typeInfo.Register((EStorable * (*)(void)) New, (void (*)(void*))Construct, (void (*)(void*))Destruct, \
                                   version, #TYPE, BASE_TYPE_INFO);                                                    \
    }                                                                                                                  \
    static ETypeInfo m_typeInfo

#define E_DECLARE_TYPE(TYPE, BASE)       \
    E_DECLARE_TYPE_OPERATIONS(TYPE, new) \
    E_DECLARE_TYPE_REGISTRATION(TYPE, &BASE::m_typeInfo)

#define E_DECLARE_RESOURCE_TYPE(TYPE, BASE) \
    E_DECLARE_TYPE_OPERATIONS(TYPE, ::new)  \
    E_DECLARE_TYPE_REGISTRATION(TYPE, &BASE::m_typeInfo)

#define E_DECLARE_INSTANCE_TYPE(TYPE, BASE)                      \
    E_DECLARE_TYPE_OPERATIONS(TYPE, new)                         \
    static ETypeInfo* GetClassTypeInfo() { return &m_typeInfo; } \
    E_DECLARE_TYPE_REGISTRATION(TYPE, &BASE::m_typeInfo);        \
    TYPE* CreateCopy() const { return (TYPE*)EStorable::CreateCopy(); }

#define E_DECLARE_ALIGNED_TYPE(TYPE, BASE)                                                       \
    E_DECLARE_INSTANCE_TYPE(TYPE, BASE)                                                          \
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); } \
    void* operator new(size_t, void* p) { return p; }                                            \
    void operator delete(void* p) { MainHeap()->Free(p); }

#define E_DECLARE_ALIGNED_ZEROED_TYPE(TYPE, BASE)                        \
    E_DECLARE_INSTANCE_TYPE(TYPE, BASE)                                  \
    void* operator new(size_t size)                                      \
    {                                                                    \
        void* result = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); \
        memset(result, 0, size);                                         \
        return result;                                                   \
    }                                                                    \
    void* operator new(size_t, void* p) { return p; }                    \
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
    E_DECLARE_TYPE(EStorable, EStorable);
    virtual ~EStorable() {}
    virtual void Read(EStream&) {}
    virtual void Write(EStream&) {}
    virtual void Load(EFile&) {}
    EStorable* CreateCopy() const;
    EStorable* CreateNew() const;
    bool IsExactType(ETypeInfo* pType) const;
    bool IsDerivedFrom(ETypeInfo* pType) const;
    EStorable* DynamicCast(ETypeInfo* pType);
};

extern EVec3 _X_AXIS;
extern EVec3 _Y_AXIS;

#endif
