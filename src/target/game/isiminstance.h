#ifndef TARGET_GAME_ISIMINSTANCE_H
#define TARGET_GAME_ISIMINSTANCE_H
#include <stddef.h>
#include <string.h>

#include "common/base/e_standard_heap.h"

#include "target/game/level/tree_instance_enums.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "target/game/level/e_istaticmodel.h"
#include "common/base/core/e_vec3.h"
#include "target/game/ibasesiminstance.h"
#include "common/engine/graphics/e_submodelshader.h"
#include "common/base/core/e_typeinfo.h"
#include <new>

class EAnimController;
class EHouse;
class EIPortalPointLight;
class EIStaticModel;
struct ELights;
class ERLevel;
class ETypeInfo;
class EVec3;
class ObjSelector;
class cXObject;

class ISimInstance : public EIStaticModel, public IBaseSimInstance
{
public:
    static const int kNumPortalLights = 2;

public:
    E_DECLARE_TYPE(ISimInstance, EIStaticModel);
    virtual bool HasInteractions();
    virtual ~ISimInstance();
    virtual void Create(cXObject*, EHouse*) {}
    virtual void OrientSubObject(cXObject*) {}
    virtual void SetObjOrient() {}
    virtual void SetCarryOrient() {}
    virtual void CreateShadow() {}
    virtual void InsertSubModelsInHouse(ERLevel*) {}
    virtual void RemoveSubModelsFromHouse(ERLevel*) {}
    virtual void PropigateFlagsToSubModels() {}
    virtual EIStaticModel* GetShadow() { return NULL; }
    virtual void CleanupStuff(ERLevel*) {}
    virtual void SetOutOfWorld() {}
    virtual void StartBurp() {}
    virtual WindTree::eTreeType GetTreeType() { return WindTree::kErrorTree; }
    virtual EVec3 GetObCenter() { return m_instanceData.m_boundSphere.vCenter; }
    virtual void SetCursFlags(unsigned int flags) { m_cursFlags = flags; }
    virtual unsigned int GetCursFlags() { return m_cursFlags; }
    virtual ISimInstance* GetSimInstance() { return this; }
    virtual void SetPlacementError(bool on);
    virtual bool IsMultiTilePart() { return false; }
    void* operator new(size_t size)
    {
        void* result = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
        memset(result, 0, size);
        return result;
    }
    void operator delete(void* p) { MainHeap()->Free(p); }
    void* operator new(size_t, void* p) { return p; }
    unsigned int GetFlags() { return m_cursFlags; }
    void SetXOb(cXObject* pXOb) { m_pXOb = pXOb; }
    cXObject* GetXOb() { return m_pXOb; }
    bool HasModel() { return m_instanceData.m_pModel != NULL; }
    EAnimController* GetAnimController() { return &m_AC; }
    ISimInstance();
    void SetHighlight(unsigned int flag, bool on);
    bool GetIsPerson();
    ObjSelector* GetSelector();
    EVec3 GetLastNodePos();

protected:
    friend class EIObjectMan;

    cXObject* m_pXOb;
    unsigned int m_cursFlags;
    float m_cursorLightTime;
    EAnimController m_AC;
    int m_cachedInteractionExpires;
    bool m_cachedInterationPresent;

public:
    EIPortalPointLight* m_pPortalLight[kNumPortalLights];
    RaycastLastHit m_lastElevationHit;
    RaycastLastHit m_lastBoundsHit;
    RaycastLastHit m_lastBndSphereHit;

    static EVec3 _ERRORLight;
    static ELights _ERRORLightCur;
};

#endif
