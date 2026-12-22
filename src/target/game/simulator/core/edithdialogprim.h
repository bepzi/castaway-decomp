#ifndef TARGET_GAME_SIMULATOR_CORE_EDITHDIALOGPRIM_H
#define TARGET_GAME_SIMULATOR_CORE_EDITHDIALOGPRIM_H

#include "target/game/ui/targets/g2dtarget.h"
#include "common/base/core/e_vector.h"

class BString2;
class DialogParam;
class StackElem;
class StringSet;
class cXObject;

struct DialogIcon
{
    unsigned int iconShader;
    short iconHeight;
    short iconWidth;
};

struct DialogIconTable
{ VECTOR<DialogIcon> icons; };

class EdithDialogPrimitive : public UIDialog
{
public:
    static const int kPlanBalloonTimeoutMS = 2000;

    virtual ~EdithDialogPrimitive();
    virtual void SelectionCallback(int sel);
    EdithDialogPrimitive();
    void AssignString(StringSet* strings, BString2& str, int id, const unsigned short* defaultStr, bool);
    void ResetDialogParameters();
    bool SetDialog(StackElem* elem, const DialogParam* param, cXObject* pObject, bool bParseUseDefaultReplace);
    bool DoPlanThoughtBalloon(int shaderID, int timeoutMS);
    int GetModalDialogResult() const { return m_DialogResult; }

protected:
    int m_DialogResult;
};

#endif
