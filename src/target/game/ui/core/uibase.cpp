#include "target/game/ui/core/uicore.h"
#include "target/game/ui/core/uiupdate.h"
#include "target/game/ui/core/uidraw.h"
#include "target/game/ui/core/uiuserdrawcb.h"
#include "target/game/ui/core/ui2d.h"
#include "target/game/ui/core/ui3d.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/ui/core/uirouter.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/aptviewer.h"
#include "target/game/global.h"
#include "target/game/wstringutil.h"
#include "common/base/core/wcharutil.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"

#include "target/game/cas/ezodiac.h"
#include "target/game/simulator/core/motivecurvemap.h"

const float UIObjectBase::SAFE_LEFT = 0.035f;
const float UIObjectBase::SAFE_TOP = 0.04f;
const float UIObjectBase::SAFE_RIGHT = 0.965f;
const float UIObjectBase::SAFE_BOTTOM = 0.95f;

unsigned int UIObjectBase::pushAptButtonFilter(const char* targetName)
{ return _globals._pAptViewer->PushAptButtonFilter(targetName); }

void UIObjectBase::popAptButtonFilter(unsigned int filterId) { _globals._pAptViewer->PopAptButtonFilter(filterId); }

void UIObjectBase::addCmdToAptButtonFilter(unsigned int uFilterID, ECTRL_CMD cmd)
{ _globals._pAptViewer->AddCmdToAptButtonFilter(uFilterID, cmd); }

void UIObjectBase::removeCmdFromAptButtonFilter(unsigned int uFilterID, ECTRL_CMD cmd)
{ _globals._pAptViewer->RemoveCmdFromAptButtonFilter(uFilterID, cmd); }

unsigned int UIObjectBase::pushAptButtonFilterALL(const char* targetName)
{
    unsigned int uResultID = pushAptButtonFilter(targetName);
    if (uResultID == 0)
    {
        return 0;
    }

    for (size_t index = 1; index < ECTRL_CMD_LAST; index++)
    {
        addCmdToAptButtonFilter(uResultID, (ECTRL_CMD)index);
    }

    return uResultID;
}

bool UIObjectBase::makeNumberString(int number, unsigned short* pDst)
{
    if (!pDst)
    {
        return false;
    }
    char tempbuff[32] = { 0 };
    int len = Sprintf(tempbuff, "%d", number);
    UTF8ToUCS2(tempbuff, len, pDst);
    pDst[len] = 0;
    return true;
}

bool UIObjectBase::makeMoneyString(int number, unsigned short* pDst, bool bUseCurrencySymbol)
{
    if (!pDst)
    {
        return false;
    }
    StackString2<256> moneystring;
    GetMoneyString(number, moneystring, bUseCurrencySymbol ? kMoneyStringWithSymbol : kMoneyStringNoSymbol);
    ewcscpy(pDst, moneystring.c_str());
    return true;
}

bool UIObjectBase::makePetPointString(int number, unsigned short* pDst, bool bUsePetPointSymbol)
{
    if (!pDst)
    {
        return false;
    }
    StackString2<256> petpointstring;
    GetMoneyString(number, petpointstring, bUsePetPointSymbol ? kMoneyStringPetPoints : kMoneyStringNoSymbol);
    ewcscpy(pDst, petpointstring.c_str());
    return true;
}

bool UIObjectBase::doUIQDStringSubstitution(unsigned short* szString)
{ return UIQDTarget::UIQDSubstitutionStrings(szString); }

void UIObjectBase::AptViewer_CallFunction(const char* szName,
                                          char* szReturnValue,
                                          const char* szThisObject,
                                          int nNumParams,
                                          const char* const* params)
{ _globals._pAptViewer->NewCallFunction2(szName, szReturnValue, szThisObject, nNumParams, params); }

unsigned int UIObjectBase::get_blank_shader_id() { return kShader_empty; }

bool UIObjectBase::play_error_sound()
{
    UIAUDIO::Instance()->PlaySound(kSample_ui_error);
    return true;
}

bool UIObjectBase::makePaddedNumberString(int number, int numDigits, unsigned short* pDst)
{
    if (!pDst)
    {
        return false;
    }
    char tempbuff[32] = { 0 };
    int len = Sprintf(tempbuff, "%d", number);
    int numZeros = 0;
    while (numZeros + len < numDigits)
    {
        pDst[numZeros++] = L'0';
    }
    UTF8ToUCS2(tempbuff, len, pDst + numZeros);
    pDst[numZeros + len] = 0;
    return true;
}
