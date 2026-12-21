#include "common/base/core/e_file.h"
#include "common/engine/resource/export_directory.h"
#include "common/engine/resource/e_rquickdata.h"
#include "common/engine/manager/e_quickdataman.h"
#include "common/engine/resource/qd_image.h"
#include <string.h>

ERQuickdata::ERQuickdata()
{
    m_pImage = NULL;
    m_uImageSize = 0;
}

inline void ERQuickdata::operator delete(void* p) { _quickdataman.Free(p); }
ERQuickdata::~ERQuickdata() { reset(); }

void ERQuickdata::reset()
{
    if (m_pImage)
    {
        UnlockImage();
    }
    _quickdataman.Free(m_pImage);
    m_pImage = NULL;
    m_uImageSize = 0;
}

void ERQuickdata::UnlockImage() {}

void ERQuickdata::Reload(EFile* pFile)
{ ReloadXImage(pFile, m_pImage, m_uImageSize, _quickdataman.GetCurrentLanguage()); }

void ERQuickdata::Load(EFile* pFile, int iLanguage)
{
    _quickdataman.Free(m_pImage);
    m_pImage = NULL;
    m_uImageSize = 0;
    m_pImage = (QD_IMAGE*)ReloadXImage(pFile, NULL, m_uImageSize, iLanguage);
    if (m_pImage)
    {
        SetResSize(m_uImageSize);
    }
}

#pragma auto_inline off
int ERQuickdata::getTableIndex(int iMinIndex, int iMaxIndex, const char* pName)
{
    if (pName)
    {
        if (iMaxIndex - iMinIndex < 0)
            return -1;
        if (iMaxIndex - iMinIndex == 0)
        {
            if (strcmp(pName, m_pImage->table[iMinIndex].pName) == 0)
                return iMinIndex;
            return -1;
        }
        int iMiddle = iMinIndex + (iMaxIndex - iMinIndex) / 2;
        int iCmp = strcmp(pName, m_pImage->table[iMiddle].pName);
        if (iCmp == 0)
            return iMiddle;
        if (iCmp > 0)
            return getTableIndex(iMiddle + 1, iMaxIndex, pName);
        return getTableIndex(iMinIndex, iMiddle - 1, pName);
    }
    return -1;
}
#pragma auto_inline reset

void* ERQuickdata::getTable(const char* pName)
{
    void* result = NULL;
    if (pName)
    {
        int i = getTableIndex(0, m_pImage->uNumTables - 1, pName);
        if (i >= 0)
            result = &m_pImage->table[i];
    }
    return result;
}

int ERQuickdata::getRowIndex(int iMinIndex, int iMaxIndex, const char* pName, const char* const* ppRowNames)
{
    if (pName && ppRowNames)
    {
        if (iMaxIndex - iMinIndex < 0)
            return -1;
        if (iMaxIndex - iMinIndex == 0)
        {
            if (strcmp(pName, ppRowNames[iMinIndex]) == 0)
                return iMinIndex;
            return -1;
        }
        int iMiddle = iMinIndex + (iMaxIndex - iMinIndex) / 2;
        int iCmp = strcmp(pName, ppRowNames[iMiddle]);
        if (iCmp == 0)
            return iMiddle;
        if (iCmp > 0)
            return getRowIndex(iMiddle + 1, iMaxIndex, pName, ppRowNames);
        return getRowIndex(iMinIndex, iMiddle - 1, pName, ppRowNames);
    }
    return -1;
}

void* ERQuickdata::getRow(const void* _pTable, const char* pName)
{
    void* result = NULL;
    if (_pTable && pName)
    {
        const ERQTable<void>* const pTable = (const ERQTable<void>*)_pTable;
        const char* const* const ppRowNames = pTable->ppRowNames;
        if (ppRowNames)
        {
            int rowSize = pTable->uRowSize ? pTable->uRowSize : 1;
            int i = getRowIndex(0, pTable->uNumRows - 1, pName, ppRowNames);
            if (i >= 0)
                result = (char*)pTable->pData + i * rowSize;
        }
    }
    return result;
}

inline unsigned int ERQuickdata::getRowSize(int i)
{ return m_pImage->table[i].uRowSize ? m_pImage->table[i].uRowSize : 1; }

inline unsigned int ERQuickdata::getTableSize(int i)
{
    int rowSize = getRowSize(i);
    return rowSize * m_pImage->table[i].uNumRows;
}

inline unsigned int ERQuickdata::getTableStart(int i)
{
    unsigned int uStart = (unsigned int)m_pImage->table[i].pData;
    if (uStart == 0)
    {
        while (i-- > 0)
        {
            uStart = (unsigned int)m_pImage->table[i].pData;
            if (uStart != 0)
            {
                uStart += getTableSize(i);
                break;
            }
        }
    }
    return uStart;
}

int ERQuickdata::findTableIndex(int iMinIndex, int iMaxIndex, const void* pData)
{
    int iCmp = iMaxIndex - iMinIndex;

    if (iCmp < 0)
    {
        return -1;
    }
    if (iCmp == 0)
    {
        if (m_pImage->table[iMinIndex].pData)
        {
            if (pData < m_pImage->table[iMinIndex].pData)
            {
                return -1;
            }
            if ((unsigned int)pData < (unsigned int)m_pImage->table[iMinIndex].pData + getTableSize(iMinIndex))
            {
                return iMinIndex;
            }
        }
        return -1;
    }
    int iMiddle = iMinIndex + iCmp / 2;
    unsigned int uStart = getTableStart(iMiddle);
    if ((unsigned int)pData < uStart)
    {
        return findTableIndex(iMinIndex, iMiddle - 1, pData);
    }
    if ((unsigned int)pData < uStart + getTableSize(iMiddle))
    {
        return iMiddle;
    }
    return findTableIndex(iMiddle + 1, iMaxIndex, pData);
}

void* ERQuickdata::findRow(const void* pData, unsigned int* pIndex)
{
    int i = findTableIndex(0, m_pImage->uNumTables - 1, pData);
    void* result = NULL;

    if (i >= 0)
    {
        const unsigned int uRowSize = getRowSize(i);
        unsigned int diff = (unsigned int)pData - (unsigned int)m_pImage->table[i].pData;
        unsigned int uRowIndex = diff / uRowSize;
        if (diff - uRowIndex * uRowSize == 0)
        {
            result = &m_pImage->table[i];
            *pIndex = uRowIndex;
        }
    }
    return result;
}

class U32Reader
{
public:
    unsigned int Read()
    {
        unsigned int value = 0;
        if (m_uBufferIndex >= m_uBufferEntries)
        {
            unsigned int n = m_uFileEntries < 16 ? m_uFileEntries : 16;
            if (n)
            {
                unsigned int uRead = m_pFile->Read(m_uBuffer, n << 2) >> 2;
                m_uBufferIndex = 0;
                m_uBufferEntries = uRead;
                m_uFileEntries -= uRead;
            }
        }
        if (m_uBufferIndex < m_uBufferEntries)
        {
            value = m_uBuffer[m_uBufferIndex++];
        }
        else
        {
            m_bEOFReached = true;
        }
        return value;
    }

    unsigned int m_uBuffer[16];
    unsigned int m_uBufferIndex;
    unsigned int m_uBufferEntries;
    unsigned int m_uFileEntries;
    EFile* m_pFile;
    bool m_bEOFReached;
};

static bool applyFixups(void* pImage,
                        unsigned int uDiff,
                        EFile* pFile,
                        unsigned int uBaseOffs,
                        const EXPORT_DIRECTORY& directory)
{
    bool result = false;
    U32Reader reader;
    memset(&reader, 0, sizeof(reader));
    if (pFile->Seek(uBaseOffs + directory.uOffsFixup, EFile::ST_SET) == uBaseOffs + directory.uOffsFixup)
    {
        reader.m_pFile = pFile;
        reader.m_uFileEntries = directory.uFixupSize >> 2;
        unsigned int offs = reader.Read();
        while (!reader.m_bEOFReached)
        {
            unsigned int* pPtr = (unsigned int*)((char*)pImage + offs);
            switch (offs & 3)
            {
                case 0:
                    *pPtr += uDiff;
                    break;
                case 1:
                {
                    unsigned int counter = offs >> 2;
                    pPtr = (unsigned int*)((char*)pImage + reader.Read()) + counter;
                    while (pPtr--, counter--)
                    {
                        *pPtr += uDiff;
                    }
                    break;
                }
                case 2:
                    pPtr = (unsigned int*)((unsigned long)pPtr & ~3);
                    pPtr[1] += uDiff;
                    pPtr[0] += uDiff;
                    break;
                case 3:
                    pPtr = (unsigned int*)((unsigned long)pPtr & ~3);
                    pPtr[2] += uDiff;
                    pPtr[1] += uDiff;
                    pPtr[0] += uDiff;
                    break;
            }
            offs = reader.Read();
        }
        result = true;
    }
    return result;
}

void* ReloadXImage(EFile* pFile, void* pOrig, unsigned int& uOrigSize, int iExtraImage)
{
    void* result = NULL;
    EXPORT_DIRECTORY dir;
    EXPORT_DIRECTORY edir;
    unsigned int uAllocSize;
    int iExtraImagesInFile;
    unsigned int uBaseOffs = pFile->Tell();
    unsigned int uExImageSize = 0;
    if (pFile->Read(&dir, sizeof(dir)) == sizeof(dir))
    {
        if (dir.uDirSize == sizeof(dir))
        {
            edir.uOffsImage = 0;
            edir.uImageSize = 0;
            iExtraImagesInFile = (dir.uOffsImage - sizeof(dir)) / sizeof(dir);
            if (iExtraImage >= iExtraImagesInFile)
            {
                iExtraImage = iExtraImagesInFile ? 0 : -1;
            }
            uAllocSize = dir.uImageSize;
            if (iExtraImage >= 0)
            {
                int i = 0;
                do
                {
                    EXPORT_DIRECTORY xdir;
                    if (pFile->Read(&xdir, sizeof(xdir)) != sizeof(xdir))
                    {
                        goto done;
                    }
                    if (xdir.uDirSize != sizeof(xdir))
                    {
                        goto done;
                    }
                    uExImageSize = uExImageSize > xdir.uImageSize ? uExImageSize : xdir.uImageSize;
                    if (i == iExtraImage)
                    {
                        edir = xdir;
                    }
                    i++;
                } while (i < iExtraImagesInFile);
                uAllocSize = ((uAllocSize + 3) & ~3) + uExImageSize;
            }
            else
            {
                edir.uOffsImage = 0;
                edir.uImageSize = 0;
            }
            if (pFile->Seek(uBaseOffs + dir.uOffsImage, EFile::ST_SET) == uBaseOffs + dir.uOffsImage)
            {
                if (pOrig && uOrigSize)
                {
                    if (uAllocSize != uOrigSize)
                    {
                        goto done;
                    }
                    result = pOrig;
                }
                else
                {
                    result = _quickdataman.Alloc(uAllocSize, 8);
                }
                if (result)
                {
                    uOrigSize = uAllocSize;
                    if (pFile->Read(result, dir.uImageSize) != dir.uImageSize)
                    {
                        _quickdataman.Free(result);
                        result = NULL;
                    }
                    else
                    {
                        unsigned int uDiff = (unsigned int)result - dir.uDefLoadAddr;
                        if (uDiff && !applyFixups(result, uDiff, pFile, uBaseOffs, dir))
                        {
                            _quickdataman.Free(result);
                            result = NULL;
                        }
                        else if (iExtraImage >= 0)
                        {
                            if (pFile->Seek(uBaseOffs + edir.uOffsImage, EFile::ST_SET) != uBaseOffs + edir.uOffsImage)
                            {
                                _quickdataman.Free(result);
                                result = NULL;
                            }
                            else
                            {
                                if (pFile->Read((char*)result + (uAllocSize - uExImageSize), edir.uImageSize) !=
                                    edir.uImageSize)
                                {
                                    _quickdataman.Free(result);
                                    result = NULL;
                                }
                                else
                                {
                                    unsigned int uDiff = (unsigned int)result - dir.uDefLoadAddr;
                                    if (uDiff && !applyFixups((char*)result + (uAllocSize - uExImageSize), uDiff, pFile,
                                                              uBaseOffs, edir))
                                    {
                                        _quickdataman.Free(result);
                                        result = NULL;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
done:
    return result;
}
