#ifndef TARGET_GAME_WSTRINGUTIL_H
#define TARGET_GAME_WSTRINGUTIL_H

#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/utility/stringbuffer2.h"

enum MoneyStringType
{
    kMoneyStringNoSymbol = 0,
    kMoneyStringWithSymbol = 1,
    kMoneyStringPetPoints = 2
};

void GetMoneyString(int amount, StackString2<256>& outStr, MoneyStringType type);

extern BString2 _sHoursLookup;
extern BString2 _sHours24Lookup;
extern BString2 _sMinLookup;
extern BString2 _sAM_PMLookup;
extern BString2 _sNum;
extern BString2 _sAmount;
extern BString2 _sName;
extern BString2 _sLiquidate;
extern BString2 _sDlrSgn;
extern BString2 _s1000s;
extern BString2 _s100s;
extern BString2 _sColon;
extern BString2 _sComma;
extern BString2 _sLbrack;
extern BString2 _sRbrack;
extern BString2 _sButtonSymbol;
extern BString2 _sNewLine;
extern BString2 _sAButtNGC;
extern BString2 _sBButtNGC;
extern BString2 _sXButtNGC;
extern BString2 _sYButtNGC;
extern BString2 _sLButtNGC;
extern BString2 _sRButtNGC;
extern BString2 _sZButtNGC;
extern BString2 _sLanalogButtNGC;
extern BString2 _sRanalogButtNGC;
extern BString2 _sSelectButtNGC;
extern BString2 _sStartButtNGC;
extern BString2 _sWallButtonButtNGC;
extern BString2 _sCenterCursorButtonButtNGC;
extern BString2 _sDpadButtNGC;
extern BString2 _sHungerButtNGC;
extern BString2 _sComfortButtNGC;
extern BString2 _sHygieneButtNGC;
extern BString2 _sBladderButtNGC;
extern BString2 _sEnergyButtNGC;
extern BString2 _sFunButtNGC;
extern BString2 _sSocialButtNGC;
extern BString2 _sRoomButtNGC;
extern BString2 _sGButtNGC;
extern BString2 _sDButtNGC;
extern BString2 _sIButtNGC;
extern BString2 _ssxButtNGC;
extern BString2 _sdxButtNGC;
extern BString2 _sDpadUpButtNGC;
extern BString2 _sDpadDownButtNGC;
extern BString2 _sDpadLeftButtNGC;
extern BString2 _sDpadRightButtNGC;
extern BString2 _sThe1TextNGC;
extern BString2 _sThe2TextNGC;
extern BString2 _sThe3TextNGC;
extern BString2 _sButton1NGC;
extern BString2 _sButton2NGC;
extern BString2 _sButton3NGC;
static const int kFloatStrBuffSize = 32;
extern unsigned short __floatstrbuff[kFloatStrBuffSize];
void GetTimeString(int hours, int mins, const unsigned short*, StackString2<256>& outStr);

#endif
