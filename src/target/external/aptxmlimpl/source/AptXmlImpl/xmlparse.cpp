#include "target/external/aptxmlimpl/source/AptXmlImpl/xmlparse.h"

static const unsigned char _Xml_BtmDecode[256] = {
    0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  0,  0,  0,  0,  0,  0,  0,
    0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0, 0, 0, 0,  0,  0,  10, 11, 12, 13, 14,
    15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 11, 12, 13, 14, 15
};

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
