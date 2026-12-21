#ifndef COMMON_ENGINE_RESOURCE_E_RCHARACTER_H
#define COMMON_ENGINE_RESOURCE_E_RCHARACTER_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/base/core/e_mat4.h"
#include "common/base/core/e_quat.h"
#include "common/base/core/e_string.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_boundsphere.h"
#include "common/engine/resource/e_resource.h"
#include "common/base/core/e_array.h"

class EFile;
class ETypeInfo;
#include "common/engine/manager/e_characterman.h"
#include "common/engine/manager/e_characterman.h"

class TArrayERCharacterAllocator
{
public:
    static void Free(void* p) { _characterman.Free(p); }
    static void* Alloc(unsigned long n) { return _characterman.Alloc(n, 8); }
    static void* AllocAligned(unsigned long n, unsigned long a) { return _characterman.Alloc(n, a); }
};

class ECharacterNode
{
private:
    friend EFile& operator>>(EFile& s, ECharacterNode& node);
    friend class EAnimController;

    int nParentIndex;
    TArray<int, TArrayERCharacterAllocator> childIndices;
    EVec3 vPivot;
    EQuat qLocal;
    EMat4 mLocalRot;
    EMat4 mInvLocalRot;
    bool localRotIsIdentity;
    EString name;
};

class ERCharacter : public EResource
{
public:
    void* operator new(size_t size) { return _characterman.Alloc(size, 8); }
    void operator delete(void* p) { _characterman.Free(p); }
    E_DECLARE_RESOURCE_TYPE(ERCharacter, EResource);
    virtual ~ERCharacter();
    virtual void Load(EFile& s);
    virtual void Refresh(EFile* pFile);
    ERCharacter();

private:
    friend class EAnimController;

    TArray<ECharacterNode, TArrayERCharacterAllocator> m_nodes;
    EBoundSphere m_boundSphere;
    float m_radius;
};

#endif
