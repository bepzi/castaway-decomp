#include "common/base/core/e_hashtable.h"

EHashTable::EHashTable(int tableSize) { InitTable(tableSize); }

EHashTable::~EHashTable()
{
    RemoveAll();
    MainHeap()->Free(m_table);
    m_table = NULL;
}

void EHashTable::InitTable(int tableSize)
{
    m_table = (EHashTableNode**)MainHeap()->MallocWrapper(tableSize * sizeof(*m_table), 0);
    m_tableSize = tableSize;
    ClearTable();
}

void EHashTable::ClearTable() { memset(m_table, 0, m_tableSize * sizeof(*m_table)); }

HTIteratorPtrType* EHashTable::Insert(unsigned int key, unsigned int value, bool bAllowDuplicates)
{
    EHashTableNode* pNode;
    unsigned int hash = key % m_tableSize;
    if (bAllowDuplicates)
    {
        pNode = (EHashTableNode*)InsertNew(hash, key, value);
    }
    else
    {
        pNode = (EHashTableNode*)Find(hash, key);
        pNode = pNode ? NULL : (EHashTableNode*)InsertNew(hash, key, value);
    }
    return (HTIteratorPtrType*)pNode;
}

HTIteratorPtrType* EHashTable::InsertNew(unsigned int hash, unsigned int key, unsigned int value)
{
    EHashTableNode* pNode = (EHashTableNode*)MainHeap()->MallocWrapper(sizeof(*pNode), 0);
    if (!pNode)
        return NULL;
    pNode->key = key;
    pNode->value = value;
    EHashTableNode*& pHead = m_table[hash];
    pNode->pEntryNext = pHead;
    pHead = pNode;
    m_list.AddTail(pNode);
    return (HTIteratorPtrType*)pNode;
}

void EHashTable::Remove(HTIteratorPtrType* i) { Remove(((EHashTableNode*)i)->key % m_tableSize, i); }

void EHashTable::Remove(unsigned int index, HTIteratorPtrType* i)
{
    EHashTableNode** ppNode = &m_table[index];
    EHashTableNode* pNode = *ppNode;
    while (pNode)
    {
        if (pNode == (EHashTableNode*)i)
        {
            break;
        }
        ppNode = &pNode->pEntryNext;
        pNode = pNode->pEntryNext;
    }
    *ppNode = pNode->pEntryNext;
    m_list.Remove(pNode);
    MainHeap()->Free(pNode);
}

HTIteratorPtrType* EHashTable::Find(unsigned int key, unsigned int* pValue) const
{
    EHashTableNode* pNode = m_table[key % m_tableSize];
    while (pNode)
    {
        if (pNode->key == key)
        {
            if (pValue)
            {
                *pValue = pNode->value;
            }
            return (HTIteratorPtrType*)pNode;
        }
        pNode = pNode->pEntryNext;
    }
    return NULL;
}

HTIteratorPtrType* EHashTable::FindNext(HTIteratorPtrType* i, unsigned int* pValue) const
{
    EHashTableNode* pNode = (EHashTableNode*)i;
    unsigned int key = pNode->key;
    pNode = pNode->pEntryNext;
    while (pNode)
    {
        if (pNode->key == key)
        {
            if (pValue)
            {
                *pValue = pNode->value;
            }
            return (HTIteratorPtrType*)pNode;
        }
        pNode = pNode->pEntryNext;
    }
    return NULL;
}

HTIteratorPtrType* EHashTable::Find(unsigned int index, unsigned int key) const
{
    EHashTableNode* pNode = m_table[index];
    while (pNode)
    {
        if (pNode->key == key)
        {
            return (HTIteratorPtrType*)pNode;
        }
        pNode = pNode->pEntryNext;
    }
    return NULL;
}

void EHashTable::RemoveAll()
{
    m_list.DeleteAll();
    ClearTable();
}

int EHashTable::GetSize() const { return m_list.GetSize(); }

void EHashTable::AutoSizeTable()
{
    int count = GetSize();
    int tableSize = 1;
    while (tableSize < count)
        tableSize *= 2;
    if (tableSize > 1)
        tableSize--;
    SetTableSize(tableSize);
}

void EHashTable::SetTableSize(int tableSize)
{
    if (m_tableSize != tableSize)
    {
        MainHeap()->Free(m_table);
        m_table = NULL;
        InitTable(tableSize);
        EHashTableNode* pNode = m_list.Head();
        while (pNode)
        {
            EHashTableNode*& pHead = m_table[pNode->key % m_tableSize];
            pNode->pEntryNext = pHead;
            pHead = pNode;
            pNode = pNode->pListNext;
        }
    }
}
