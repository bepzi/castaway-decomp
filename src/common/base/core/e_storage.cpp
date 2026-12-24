#include "common/base/core/e_storage.h"
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_storable.h"
#include "common/base/core/e_array.h"
#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_redblacktree.h"
#include "common/base/core/e_typeinfo.h"
#include "common/base/core/e_memorystream.h"
#include "common/base/core/e_boundsphere.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec4.h"

static const unsigned char kObjectEndMarker = 0xB7;
static const int kMaxTruncatedStringSize = 80;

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
    while (!objectsToStore.IsEmpty())
    {
        EStorable* pObject = objectsToStore.RemoveHead();
        tempStream.m_iObjectsToStoreInsertBefore = objectsToStore.Head();

        ETypeInfo* pType = pObject->GetTypeInfo();
        TNodeList<int>* pIndices;
        bool newType = false;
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
        storedObjectsToIndices[pObject] = nStored++;
        int oldPos = tempStream.m_pos;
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
        while (typesToListsOfIndices.IsValid(rbi))
        {
            TNodeList<int>* pList = typesToListsOfIndices.GetValue(rbi);
            if (pass ^ (pList->Head() == NULL))
            {
                int count = 0;
                for (NLIteratorPtrType* nli = pList->Head(); pList->IsValid(nli); nli = pList->Next(nli))
                {
                    newIndices[cStore] = pList->GetData(nli);
                    cStore++;
                    count++;
                }
                ETypeInfo* pType = typesToListsOfIndices.GetKey(rbi);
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
    while (pointerOffsets.IsValid(poi))
    {
        int pointerOffset = pointerOffsets.GetData(poi);
        unsigned int pointerValue1 = 0;
        for (int i = 0; i < (int)sizeof(pointerValue1); i++)
        {
            ((unsigned char*)&pointerValue1)[i] = tempStream[pointerOffset + i];
        }

        unsigned int pointerValue2 = storedObjectsToIndices[(EStorable*)pointerValue1];
        unsigned int pointerValue3 = oldIndices[pointerValue2] + 1;
        for (int i = 0; i < (int)sizeof(pointerValue3); i++)
        {
            tempStream[pointerOffset + i] = ((unsigned char*)&pointerValue3)[i];
        }

        poi = pointerOffsets.Next(poi);
    }

    for (cStore = 0; cStore < nStored; cStore++)
    {
        tempStream.WriteRange(*this, offsetsToObjects[newIndices[cStore]], sizesOfObjects[newIndices[cStore]]);
        *this << kObjectEndMarker;
    }

    *this << oldIndices[0];
    SAFE_DELETE_ARR(oldIndices);
    SAFE_DELETE_ARR(newIndices);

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
        Read(&validate, sizeof(validate));
    }

    int root;
    Read(&root, sizeof(root));
    EStorable* pRoot = m_pObjectsToLoad[root];

    delete[] m_pObjectsToLoad;
    m_streamingStructure = false;
    return pRoot;
}

EStream& operator<<(EStream& s, EStorable* pD)
{
    if (pD)
    {
        if (s.m_streamingStructure)
        {
            s.m_pPointerOffsets->AddTail(s.GetPos());
            s << (unsigned int)pD;
            if (s.m_pStoredObjectsToIndices->Insert(pD, -1, false))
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
        Read(&c, sizeof(c));
        if (pos < bufferSize)
        {
            szBuffer[pos] = c;
        }
        pos++;
    } while (c);

    if (pos > bufferSize)
    {
        bufferSize = bufferSize < kMaxTruncatedStringSize ? bufferSize : kMaxTruncatedStringSize;
        szBuffer[bufferSize - 1] = 0;
    }
    return pos;
}

int EStream::WriteString(const char* sz)
{
    int pos;
    for (pos = 0; sz[pos]; pos++)
    {
        *this << sz[pos];
    }
    *this << (char)0;
    return pos + 1;
}

EFile* EStream::GetFile() { return NULL; }

void EStream::CopyFrom(EStream& s, int size)
{
    char buffer[16];
    while (size > 0)
    {
        int count = size < (int)sizeof(buffer) ? size : sizeof(buffer);
        s.Read(buffer, count);
        Write(buffer, count);
        size -= count;
    }
}

EStream& operator<<(EStream& s, const EVec4& v)
{
    s << v[0] << v[1] << v[2] << v[3];
    return s;
}

EStream& operator<<(EStream& s, const EVec3& v)
{
    s << v[0] << v[1] << v[2];
    return s;
}

EStream& operator<<(EStream& s, const EVec2& v)
{
    s << v[0] << v[1];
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

EStream& operator>>(EStream& s, EVec4& v)
{
    s >> v[0] >> v[1] >> v[2] >> v[3];
    return s;
}

EStream& operator>>(EStream& s, EVec3& v)
{
    s >> v[0] >> v[1] >> v[2];
    return s;
}

EStream& operator>>(EStream& s, EVec2& v)
{
    s >> v[0] >> v[1];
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
