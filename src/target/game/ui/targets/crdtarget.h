#ifndef TARGET_GAME_UI_TARGETS_CRDTARGET_H
#define TARGET_GAME_UI_TARGETS_CRDTARGET_H

#include "common/base/core/e_array.h"
#include "common/engine/graphics/e_texture.h"
#include "common/engine/graphics/e_shaderdef.h"
#include "common/base/core/e_mat4.h"
#include "common/engine/graphics/e_texturedef.h"
#include "target/game/ui/core/uibase.h"

class ERC;
class ERenderSurface;
class EShader;
class ETexture;
class EWindow;
class UIObjectBase;
struct structDrawCBparams;

class CRDTarget : public UIObjectBase
{
public:
    static bool MakePhotoShader(ETexture* pTexture, int nPasses);
    virtual ~CRDTarget();
    virtual void SetVariable(const char* szCommand, const char*);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char*);
    virtual void Update();
    virtual void Draw(ERC*);
    CRDTarget(UIObjectBase* pCallingTarget);
    void ShowCredits();
    void HideCredits();
    void StartCredits();
    void EndCredits();
    void InitCreditsTextFetch();
    void ScrollingCallback(ERC* prc, const structDrawCBparams* params);
    void ShowPhoto();
    void HidePhoto() const;

private:
    bool m_CRDLoaded;
    bool m_CRDActive;
    bool m_tweenActive;
    bool m_displayState;
    int m_cheatTickCount;
    bool m_cheatEnabled;
    int m_creditsDone;
    int m_startCredits;
    float m_creditsStartTime;
    float m_creditsFadeRange;
    float m_creditsSpeed;
    int m_nNextBlock;
    float m_nCreditsLineHeight;
    unsigned short* m_pCreditsText;
    unsigned short* m_pCreditsTextPos;
    bool m_cheatState;
    ERenderSurface* renderSurface;
    EWindow* win;
    EWindow* prevWin;
    ETextureDef def;
    ETexture* pAlphaTex;
    EShader* pShad;
    UIObjectBase* m_pCallingTarget;
    unsigned int m_filterId;
};

#endif
