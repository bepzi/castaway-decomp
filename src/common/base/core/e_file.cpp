#include "common/base/core/e_file.h"

static const int kMaxPathPartLength = 255;
static const int kStringBufferSize = 64;

EFile::EFile()
    : m_streamingStructure(false)
    , m_pObjectsToLoad(NULL)
    , m_eIOMode(IOM_UNSPECIFIED)
    , m_eAccess(AM_UNSPECIFIED)
    , m_eDevice(DT_UNSPECIFIED)
    , m_length(0)
    , m_Path(NULL)
    , m_Name(NULL)
{
    m_Drive[0] = 0;
    m_Ext[0] = 0;
}

EFile::~EFile()
{
    MainHeap()->Free(m_Path);
    MainHeap()->Free(m_Name);
    m_Path = NULL;
    m_Name = NULL;
}

void SplitPath(const char* path, char* drive, char* dir, char* fname, char* ext)
{
    char* dot = NULL;
    if (strlen(path) >= 1 && path[1] == ':')
    {
        if (drive)
        {
            strncpy(drive, path, 2);
            drive[2] = 0;
        }
        path += 2;
    }
    else if (drive)
    {
        *drive = 0;
    }

    char* p = (char*)path;
    char* last_slash = NULL;
    for (; *p; p++)
    {
        if (*p == '/' || *p == '\\')
        {
            last_slash = p + 1;
        }
        else if (*p == '.')
        {
            dot = p;
        }
    }

    if (last_slash)
    {
        if (dir)
        {
            unsigned int len = (unsigned int)(last_slash - path) < kMaxPathPartLength ?
                                   (unsigned int)(last_slash - path) :
                                   kMaxPathPartLength;
            strncpy(dir, path, len);
            dir[len] = 0;
        }
        path = last_slash;
    }
    else if (dir)
    {
        *dir = 0;
    }

    if (dot && dot >= path)
    {
        if (fname)
        {
            unsigned int len =
                (unsigned int)(dot - path) < kMaxPathPartLength ? (unsigned int)(dot - path) : kMaxPathPartLength;
            strncpy(fname, path, len);
            fname[len] = 0;
        }
        if (ext)
        {
            unsigned int len =
                (unsigned int)(p - dot) < kMaxPathPartLength ? (unsigned int)(p - dot) : kMaxPathPartLength;
            strncpy(ext, dot, len);
            ext[len] = 0;
        }
    }
    else
    {
        if (fname)
        {
            unsigned int len =
                (unsigned int)(p - path) < kMaxPathPartLength ? (unsigned int)(p - path) : kMaxPathPartLength;
            strncpy(fname, path, len);
            fname[len] = 0;
        }
        if (ext)
            *ext = 0;
    }
}

void EFile::SetName(const char* szName)
{
    char drive[3];
    char path[kMaxPathPartLength + 1];
    char name[kMaxPathPartLength + 1];
    char ext[kMaxPathPartLength + 1];
    SplitPath(szName, drive, path, name, ext);

    size_t extLen = strlen(ext);
    if (extLen && ext[0] == '.')
    {
        strcpy(ext, ext + 1);
    }

    strncpy(m_Drive, drive, sizeof(m_Drive));
    m_Drive[sizeof(m_Drive) - 1] = 0;
    strncpy(m_Ext, ext, sizeof(m_Ext));
    m_Ext[sizeof(m_Ext) - 1] = 0;

    MainHeap()->Free(m_Path);
    MainHeap()->Free(m_Name);

    char* p = (char*)MainHeap()->MallocWrapper(strlen(path) + 1, 0);
    if (p)
        strcpy(p, path);
    else
        p = NULL;
    m_Path = p;

    p = (char*)MainHeap()->MallocWrapper(strlen(name) + 1, 0);
    if (p)
        strcpy(p, name);
    else
        p = NULL;
    m_Name = p;
}

EStorable* EFile::ReadStructure(unsigned int nObjects)
{
    m_streamingStructure = true;
    m_pObjectsToLoad = new EStorable*[nObjects];

    unsigned int pos = 0;
    while (pos < nObjects)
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

    for (unsigned int cObject = 0; cObject < nObjects; cObject++)
    {
        m_pObjectsToLoad[cObject]->Load(*this);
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

EFile& operator>>(EFile& f, EString& s)
{
    char buffer[kStringBufferSize];
    s.Empty();
    int pos = 0;
    for (;;)
    {
        f.Read(&buffer[pos], 1);
        if (buffer[pos] == 0)
        {
            break;
        }

        pos++;
        if (pos == kStringBufferSize - 1)
        {
            buffer[kStringBufferSize - 1] = 0;
            s += buffer;
            pos = 0;
        }
    }

    s += buffer;
    return f;
}

EFile& operator>>(EFile& s, EStorable& d)
{
    ETypeInfo* pType = d.GetTypeInfo();
    do
    {
        unsigned short typeVersion;
        s.Read(&typeVersion, sizeof(typeVersion));
        pType->m_readVersion = typeVersion;
        pType = pType->m_pBaseClass;
    } while (pType);
    d.Load(s);
    return s;
}

EFile& operator>>(EFile& s, EStorable*& pD)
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
