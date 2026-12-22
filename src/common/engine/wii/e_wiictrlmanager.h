#ifndef COMMON_ENGINE_WII_E_WIICTRLMANAGER_H
#define COMMON_ENGINE_WII_E_WIICTRLMANAGER_H

#include "common/engine/utility/e_ctrl.h"
#include "common/engine/ngc/e_ngcctrlmanager.h"
#include "target/game/Wii/kpadstatus.h"
#include "common/base/ngc/dvd_fileinfo.h"
#include <revolution/wpad.h>
#include "common/engine/wii/e_wiipadinfo.h"

class EControllerManager;
class EGraphics;
class EKeyboard;
class EMemoryCard;
class EWiiController;
class EWiiControllerManager;
struct KPADStatus;
struct _WiiPadInfo;

class EControllerManager;
extern EControllerManager* _pCtrlMan;

class EWiiControllerManager : public ENgcControllerManager
{
public:
    EWiiControllerManager()
    {
        _pCtrlMan = this;
        m_numControllers = kMaxControllers;
    }
    virtual ~EWiiControllerManager();
    virtual void Update();
    virtual bool Init();
    virtual void Shutdown();
    virtual void ToggleDPD(bool on);
    virtual bool IsDPDEnabled() { return m_dpd1Enabled; }
    static _WiiPadInfo* GetWPADInfo(unsigned int chan);
    bool WasHomeButtonPressed(bool bClear, unsigned int chan);
    void UpdatePad(int i);

protected:
    KPADStatus m_kpads[kMaxControllers][KPAD_MAX_READ_BUFS];
    int m_numControllers;
    int m_numReads;
    bool m_dpd1Enabled;
};

extern EWiiControllerManager _wiiCtrlman;
extern EWiiController** _wiiCtrlPads;

#endif
