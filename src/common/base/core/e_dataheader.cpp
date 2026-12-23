#include "common/base/core/e_dataheader.h"
#include "common/base/core/e_file.h"
#include "common/base/core/e_filesystem.h"
#include "common/base/e_standard_heap.h"

EDataHeader::EDataHeader()
{
    m_name = NULL;
    Clear();
}

EDataHeader::~EDataHeader() { Clear(); }

void EDataHeader::Clear()
{
    m_nVersion = 0;
    m_nSignature = 0;
    m_nSize = 0;
    m_reserved = 0xFFFFFFFF;
    MainHeap()->Free(m_name);
    m_name = NULL;
}

static const int kMaxReadTries = 4;

bool EDataHeader::Read(EFile& f, unsigned int signature, unsigned int minVersion, unsigned int maxVersion)
{
    unsigned int pos = f.Tell();
    unsigned int data[4];
    int retryCnt = 0;
    do
    {
        // RETAIL BUG: retryCnt also steps in the loop test, so a bad header is tried twice, not four times.
        retryCnt++;
        Clear();
        f.Seek(pos, EFile::ST_SET);
        f.Read(data, sizeof(data));

        m_nVersion = data[0];
        m_nSignature = data[1];
        m_reserved = data[2];
        int nameLength = data[3];

        if (m_nSignature != signature)
        {
            char szExpected[sizeof(signature) + 1];
            char szFound[sizeof(signature) + 1];
            int i;
            for (i = 0; i < (int)sizeof(signature); i++)
            {
                szExpected[i] = ((char*)&signature)[i];
                szFound[i] = ((char*)&m_nSignature)[i];
            }
            szExpected[i] = 0;
            szFound[i] = 0;

            if (retryCnt < kMaxReadTries)
            {
                continue;
            }
            break;
        }

        if (m_nVersion > maxVersion)
        {
            if (retryCnt < kMaxReadTries)
            {
                continue;
            }
            break;
        }

        if (m_nVersion < minVersion)
        {
            if (retryCnt < kMaxReadTries)
            {
                continue;
            }
            break;
        }

        if (nameLength == 0)
        {
            m_name = NULL;
        }
        else
        {
            m_name = (char*)MainHeap()->MallocWrapper(nameLength, 0);
            f.Read(m_name, nameLength);
        }

        f.Read(&m_nSize, sizeof(m_nSize));
        return true;
    } while (++retryCnt < kMaxReadTries);

    Clear();
    f.Seek(pos, EFile::ST_SET);
    return false;
}

char* EDataHeader::GetName() { return m_name; }
