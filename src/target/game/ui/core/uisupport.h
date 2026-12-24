#ifndef TARGET_GAME_UI_CORE_UISUPPORT_H
#define TARGET_GAME_UI_CORE_UISUPPORT_H

#include "target/game/ui/core/uibase.h"

class ERShader;

class UIAUDIOTarget : public UIObjectBase
{
public:
    virtual ~UIAUDIOTarget();
    virtual void SetVariable(const char* szVar, const char* szValue);
    virtual char* GetVariable(const char* szVar);
    UIAUDIOTarget();
};

class UIAnalog : public UIObjectBase
{
public:
    virtual ~UIAnalog();
    virtual char* GetVariable(const char* szVar);
    UIAnalog();
};

class UIButtonImages
{
public:
    static const int kNumButtonImages = 35;

    enum ButtonPlatform
    {
        kButtonPlatformPS2 = 0,
        kButtonPlatformPS2CircleAccept = 1,
        kButtonPlatformXBox = 2,
        kButtonPlatformNintendo = 3
    };

public:
    virtual ~UIButtonImages();
    static void Startup();
    static void Shutdown();
    UIButtonImages();
    void DefineIDs();
    void AddRefAll();
    void DelRefAll();
    static ERShader* GetButtonShader(int id);
    static float GetButtonMinSize(int id);
    static void LocalizeXBoxImages();
    static void LocalizePS2Images();

    static UIButtonImages* instance;

private:
    unsigned int buttonShaderIDs[kNumButtonImages];
    ERShader* buttonShaders[kNumButtonImages];
    float buttonMinSizes[kNumButtonImages];
    bool m_bDoneAddRef;
    int m_button_platform;
};

class CursorStackItem
{
public:
    CursorStackItem() { Reset(); }
    void Reset() { Set(0, false, NULL); }
    void Set(int refId, bool bOn, const char* pDebugString)
    {
        m_refId = refId;
        m_bOn = bOn;
        m_pDebugString = (char*)pDebugString;
    }

    int m_refId;
    bool m_bOn;
    char* m_pDebugString;
};

class CURTarget : public UIObjectBase
{
public:
    enum CursorState
    {
        kCursorState_Arrow = 0,
        kCursorState_Feet = 1,
        kCursorState_Grab = 2,
        kCursorState_Place = 3,
        kCursorState_Copy = 4,
        kCursorState_Paste = 5,
        kCursorState_Floor = 6,
        kCursorState_Wall = 7,
        kCursorState_Wallpaper = 8,
        kCursorState_Demolish = 9,
        kCursorState_Family = 10,
        kCursorState_Panning = 11,
        kCursorState_Disabled = 12
    };

    static const int m_sAlphaValueLow = 35;
    static const int m_sAlphaValueMax = 100;
    static const int kCursorStackSize = 30;

public:
    virtual ~CURTarget();
    CURTarget::CursorState GetCursorState() const { return m_CursorState; }
    void EnableClamping() { m_bUseClamping = true; }
    void DisableClamping() { m_bUseClamping = false; }
    CURTarget();
    static CURTarget* Instance();
    static void Shutdown();
    bool SetPosition(int x, int y);
    bool ClampCursor();
    void GetPosition(int& x, int& y);
    void SetCursorCutoffs(int left, int right, int top, int bottom);
    void GetCursorCutoffs(int& left, int& right, int& top, int& bottom);
    void UpdateFlashWithPosition(int x, int y);
    void AddVisibilityRef(int& refID, const char* action);
    void DelVisibilityRef(int& refID, const char* action);
    int DoAddRemoveFromStack(bool on, int refID, const char* action);
    void SetVisible(bool visible);
    bool GetCursorHighlight();
    void SetCursorState(CURTarget::CursorState state);
#if defined(EA_PLATFORM_REVOLUTION)
    void SetCursorAlpha(int alpha);
    void SetCursorAlpha_Low();
    void SetCursorAlpha_Max();
#endif
    void SetCursorHighlight(bool highlight);
    void ToggleCursorHighlight();
    void UpdateFlashCursor();

    static CURTarget* s_SingletonCURTarget;

private:
    bool m_bIsVisible;
    int m_CurrentPixelX;
    int m_CurrentPixelY;
    int m_PreviousPixelX;
    int m_PreviousPixelY;
    int m_ScreenLeftCursorCutoff;
    int m_ScreenRightCursorCutoff;
    int m_ScreenTopCursorCutoff;
    int m_ScreenBottomCursorCutoff;
#if defined(EA_PLATFORM_REVOLUTION)
    int m_AlphaValue;
#endif
    CURTarget::CursorState m_CursorState;
    bool m_bHighlighted; // POTENTIAL RETAIL BUG: constructor leaves it unset
    bool m_bUseClamping;
    int m_currentCURRefID;
    CursorStackItem m_cursorStack[kCursorStackSize];
};

#endif
