#ifndef COMMON_ENGINE_RESOURCE_E_RCHARACTER_H
#define COMMON_ENGINE_RESOURCE_E_RCHARACTER_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/base/core/e_file.h"
#include "common/base/core/e_filecommonoperextract.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_quat.h"
#include "common/base/core/e_string.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_boundsphere.h"
#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_characterman.h"
#include "common/base/core/e_array.h"

class EFile;
class ETypeInfo;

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

inline EFile& operator>>(EFile& s, ECharacterNode& node)
{
    s >> node.nParentIndex;
    s >> node.childIndices;
    s.Read(&node.vPivot, sizeof(node.vPivot));
    s.Read(&node.qLocal, sizeof(node.qLocal));
    unsigned char b;
    s.Read(&b, 1);
    node.localRotIsIdentity = b != 0;
    s.Read(&node.mLocalRot, sizeof(node.mLocalRot));
    s.Read(&node.mInvLocalRot, sizeof(node.mInvLocalRot));
    s >> node.name;
    return s;
}

class ERCharacter : public EResource
{
public:
    E_DECLARE_INSTANCE_TYPE(ERCharacter, EResource);
    void* operator new(size_t size) { return _characterman.Alloc(size, 8); }
    void* operator new(size_t, void* p) { return p; }
    void operator delete(void* p) { _characterman.Free(p); }
    const ECharacterNode& GetNode(int i) const { return m_nodes[i]; }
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
