#include "target/game/simulator/core/relmatriximpl.h"
#include "common/base/core/e_debug.h"
#include "recon.h"
#include "reconvector.h"

static int numMatricies = 0;
static int numKeys = 0;
static int numEntries = 0;

inline RelMatrixImpl::RelMatrixImpl() {}

RelMatrix* RelMatrix::CreateInstance() { return new RelMatrixImpl; }

void RelMatrix::DestroyInstance(RelMatrix* p) { delete p; }

void RelInt::DoStream(ReconBuffer* rb, int) { rb->Recon32(&n, 1); }

bool RelMatrixImpl::Init() { return true; }

inline RelArray::RelArray() { key = 0; }

void RelMatrixImpl::CopyTo(RelMatrix& dest)
{
    RelArray** i;
    int numValues;
    int index;

    for (i = m_pArray.begin(); i != m_pArray.end(); ++i)
    {
        RelArray* currentArray = *i;
        numValues = currentArray->size();
        dest.SetArraySize(currentArray->key, numValues);

        for (index = 0; index < numValues; index++)
        {
            dest.SetValue(currentArray->key, index, (*currentArray)[index].n);
        }
    }
}

int RelMatrixImpl::GetArraySize(int key)
{
    RelArray** array = FindArray(key);
    if (array != m_pArray.end())
    {
        return (*array)->size();
    }
    return 0;
}

void RelMatrixImpl::RemoveArray(int key)
{
    for (RelArray** i = m_pArray.begin(); i != m_pArray.end(); ++i)
    {
        if ((*i)->key == key)
        {
            delete *i;
            m_pArray.erase(i);
            break;
        }
    }
}

inline RelInt::RelInt(int value) { n = value; }
inline RelArray::RelArray(int inKey) { key = inKey; }

void RelMatrixImpl::SetArraySize(int key, int numValues)
{
    RelArray** array = FindArray(key);
    if (array == m_pArray.end())
    {
        CreateNewArray(key);
        array = FindArray(key);
    }

    if (array == m_pArray.end())
    {
        return;
    }

    RelArray* r = *array;
    if (r->size() < numValues)
    {
        RelInt fillVal(0);
        int index = numValues - r->size();
        r->insert(r->end(), index, fillVal);
    }
    else if (r->size() > numValues)
    {
        int extraCount = r->size() - numValues;
        r->erase(r->end() - extraCount, r->end());
    }
}

void RelMatrixImpl::CreateNewArray(int key)
{
    RelArray* newArray = new RelArray(key);
    m_pArray.push_back(newArray);
}

RelArray** RelMatrixImpl::FindArray(int key)
{
    RelArray** i;
    for (i = m_pArray.begin(); i != m_pArray.end(); ++i)
    {
        if ((*i)->key == key)
        {
            break;
        }
    }

    return i;
}

int RelMatrixImpl::GetValue(int key, int index)
{
    RelArray** array = FindArray(key);
    E_ASSERT(array != m_pArray.end());
    E_ASSERT(index >= 0 && index < (*array)->size());
    return (**array)[index].n;
}

void RelMatrixImpl::SetValue(int key, int index, int value)
{
    RelArray** array = FindArray(key);
    E_ASSERT(array <= m_pArray.end());
    if (array == m_pArray.end() || index >= (*array)->size())
    {
        SetArraySize(key, index + 1);
        array = FindArray(key);
        E_ASSERT(array != m_pArray.end());
        E_ASSERT(index < (*array)->size());
    }

    if (array && *array && (int)(*array)->size() > index && (**array)[index].n != value)
    {
        (**array)[index].n = value;
    }
}

void ResetRelMatrixStats()
{
    numMatricies = 0;
    numKeys = 0;
    numEntries = 0;
}

void LogRelMatrixStats()
{
    static bool firstRun = true;
    if (firstRun)
    {
        firstRun = false;
    }
}

void RelMatrixImpl::DoStream(ReconBuffer* rb, int version)
{
    numMatricies++;
    numKeys += CountKeys();
    for (int i = 0; i < CountKeys(); i++)
    {
        numEntries += GetArraySize(GetNthKey(i));
    }

    int mver = -1;
    rb->Recon32(&mver, 1);
    if (!rb->IsReading() && version < 84)
    {
        int writeHUID = 0;
        rb->Recon32(&writeHUID, 1);
    }

    if (mver < 0)
    {
        if (rb->IsReading() && version > 78 && version < 84)
        {
            int readHUID;
            rb->Recon32(&readHUID, 1);
        }
        DoPtrVectorStream(m_pArray, rb, version);
    }
    else
    {
        E_ASSERT(rb->IsReading());
        Clear();
        int size = mver;
        for (int cnt = 0; cnt < size; cnt++)
        {
            RelArray* newArray = new RelArray;
            newArray->DoStream(rb, version);
            m_pArray.push_back(newArray);
        }
    }
}

void RelArray::DoStream(ReconBuffer* rb, int version)
{
    if (version >= 1)
    {
        rb->Recon32(&key, 1);
    }
    DoContainerStream(*this, begin(), rb, version);
}

void RelMatrixImpl::Clear()
{
    while (m_pArray.begin() != m_pArray.end())
    {
        RelArray** i = m_pArray.end() - 1;
        RelArray* del = *i;
        m_pArray.erase(i);
        delete del;
    }
}

RelMatrixImpl::~RelMatrixImpl() { Clear(); }

int RelMatrixImpl::CountKeys() { return m_pArray.size(); }

int RelMatrixImpl::GetNthKey(int n)
{
    if (n >= 0 && n < m_pArray.size())
    {
        return m_pArray[n]->key;
    }
    return 0;
}
