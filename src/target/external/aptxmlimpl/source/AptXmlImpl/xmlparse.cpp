#include "target/external/aptxmlimpl/source/AptXmlImpl/xmlparse.h"
#include <time.h>

static const int kEpochYear = 1970;
static const int kEpochWeekDay = 4;
static const int kTmBaseYear = 1900;
static const int kDaysPerYear = 365;
static const int kDaysPerLeapYear = 366;
static const int kDaysPerFourYears = 1461;
static const unsigned int kSecondsPerMinute = 60;
static const unsigned int kSecondsPerHour = 3600;
static const unsigned int kSecondsPerDay = 86400;

static const unsigned char _Xml_TopDecode[256] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x20, 0x30, 0x40, 0x50,
    0x60, 0x70, 0x80, 0x90, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xA0, 0xB0, 0xC0, 0xD0, 0xE0, 0xF0, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xA0, 0xB0, 0xC0, 0xD0, 0xE0, 0xF0
};

static const unsigned char _Xml_BtmDecode[256] = {
    0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  0,  0,  0,  0,  0,  0,  0,
    0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0, 0, 0, 0,  0,  0,  10, 11, 12, 13, 14,
    15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 11, 12, 13, 14, 15
};

static void _SecondsToTime(unsigned int uSeconds, struct tm* pTime)
{
    static const int iDaysPerMonth[2][12] = {
        { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 },
        { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 },
    };

    pTime->tm_sec = uSeconds % 60;
    pTime->tm_min = (uSeconds / kSecondsPerMinute) % 60;
    pTime->tm_hour = (uSeconds / kSecondsPerHour) % 24;

    int iDays = uSeconds / kSecondsPerDay;
    pTime->tm_wday = (iDays + kEpochWeekDay) % 7;

    int iYear = kEpochYear + (iDays / kDaysPerFourYears) * 4;
    iDays %= kDaysPerFourYears;
    while (iDays >= ((iYear & 3) ? kDaysPerYear : kDaysPerLeapYear))
    {
        iDays -= (iYear & 3) ? kDaysPerYear : kDaysPerLeapYear;
        iYear++;
    }
    pTime->tm_year = iYear - kTmBaseYear;
    pTime->tm_yday = iDays;

    int iMonth = 0;
    const int* pDaysPerMonth = iDaysPerMonth[(iYear & 3) != 0];
    while (iDays >= *pDaysPerMonth)
    {
        iDays -= *pDaysPerMonth++;
        iMonth++;
    }
    pTime->tm_mon = iMonth;
    pTime->tm_mday = iDays + 1;
    pTime->tm_isdst = 0;
}

static const unsigned char* _XmlContentChar(const unsigned char* pIn, unsigned char* pOut)
{
    unsigned int uNumber;
    *pOut = '~';

    if (*pIn == '#')
    {
        if (pIn[1] == 'x')
        {
            pIn += 2;
            uNumber = 0;
            while (*pIn >= '0')
            {
                uNumber = (uNumber << 4) | _Xml_BtmDecode[*pIn];
                pIn++;
            }
            *pOut = uNumber;
        }
        else
        {
            pIn++;
            uNumber = 0;
            while (*pIn >= '0' && *pIn <= '9')
            {
                uNumber = uNumber * 10 + (*pIn & 0xF);
                pIn++;
            }
            *pOut = uNumber;
        }
    }
    else if (pIn[0] == 'a' && pIn[1] == 'm' && pIn[2] == 'p')
    {
        pIn += 3;
        *pOut = '&';
    }
    else if (pIn[0] == 'a' && pIn[1] == 'p' && pIn[2] == 'o' && pIn[3] == 's')
    {
        pIn += 4;
        *pOut = '\'';
    }
    else if (pIn[0] == 'q' && pIn[1] == 'u' && pIn[2] == 'o' && pIn[3] == 't')
    {
        pIn += 4;
        *pOut = '"';
    }
    else if (pIn[0] == 'l' && pIn[1] == 't')
    {
        pIn += 2;
        *pOut = '<';
    }
    else if (pIn[0] == 'g' && pIn[1] == 't')
    {
        pIn += 2;
        *pOut = '>';
    }

    if (*pIn == ';')
    {
        pIn++;
    }
    return pIn;
}

static const unsigned char* _XmlContentFind(const unsigned char* pXmlData)
{
    if (pXmlData == NULL || *pXmlData != '<')
    {
        return NULL;
    }

    while (*pXmlData != 0 && *pXmlData != '>')
    {
        pXmlData++;
    }
    if (*pXmlData == 0)
    {
        return pXmlData;
    }
    if (pXmlData[-1] == '/')
    {
        return NULL;
    }
    return pXmlData + 1;
}

static const unsigned char* _ParseNumber(const unsigned char* pData, int* pNumber)
{
    *pNumber = 0;
    while (*pData >= '0' && *pData <= '9')
    {
        *pNumber = *pNumber * 10 + (*pData & 0xF);
        pData++;
    }
    return pData;
}

static void _ParseDate(const unsigned char* pData, struct tm* pTime)
{
    pData = _ParseNumber(pData, &pTime->tm_year) + 1;
    pData = _ParseNumber(pData, &pTime->tm_mon) + 1;
    pData = _ParseNumber(pData, &pTime->tm_mday);
    pTime->tm_year -= kTmBaseYear;
    pTime->tm_mon -= 1;
    pTime->tm_hour = 0;
    pTime->tm_min = 0;
    pTime->tm_sec = 0;

    if (*pData == 'T' || *pData == ' ')
    {
        pData = _ParseNumber(pData + 1, &pTime->tm_hour) + 1;
        pData = _ParseNumber(pData, &pTime->tm_min) + 1;
        _ParseNumber(pData, &pTime->tm_sec);
    }
}

static const unsigned char* _XmlAttribFind(const unsigned char* pXmlData, const char* pAttrib)
{
    if (pXmlData == NULL || *pXmlData != '<')
    {
        return NULL;
    }

    while (*pXmlData != 0 && *pXmlData > ' ')
    {
        pXmlData++;
    }

    int iCount = 0;
    while (*pXmlData != 0 && *pXmlData != '>')
    {
        while (*pXmlData != 0 && *pXmlData <= ' ')
        {
            pXmlData++;
        }

        for (iCount = 0; pAttrib[iCount] != 0 && pXmlData[iCount] == (unsigned char)pAttrib[iCount]; iCount++) {}
        if (pAttrib[iCount] == 0 && pXmlData[iCount] == '=')
        {
            break;
        }

        while (*pXmlData != 0 && *pXmlData != '>' && *pXmlData != '=')
        {
            pXmlData++;
        }
        if (*pXmlData == '=')
        {
            pXmlData++;
        }
        if (*pXmlData == '"' || *pXmlData == '\'')
        {
            unsigned char uTerm = *pXmlData++;
            while (*pXmlData != 0 && *pXmlData != uTerm)
            {
                pXmlData++;
            }
            if (*pXmlData == uTerm)
            {
                pXmlData++;
            }
        }
    }

    if (*pXmlData == 0 || *pXmlData == '>')
    {
        return NULL;
    }
    return pXmlData + iCount + 1;
}

static const unsigned char* _XmlAttribFindByIndex(const unsigned char* pXmlData, int iIndex)
{
    int iAttrib;
    unsigned char uTerm;
    const unsigned char* pAttrib = NULL;
    if (pXmlData != NULL && *pXmlData == '<')
    {
        while (*pXmlData != 0 && *pXmlData > ' ')
        {
            pXmlData++;
        }

        for (iAttrib = 0; iAttrib <= iIndex; iAttrib++)
        {
            while (*pXmlData != 0 && *pXmlData <= ' ')
            {
                pXmlData++;
            }

            pAttrib = pXmlData;
            while (*pXmlData != 0 && *pXmlData != '>' && *pXmlData != '=')
            {
                pXmlData++;
            }
            if (*pXmlData != '=')
            {
                pAttrib = NULL;
                break;
            }

            pXmlData++;
            while (*pXmlData != 0 && *pXmlData <= ' ')
            {
                pXmlData++;
            }

            if (*pXmlData == '"' || *pXmlData == '\'')
            {
                uTerm = *pXmlData++;
                while (*pXmlData != 0 && *pXmlData != uTerm)
                {
                    pXmlData++;
                }
                if (*pXmlData == uTerm)
                {
                    pXmlData++;
                }
            }
            else
            {
                while (*pXmlData != 0 && *pXmlData <= ' ')
                {
                    pXmlData++;
                }
            }
        }
    }
    return pAttrib;
}

extern "C" const unsigned char* XmlSkip(const unsigned char* pXmlData)
{
    if (pXmlData == NULL || *pXmlData != '<')
    {
        return NULL;
    }

    int iIndex;
    if (pXmlData[1] == '?')
    {
        pXmlData += 2;
        while (*pXmlData != 0 && *pXmlData != '?' && pXmlData[1] != '>')
        {
            pXmlData++;
        }
        if (*pXmlData != 0)
        {
            pXmlData += 2;
        }
    }
    else if (*pXmlData == '<' && pXmlData[1] == '!')
    {
        pXmlData++;
        iIndex = 1;
        while (*pXmlData != 0 && iIndex > 0)
        {
            if (*pXmlData == '>')
            {
                iIndex--;
            }
            if (*pXmlData == '<')
            {
                iIndex++;
            }
            pXmlData++;
        }
    }
    else
    {
        pXmlData++;
        iIndex = 1;
        while (iIndex > 0 && *pXmlData != 0)
        {
            if (*pXmlData == '<')
            {
                iIndex += (pXmlData[1] != '/') ? 1 : -1;
                pXmlData++;
                while (*pXmlData != 0 && *pXmlData != '>')
                {
                    pXmlData++;
                }
                if (pXmlData[-1] == '/')
                {
                    pXmlData--;
                }
                else if (*pXmlData == '>')
                {
                    pXmlData++;
                }
            }
            else if (*pXmlData == '/' && pXmlData[1] == '>')
            {
                iIndex--;
                pXmlData += 2;
            }
            else
            {
                pXmlData++;
            }
        }
    }

    while (*pXmlData != 0 && *pXmlData <= ' ')
    {
        pXmlData++;
    }
    if (*pXmlData == 0)
    {
        return NULL;
    }
    return pXmlData;
}

extern "C" const unsigned char* XmlFind(const unsigned char* pXmlData, const char* pName)
{
    if (pXmlData == NULL || *pXmlData != '<')
    {
        return NULL;
    }

    while (pXmlData != NULL && (pXmlData[1] == '?' || pXmlData[1] == '!'))
    {
        pXmlData = XmlSkip(pXmlData);
    }

    while (pXmlData != NULL && pXmlData[1] != '/')
    {
        int iCount = 0;
        while (pName[iCount] != 0 && pXmlData[iCount + 1] == (unsigned char)pName[iCount])
        {
            iCount++;
        }

        unsigned char uEnd = pXmlData[iCount + 1];
        if (pName[iCount] == 0 && (uEnd <= ' ' || uEnd == '>' || uEnd == '/'))
        {
            return pXmlData;
        }

        pXmlData = XmlSkip(pXmlData);
    }
    return NULL;
}

extern "C" const unsigned char* XmlNextChild(const unsigned char* pXmlData)
{
    pXmlData++;
    while (*pXmlData != 0 && *pXmlData != '/' && *pXmlData != '<')
    {
        pXmlData++;
    }
    if (*pXmlData == '/')
    {
        return NULL;
    }
    if (*pXmlData == '<' && pXmlData[1] == '/')
    {
        return NULL;
    }
    return pXmlData;
}

extern "C" int XmlGetNodeName(const unsigned char* pXmlData, char* pBuf, int iSizeBuf)
{
    if (*pXmlData != '<')
    {
        return -1;
    }
    pXmlData++;

    int iCount;
    iSizeBuf--;
    for (iCount = 0; pXmlData[iCount] != 0 && pXmlData[iCount] != '>' && pXmlData[iCount] != '/' &&
                     pXmlData[iCount] != ' ' && iCount < iSizeBuf;
         iCount++)
    {
        pBuf[iCount] = pXmlData[iCount];
    }

    pBuf[iCount] = 0;
    return iCount + 1;
}

extern "C" int XmlGetNodeValue(const unsigned char* pXmlData, char* pBuf, int iSizeBuf)
{
    int iCount;
    iSizeBuf--;
    for (iCount = 0; pXmlData[iCount] != 0 && pXmlData[iCount] != '<' && iCount < iSizeBuf; iCount++)
    {
        pBuf[iCount] = pXmlData[iCount];
    }

    pBuf[iCount] = 0;
    return iCount + 1;
}

extern "C" int XmlGetAttribName(const unsigned char* pXmlData, int iIndex, char* pKeyBuf, int iSizeBuf)
{
    pXmlData = _XmlAttribFindByIndex(pXmlData, iIndex);
    if (pXmlData == NULL)
    {
        return -1;
    }

    int iCount;
    iSizeBuf--;
    for (iCount = 0; pXmlData[iCount] != 0 && pXmlData[iCount] != '=' && iCount < iSizeBuf; iCount++)
    {
        pKeyBuf[iCount] = pXmlData[iCount];
    }

    pKeyBuf[iCount] = 0;
    return iCount + 1;
}

extern "C" int XmlGetAttribValue(const unsigned char* pXmlData, int iIndex, char* pValBuf, int iSizeBuf)
{
    pXmlData = _XmlAttribFindByIndex(pXmlData, iIndex);
    if (pXmlData == NULL)
    {
        return -1;
    }

    int iCount;
    for (iCount = 0; pXmlData[iCount] != 0 && pXmlData[iCount] != '='; iCount++) {}
    if (pXmlData[iCount] != '=')
    {
        return -1;
    }

    iCount++;
    while (pXmlData[iCount] == ' ' || pXmlData[iCount] == '\t')
    {
        iCount++;
    }

    unsigned char uTerm;
    if (pXmlData[iCount] == '"' || pXmlData[iCount] == '\'')
    {
        uTerm = pXmlData[iCount++];
    }
    else
    {
        uTerm = 0;
    }

    pXmlData += iCount;
    iSizeBuf--;
    for (iCount = 0; *pXmlData != 0 && *pXmlData != uTerm && *pXmlData != '>' && iCount < iSizeBuf; iCount++)
    {
        if (*pXmlData == '&')
        {
            pXmlData = _XmlContentChar(pXmlData + 1, (unsigned char*)pValBuf++);
        }
        else
        {
            *pValBuf++ = *pXmlData++;
        }
    }

    *pValBuf = 0;
    return iCount + 1;
}

extern "C" int XmlContentGetString(const unsigned char* pXmlData,
                                   unsigned char* pBuffer,
                                   int iLength,
                                   const unsigned char* pDefault)
{
    if (pBuffer == NULL || iLength < 1)
    {
        return -1;
    }

    int iLen;
    const unsigned char* strData = _XmlContentFind(pXmlData);
    if (strData != NULL)
    {
        while (*strData != 0 && *strData <= ' ')
        {
            strData++;
        }

        for (iLen = 1; iLen < iLength && *strData != 0 && *strData != '<'; iLen++)
        {
            if (*strData == '&')
            {
                strData = _XmlContentChar(strData + 1, pBuffer++);
            }
            else
            {
                *pBuffer++ = *strData++;
            }
        }

        while (iLen > 1 && pBuffer[-1] <= ' ')
        {
            iLen--;
            pBuffer--;
        }
        *pBuffer = 0;
    }
    else if (pDefault != NULL)
    {
        for (iLen = 1; iLen < iLength && *pDefault != 0; iLen++)
        {
            *pBuffer++ = *pDefault++;
        }
        *pBuffer = 0;
    }
    else
    {
        iLen = 0;
    }

    return iLen - 1;
}

extern "C" int XmlAttribGetString(const unsigned char* pXmlData,
                                  const char* pAttrib,
                                  char* pBuffer,
                                  int iLength,
                                  const char* pDefault)
{
    const unsigned char* pValue = _XmlAttribFind(pXmlData, pAttrib);
    int iCount;
    iLength--;
    if (pValue == NULL)
    {
        if (pDefault == NULL)
        {
            return -1;
        }
        for (iCount = 0; pDefault[iCount] != 0 && iCount < iLength; iCount++)
        {
            pBuffer[iCount] = pDefault[iCount];
        }
    }
    else
    {
        unsigned char uTerm = *pValue++;
        for (iCount = 0; pValue[iCount] != 0 && pValue[iCount] != uTerm && iCount < iLength; iCount++)
        {
            pBuffer[iCount] = pValue[iCount];
        }
    }

    pBuffer[iCount] = 0;
    return iCount + 1;
}

extern "C" int XmlContentGetBinary(const unsigned char* pXmlData, unsigned char* pBuffer, int iLength)
{
    const unsigned char* pData = _XmlContentFind(pXmlData);
    if (pData == NULL)
    {
        return -1;
    }

    int iCount;
    for (iCount = 0; pData[0] != 0 && pData[0] != '<' && iCount < iLength; iCount++)
    {
        pBuffer[iCount] = _Xml_TopDecode[pData[0]] | _Xml_BtmDecode[pData[1]];
        pData += 2;
    }
    return iCount;
}

extern "C" void XmlContentGetDate(const unsigned char* pXmlData, struct tm* pTime, unsigned int uDefault)
{
    const unsigned char* pData = _XmlContentFind(pXmlData);
    if (pData != NULL)
    {
        _ParseDate(pData, pTime);
    }
    else
    {
        _SecondsToTime(uDefault, pTime);
    }
}
