#include "target/game/simulator/core/xlingo.h"
#include "common/engine/resource/e_rquickdata.h"
#include "common/base/core/e_vector.h"
#include "target/game/global.h"
#include "target/game/simulator/core/edithdialogprim.h"
#include "target/game/simulator/objectdata/resourceids.h"

void XObjLang::GetTreeTypeName(int, StringBuffer&) {}

void XObjLang::GetNodeText(Behavior*, short, const BehaviorNode*, StringBuffer&) {}

void XObjLang::GetPrimName(short, StringBuffer&) {}

bool XObjLang::IsSingleExit(const BehaviorNode*) { return false; }

int XObjLang::CountPrimitives() { return 0; }

void (*XObjLang::GetSwizzler())(void*, int) { return NULL; }

XObjLang::XObjLang(ObjSelector* selector) { fLangSelector = selector; }

enum ConstantsScope
{
    kConstantsScopePrivate = 0,
    kConstantsScopeSemiGlobal = 1,
    kConstantsScopeGlobal = 2
};

static const int kConstantsScopeShift = 13;
static const int kConstantsScopeMask = 0x7;
static const int kConstantsTableShift = 7;
static const int kConstantsTableMask = 0x3F;
static const int kConstantsIndexMask = 0x7F;

bool XObjLang::GetConstantsID(short id, short* constid, int* constidx)
{
    switch ((id >> kConstantsScopeShift) & kConstantsScopeMask)
    {
        case kConstantsScopePrivate:
            *constid = kPrivateBaseID;
            break;
        case kConstantsScopeSemiGlobal:
            *constid = kSemiGlobalBaseID;
            break;
        case kConstantsScopeGlobal:
            *constid = kGlobalBaseID;
            break;
        default:
            return false;
    }

    *constid += (id >> kConstantsTableShift) & kConstantsTableMask;
    *constidx = id & kConstantsIndexMask;
    return true;
}

int FindDialogIcon(unsigned int shaderID)
{
    const ERQTable<DialogIconTable>* pDialogIconTable;
    _globals.m_pUrbzUiData->GetTable<DialogIconTable>("DialogIconTable", &pDialogIconTable);
    if (pDialogIconTable)
    {
        for (unsigned int i = 0; i < pDialogIconTable->pData->icons.size(); i++)
        {
            const DialogIcon& dialogIcon = pDialogIconTable->pData->icons[i];
            if (dialogIcon.iconShader == shaderID)
            {
                return i;
            }
        }
    }

    return -1;
}

const char* GetShaderLabel() { return "Shader: "; }
