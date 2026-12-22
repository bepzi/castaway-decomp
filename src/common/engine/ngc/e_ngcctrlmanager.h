#ifndef COMMON_ENGINE_NGC_E_NGCCTRLMANAGER_H
#define COMMON_ENGINE_NGC_E_NGCCTRLMANAGER_H

#include "common/engine/utility/e_ctrl.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include <revolution/PAD.h>
#include <revolution/DVD.h>

class EClockMan;
class ENgcController;

extern bool s_bShuttingDown;

static const unsigned int kNumPads = 4;

class ENgcControllerManager : public EControllerManager
{
public:
    virtual ~ENgcControllerManager();
    virtual void Update();
    virtual bool Init();
    virtual void Shutdown();

protected:
    PADStatus m_Pads[kNumPads];
};

extern ENgcController** _ngcCtrlPads;

#endif
