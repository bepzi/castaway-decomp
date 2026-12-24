#ifndef TARGET_GAME_UNLOCKDISPLAYOBJECT_H
#define TARGET_GAME_UNLOCKDISPLAYOBJECT_H

#include "common/base/core/e_vec3.h"

class EAnimController;
class EIStaticModel;
class EMat4;
class ERAnim;
class ERC;
class ERModel;
class EVec3;

enum eUnlockDisplayType
{
    eUnlockDisplayType_None = 0,
    eUnlockDisplayType_object = 1,
    eUnlockDisplayType_person = 2,

    eUnlockDisplayType_LAST
};

class CUnlockDisplayObject
{
public:
    enum eUnlockDisplayStates
    {
        eUnlockDisplayStates_None = 0,
        eUnlockDisplayStates_Init = 1,
        eUnlockDisplayStates_WaitForStart = 2,
        eUnlockDisplayStates_Active = 3,
        eUnlockDisplayStates_Done = 4,

        eUnlockDisplayStates_LAST
    };

public:
    virtual ~CUnlockDisplayObject();
    virtual void Draw(ERC* prc);
    virtual void Setup();
    virtual bool ServiceDataReady();
    void SetModelID(unsigned int id) { m_modelID = id; }
    void SetCharacterID(unsigned int id)
    {
        m_characterID = id;
        m_bSimple = (id == 0 || m_animationID == 0);
    }
    void SetAnimationID(unsigned int id)
    {
        m_animationID = id;
        m_bSimple = (m_characterID == 0 || id == 0);
    }
    void SetPos(const EVec3& v) { m_vPos = v; }
    EVec3 GetPos() { return m_vPos; }
    void SetRot(const EVec3& v) { m_vRot = v; }
    EVec3 GetRot() { return m_vRot; }
    void SetRotAdd(const EVec3& v) { m_vRotAdd = v; }
    EVec3 GetRotAdd() { return m_vRotAdd; }
    void SetAnimationLoops(unsigned int loops) { m_animationLoops = loops; }
    bool IsReady() { return m_bReady; }
    void SetTrigger() { m_bTrigger = true; }
    bool IsDone() { return m_bDone; }
    float GetRadius() { return m_radius; }
    EVec3 GetCenter() { return m_centerPoint; }
    CUnlockDisplayObject();
    void Update();
    bool IsActive();
    void SetMultiColorIndex(int index);

    CUnlockDisplayObject* m_next;

protected:
    eUnlockDisplayType m_objectType;
    CUnlockDisplayObject::eUnlockDisplayStates m_state;
    bool m_bDrawEnable;
    EAnimController* m_pAC;
    ERModel* m_pModel;
    int m_colorIndex;
    EIStaticModel* m_staticModel;
    ERAnim* m_pAnimation;
    EMat4* m_pmOrient;
    float m_radius;
    unsigned int m_modelID;
    unsigned int m_characterID;
    unsigned int m_animationID;
    unsigned int m_animationLoops;
    EVec3 m_vPos;
    EVec3 m_vRot;
    EVec3 m_vRotAdd;
    EVec3 m_centerPoint;
    bool m_bPlayAndHold;
    bool m_bTrigger;
    bool m_bReady;
    bool m_bDone;
    bool m_bHasDrawn;
    bool m_bSimple;
};

#endif
