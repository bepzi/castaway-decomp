#ifndef TARGET_GAME_CAS_CASNPCEDITOR_H
#define TARGET_GAME_CAS_CASNPCEDITOR_H

#include "common/engine/resource/e_rfont.h"
#include "common/base/core/e_vec3.h"
#include "target/game/cas/caseventresetcharacter_enums.h"
#include "target/game/cas/simbodypart_enums.h"
#include "target/game/cas/simmodel_enums.h"
#include "target/game/cas/caslistener.h"
#include "target/game/cas/cassimdescription.h"
#include "common/base/core/e_string.h"
#include "target/game/assets/samples.h"

class CasSimDescription;
class ERC;
class SimBodyPart;
class UserDataSaveLoad;

class CasNpcEditor : public CasListener
{
public:
    static const int NUM_ICONS = 13;

    enum eNPCEditTypeFlag
    {
        kEDIT_TYPES_START = 0,
        kEDIT_NONE = 0,
        kEDIT_NPC = 1,
        kEDIT_ICONS = 2,

        kEDIT_TYPES_END
    };

    static const float LOAD_PREVIEW_TIME;
    static const unsigned int SUCCESS_SOUND;
    static const unsigned int FAILURE_SOUND;

public:
    struct _IconImageInfo;
    struct _IconImageInfo
    {
        _IconImageInfo()
        {
            fCameraFOV = 0.0f;
            nBackgroundImageID = 0;
            nAnimationID = 0;
            bExclude = false;
            bTattooPass = false;
        }

        EVec3 cameraPos;
        EVec3 cameraTarget;
        float fCameraFOV;
        unsigned int nBackgroundImageID;
        unsigned int nAnimationID;
        bool bExclude;
        bool bTattooPass;
    };

    virtual ~CasNpcEditor();
    CasNpcEditor();
    void Enable(CasNpcEditor::eNPCEditTypeFlag nEditType);
    void Update(float fDeltaSeconds);
    void Draw(ERC* prc);
    bool LoadCurrentCharacter();
    bool SaveSim();
    bool SaveNpc();
    void MakeDataset(const UserDataSaveLoad&) const;
    bool SaveAllNpcs();
    EString GetNPCCompositeTextureName(CasSimDescription& simDesc, unsigned char quadrant);
    bool WriteCompositedTextures(CasSimDescription& simDesc);
    bool SaveAllIcons();
    bool SaveIcon();
    bool GetNpcData(unsigned int npcIndex, UserDataSaveLoad* npcData) const;
    bool HasNpcChanged();
    bool IsLoadInProgress() const;
    void DoInitialLoad();
    bool ReadIconConfig();
    void SetBodyPartData();
    bool IncrementIcon();
    bool DecrementIcon();

    struct ButtonInfo
    {
        const char* text;
        unsigned int mask;
    };

    static const int kNumEditorButtons = 7;

    static char* s_NPCEditTypeNames[kEDIT_TYPES_END];
    static const ButtonInfo s_buttonInfo[kNumEditorButtons];
    static const char* CAS_ICON_EDITOR_CONFIG_FILENAME;

protected:
    CasNpcEditor::eNPCEditTypeFlag m_editType;
    unsigned int m_guid;
    unsigned int m_npcIndex;
    float m_secondsUntilLoad;
    char m_firstName[CasSimDescription::kMaxNameLength];
    char m_lastName[CasSimDescription::kMaxNameLength];
    EString m_strRootDir;
    EString m_strThumbnailsDir;
    EString m_strTexturesDir;
    _IconImageInfo m_iconImageInfo[NUM_ICONS];
    SimBodyPart* m_pBodyPart;
    bool m_bMale;
    Character::eBodyPart m_nCurrentBodyPart;
    unsigned char m_nCurrentBodyPartIndex;
    unsigned char m_nCurrentActualModelIndex;
    unsigned char m_nCurrentActualStyleIndex;
    unsigned char m_nCurrentActualModelCodeIndex;
    bool m_bTattooPass;
    Sim::eTattooLocation m_nCurrentTattooLocation;
    unsigned char m_nCurrentTattooIndex;
    Character::eBodyPart m_initialBodyPart;
    Character::eSpecies m_initialSpecies;
    unsigned char m_nInitialClothingSetIndex;
    unsigned char m_nInitialStyleIndex;
    unsigned char m_nInitialTextureIndex;
    unsigned char m_nInitialDegradationState;
    int m_nIconHeight;
    int m_nIconWidth;
    int m_nIconDepth;
    bool m_bInitialLoadDone;
    bool m_bUseShadowMap;
};

#endif
