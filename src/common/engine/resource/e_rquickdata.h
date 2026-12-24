#ifndef COMMON_ENGINE_RESOURCE_E_RQUICKDATA_H
#define COMMON_ENGINE_RESOURCE_E_RQUICKDATA_H

#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_quickdataman.h"

class EFile;
struct QD_IMAGE;

#include "common/engine/resource/qd_image.h"

class ERQuickdata : public EResource
{
public:
    virtual ~ERQuickdata();
    void* operator new(size_t size) { return _quickdataman.Alloc(size, 8); }
    void operator delete(void* p) { _quickdataman.Free(p); }
    ERQuickdata();
    void reset();
    void UnlockImage();
    void Reload(EFile* pFile);
    void Load(EFile* pFile, int iLanguage);
    int getTableIndex(int iMinIndex, int iMaxIndex, const char* pName);
    void* getTable(const char* pName);
    static int getRowIndex(int iMinIndex, int iMaxIndex, const char* pName, const char* const* ppRowNames);
    void* getRow(const void* _pTable, const char* pName);
    int findTableIndex(int iMinIndex, int iMaxIndex, const void* pData);
    unsigned int getRowSize(int i);
    unsigned int getTableEnd(int i, unsigned int uStart);
    unsigned int getTableStart(int i);
    void* findRow(const void* pData, unsigned int* pIndex);
    int getRevision() const;
    template <class T>
    bool FindRow(const T* pRow, const char** ppName, unsigned int* pIndex)
    { return FindRow(pRow, (const ERQTable<T>**)0, ppName, pIndex); }
    template <class T>
    bool GetTable(const char* pName, const ERQTable<T>** ppTable)
    {
        const ERQTable<T>* pTable = (const ERQTable<T>*)getTable(pName);
        if (pTable)
        {
            if (ppTable)
            {
                *ppTable = pTable;
            }
            return true;
        }

        if (ppTable)
        {
            *ppTable = 0;
        }
        return false;
    }
    template <class T>
    bool GetRow(const ERQTable<T>* pTable, const char* pName, const T** ppData)
    {
        const T* pData = (const T*)getRow(pTable, pName);
        if (ppData)
        {
            *ppData = pData;
        }
        return pData != 0;
    }
    template <class T>
    bool FindRow(const T* pRow, const ERQTable<T>** ppTable, const char** ppRowName, unsigned int* pIndex)
    {
        unsigned int index;
        const ERQTable<T>* pTable = (const ERQTable<T>*)findRow(pRow, &index);
        if (pTable)
        {
            if (ppTable)
            {
                *ppTable = pTable;
            }
            if (ppRowName)
            {
                if (pTable->ppRowNames)
                {
                    *ppRowName = pTable->ppRowNames[index];
                }
                else
                {
                    *ppRowName = NULL;
                }
            }
            if (pIndex)
            {
                *pIndex = index;
            }
            return true;
        }

        if (ppTable)
        {
            *ppTable = 0;
        }
        if (ppRowName)
        {
            *ppRowName = NULL;
        }
        if (pIndex)
        {
            *pIndex = -1;
        }
        return false;
    }
    template <class T>
    const char* GetRowName(const T* pRow)
    {
        const char* result;
        FindRow(pRow, (const ERQTable<T>**)0, &result, (unsigned int*)NULL);
        return result;
    }

    void* GetImage() const { return m_pImage; }

protected:
    QD_IMAGE* m_pImage;
    unsigned int m_uImageSize;
};

void* ReloadXImage(EFile* pFile, void* pOrig, unsigned int& uOrigSize, int iExtraImage);

#endif
