#ifndef TARGET_GAME_UI_CORE_UIBASE_H
#define TARGET_GAME_UI_CORE_UIBASE_H

#include "target/game/interactor/interactorinputmanager_enums.h"
#include "target/game/ui/core/callback.hpp"
#include "common/base/core/e_vec2.h"
#include "common/engine/graphics/e_rc.h"
#include "target/game/ui/core/uidraw.h"
#include "target/game/ui/core/uiupdate.h"
#include "target/game/aptauxpceorgl.h"

class EControllerManager;
class ERC;
class ERShader;
class GetLocalizableCommandTable;
class GetVariableCommandTable;
class SetVariableCommandTable;
class UI2D;
class UI3D;
class UIAUDIO;
class UIDrawTable;
class UIUpdateTable;
class UIUserDrawCBTable;

struct structDrawCBparams;

#define UI_OBJECT_BASE_INIT(TYPE, NAME)                                                                            \
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &TYPE::GetVariable);                 \
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &TYPE::SetVariable);               \
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &TYPE::GetLocalizable); \
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &TYPE::Update);                                           \
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &TYPE::Draw);                                         \
    m_className = NAME;                                                                                            \
    UIObjectBaseInit()

class UIObjectBase
{
public:
    static const float SAFE_LEFT;
    static const float SAFE_TOP;
    static const float SAFE_RIGHT;
    static const float SAFE_BOTTOM;

    static const size_t kReturnStringSize = 32;
    static const size_t kLocalizableStringSize = 4096;

public:
    virtual ~UIObjectBase() {}
    virtual void SetVariable(const char*, const char*) {}
    virtual char* GetVariable(const char*) { return NULL; }
    virtual unsigned short* GetLocalizable(const char*) { return NULL; }
    virtual void Update() {}
    virtual void Draw(ERC*) {}
    UIObjectBase()
        : m_initialized(false)
        , m_pGVCTable(NULL)
        , m_pSVCTable(NULL)
        , m_pGLCTable(NULL)
        , m_pUpdateTable(NULL)
        , m_pDrawTable(NULL)
        , m_pUserDrawCBTable(NULL)
        , m_userDrawCBFtor(NULL)
        , m_CURRefID(0)
    {
    }
    static unsigned int pushAptButtonFilter(const char* targetName);
    static void popAptButtonFilter(unsigned int filterId);
    static void addCmdToAptButtonFilter(unsigned int uFilterID, ECTRL_CMD cmd);
    static void removeCmdFromAptButtonFilter(unsigned int uFilterID, ECTRL_CMD cmd);
    static unsigned int pushAptButtonFilterALL(const char* targetName);
    static bool makeNumberString(int number, unsigned short* pDst);
    static bool makeMoneyString(int number, unsigned short* pDst, bool bUseCurrencySymbol);
    static bool makePetPointString(int number, unsigned short* pDst, bool bUsePetPointSymbol);
    static bool doUIQDStringSubstitution(unsigned short* szString);
    static void AptViewer_CallFunction(const char* szName,
                                       char* szReturnValue,
                                       const char* szThisObject,
                                       int nNumParams,
                                       const char* const* params);
    static unsigned int get_blank_shader_id();
    static bool play_error_sound();
    static bool makePaddedNumberString(int number, int numDigits, unsigned short* pDst);
    bool InstallSetVariableCommand(const char* cmd);
    bool InstallGetVariableCommand(const char* cmd);
    void UIObjectBaseInit();
    void UIObjectBaseClean();
    bool InstallUpdate(UIUpdateTable::UpdateTablePriority priority)
    {
        if (m_initialized && m_updateFtor)
        {
            return m_pUpdateTable->InstallEntry(priority, m_updateFtor, m_className);
        }
        return false;
    }
    bool Install2DObject(const char* flashName, unsigned int shaderId, int colorIndex);
    bool InstallAudio(const char* flashName, unsigned int sampleId);
    bool InstallGetLocalizableCommand(const char* cmd);
#if defined(EA_PLATFORM_REVOLUTION)
    bool ReadControllerCursorPosition(EControllerManager* pCtrlMan);
#endif
    static bool varcmp(const char* a, const char* b);
    bool Install2DObject(const char* flashName, ERShader* pShader, int colorIndex);
    bool InstallDraw(UIDrawTable::DrawTablePriority priority);
    bool UnInstallUpdate();
    bool UnInstallSetVariableCommand(const char* cmd);
    bool UnInstall3DObject(const char* flashName);
    bool UnInstall2DObject(const char* flashName);
    bool Install3DObject(const char* flashName,
                         unsigned int characterID,
                         unsigned int modelID,
                         unsigned int animationID,
                         int colorIndex);
    bool UnInstallAudio(const char* flashName);

protected:
    bool m_initialized;
    GetVariableCommandTable* m_pGVCTable;
    SetVariableCommandTable* m_pSVCTable;
    GetLocalizableCommandTable* m_pGLCTable;
    UIUpdateTable* m_pUpdateTable;
    UIDrawTable* m_pDrawTable;
    UIUserDrawCBTable* m_pUserDrawCBTable;
    UI2D* m_pUi2d;
    UI3D* m_pUi3d;
    UIAUDIO* m_pAudio;
    CBFunctor1wRet<const char*, char*> m_getFtor;
    CBFunctor2<const char*, const char*> m_setFtor;
    CBFunctor1wRet<const char*, unsigned short*> m_getlocFtor;
    CBFunctor0 m_updateFtor;
    CBFunctor1<ERC*> m_drawFtor;
    CBFunctor2<ERC*, structDrawCBparams*>* m_userDrawCBFtor;
    const char* m_className;
#if defined(EA_PLATFORM_REVOLUTION)
    EVec2 m_CurrentControllerCursorPosXY;
#endif
    int m_CURRefID;
};

inline void UCS2ToUTF8(const unsigned short* pSrc, int len, char* pDst)
{ UCS2ToUTF8((unsigned short*)pSrc, len, pDst); }
inline void UTF8ToUCS2(const char* pSrc, int len, unsigned short* pDst) { UTF8ToUCS2((char*)pSrc, len, pDst); }

#include "target/game/ui/core/uicore.h"
#include "target/game/ui/core/uiuserdrawcb.h"
#include "target/game/ui/core/ui2d.h"
#include "target/game/ui/core/ui3d.h"
#include "target/game/ui/core/uiaudio.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/manager/e_ctrlmanager.h"
#endif
#include <string.h>

inline void UIObjectBase::UIObjectBaseInit()
{
    m_pGVCTable = GetVariableCommandTable::Instance();
    m_pSVCTable = SetVariableCommandTable::Instance();
    m_pGLCTable = GetLocalizableCommandTable::Instance();
    m_pUpdateTable = UIUpdateTable::Instance();
    m_pDrawTable = UIDrawTable::Instance();
    m_pUserDrawCBTable = UIUserDrawCBTable::Instance();
    m_pUi2d = UI2D::Instance();
    m_pUi3d = UI3D::Instance();
    m_pAudio = UIAUDIO::Instance();
    m_initialized = true;
}

inline void UIObjectBase::UIObjectBaseClean()
{
    if (m_initialized)
    {
        m_pGVCTable->UnInstallAllCommands(m_getFtor);
        m_pSVCTable->UnInstallAllCommands(m_setFtor);
        m_pGLCTable->UnInstallAllCommands(m_getlocFtor);

        if (m_updateFtor)
        {
            m_pUpdateTable->UnInstallEntry(m_updateFtor);
        }
        if (m_drawFtor)
        {
            m_pDrawTable->UnInstallEntry(m_drawFtor);
        }
        if (m_pUserDrawCBTable)
        {
            m_pUserDrawCBTable->UnInstallAllName(m_className);
        }
        if (m_pUi2d)
        {
            m_pUi2d->UnInstallAllEntries(m_className);
        }
        if (m_pUi3d)
        {
            m_pUi3d->UnInstallAllEntries(m_className);
        }
        if (m_pAudio)
        {
            m_pAudio->UnInstallAllEntries(m_className);
        }
    }
}

inline bool UIObjectBase::InstallGetVariableCommand(const char* cmd)
{
    if (m_initialized)
    {
        return m_pGVCTable->InstallCommand(cmd, m_getFtor);
    }
    return false;
}

inline bool UIObjectBase::InstallSetVariableCommand(const char* cmd)
{
    if (m_initialized)
    {
        return m_pSVCTable->InstallCommand(cmd, m_setFtor);
    }
    return false;
}

inline bool UIObjectBase::UnInstallSetVariableCommand(const char* cmd)
{
    if (m_initialized)
    {
        return m_pSVCTable->UnInstallCommand(cmd);
    }
    return false;
}

inline bool UIObjectBase::InstallGetLocalizableCommand(const char* cmd)
{
    if (m_initialized)
    {
        return m_pGLCTable->InstallCommand(cmd, m_getlocFtor);
    }
    return false;
}

inline bool UIObjectBase::UnInstallUpdate()
{
    if (m_initialized && m_updateFtor)
    {
        return m_pUpdateTable->UnInstallEntry(m_updateFtor);
    }
    return false;
}

inline bool UIObjectBase::InstallDraw(UIDrawTable::DrawTablePriority priority)
{
    if (m_initialized && m_drawFtor)
    {
        return m_pDrawTable->InstallEntry(priority, m_drawFtor, m_className);
    }
    return false;
}

inline bool UIObjectBase::Install2DObject(const char* flashName, unsigned int shaderId, int colorIndex)
{
    if (m_initialized && m_pUi2d)
    {
        return m_pUi2d->InstallEntry(flashName, shaderId, m_className, colorIndex);
    }
    return false;
}

#if defined(EA_PLATFORM_REVOLUTION)
inline bool UIObjectBase::ReadControllerCursorPosition(EControllerManager* pCtrlMan)
{
    EController* pCtrl = pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    if (!pCtrl)
    {
        return false;
    }
    pCtrl->GetControllerCursorPosition(&m_CurrentControllerCursorPosXY);
    return true;
}
#endif

inline bool UIObjectBase::Install2DObject(const char* flashName, ERShader* pShader, int colorIndex)
{
    if (m_initialized && m_pUi2d)
    {
        return m_pUi2d->InstallEntry(flashName, pShader, m_className, colorIndex);
    }
    return false;
}

inline bool UIObjectBase::UnInstall2DObject(const char* flashName)
{
    if (m_initialized && m_pUi2d)
    {
        return m_pUi2d->UnInstallEntry(flashName);
    }
    return false;
}

inline bool UIObjectBase::Install3DObject(const char* flashName,
                                          unsigned int characterID,
                                          unsigned int modelID,
                                          unsigned int animationID,
                                          int colorIndex)
{
    if (m_initialized && m_pUi3d)
    {
        return m_pUi3d->InstallEntry(flashName, characterID, modelID, animationID, m_className, colorIndex);
    }
    return false;
}

inline bool UIObjectBase::UnInstall3DObject(const char* flashName)
{
    if (m_initialized && m_pUi3d)
    {
        return m_pUi3d->UnInstallEntry(flashName);
    }
    return false;
}

inline bool UIObjectBase::InstallAudio(const char* flashName, unsigned int sampleId)
{
    if (m_initialized && m_pAudio)
    {
        return m_pAudio->InstallEntry(flashName, sampleId, m_className);
    }
    return false;
}

inline bool UIObjectBase::UnInstallAudio(const char* flashName)
{
    if (m_initialized && m_pAudio)
    {
        return m_pAudio->UnInstallEntry(flashName);
    }
    return false;
}

inline bool UIObjectBase::varcmp(const char* a, const char* b) { return strcmp(a, b) == 0; }

#endif
