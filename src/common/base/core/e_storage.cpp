#include "common/base/core/e_storage.h"
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_storable.h"
#include "common/base/core/e_array.h"
#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_redblacktree.h"
#include "common/base/core/e_typeinfo.h"
#include "common/base/core/e_memorystream.h"
#include "common/base/core/e_boundsphere.h"

static const unsigned char kObjectEndMarker = 0xB7;

int EStream::WriteStructure(EStorable& Root)
{
    m_streamingStructure = true;
    int startPos = GetPos();

    TNodeList<EStorable*> objectsToStore;
    m_pObjectsToStore = &objectsToStore;
    TRedBlackTree<EStorable*, int> storedObjectsToIndices;
    m_pStoredObjectsToIndices = &storedObjectsToIndices;

    objectsToStore.AddTail(&Root);
    storedObjectsToIndices[&Root] = -1;
    int nStored = 0;

    TRedBlackTree<ETypeInfo*, TNodeList<int>*> typesToListsOfIndices;
    TNodeList<int> pointerOffsets;
    m_pPointerOffsets = &pointerOffsets;

    EMemoryWriteStream tempStream;
    tempStream.m_streamingStructure = true;
    tempStream.m_pPointerOffsets = m_pPointerOffsets;
    tempStream.m_pObjectsToStore = m_pObjectsToStore;
    tempStream.m_pStoredObjectsToIndices = m_pStoredObjectsToIndices;

    TArray<int, TArrayDefaultAllocator> offsetsToObjects, sizesOfObjects;
    ETypeInfo* pType;
    TNodeList<int>* pIndices;
    bool newType;

    while (objectsToStore.Head())
    {
        EStorable* pObject = objectsToStore.RemoveHead();
        tempStream.m_iObjectsToStoreInsertBefore = objectsToStore.Head();
        pType = pObject->GetTypeInfo();
        if (!typesToListsOfIndices.Find(pType, &pIndices))
        {
            newType = true;
            pIndices = new TNodeList<int>;
            typesToListsOfIndices[pType] = pIndices;
        }
        else
        {
            newType = false;
        }

        pIndices->AddTail(nStored);
        storedObjectsToIndices[pObject] = nStored;
        int oldPos = tempStream.m_pos;
        nStored++;
        pObject->Write(tempStream);
        offsetsToObjects.Add(oldPos);
        sizesOfObjects.Add(tempStream.m_pos - oldPos);

        if (!newType)
        {
            continue;
        }

        pType = pType->m_pBaseClass;
        while (pType)
        {
            if (typesToListsOfIndices.Find(pType, NULL))
            {
                break;
            }
            pIndices = new TNodeList<int>;
            typesToListsOfIndices[pType] = pIndices;
            pType = pType->m_pBaseClass;
        }
    }

    *this << nStored;
    unsigned int* oldIndices = new unsigned int[nStored];
    unsigned int* newIndices = new unsigned int[nStored];
    int cStore = 0;

    for (int pass = 0; pass < 2; pass++)
    {
        RBIteratorPtrType* rbi = typesToListsOfIndices.Head();
        while (rbi)
        {
            TNodeList<int>* pList = typesToListsOfIndices.GetValue(rbi);
            if (pass ^ (pList->Head() == NULL))
            {
                int count = 0;
                for (NLIteratorPtrType* nli = pList->Head(); nli; nli = pList->Next(nli))
                {
                    newIndices[cStore] = pList->GetData(nli);
                    count++;
                    cStore++;
                }
                pType = typesToListsOfIndices.GetKey(rbi);
                *this << pType->m_key << pType->m_version << count;
            }

            if (pass)
            {
                delete pList;
            }

            rbi = typesToListsOfIndices.Next(rbi);
        }
    }

    for (cStore = 0; cStore < nStored; cStore++)
    {
        oldIndices[newIndices[cStore]] = cStore;
    }

    NLIteratorPtrType* poi = pointerOffsets.Head();
    while (poi)
    {
        int pointerOffset = pointerOffsets.GetData(poi);
        unsigned int pointerValue1 = 0;
        for (int i = 0; i < (int)sizeof(pointerValue1); i++)
            ((unsigned char*)&pointerValue1)[i] = tempStream[pointerOffset + i];

        unsigned int pointerValue2 = pointerValue1;
        pointerValue2 = storedObjectsToIndices[(EStorable*)pointerValue2];
        unsigned int pointerValue3 = oldIndices[pointerValue2] + 1;

        for (int i = 0; i < (int)sizeof(pointerValue3); i++)
            tempStream[pointerOffset + i] = ((unsigned char*)&pointerValue3)[i];
        poi = pointerOffsets.Next(poi);
    }

    for (cStore = 0; cStore < nStored; cStore++)
    {
        tempStream.WriteRange(*this, offsetsToObjects[newIndices[cStore]], sizesOfObjects[newIndices[cStore]]);
        *this << kObjectEndMarker;
    }

    *this << oldIndices[0];
    delete[] oldIndices;
    delete[] newIndices;

    m_streamingStructure = false;
    tempStream.m_streamingStructure = false;
    return GetPos() - startPos;
}

EStorable* EStream::ReadStructure(unsigned int FirstWord)
{
    m_streamingStructure = true;
    m_pObjectsToLoad = new EStorable*[FirstWord];

    int pos = 0;
    while (pos < (int)FirstWord)
    {
        unsigned int key;
        Read(&key, sizeof(key));
        ETypeInfo* pType = ETypeInfo::Find(key);

        unsigned short typeVersion;
        Read(&typeVersion, sizeof(typeVersion));
        pType->m_readVersion = typeVersion;

        int nCount;
        Read(&nCount, sizeof(nCount));
        while (nCount--)
        {
            m_pObjectsToLoad[pos++] = pType->m_pfnNew();
        }
    }

    for (int cObject = 0; cObject < (int)FirstWord; cObject++)
    {
        m_pObjectsToLoad[cObject]->Read(*this);
        unsigned char validate;
        Read(&validate, 1);
    }

    int root;
    Read(&root, sizeof(root));
    EStorable* pRoot = m_pObjectsToLoad[root];

    delete[] m_pObjectsToLoad;
    m_streamingStructure = false;
    return pRoot;
}

static inline RBIteratorPtrType* InsertUnique(ERedBlackTree* pTree, unsigned int key, unsigned int value)
{
    ERedBlackTreeNode* p = pTree->FindKeyOrParent(key);
    if (p && p->key == key)
    {
        return NULL;
    }
    return pTree->InsertAt(p, key, value);
}

EStream& operator<<(EStream& s, EStorable* pD)
{
    if (pD)
    {
        if (s.m_streamingStructure)
        {
            s.m_pPointerOffsets->AddTail(s.GetPos());
            s << (unsigned int)pD;
            if (InsertUnique(s.m_pStoredObjectsToIndices, (unsigned int)pD, -1))
            {
                if (s.m_iObjectsToStoreInsertBefore)
                {
                    s.m_pObjectsToStore->InsertBefore(s.m_iObjectsToStoreInsertBefore, pD);
                }
                else
                {
                    s.m_pObjectsToStore->AddTail(pD);
                }
            }
        }
        else
        {
            s.WriteStructure(*pD);
        }
    }
    else
    {
        s << 0;
    }
    return s;
}

EStream& operator>>(EStream& s, EStorable*& pD)
{
    unsigned int index;
    s.Read(&index, sizeof(index));
    if (index)
    {
        if (s.m_streamingStructure)
        {
            pD = s.m_pObjectsToLoad[index - 1];
        }
        else
        {
            pD = s.ReadStructure(index);
        }
    }
    else
    {
        pD = NULL;
    }
    return s;
}

int EStream::ReadString(char* szBuffer, int bufferSize)
{
    char c;
    int pos = 0;

    do
    {
        Read(&c, 1);
        if (pos < bufferSize)
            szBuffer[pos] = c;
        pos++;
    } while (c != 0);

    if (pos > bufferSize)
        szBuffer[(bufferSize < 80 ? bufferSize : 80) - 1] = 0;
    return pos;
}

int EStream::WriteString(const char* sz)
{
    const char* p = sz;
    int pos = 0;
    for (; *p; p++)
    {
        char c = *p;
        Write(&c, 1);
        pos++;
    }
    char c = 0;
    Write(&c, 1);
    return pos + 1;
}

EFile* EStream::GetFile() { return NULL; }

EStream& operator<<(EStream& s, const EVec3& v)
{
    s << v[0] << v[1] << v[2];
    return s;
}

EStream& operator<<(EStream& s, const EBound3& b)
{
    s << b.vMin[0] << b.vMin[1] << b.vMin[2];
    s << b.vMax[0] << b.vMax[1] << b.vMax[2];
    return s;
}

EStream& operator<<(EStream& s, const EBoundSphere& b)
{
    s << b.vCenter << b.radius;
    return s;
}

EStream& operator>>(EStream& s, EVec3& v)
{
    s >> v[0] >> v[1] >> v[2];
    return s;
}

EStream& operator>>(EStream& s, EBound3& b)
{
    s >> b.vMin[0] >> b.vMin[1] >> b.vMin[2];
    s >> b.vMax[0] >> b.vMax[1] >> b.vMax[2];
    return s;
}

EStream& operator>>(EStream& s, EBoundSphere& b)
{
    s >> b.vCenter >> b.radius;
    return s;
}
