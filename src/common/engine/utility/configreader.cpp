#include "common/engine/utility/configreader.h"
#include <EASTL/vector.h>
#include "common/base/core/allocpoolmanager.h"
#include "common/base/core/e_filesystem.h"
#include "common/base/core/e_platformfilesystem.h"
#include "common/base/e_standard_heap.h"
#include "common/base/stdio/ea_printf.h"
#include <string.h>
#include <stdlib.h>
#if defined(EA_PLATFORM_PS2)
#include <eekernel.h>
#endif

static inline bool IsWhiteSpace(char c) { return c == ' ' || c == '\t'; }

ConfigReader::ConfigReader()
{
    m_szRawData = NULL;
    m_nRawDataLen = 0;
    m_szNextDataLocation = NULL;
}

ConfigReader::~ConfigReader()
{
    for (Section** iter = m_lSectionList.begin(); iter != m_lSectionList.end(); ++iter)
    {
        Section* pSection = *iter;
        delete pSection;
    }

    if (m_szRawData)
    {
        MainHeap()->Free(m_szRawData);
        m_szRawData = NULL;
    }
}

bool ConfigReader::Init(const char* szFilename, unsigned int nDevice)
{
    EFile* pFile = NULL;
#if defined(EA_PLATFORM_PS2)
    FlushCache(WRITEBACK_DCACHE);
#endif

    if (!_eorFileSys.Create(pFile, szFilename, "r", (EFile::DeviceType)nDevice, EFile::AM_UNSPECIFIED, 0))
    {
        return false;
    }

    size_t nLen = pFile->GetLength();
    char* pszBuffer = (char*)MainHeap()->MallocWrapper(nLen + 1, 0);
    if (!pszBuffer)
    {
        _eorFileSys.Destroy(pFile);
        return false;
    }

    size_t nNumRead = pFile->Read(pszBuffer, nLen);
    pszBuffer[nLen] = 0;
    _eorFileSys.Destroy(pFile);

    if (nNumRead != nLen)
    {
        MainHeap()->Free(pszBuffer);
        return false;
    }

    m_nRawDataLen = nLen;
    m_szRawData = (char*)MainHeap()->MallocWrapper(m_nRawDataLen, 0);
    if (!m_szRawData)
    {
        MainHeap()->Free(pszBuffer);
        return false;
    }

    m_szNextDataLocation = m_szRawData;
    int nCurrentSectionIndex = INVALID_INDEX;
    char* pCurPos = pszBuffer;
    while (*pCurPos)
    {
        AdvancePastWhiteSpace(pCurPos);
        if (!*pCurPos)
        {
            break;
        }

        switch (*pCurPos)
        {
            case '[':
                if (AddSection(pCurPos))
                {
                    nCurrentSectionIndex++;
                }
                break;

            case ';':
            case '\r':
            case '\n':
                AdvanceToNextLine(pCurPos);
                break;

            default:
                if (nCurrentSectionIndex == INVALID_INDEX)
                {
                    Section* pSection = new Section;
                    if (pSection)
                    {
                        pSection->szSectionName = NULL;
                        m_lSectionList.push_back(pSection);
                        nCurrentSectionIndex = 0;
                    }
                }

                AddItem(pCurPos, nCurrentSectionIndex);
                break;
        }
    }

    MainHeap()->Free(pszBuffer);
    return true;
}

void ConfigReader::AdvancePastWhiteSpace(char*& pCurPos)
{
    while (IsWhiteSpace(*pCurPos) && *pCurPos != 0)
    {
        pCurPos++;
    }
}

void ConfigReader::AdvanceToNextLine(char*& pCurPos)
{
    while (*pCurPos != '\r' && *pCurPos != '\n' && *pCurPos != 0)
    {
        pCurPos++;
    }
    if (*pCurPos == '\r')
    {
        pCurPos++;
    }
    if (*pCurPos == '\n')
    {
        pCurPos++;
    }
}

bool ConfigReader::AddSection(char*& pCurPos)
{
    char* pStartPos = ++pCurPos;
    while (*pCurPos != ']' && *pCurPos != '\r' && *pCurPos != '\n' && *pCurPos != 0)
    {
        pCurPos++;
    }

    char* szSectionName = NULL;
    if (*pCurPos == ']')
    {
        size_t nLen = pCurPos - pStartPos;
        memcpy(m_szNextDataLocation, pStartPos, nLen);
        szSectionName = m_szNextDataLocation;
        m_szNextDataLocation += nLen;
        *m_szNextDataLocation = 0;
        m_szNextDataLocation++;
    }

    if (!szSectionName || *pCurPos != ']')
    {
        return false;
    }

    AdvanceToNextLine(pCurPos);

    Section* pSection = new Section;
    if (pSection)
    {
        pSection->szSectionName = szSectionName;
        m_lSectionList.push_back(pSection);
        return true;
    }

    return false;
}

void ConfigReader::AddItem(char*& pCurPos, int nSectionIndex)
{
    char* pStartPos;
    bool quotedIdentifier;
    char* pQuotedIdentifierEnd = NULL;
    pStartPos = pCurPos;
    quotedIdentifier = *pStartPos == '"';
    if (quotedIdentifier)
    {
        pStartPos++;
        pCurPos++;
        while (*pCurPos != 0 && *pCurPos != '"')
        {
            pCurPos++;
        }

        pQuotedIdentifierEnd = pCurPos;
    }

    // POTENTIAL RETAIL BUG: runs past the terminator
    while (!IsWhiteSpace(*pCurPos) && *pCurPos != '=')
    {
        pCurPos++;
    }

    Item item;
    item.m_szItemName = NULL;
    item.m_szItemValue = NULL;
    if (*pCurPos != 0)
    {
        size_t nLen;
        if (quotedIdentifier)
        {
            nLen = pQuotedIdentifierEnd - pStartPos;
        }
        else
        {
            nLen = pCurPos - pStartPos;
        }

        memcpy(m_szNextDataLocation, pStartPos, nLen);
        item.m_szItemName = m_szNextDataLocation;
        m_szNextDataLocation += nLen;
        *m_szNextDataLocation = 0;
        m_szNextDataLocation++;
    }

    AdvancePastWhiteSpace(pCurPos);
    if (*pCurPos == '=')
    {
        pCurPos++;
    }
    AdvancePastWhiteSpace(pCurPos);

    bool bHasQuotes = false;
    if (*pCurPos == '"')
    {
        bHasQuotes = true;
        pCurPos++;
    }

    pStartPos = pCurPos;
    while (*pCurPos != '\r' && *pCurPos != '\n' && *pCurPos != 0)
    {
        pCurPos++;
    }

    size_t nLen = pCurPos - pStartPos;
    while (nLen != 0 && IsWhiteSpace(pStartPos[nLen - 1]))
    {
        nLen--;
    }
    if (bHasQuotes && nLen != 0 && *(pStartPos + nLen - 1) == '"')
    {
        nLen--;
    }

    if (nLen != 0)
    {
        memcpy(m_szNextDataLocation, pStartPos, nLen);
        item.m_szItemValue = m_szNextDataLocation;
        m_szNextDataLocation += nLen;
        *m_szNextDataLocation = 0;
        m_szNextDataLocation++;
    }

    if (item.m_szItemName && GetItemIndex(nSectionIndex, item.m_szItemName) == INVALID_INDEX)
    {
        m_lSectionList[nSectionIndex]->m_lItemList.push_back(item);
    }

    AdvanceToNextLine(pCurPos);
}

ConfigReader::Section* ConfigReader::FindSection(const char* szSectionName)
{
    for (Section** iter = m_lSectionList.begin(); iter != m_lSectionList.end(); ++iter)
    {
        Section* pSection = *iter;
        if (strnicmp(pSection->szSectionName, szSectionName, MAX_LINE_LEN) == 0)
        {
            return pSection;
        }
    }

    return NULL;
}

int ConfigReader::GetItemIndex(int nSectionIndex, const char* szItemName)
{
    if (szItemName && *szItemName && nSectionIndex >= 0 && nSectionIndex < (int)m_lSectionList.size())
    {
        int nItemIndex = 0;
        Item item;
        for (Item* iter = m_lSectionList[nSectionIndex]->m_lItemList.begin();
             iter != m_lSectionList[nSectionIndex]->m_lItemList.end(); ++iter, ++nItemIndex)
        {
            item = *iter;
            if (strnicmp(item.m_szItemName, szItemName, MAX_LINE_LEN) == 0)
            {
                return nItemIndex;
            }
        }
    }

    return INVALID_INDEX;
}

char* ConfigReader::GetItemName(int nSectionIndex, int nItemIndex)
{
    if (nSectionIndex >= 0 && nSectionIndex < (int)m_lSectionList.size() && nItemIndex >= 0 &&
        nItemIndex < (int)m_lSectionList[nSectionIndex]->m_lItemList.size())
    {
        return m_lSectionList[nSectionIndex]->m_lItemList[nItemIndex].m_szItemName;
    }

    return NULL;
}

char* ConfigReader::GetValue(int nSectionIndex, int nItemIndex)
{
    if (nSectionIndex >= 0 && nSectionIndex < (int)m_lSectionList.size() && nItemIndex >= 0 &&
        nItemIndex < (int)m_lSectionList[nSectionIndex]->m_lItemList.size())
    {
        return m_lSectionList[nSectionIndex]->m_lItemList[nItemIndex].m_szItemValue;
    }

    return NULL;
}

bool ConfigReader::GetBoolValue(int nSectionIndex, int nItemIndex, bool& bValue)
{
    char* szValue = GetValue(nSectionIndex, nItemIndex);
    if (!szValue)
    {
        return false;
    }

    if (strncmp(szValue, "1", MAX_LINE_LEN) == 0 || strnicmp(szValue, "true", MAX_LINE_LEN) == 0)
    {
        bValue = true;
        return true;
    }
    if (strncmp(szValue, "0", MAX_LINE_LEN) == 0 || strnicmp(szValue, "false", MAX_LINE_LEN) == 0)
    {
        bValue = false;
        return true;
    }

    return false;
}

bool ConfigReader::GetFloatValue(int nSectionIndex, int nItemIndex, float& fValue)
{
    char* szValue = GetValue(nSectionIndex, nItemIndex);
    if (!szValue)
    {
        return false;
    }

#if defined(EA_PLATFORM_PS2)
    fValue = AtoF(szValue);
    return true;
#else
    char* szStopScanChar = NULL;
    fValue = (float)strtod(szValue, &szStopScanChar);
    return !szStopScanChar || !*szStopScanChar;
#endif
}

bool ConfigReader::GetIntValue(int nSectionIndex, int nItemIndex, int& nValue)
{
    char* szValue = GetValue(nSectionIndex, nItemIndex);
    if (!szValue)
    {
        return false;
    }

    char* szStopScanChar = NULL;
    nValue = strtol(szValue, &szStopScanChar, 0);
    return !szStopScanChar || !*szStopScanChar;
}
