#ifndef TARGET_GAME_CAS_CASSCENE_H
#define TARGET_GAME_CAS_CASSCENE_H

#include "target/game/cas/scenes/casscenedefault_enums.h"
#include "target/game/cas/scenes/cassceneingame_enums.h"
#include "target/game/cas/caslistener.h"
#include "common/base/core/e_vec3.h"
#include "target/game/simulator/core/timeofday.h"
#include "target/game/simulator/core/iconsoleunknown.h"
#include "common/base/core/e_mat4.h"

class AmbientScorePlayer;
class CasEventChangeFocus;
class CasMediator;
class E3DWindow;
class EMat4;
class EMidLotInstance;
class ERC;
class ERLevel;
class EVec3;

struct CameraAngle
{
    float position[3];
    float target[3];
};

class CasScene : public IConsoleUnknown, public CasListener
{
public:
    static const unsigned int kIID_CasScene = 0xDF5C48C6;
    static const float DEFAULT_CAMERA_DURATION;
    static const float NO_CAMERA_DURATION;
    static const float DEFAULT_CAMERA_DELAY;
    static const float NO_CAMERA_DELAY;
    static const int NUM_CAMERA_ANGLES = 9;
    static const CameraAngle m_cameraAngles[NUM_CAMERA_ANGLES];
    static const CameraAngle m_altCameraAngles[NUM_CAMERA_ANGLES];

public:
    virtual bool QueryInterface(unsigned int iid, void** ppvObject)
    {
        switch (iid)
        {
            case kIID_CasScene:
                AddRef();
                *ppvObject = this;
                return true;
            case kIID_IConsoleUnknown:
                AddRef();
                *ppvObject = this;
                return true;
        }
        return false;
    }
    virtual unsigned int AddRef() { return ++mRefCount; }
    virtual unsigned int Release()
    {
        if (--mRefCount != 0)
            return mRefCount;
        delete this;
        return 0;
    }
    virtual ~CasScene();
    virtual void SetMediator(CasMediator* m);
    virtual void Update(float dt);
    virtual void Draw(ERC* prc);
    virtual void ApplyLighting(ERC* prc, const EVec3& pos, bool bApplySimLighting);
    virtual void Reload() = 0;
    virtual unsigned char GetObjectPosition(unsigned int nObject, EVec3& pos, float& rotation);
    virtual eSlideShowPositions MapSimIndexToCrewPosition(unsigned int i) { return (eSlideShowPositions)i; }
    virtual void GetSimOrient(unsigned int, EMat4& m) { m.Id(); }
    virtual void PlayClosingSequence() {}
    virtual bool IsClosingSequenceComplete() { return true; }
    virtual bool IsClosingSequenceStarted() { return false; }
    virtual void PauseSequence() {}
    virtual void UnpauseSequence() {}
    virtual float GetSceneFade() { return 1.0f; }
    virtual EMidLotInstance* GetPropForSim(unsigned int) { return NULL; }
    virtual unsigned int GetPropBoneForSim(unsigned int) { return 0; }
    virtual void HandleEventChangeFocus(const CasEventChangeFocus& event);
    virtual void DrawRoom(ERC*, const EMat4&) {}
    virtual RoomId GetRoomID() const = 0;
    virtual char* const GetAmbientScoreName() const = 0;
    virtual bool GetMirrorCorners(EVec3*) const = 0;
    virtual const char* const GetSceneName() const = 0;
    virtual unsigned int GetRoomModelId() const = 0;
    virtual void DoFirstUpdate() {}
    bool IsCameraMoving() { return m_cameraBlend < 1.0f && m_cameraMoveDelay <= 0.0f; }
    E3DWindow* Get3DWindow() const { return m_pWin; }
    CasScene();
    void Init();
    void SetProjectionParams(float fov, float clipNear, float clipFar);
    void RepositionCamera(unsigned int newAngleIndex, float duration, float delay);
    void InitCamera(unsigned int idx);
    void UpdateCamera(float dt);
    void SetUpWindow(ERC* prc);

protected:
    unsigned int mRefCount;
    ERLevel* m_pRoomClothing;
    EVec3 m_cameraPos;
    EVec3 m_cameraTarget;
    float m_cameraBlend;
    float m_cameraMoveDelay;
    float m_altCameraBlend;
    unsigned int m_currentAngle;
    unsigned int m_oldAngle;
    float m_fov;
    AmbientScorePlayer* m_pAmbientPlayer;
    GameTime m_nCurrentGameTime;
    int m_nSecondsToAdvancePerFrame;
    bool m_bAdvanceWeatherTime;
    bool m_bFirstUpdate;

private:
    EVec3 m_cameraPosOld;
    EVec3 m_cameraPosNew;
    EVec3 m_altCameraPosNew;
    EVec3 m_altCameraTargetNew;
    EVec3 m_cameraTargetOld;
    EVec3 m_cameraTargetNew;
    float m_blendDuration;
    float m_clipNear;
    float m_clipFar;
    E3DWindow* m_pWin;

    static float CAMERA_DPAD_ROTATION_DELTA;
};

#endif
