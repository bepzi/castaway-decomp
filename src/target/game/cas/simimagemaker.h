#ifndef TARGET_GAME_CAS_SIMIMAGEMAKER_H
#define TARGET_GAME_CAS_SIMIMAGEMAKER_H

#include "target/game/cas/caseventresetcharacter_enums.h"
#include "target/game/cas/simmodel_enums.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/engine/graphics/e_lights.h"
#include "common/base/core/e_vec3.h"
#include "target/game/cas/simbodypart_enums.h"

class E3DWindow;
class EIStaticModel;
class ERC;
class ERTexture;
class EShader;
class ETexture;
class EVec3;
class EVec4;
class SimModelTSC6;

class CharacterImageMaker
{
public:
    static const unsigned int kDefaultImageWidth = 32;
    static const unsigned int kDefaultImageHeight = 32;
    static const unsigned int kDefaultImageDepth = 8;
    static const float kDefaultCameraFOV;
    static const int kDefaultLightNumDir = 3;
    static const int kDefaultLightNumPoint = 0;
    static const unsigned char kClearPinkArray[4];
    static const unsigned char kCatalogBackgroundColorArray[4];
#if defined(EA_PLATFORM_PS2)
    static const unsigned char BACKGROUND_THRESHOLD_VALUE = 0xFD;
    static const unsigned char BACKGROUND_THRESHOLD_VALUE_16 = 0xF8;
#else
    static const unsigned char BACKGROUND_THRESHOLD_VALUE = 0xA2;
    static const unsigned char BACKGROUND_THRESHOLD_VALUE_16 = 200;
#endif
    static const unsigned char FURCARD_BACKGROUND_THRESHOLD_VALUE = 0x80;
    static const unsigned char ONE_MINUS_FURCARD_BACKGROUND_THRESHOLD_VALUE = 0x7F;

public:
    virtual ~CharacterImageMaker();
    virtual void Reset() = 0;
    virtual void SetModel(Character::eBodyPart, const EIStaticModel*) = 0;
    virtual void SetPortraitModels() = 0;
    virtual void SetSpecies(Character::eSpecies) = 0;
    virtual void RenderCharacter(ERC* prc);
    virtual bool Init() = 0;
    virtual void Shutdown() = 0;
    virtual void PoseCharacter(ERC* prc) = 0;
    CharacterImageMaker();
    void OverrideImageSize(unsigned int width, unsigned int height, unsigned int depth);
    void OverridePose(unsigned int animId);
    void OverrideCamera(const EVec3& camPos, const EVec3& camTarget, const EVec3& camUp, float camFOV);
    void OverrideBackground(unsigned int bgTexId);
    ETexture* CreateImage(bool bCatalogThumbnail);
    void InitWindow(E3DWindow& window, ERC* prc);
    ETexture* CopyToFinalImage(ETexture* pOriginalTexture, bool bCatalogThumbnail);
    ETexture* CreateImage32x32(bool bCatalogThumbnail);
    void SetSkinShader(EShader* pShader) { m_pSkinShader = pShader; }
    void SetUseShadowMapAsRenderSurface(bool b) { m_bUseShadowMapAsRenderSurface = b; }

    static EVec4 kDefaultBackgroundColor;
    static EVec3 kDefaultLightAmbientColor;
    static EVec3 kDefaultCameraPos;
    static EVec3 kDefaultCameraTarget;
    static EVec3 kDefaultCameraUp;
    static EVec3 kDefaultDirLightColor[ELights::kMaxDirLights];
    static EVec3 kDefaultDirLightDir[ELights::kMaxDirLights];

protected:
    unsigned int m_width;
    unsigned int m_height;
    unsigned int m_depth;
    bool m_bSepia;
    bool m_bUseShadowMapAsRenderSurface;
    EAnimController m_ac;
    Character::eSpecies m_nSpecies;
    EShader* m_pSkinShader;
    ELights m_lights;
    EVec3 m_camPos;
    EVec3 m_camTarget;
    EVec3 m_camUp;
    float m_camFOV;
    unsigned int m_animId;
    ERTexture* m_pBackgroundTexture;
    SimModelTSC6* m_pSimModel;
};

class SimImageMaker : public CharacterImageMaker
{
public:
    static const unsigned int kDefaultAnimID[Character::kNumSimGenders];
    static const unsigned int kSkeletonID[Character::kNumSimGenders];

public:
    virtual ~SimImageMaker();
    virtual void Reset();
    virtual void SetModel(Character::eBodyPart bodyPart, const EIStaticModel* pModel);
    virtual void SetPortraitModels();
    virtual void SetSpecies(Character::eSpecies species);
    virtual void RenderCharacter(ERC* prc);
    virtual bool Init();
    virtual void Shutdown();
    virtual void PoseCharacter(ERC* prc);
    SimImageMaker(SimModelTSC6* pSimModel);
    void SetToDefaultValues();
    void SetImageModels(Sim::eImageModelSetType imageModelSetType);

private:
    EIStaticModel* m_pModels[Character::kSIM_NUM_BODY_PARTS_TSC6];
};

#endif
