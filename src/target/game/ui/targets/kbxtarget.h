
#ifndef TARGET_GAME_UI_TARGETS_KBXTARGET_H
#define TARGET_GAME_UI_TARGETS_KBXTARGET_H

#include "target/game/ui/targets/k2ytarget.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/helpdialog.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/core/person.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/ui/core/uiambient.h"
#include "common/base/core/wcharutil.h"
#include "target/game/simulator/core/object.h"
#include <string.h>
#include "target/game/aptauxpceorgl.h"
#include "common/base/core/e_locstring.h"

class K2YTarget;
class Neighbor;

class KBXTarget : public UIObjectBase, public HelpDialogCallback
{
public:
    static const size_t kReturnStringSize = 128;

public:
    virtual ~KBXTarget();
    virtual void SetVariable(const char* zCommand, const char* zValue);
    virtual char* GetVariable(const char*);
    virtual unsigned short* GetLocalizable(const char*);
    virtual void Update();
    KBXTarget();
    static void SetNeighborToBeNamed(Neighbor* n);
    void EndDialog(bool b);
    void TryQuit();
    void TryQuit_DialogSelectionCallback(int sel);
    void DestroyKeyboard();
    void LaunchKeyboard();
    void SetLastName(const unsigned short* lastName);

    static Neighbor* m_spNeighbor;

protected:
    UIDialog m_UIDialog;
    unsigned int m_ControllerFilterID0;
    bool m_bInitialized;
    K2YTarget* m_pK2YTarget;
    unsigned short m_InputBufferFirstName[32];
    unsigned short m_InputBufferLastName[32];
};

#endif
