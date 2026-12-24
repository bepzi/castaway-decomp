#ifndef COMMON_ENGINE_UTILITY_CONFIGREADER_H
#define COMMON_ENGINE_UTILITY_CONFIGREADER_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>

class ConfigReader
{
public:
    static const int INVALID_INDEX = -1;
    static const int MAX_LINE_LEN = 0x400;

public:
    struct Item;
    struct Section;
    struct Item
    {
        char* m_szItemName;
        char* m_szItemValue;
    };
    struct Section
    {
        char* szSectionName;
        eastl::vector<ConfigReader::Item, eastl::allocator> m_lItemList;
    };

    int GetNumSections() { return m_lSectionList.size(); }
    char* GetSectionName(int nSectionIndex)
    {
        if (nSectionIndex >= 0 && nSectionIndex < (int)m_lSectionList.size())
        {
            return m_lSectionList[nSectionIndex]->szSectionName;
        }
        return NULL;
    }
    bool GetStringValue(int nSectionIndex, const char* szItemName, const char*& szValue)
    { return GetStringValue(nSectionIndex, GetItemIndex(nSectionIndex, szItemName), szValue); }
    bool GetStringValue(int nSectionIndex, int nItemIndex, const char*& szValue)
    {
        szValue = GetValue(nSectionIndex, nItemIndex);
        return szValue != NULL;
    }
    bool GetBoolValue(int nSectionIndex, const char* szItemName, bool& bValue)
    { return GetBoolValue(nSectionIndex, GetItemIndex(nSectionIndex, szItemName), bValue); }
    bool GetFloatValue(int nSectionIndex, const char* szItemName, float& fValue)
    { return GetFloatValue(nSectionIndex, GetItemIndex(nSectionIndex, szItemName), fValue); }
    bool GetIntValue(int nSectionIndex, const char* szItemName, int& nValue)
    { return GetIntValue(nSectionIndex, GetItemIndex(nSectionIndex, szItemName), nValue); }
    ConfigReader();
    ~ConfigReader();
    bool Init(const char* szFilename, unsigned int nDevice);
    void AdvancePastWhiteSpace(char*& pCurPos);
    void AdvanceToNextLine(char*& pCurPos);
    bool AddSection(char*& pCurPos);
    void AddItem(char*& pCurPos, int nSectionIndex);
    Section* FindSection(const char* szSectionName);
    int GetItemIndex(int nSectionIndex, const char* szItemName);
    char* GetItemName(int nSectionIndex, int nItemIndex);
    char* GetValue(int nSectionIndex, int nItemIndex);
    bool GetBoolValue(int nSectionIndex, int nItemIndex, bool& bValue);
    bool GetFloatValue(int nSectionIndex, int nItemIndex, float& fValue);
    bool GetIntValue(int nSectionIndex, int nItemIndex, int& nValue);

private:
    eastl::vector<ConfigReader::Section*, eastl::allocator> m_lSectionList;
    char* m_szRawData;
    size_t m_nRawDataLen;
    char* m_szNextDataLocation;
};

#endif
