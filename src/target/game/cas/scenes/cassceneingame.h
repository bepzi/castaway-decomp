#ifndef TARGET_GAME_CAS_SCENES_CASSCENEINGAME_H
#define TARGET_GAME_CAS_SCENES_CASSCENEINGAME_H

#include "target/game/cas/scenes/cassceneingame_enums.h"
#include "target/game/cas/casscene.h"
#include "common/engine/graphics/e_mirrorportal.h"
#include "target/game/assets/models.h"
#include "target/game/assets/shaders.h"

class EMat4;
class EMirrorPortal;
class ERC;
class ERModel;
class EVec3;

class CasSceneInGame : public CasScene
{
public:
    static const unsigned int CAS_INGAME_ROOM_ID;
    static const unsigned int kMirrorModelID = kModel_cas_default_clothing_mirror2;
    static const unsigned int kMirrorPortalShaderID = kShader_mirror;
    static const float kMirrorCornerOffset;
    static const float kSceneFOV;
    static const float kSceneNearPlaneDistance;
    static const float kSceneFarPlaneDistance;
    static const float kMirrorFOV;
    static const float kMirrorNearPlaneDistance;
    static const float kMirrorFarPlaneDistance;

public:
    virtual ~CasSceneInGame();
    virtual void Reload();
    virtual void DrawRoom(ERC* prc, const EMat4& transform);
    virtual const char* const GetSceneName() const { return "ingame"; }
    virtual unsigned int GetRoomModelId() const { return CasSceneInGame::CAS_INGAME_ROOM_ID; }
    virtual RoomId GetRoomID() const { return ROOM_INGAME; }
    virtual char* const GetAmbientScoreName() const { return "scoreCAS"; }
    virtual bool GetMirrorCorners(EVec3* pCorners) const;
    virtual void DoFirstUpdate();
    CasSceneInGame();
    void SetMirrorProjectionParams(float fov, float nearPlane, float farPlane);

    static EVec3 kMirrorClothingCorners[EMirrorPortal::kMaxCorners];

private:
    ERModel* m_pMirrorModel;
    EMirrorPortal* m_pMirrorPortal;
};

#endif
