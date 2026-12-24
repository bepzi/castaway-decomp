#include "target/game/simulator/utility/bstring2.h"
#include "target/game/global.h"
#include "common/base/core/wcharutil.h"
#include "target/game/simulator/utility/stringbuffer2.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/wstringutil.h"

static const unsigned short kBracketNotFound = 0xffff;
static const int kFloatStrBuffSize = 32;
extern unsigned short __floatstrbuff[kFloatStrBuffSize];

bool SubstituteString(const unsigned short* formatString,
                      const unsigned short* searchString,
                      const unsigned short* substring,
                      StackString2<256>& outBuff)
{
    StackString2<256> buff(formatString);
    int formatLen = buff.length();
    int searchLen = ewcslen(searchString);

    outBuff.erase();

    unsigned short lbrack = buff.find(_sLbrack.c_str(), 0);
    unsigned short rbrack = buff.find(_sRbrack.c_str(), 0);
    if (lbrack == kBracketNotFound || rbrack == kBracketNotFound)
    {
        outBuff.erase();
        outBuff.append(buff.c_str(), -1);
        return false;
    }
    if (rbrack <= lbrack)
    {
        outBuff.erase();
        outBuff.append(buff.c_str(), -1);
        return false;
    }

    unsigned short ncmp = rbrack - lbrack - 1;
    bool done = false;
    do
    {
        if (ncmp != 0 && ncmp == searchLen && ewcsncmp(buff.AddrAt(lbrack + 1), searchString, ncmp) == 0)
        {
            if (lbrack != 0)
            {
                outBuff.append(buff.c_str(), lbrack);
            }

            outBuff.append(substring, -1);
            if (rbrack + 1 < formatLen)
            {
                outBuff.append(buff.AddrAt(rbrack + 1), -1);
            }

            done = true;
        }
        else
        {
            lbrack = buff.find(_sLbrack.c_str(), rbrack + 1);
            rbrack = buff.find(_sRbrack.c_str(), rbrack + 1);
            if (lbrack == kBracketNotFound || rbrack == kBracketNotFound)
            {
                outBuff.erase();
                outBuff.append(buff.c_str(), -1);
                return false;
            }
            if (rbrack <= lbrack)
            {
                outBuff.erase();
                outBuff.append(buff.c_str(), -1);
                return false;
            }

            ncmp = rbrack - lbrack - 1;
        }
    } while (!done);

    return true;
}

bool SubstituteButtonString(const unsigned short* formatString,
                            const unsigned short* buttonName,
                            const unsigned short* substring,
                            StackString2<256>& outBuff)
{
    int symbolLen = _sButtonSymbol.length();
    bool bFound = false;

    outBuff.erase();
    const unsigned short* pText = formatString;
    const unsigned short* pLbrack = ewcsstr(pText, _sLbrack.c_str());
    while (pLbrack != NULL)
    {
        const unsigned short* pRbrack = ewcsstr(pLbrack, _sRbrack.c_str());
        if (pRbrack == NULL)
        {
            break;
        }

        outBuff.append(pText, pLbrack - pText);
        const unsigned short* pName = pLbrack + 1 + symbolLen;
        if (ewcsncmp(pLbrack + 1, _sButtonSymbol.c_str(), symbolLen) == 0 && pRbrack - pName == ewcslen(buttonName) &&
            ewcsncmp(pName, buttonName, pRbrack - pName) == 0)
        {
            outBuff.append(substring, -1);
            bFound = true;
        }
        else
        {
            outBuff.append(pLbrack, pRbrack - pLbrack + 1);
        }

        pText = pRbrack + 1;
        pLbrack = ewcsstr(pText, _sLbrack.c_str());
    }

    outBuff.append(pText, -1);
    return bFound;
}

void GetTimeString(int hours, int mins, const unsigned short*, StackString2<256>& outStr)
{
    StackString2<256> szTimeFormat;
    szTimeFormat = StackString2<256>(_globals.GetNewUIString("time format", NULL));

    bool b24HrTime = true;
    bool usePM = false;

    if (szTimeFormat.find(_sAM_PMLookup.c_str(), 0) != -1)
    {
        if (hours >= 12)
        {
            usePM = true;
        }

        hours %= 12;
        if (hours == 0)
        {
            hours = 12;
        }

        b24HrTime = false;
    }

    outStr.erase();

    __floatstrbuff[0] = 0;
    IntToWString(mins, __floatstrbuff, kFloatStrBuffSize, 2);
    SubstituteString(szTimeFormat.c_str(), _sMinLookup.c_str(), __floatstrbuff, outStr);

    __floatstrbuff[0] = 0;
    if (!b24HrTime)
    {
        IntToWString(hours, __floatstrbuff, kFloatStrBuffSize, 0);
        SubstituteString(outStr.c_str(), _sHoursLookup.c_str(), __floatstrbuff, outStr);
    }
    else
    {
        IntToWString(hours, __floatstrbuff, kFloatStrBuffSize, 2);
        SubstituteString(outStr.c_str(), _sHours24Lookup.c_str(), __floatstrbuff, outStr);
    }

    __floatstrbuff[0] = 0;
    SubstituteString(outStr.c_str(), _sColon.c_str(), _globals.GetNewUIString("time seperator", NULL), outStr);

    if (!b24HrTime)
    {
        if (usePM)
        {
            SubstituteString(outStr.c_str(), _sAM_PMLookup.c_str(), (const unsigned short*)L"pm", outStr);
        }
        else
        {
            SubstituteString(outStr.c_str(), _sAM_PMLookup.c_str(), (const unsigned short*)L"am", outStr);
        }
    }
}

void GetMoneyString(int amount, StackString2<256>& outStr, MoneyStringType type)
{
    bool bNegative = false;
    const unsigned short* pRawString;

    if (amount < 0)
    {
        amount = EABS(amount);
        bNegative = true;
    }

    amount = ECLAMP(amount, 0, cSimulator::MAX_FUNDS);

    switch (type)
    {
        default:
        case kMoneyStringWithSymbol:
        {
            const unsigned short* pString = amount < 1000 ? _globals.GetNewUIString("money_less_than_1000", NULL) :
                                                            _globals.GetNewUIString("money_greater_than_999", NULL);
            pRawString = pString;
            break;
        }
        case kMoneyStringNoSymbol:
        {
            const unsigned short* pString = amount < 1000 ?
                                                _globals.GetNewUIString("money_less_than_1000_no_symbol", NULL) :
                                                _globals.GetNewUIString("money_greater_than_999_no_symbol", NULL);
            pRawString = pString;
            break;
        }
        case kMoneyStringPetPoints:
        {
            const unsigned short* pString = amount < 1000 ?
                                                _globals.GetNewUIString("money_less_than_1000_as_petpoints", NULL) :
                                                _globals.GetNewUIString("money_greater_than_999_as_petpoints", NULL);
            pRawString = pString;
            break;
        }
    }

    if (pRawString != NULL)
    {
        if (pRawString != NULL)
        {
            int thou = amount / 1000;
            int hund = amount % 1000;

            __floatstrbuff[0] = 0;
            IntToWString(thou, __floatstrbuff, kFloatStrBuffSize, 0);

            StackString2<256> tempStr;
            unsigned short negStr[kFloatStrBuffSize];
            tempStr.erase();
            if (bNegative)
            {
                CopyCharStrToWString("-", negStr, kFloatStrBuffSize);
                tempStr.append(negStr, -1);
            }

            tempStr.append(pRawString, -1);
            SubstituteString(tempStr.c_str(), _s1000s.c_str(), __floatstrbuff, outStr);

            __floatstrbuff[0] = 0;
            if (thou != 0 || hund >= 100)
            {
                IntToWString(hund, __floatstrbuff, kFloatStrBuffSize, 3);
            }
            else if (hund >= 10)
            {
                IntToWString(hund, __floatstrbuff, kFloatStrBuffSize, 2);
            }
            else
            {
                IntToWString(hund, __floatstrbuff, kFloatStrBuffSize, 1);
            }

            SubstituteString(outStr.c_str(), _s100s.c_str(), __floatstrbuff, outStr);
            __floatstrbuff[0] = 0;
        }
    }
}

BString2 _sHoursLookup;
BString2 _sHours24Lookup;
BString2 _sMinLookup;
BString2 _sAM_PMLookup;
BString2 _sNum;
BString2 _sAmount;
BString2 _sName;
BString2 _sLiquidate;
BString2 _sDlrSgn;
BString2 _s1000s;
BString2 _s100s;
BString2 _sColon;
BString2 _sComma;
BString2 _sLbrack;
BString2 _sRbrack;
BString2 _sButtonSymbol;
BString2 _sNewLine;
BString2 _sAButtNGC;
BString2 _sBButtNGC;
BString2 _sXButtNGC;
BString2 _sYButtNGC;
BString2 _sLButtNGC;
BString2 _sRButtNGC;
BString2 _sZButtNGC;
BString2 _sLanalogButtNGC;
BString2 _sRanalogButtNGC;
BString2 _sSelectButtNGC;
BString2 _sStartButtNGC;
BString2 _sWallButtonButtNGC;
BString2 _sCenterCursorButtonButtNGC;
BString2 _sDpadButtNGC;
BString2 _sHungerButtNGC;
BString2 _sComfortButtNGC;
BString2 _sHygieneButtNGC;
BString2 _sBladderButtNGC;
BString2 _sEnergyButtNGC;
BString2 _sFunButtNGC;
BString2 _sSocialButtNGC;
BString2 _sRoomButtNGC;
BString2 _sGButtNGC;
BString2 _sDButtNGC;
BString2 _sIButtNGC;
BString2 _ssxButtNGC;
BString2 _sdxButtNGC;
BString2 _sDpadUpButtNGC;
BString2 _sDpadDownButtNGC;
BString2 _sDpadLeftButtNGC;
BString2 _sDpadRightButtNGC;
BString2 _sThe1TextNGC;
BString2 _sThe2TextNGC;
BString2 _sThe3TextNGC;
BString2 _sButton1NGC;
BString2 _sButton2NGC;
BString2 _sButton3NGC;
#if !defined(EA_PLATFORM_REVOLUTION)
BString2 _sR2ButtPS2;
#endif
unsigned short __floatstrbuff[kFloatStrBuffSize];

namespace simstd
{
    unsigned char _S_bit_count[256] = {
        0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4, 1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5, 1, 2, 2, 3, 2,
        3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5, 2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6, 1, 2, 2, 3, 2, 3, 3, 4, 2, 3,
        3, 4, 3, 4, 4, 5, 2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6, 2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5,
        6, 3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7, 1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5, 2, 3, 3, 4,
        3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6, 2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6, 3, 4, 4, 5, 4, 5, 5, 6, 4,
        5, 5, 6, 5, 6, 6, 7, 2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6, 3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6,
        6, 7, 3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7, 4, 5, 5, 6, 5, 6, 6, 7, 5, 6, 6, 7, 6, 7, 7, 8
    };
}

namespace simstd
{
    unsigned char _S_first_one[256] = {
        0, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0, 4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0, 5, 0, 1, 0, 2,
        0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0, 4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0, 6, 0, 1, 0, 2, 0, 1, 0, 3, 0,
        1, 0, 2, 0, 1, 0, 4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0, 5, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1,
        0, 4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0, 7, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0, 4, 0, 1, 0,
        2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0, 5, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0, 4, 0, 1, 0, 2, 0, 1, 0, 3,
        0, 1, 0, 2, 0, 1, 0, 6, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0, 4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0,
        1, 0, 5, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0, 4, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1
    };
}
