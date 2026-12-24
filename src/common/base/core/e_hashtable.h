#ifndef COMMON_BASE_CORE_E_HASHTABLE_H
#define COMMON_BASE_CORE_E_HASHTABLE_H

#include "common/base/core/e_linkedlist.h"
#include "common/base/core/ehashtablenode.h"
#include "common/base/core/e_storage.h"
class HTIteratorPtrType;

class EHashTable
{
public:
    HTIteratorPtrType* FindFirst(unsigned int key, unsigned int* pValue) const { return Find(key, pValue); }
    EHashTable(int tableSize);
    EHashTable(const EHashTable& s);
    EHashTable& operator=(const EHashTable& s);
    ~EHashTable();
    void InitTable(int tableSize);
    void ClearTable();
    unsigned int& operator[](unsigned int key);
    HTIteratorPtrType* Insert(unsigned int key, unsigned int value, bool bAllowDuplicates);
    HTIteratorPtrType* InsertNew(unsigned int hash, unsigned int key, unsigned int value);
    void Remove(HTIteratorPtrType* i);
    void Remove(unsigned int index, HTIteratorPtrType* i);
    HTIteratorPtrType* Find(unsigned int key, unsigned int* pValue) const;
    HTIteratorPtrType* FindNext(HTIteratorPtrType* i, unsigned int* pValue) const;
    HTIteratorPtrType* Find(unsigned int index, unsigned int key) const;
    void RemoveAll();
    void MoveContents(EHashTable& source);
    int GetSize() const;
    void AutoSizeTable();
    void SetTableSize(int tableSize);
    EHashTable& operator+=(const EHashTable& s);
    unsigned int GetTableSize() const { return m_tableSize; }
    unsigned int Hash(unsigned int key) const { return key % m_tableSize; }
    HTIteratorPtrType* Head() const { return (HTIteratorPtrType*)m_list.Head(); }
    static HTIteratorPtrType* Next(HTIteratorPtrType* i) { return (HTIteratorPtrType*)((EHashTableNode*)i)->pListNext; }
    static unsigned int GetKey(HTIteratorPtrType* i) { return ((EHashTableNode*)i)->key; }
    static unsigned int GetValue(HTIteratorPtrType* i) { return ((EHashTableNode*)i)->value; }

protected:
    TLinkedList<EHashTableNode, offsetof(EHashTableNode, pListLast), offsetof(EHashTableNode, pListNext)> m_list;
    EHashTableNode** m_table;
    unsigned int m_tableSize;
};

template <class T, class T2>
class THashTable : public EHashTable
{
public:
    THashTable() : EHashTable(0) {}
    THashTable(int size) : EHashTable(size) {}
    HTIteratorPtrType* Insert(T key, T2 value, bool b) { return EHashTable::Insert(key, *(unsigned int*)&value, b); }
    HTIteratorPtrType* FindFirst(T key, T2* pValue) const { return EHashTable::FindFirst(key, (unsigned int*)pValue); }
    HTIteratorPtrType* FindNext(HTIteratorPtrType* i, T2* pValue) const
    { return EHashTable::FindNext(i, (unsigned int*)pValue); }
    static T GetKey(HTIteratorPtrType* i) { return (T)EHashTable::GetKey(i); }
    static T2 GetValue(HTIteratorPtrType* i) { return (T2)EHashTable::GetValue(i); }
    void Remove(HTIteratorPtrType* i) { EHashTable::Remove(i); }
    void SafeDeleteAll()
    {
        HTIteratorPtrType* i = Head();
        while (i)
        {
            HTIteratorPtrType* next = Next(i);
            GetValue(i)->SafeDelete();
            i = next;
        }
        RemoveAll();
    }
};

template <class T, class T2>
EStream& operator<<(EStream& s, const THashTable<T, T2>& d)
{
    s << d.GetTableSize();
    int count = d.GetSize();
    s << count;
    for (HTIteratorPtrType* i = d.Head(); i; i = d.Next(i))
    {
        s << d.GetKey(i) << d.GetValue(i);
    }
    return s;
}

template <class T, class T2>
EStream& operator>>(EStream& s, THashTable<T, T2>& d)
{
    int tableSize;
    int count;
    T key;
    T2 val;
    d.RemoveAll();
    s >> tableSize;
    d.SetTableSize(tableSize);
    s >> count;
    while (count--)
    {
        s >> key >> val;
        d.Insert(key, val, true);
    }
    return s;
}

#endif
