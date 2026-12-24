#ifndef TARGET_GAME_CAS_CASMEDIATOR_H
#define TARGET_GAME_CAS_CASMEDIATOR_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>

class CAFTarget;
class CASTargetTSC6;
class CasEvent;
class CasListener;
class CasScene;
class CasSimDescription;
class CasSimRenderer;
class CasSimState;
class ERC;

class CasMediator
{
public:
    enum CasMode
    {
        kCasModeNewGame = 0,
        kCasModeInGame = 1,
        kCasModeUnknown2 = 2,
        kCasModeFamily = 3,
        kCasModeUnknown4 = 4,
        kCasModeUnknown5 = 5,
        kCasModeCreateAFamily = 6,
        kCasModeCAFNewSim = 7,
        kCasModeCAFEditSim = 8,
        kCasModeCAFEditFashion = 9,
        kCasModeUnknown10 = 10,
        kCasModeUnknown11 = 11
    };

    static const unsigned int kNumControllerFilterIds = 2;

public:
    virtual ~CasMediator();
    CasMediator();
    void AddListener(CasListener* listener);
    void RemoveListener(CasListener* listener);
    void RemoveAllListeners();
    int GetNumListeners() const;
    void PostEvent(const CasEvent& event) const;
    void SetScene(CasScene* pScene);
    bool IsCameraMoving();
    void DrawSim(ERC* prc);
    void SetControllerFilterId(unsigned int id, unsigned int idx);
    unsigned int GetControllerFilterId(unsigned int idx) const;
    CasSimDescription* GetEditSimDescription();
    void SetCasMode(int mode);
    void SetSimState(CasSimState* p) { m_pMediatorSimState = p; }
    CasSimState* GetSimState() { return m_pMediatorSimState; }
    void SetSimRenderer(CasSimRenderer* p) { m_pMediatorSimRenderer = p; }
    CasSimRenderer* GetSimRenderer() { return m_pMediatorSimRenderer; }
    CasScene* GetScene() { return m_pMediatorScene; }
    void SetCAFTarget(CAFTarget* p) { m_pCAFTarget = p; }
    CAFTarget* GetCAFTarget() { return m_pCAFTarget; }
    void SetNavTarget(CASTargetTSC6* p) { m_pNavTarget = p; }

    CASTargetTSC6* GetNavTarget() { return m_pNavTarget; }

    int GetPlayerNumber() const { return 0; }

    int GetCasMode() const { return m_nCASMode; }

protected:
    eastl::vector<CasListener*, eastl::allocator> m_listeners;
    CasSimState* m_pMediatorSimState;
    CasSimRenderer* m_pMediatorSimRenderer;
    CasScene* m_pMediatorScene;
    CASTargetTSC6* m_pNavTarget;
    CAFTarget* m_pCAFTarget;
    unsigned int m_filterId[kNumControllerFilterIds];
    int m_nCASMode;
};

#endif
