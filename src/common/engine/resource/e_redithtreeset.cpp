#include "common/engine/resource/e_redithtreeset.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/manager/e_edithtreesetman.h"
#include "common/base/core/e_typeinfo.h"
#include "common/base/core/e_dataheader.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_file.h"
#include "common/base/e_standard_heap.h"
#include "common/engine/resource/iffmap.h"
#include <string.h>
#include <stdlib.h>
#include <extras.h>

struct TreeSetHeader
{
    int version;
    int empty[3];
    int size;
};

class ChunkHeader
{
public:
    static const int headerSize = 76;

public:
    ChunkHeader(unsigned char* p)
    {
        type[0] = p[0];
        type[1] = p[1];
        type[2] = p[2];
        type[3] = p[3];
        size = (p[4] << 24) | (p[5] << 16) | (p[6] << 8) | p[7];
        id = (p[8] << 8) | p[9];
        name = (char*)(p + 12);
        data = p + headerSize;
    }

    char type[4];
    unsigned int size;
    unsigned short id;
    char* name;
    void* data;
};

E_IMPLEMENT_TYPE(EREdithTreeSet, 0);

int IffMapCompare(const void* a, const void* b)
{
    if (((const IffMap*)a)->id < ((const IffMap*)b)->id)
    {
        return -1;
    }
    return ((const IffMap*)a)->id > ((const IffMap*)b)->id;
}

EREdithTreeSet::EREdithTreeSet()
{
    m_pData = NULL;
    m_trees = NULL;
}

EREdithTreeSet::~EREdithTreeSet() { Deallocate(); }

void EREdithTreeSet::Deallocate()
{
    _edithtreesetman.Free(m_pData);
    m_pData = NULL;
    if (m_trees)
    {
        _edithtreesetman.Free(m_trees);
        m_trees = NULL;
    }
}

void EREdithTreeSet::Write(EStream&) { EA_DEBUG_BREAK(); }

void EREdithTreeSet::Read(EStream&) { EA_DEBUG_BREAK(); }

static const int kTreeSetVersion = 3;

void EREdithTreeSet::Load(EFile* pFile, unsigned int)
{
    Deallocate();
    EDataHeader resourceHeader;
    if (resourceHeader.Read(*pFile, 'EDTH', kTreeSetVersion, kTreeSetVersion))
    {
        E_ASSERT(resourceHeader.GetName());
        SetResSize(resourceHeader.m_nSize);
        m_pData = _edithtreesetman.Alloc(resourceHeader.m_nSize, 8);
        pFile->Read(m_pData, resourceHeader.m_nSize);
    }
    else
    {
        TreeSetHeader header;
        pFile->Read(&header, sizeof(header));
        if (header.version != ' FFI')
        {
            unsigned char* buffer = (unsigned char*)MainHeap()->MallocWrapper(header.size, 0);
            pFile->Read(buffer, header.size);

            char* ptr = (char*)buffer;
            int nameLen = strlen(ptr) + 1;
            int size = header.size - nameLen;
            ptr += nameLen;
            SetResSize(size);
            m_pData = _edithtreesetman.Alloc(size, 8);
            memcpy(m_pData, ptr, size);
            resourceHeader.m_nSize = size;
            MainHeap()->Free(buffer);
        }
    }

    unsigned char* nextByte = (unsigned char*)m_pData;
    int bytesLeft = resourceHeader.m_nSize;
    m_numTrees = 0;
    nextByte += kUniqueHeaderSize;
    bytesLeft -= kUniqueHeaderSize;
    while (bytesLeft >= ChunkHeader::headerSize)
    {
        ChunkHeader header(nextByte);
        if (strncmp(header.type, "BHAV", sizeof(header.type)) == 0)
        {
            m_numTrees++;
        }
        nextByte += header.size;
        bytesLeft -= header.size;
    }

    if (m_numTrees)
    {
        m_trees = (IffMap*)_edithtreesetman.Alloc(m_numTrees * sizeof(IffMap), 8);
        int n = 0;
        nextByte = (unsigned char*)m_pData;
        bytesLeft = resourceHeader.m_nSize;
        nextByte += kUniqueHeaderSize;
        bytesLeft -= kUniqueHeaderSize;
        while (bytesLeft >= ChunkHeader::headerSize)
        {
            ChunkHeader header(nextByte);
            if (strncmp(header.type, "BHAV", sizeof(header.type)) == 0)
            {
                m_trees[n].id = header.id;
                strlwr(header.name);
                m_trees[n].name = header.name;
                m_trees[n].data = header.data;
                n++;
            }

            nextByte += header.size;
            bytesLeft -= header.size;
        }

        qsort(m_trees, m_numTrees, sizeof(IffMap), IffMapCompare);
    }
}

void* EREdithTreeSet::GetBehaviorTree(int id)
{
    unsigned int lowItem;
    if (m_numTrees == 0)
    {
        return NULL;
    }

    lowItem = 0;
    unsigned int highItem = m_numTrees - 1;
    while (lowItem <= highItem)
    {
        unsigned int middleItem = (lowItem + highItem) >> 1;
        if (id == m_trees[middleItem].id)
        {
            return m_trees[middleItem].data;
        }

        if (id < m_trees[middleItem].id)
        {
            // POTENTIAL RETAIL BUG: wraps if middleItem is 0
            highItem = middleItem - 1;
        }
        if (id >= m_trees[middleItem].id)
        {
            lowItem = middleItem + 1;
        }
    }
    return NULL;
}

int EREdithTreeSet::GetTreeIDByIndex(int index)
{
    index--;
    if (index < 0 || index >= (int)m_numTrees)
    {
        return 0;
    }
    return m_trees[index].id;
}

int EREdithTreeSet::GetTreeIDByName(const char* name)
{
    for (unsigned int treeCount = 0; treeCount < m_numTrees; treeCount++)
    {
        if (strcmpi(m_trees[treeCount].name, name) == 0)
        {
            return m_trees[treeCount].id;
        }
    }
    return 0;
}
