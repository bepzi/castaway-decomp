#ifndef TARGET_GAME_LEVEL_E_INSTANCE_H
#define TARGET_GAME_LEVEL_E_INSTANCE_H

#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_storable.h"
#include "common/base/core/e_typeinfo.h"
#include "common/engine/graphics/e_3dwindow.h"
#include <new>

enum EInstanceFlags
{
    E_INSTANCE_VISIBLE0 = 1 << 0,
    E_INSTANCE_VISIBLE1 = 1 << 1,
    E_INSTANCE_UNKNOWN2 = 1 << 2,
    E_INSTANCE_UNKNOWN3 = 1 << 3,
    E_INSTANCE_NOUPDATE = 1 << 4,
    E_INSTANCE_INBOUNDTREE = 1 << 7,
    E_INSTANCE_ALWAYSUPDATE = 1 << 8,
    E_INSTANCE_UNKNOWN9 = 1 << 9,
    E_INSTANCE_READBYLEVEL = 1 << 13,
    E_INSTANCE_UNKNOWN14 = 1 << 14,
    E_INSTANCE_HASFLOOR = 1 << 15,
    E_INSTANCE_FLOOR = 1 << 16,
    E_INSTANCE_SHADOWCASTER = 1 << 17,
    E_INSTANCE_SHADOW = 1 << 18,
    E_INSTANCE_SHADOWRECEIVER = 1 << 19,
    E_INSTANCE_LIGHT = 1 << 20,
    E_INSTANCE_SHADOWHIDDEN = 1 << 21,
    E_INSTANCE_SIM = 1 << 22
};

class E3DWindow;
class EBound3;
class EBoundSphere;
class EBoundTreeNode;
class EFile;
class EIStaticSubModel;
class EInstance;
struct ELevelDrawData;
struct ELights;
class EMat4;
class EOrderTableData;
class ERC;
class ERLevel;
class EStream;
class ETypeInfo;
class EVec3;
class InstanceData;
class NLIteratorPtrType;
class RBIteratorPtrType;

enum EPortalType
{
    ePortalNone = 0,
    ePortalStandardWindow = 1,
    ePortalSmallHigh = 2,
    ePortalFullLength = 3
};

enum EFrontPlaneFade
{
    eFrontPlaneFadeNone = 0,
    eFrontPlaneFadeSmooth = 1,
    eFrontPlaneFadeInstant = 2
};

class EBaseInstance
{
public:
    virtual void DrawShadow(ELevelDrawData& renderParam) = 0;
    virtual void DrawWithShadow(ELevelDrawData&, EMat4&, float) {}
    virtual unsigned int VisibilityTest(E3DWindow&) = 0;
    virtual const EBound3& GetBounds() const = 0;
    virtual void GetBoundSphere(EBoundSphere&) {}
    virtual unsigned int GetInstanceFlags() { return 0; }
    virtual InstanceData* GetInstanceData() { return NULL; }
    EBaseInstance()
        : m_instanceAlpha(0.0f)
        , m_visFlags(0)
        , m_shouldFrontPlaneFade(eFrontPlaneFadeSmooth)
        , m_shouldInterestFade(1)
        , m_shouldCull(1)
    {
    }
    void SetInstAlpha(float a)
    {
        if (a < 0.0f)
        {
            a = 0.0f;
        }
        else if (a > 1.0f)
        {
            a = 1.0f;
        }
        m_instanceAlpha = a;
    }
    float GetInstAlpha() { return m_instanceAlpha; }
    int ShouldFrontPlaneFade() { return m_shouldFrontPlaneFade; }

    int ShouldInterestFade() { return m_shouldInterestFade; }

    float m_instanceAlpha;
    unsigned int m_visFlags;
    int m_shouldFrontPlaneFade;
    int m_shouldInterestFade;
    int m_shouldCull;
};

class EInstance : public EStorable, public EBaseInstance
{
public:
    enum InstType
    {
        kInstTypeUnnamed = 0,
        kInstTypeFloor = 2,
        kInstTypeStaticModel = 3,
        kInstTypeStaticSubModel = 4,
        kInstTypeEmitter = 5
    };

public:
    E_DECLARE_INSTANCE_TYPE(EInstance, EStorable)
    virtual ~EInstance();
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    virtual void Load(EFile& s);
    virtual void Init() {}
    virtual void Update() {}
    virtual void DoAnimation() {}
    virtual void DoLightingCalculation() {}
    virtual unsigned int VisibilityTest(E3DWindow& win) { return E_VIS_CULLED; }
    virtual void Draw(ELevelDrawData&) {}
    virtual void DrawShadow(ELevelDrawData&) {}
    virtual void DrawWireFrame(ERC*) {}
    virtual void SetOrient(const EMat4&) {}
    virtual void RebuildShaders() {}
    virtual const char* GetInstName(InstType& type)
    {
        type = kInstTypeUnnamed;
        return "Unnamed inst type";
    }
    virtual unsigned int GetUpdatePriority() { return 50; }
    virtual void RegisterFloor() {}
    void ResetLocation()
    {
        short lightLocationId;
        short locationId;
        if (m_thisSideFn)
        {
            m_thisSideFn(m_thisSideData, true, locationId, lightLocationId);
        }
        else
        {
            lightLocationId = 0;
            locationId = 0;
        }

        if (m_otherSideFn)
        {
            m_otherSideFn(m_otherSideData, true, locationId, lightLocationId);
        }
    }
    void GetLocationId(short& loc, short& lightLoc)
    {
        if (m_thisSideFn)
        {
            m_thisSideFn(m_thisSideData, false, loc, lightLoc);
        }
        else
        {
            lightLoc = 0;
            loc = 0;
        }
    }
    void GetOtherSide(short& a, short& b)
    {
        if (m_otherSideFn)
        {
            m_otherSideFn(m_otherSideData, false, a, b);
        }
        else
        {
            b = -1;
            a = -1;
        }
    }
    void SetPortalType(EPortalType type) { m_portalType = type; }
    EPortalType GetPortalType() { return m_portalType; }
    void RegisterOtherSideFn(unsigned int data, void (*fn)(unsigned int, bool, short&, short&))
    {
        m_otherSideData = data;
        m_otherSideFn = fn;
    }
    unsigned int GetThisSideData() { return m_thisSideData; }
    void (*GetThisSideFn())(unsigned int, bool, short&, short&) { return m_thisSideFn; }
    unsigned int GetOtherSideData() { return m_otherSideData; }
    void (*GetOtherSideFn())(unsigned int, bool, short&, short&) { return m_otherSideFn; }
    void RegisterThisSideFn(unsigned int data, void (*fn)(unsigned int, bool, short&, short&))
    {
        m_thisSideData = data;
        m_thisSideFn = fn;
    }
    void RegisterHiddenFn(unsigned int data, bool (*fn)(unsigned int))
    {
        m_hiddenData = data;
        m_hiddenFn = fn;
    }
    bool IsHidden()
    {
        if (m_hiddenFn)
        {
            return m_hiddenFn(m_hiddenData);
        }
        return false;
    }
    void SetShadowInterpolated(bool isShadowInterpolated) { m_isShadowInterpolated = isShadowInterpolated; }
    virtual void GetShadowCenter(EVec3&) const {}
    virtual const EBound3& GetBounds() const { return m_bPos; }
    virtual void GetBoundSphere(EBoundSphere& bsOut);
    virtual void ReadInstanceData(EStream&, bool) {}
    virtual bool CanReloadInstanceData() { return false; }
    virtual ERLevel* GetLevel() { return m_pLevel; }
    virtual EInstance* GetOwner() { return this; }
    virtual unsigned short GetNumRoomID() { return 0; }
    virtual unsigned short GetRoomID(unsigned int) { return 0; }
    virtual unsigned int GetInstanceFlags() { return m_instanceFlags; }
    virtual unsigned int GetSubModelId() { return 0; }
    virtual EIStaticSubModel* GetStaticSubModel() { return NULL; }
    virtual void GetVelocity(EVec3& v) { v.Set(0.0f); }
    virtual void GetPos(EVec3& v) { v.Set(0.0f); }
    virtual void GetOrient(EMat4& m) { m.Id(); }
    virtual bool HasModifiableColor() { return false; }
    virtual void ModifyColor(unsigned int) {}
    virtual unsigned int GetModifiableColor(unsigned int) { return 0; }
    virtual void AddedToLevel(ERLevel*) {}
    virtual void AboutToBeRemovedFromLevel(ERLevel*) {}
    virtual void RemovedFromLevel(ERLevel*) {}
    bool IsShadow() { return m_shadowOwner != NULL; }
    virtual bool HasInteractions() { return false; }
    virtual void RealizeShaderTuning() {}

    EInstance();
    void SetBounds(const EBound3& b);
    void RemoveFromLevel();
    void ShadowDirAtPoint(const EVec3& vTargetPos, EVec3& vTotalDir, int modelLocation);
    void CalcShadowLight(EVec3& vDir, short modelLocation);
    void ShadowDirAtPointWeighted(const EVec3& vTargetPos, EVec3& vTotalDir, int modelLocation);
    void CalcLights(const EVec3& vTargetPos, ELights& lightsOut, bool, bool);
    void InsertInOrderTable(EOrderTableData& otd);

    static int GetContext() { return 0; }

    bool IsWall() { return m_isWall; }

    void ShouldInterestFade(bool b) { m_shouldInterestFade = b == true; }

protected:
    ERLevel* m_pLevel;
    bool m_isLitFromBothSides;
    bool m_isShadowInterpolated;
    bool m_isWall;
    EPortalType m_portalType;
    EInstance* m_shadowOwner;
    void (*m_thisSideFn)(unsigned int, bool, short&, short&);
    void (*m_otherSideFn)(unsigned int, bool, short&, short&);
    unsigned int m_otherSideData;
    unsigned int m_thisSideData;
    unsigned int m_hiddenData;
    bool (*m_hiddenFn)(unsigned int);
    RBIteratorPtrType* m_iAlwaysUpdate;
    EBoundTreeNode* m_pBoundTreeParent;
    EBound3 m_bPos;
    int m_levelRoomIx;

    friend class ERLevel;

public:
    unsigned int m_instanceId;
    unsigned int m_instanceFlags;
    int m_nReceivingPointLights;
    NLIteratorPtrType* m_iLevelList;
};

EStream& operator<<(EStream& s, EInstance* pD);
EStream& operator>>(EStream& s, EInstance*& pD);
EFile& operator>>(EFile& s, EInstance*& pD);
void TruncateLightDirection(EVec3& vDir);

#endif
