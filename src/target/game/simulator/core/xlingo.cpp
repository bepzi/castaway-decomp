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

bool XObjLang::GetConstantsID(short id, short* constid, int* constidx)
{
    switch ((id >> 13) & 0x7)
    {
        case 0:
            *constid = kPrivateBaseID;
            break;
        case 1:
            *constid = kSemiGlobalBaseID;
            break;
        case 2:
            *constid = kGlobalBaseID;
            break;
        default:
            return false;
    }
    *constid += (id >> 7) & 0x3f;
    *constidx = id & 0x7f;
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
                return i;
        }
    }
    return -1;
}

const char* GetShaderLabel() { return "Shader: "; }
