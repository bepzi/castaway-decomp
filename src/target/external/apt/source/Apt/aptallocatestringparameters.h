#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTALLOCATESTRINGPARAMETERS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTALLOCATESTRINGPARAMETERS_H

#include "target/external/apt/source/Apt/_Apt_enums.h"

struct AptAllocateStringParameters
{
    const char* szFontName;
    float x0;
    float y0;
    float x1;
    float y1;
    AptStringAlignment eAlignment;
    AptStringAlignment eBoxAlignment;
    int nMaxScroll;
    float fStrLen;
    int bMultiline;
    int bWordWrap;
    unsigned int nColour;
    unsigned int nBackColor;
    unsigned int nBorderColor;
    int bBackground;
    int bBorder;
    float fTextWidth;
    float fTextHeight;
    float fFontHeight;
    int nLineOffset;
    int* pnNumLines;
    const char* szString;
    unsigned int eFlags;
    void* pCurrString;
    unsigned int nFontStyle;
    int nIndent;
    int nLeftMargin;
    int nRightMargin;
};

#endif
