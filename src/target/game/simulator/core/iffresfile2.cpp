#include "target/game/simulator/utility/memfile.h"

#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/core/resfile.h"
#include <common/Eastl/1.03.00/include/EASTL/vector.h>
#include "recon.h"
#include "reconvector.h"
#include <string.h>
#include "common/base/core/allocpoolmanager.h"
#include "common/base/core/e_debug.h"
#include "common/base/e_standard_heap.h"
#include "target/game/simulator/utility/fileutils.h"
#include "target/game/simulator/utility/swizzle.h"

#include "target/game/simulator/core/iffresfile2.h"
#include "common/base/e_standard_macros.h"
#include "common/engine/resource/iffmap.h"

#define CHECK_FILE_OPEN(onError)  \
    if (!ValidFile())             \
    {                             \
        SetError(kResErrNotOpen); \
    }                             \
    else                          \
    {                             \
        SetError(0);              \
    }                             \
    if (GetError() != 0)          \
    {                             \
        onError;                  \
    }

struct IFFHeader
{
    static const int kMaxNameLength = 64;

    void SetName(const StackString<64>& name)
    {
        name.length();
        strncpy(fName, name.c_str(), kMaxNameLength - 1);
        fName[kMaxNameLength - 1] = 0;
    }
    void Swizzle()
    {
        // the file is big-endian
        if (!kIsBigEndian)
        {
            Swizzle4(&fType);
            Swizzle4(&fSize);
            Swizzle2(&fID);
            Swizzle2(&fFlags);
        }
    }

    int fType;
    int fSize;
    signed short fID;
    signed short fFlags;
    char fName[kMaxNameLength];
};

class IFFResNode
{
public:
    void DoStream(ReconBuffer* r, int version);
    IFFResNode() : fFileoffset(-1), fID(-1), fFlags(-1), fSavedFlags(-1), fHandle(NULL) {}

    int fFileoffset;
    int fID;
    signed short fFlags;
    signed short fSavedFlags;
    Memory::HandleNode* fHandle;
    StackString<64> fName;
};

class IFFResList : public eastl::vector<IFFResNode, eastl::allocator>
{
public:
    IFFResList(unsigned int type) : fType(type), fLastSwizUsed(NULL) {}
    IFFResList()
    {
        fType = 0;
        fLastSwizUsed = NULL;
    }
    void DoStream(ReconBuffer* r, int version);

    unsigned int fType;
    void (*fLastSwizUsed)(void*, int);
};

class IFFResMap : private eastl::vector<IFFResList, eastl::allocator>
{
public:
    IFFResMap() { fFragSize = 0; }
    bool UpdateOffset(int offsetMoving, int delta);
    IFFResList* GetResList(unsigned int type, bool makeNew);
    IFFResNode* MakeNewNode(unsigned int type);
    IFFResNode* GetNode(unsigned int type, int id, void (*swiz)(void*, int));
    IFFResNode* GetNodeWithLanguage(unsigned int type, int id, char lang, void (*swiz)(void*, int));
    IFFResNode* GetNode(unsigned int type, const StackString<64>& name, void (*swiz)(void*, int));
    IFFResNode* GetNode(Memory::HandleNode* h, unsigned int* type, void (*swiz)(void*, int));
    IFFResNode* GetIndNode(unsigned int type, int index, void (*swiz)(void*, int));
    int GetFragSize() { return fFragSize; }
    void RemoveNode(IFFResNode* n);
    int CountTypes();
    unsigned int GetIndexedType(int index);
    int CountNodes(unsigned int type);
    void FreeAllHandles();
    void RemoveAllNodes();
    void RemoveAllNodesOfType(unsigned int type);
    bool HasNodesOfType(unsigned int type);
    signed short GetHighestID(unsigned int type, short lowest);
    void DoStream(ReconBuffer* r, int version);
    void AddToFragSize(int delta) { fFragSize += delta; }
    void SetFragSize(int size) { fFragSize = size; }

private:
    int fFragSize;
};

static const int kIFFHeaderSize = sizeof(IFFHeader);
static const int kMajorVersionPos = 9;
static const int kMinorVersionPos = 11;
static const int kMapOffsetPos = 60;
static unsigned char sUniqueHeader[kUniqueHeaderSize] = {
    'I', 'F', 'F', ' ', 'F', 'I', 'L', 'E', ' ', '*', '.', '*', ':', 'T', 'Y', 'P', 'E', ' ', 'F', 'O', 'L', 'L',
    'O', 'W', 'E', 'D', ' ', 'B', 'Y', ' ', 'S', 'I', 'Z', 'E', 0,   ' ', 'J', 'A', 'M', 'I', 'E', ' ', 'D', 'O',
    'O', 'R', 'N', 'B', 'O', 'S', ' ', '&', ' ', 'M', 'A', 'X', 'I', 'S', ' ', '1', '*', '*', '*', '*'
};

static const int kIFFVersion2_0 = 0x200;
static const int kIFFVersion2_5 = 0x205;

static const int kMaxBlockSize = 0x40000000;
static const int kUniqueIDBase = 128;

static const int kMaxExtensionLength = 12;

static const int kDefragThreshold = 10240;
static const int kDefragBufferSize = 51200;

enum IFFBlockFlag
{
    kIFFFlagFreeBlock = 1 << 2,
    kIFFFlagLittleEndian = 1 << 4,
    kIFFFlagLanguageMask = 0xFF00
};

static const int kIFFLanguageShift = 8;

static char GetLanguage(short flags) { return (flags & kIFFFlagLanguageMask) >> kIFFLanguageShift; }

static void SetLanguage(short* flags, char lang)
{ *flags = (short)(*flags & ~kIFFFlagLanguageMask) | (lang << kIFFLanguageShift); }

void IFFResNode::DoStream(ReconBuffer* r, int version)
{
    r->Recon32(&fFileoffset, 1);
    short id = fID;
    r->Recon16(&id, 1);
    fID = id;
    r->Recon16(&fSavedFlags, 1);
    if (r->IsReading())
    {
        fFlags = fSavedFlags;
    }
    r->ReconString(fName);
}

void IFFResList::DoStream(ReconBuffer* r, int version)
{
    int type = fType;
    r->Recon32(&type, 1);
    fType = type;
    DoContainerStream(static_cast<eastl::vector<IFFResNode, eastl::allocator>&>(*this), begin(), r, version);
}

bool IFFResMap::UpdateOffset(int offsetMoving, int delta)
{
    if (delta < 0)
    {
        return false;
    }

    for (IFFResList* i = begin(); i != end(); i++)
    {
        for (IFFResNode* n = i->begin(); n != i->end(); n++)
        {
            if (n->fFileoffset == offsetMoving)
            {
                n->fFileoffset -= delta;
                return true;
            }
        }
    }

    return false;
}

IFFResList* IFFResMap::GetResList(unsigned int type, bool makeNew)
{
    IFFResList* i;
    for (i = begin(); i != end(); i++)
    {
        if (i->fType == type)
        {
            break;
        }
    }

    if (makeNew && i == end())
    {
        push_back(IFFResList(type));
        i = begin() + size() - 1;
    }

    return i;
}

IFFResNode* IFFResMap::MakeNewNode(unsigned int type)
{
    IFFResList* i = GetResList(type, true);
    i->push_back(IFFResNode());
    return i->begin() + i->size() - 1;
}

IFFResNode* IFFResMap::GetNode(unsigned int type, int id, void (*swiz)(void*, int))
{
    IFFResList* i = GetResList(type, false);
    if (i == end())
    {
        return NULL;
    }

    if (swiz)
    {
        i->fLastSwizUsed = swiz;
    }

    for (IFFResNode* j = i->begin(); j != i->end(); j++)
    {
        if (j->fID == id && GetLanguage(j->fFlags) == 0)
        {
            return j;
        }
    }

    return NULL;
}

IFFResNode* IFFResMap::GetNodeWithLanguage(unsigned int type, int id, char lang, void (*swiz)(void*, int))
{
    IFFResList* i = GetResList(type, false);
    IFFResNode* j;
    if (i == end())
    {
        return NULL;
    }

    if (swiz)
    {
        i->fLastSwizUsed = swiz;
    }

    if (lang != 0)
    {
        for (j = i->begin(); j != i->end(); j++)
        {
            if (j->fID == id && GetLanguage(j->fFlags) == lang)
            {
                return j;
            }
        }
    }

    for (j = i->begin(); j != i->end(); j++)
    {
        if (j->fID == id && GetLanguage(j->fFlags) == 0)
        {
            return j;
        }
    }

    return NULL;
}

IFFResNode* IFFResMap::GetNode(unsigned int type, const StackString<64>& name, void (*swiz)(void*, int))
{
    IFFResList* i = GetResList(type, false);
    if (i == end())
    {
        return NULL;
    }

    if (swiz)
    {
        i->fLastSwizUsed = swiz;
    }

    for (IFFResNode* j = i->begin(); j != i->end(); j++)
    {
        if (j->fName.compareNoCase(name) == 0 && GetLanguage(j->fFlags) == 0)
        {
            return j;
        }
    }

    return NULL;
}

IFFResNode* IFFResMap::GetNode(Memory::HandleNode* h, unsigned int* type, void (*swiz)(void*, int))
{
    for (IFFResList* i = begin(); i != end(); i++)
    {
        for (IFFResNode* j = i->begin(); j != i->end(); j++)
        {
            if (j->fHandle == h)
            {
                if (swiz)
                {
                    i->fLastSwizUsed = swiz;
                }
                *type = i->fType;
                return j;
            }
        }
    }
    *type = 0;
    return NULL;
}

IFFResNode* IFFResMap::GetIndNode(unsigned int type, int index, void (*swiz)(void*, int))
{
    IFFResList* i = GetResList(type, false);
    if (i == end())
    {
        return NULL;
    }

    if (swiz)
    {
        i->fLastSwizUsed = swiz;
    }

    if (index >= 1 && index <= (int)i->size())
    {
        return i->begin() + index - 1;
    }

    return NULL;
}

void IFFResMap::RemoveNode(IFFResNode* n)
{
    for (IFFResList* i = begin(); i != end(); ++i)
    {
        for (IFFResNode* j = i->begin(); j != i->end(); ++j)
        {
            if (j == n)
            {
                i->erase(j);
                if (i->size() == 0)
                {
                    erase(i);
                }

                return;
            }
        }
    }
}

int IFFResMap::CountTypes() { return size(); }

unsigned int IFFResMap::GetIndexedType(int index)
{
    if (index >= 1 && index <= (int)size())
    {
        IFFResList* i = begin() + index;
        return (i - 1)->fType;
    }
    return 0;
}

int IFFResMap::CountNodes(unsigned int type)
{
    IFFResList* i = GetResList(type, false);
    if (i == end())
    {
        return 0;
    }
    return i->size();
}

void IFFResMap::FreeAllHandles()
{
    for (IFFResList* i = begin(); i != end(); ++i)
    {
        for (IFFResNode* j = i->begin(); j != i->end(); ++j)
        {
            if (j->fHandle)
            {
                Memory::HFree(j->fHandle);
            }
        }
    }
}

void IFFResMap::RemoveAllNodes() { clear(); }

void IFFResMap::RemoveAllNodesOfType(unsigned int type)
{
    IFFResList* i = GetResList(type, false);
    if (i != end())
    {
        erase(i);
    }
}

bool IFFResMap::HasNodesOfType(unsigned int type) { return GetResList(type, false) != end(); }

signed short IFFResMap::GetHighestID(unsigned int type, short lowest)
{
    short highest = lowest;
    IFFResList* i = GetResList(type, false);
    if (i != end())
    {
        for (IFFResNode* j = i->begin(); j != i->end(); ++j)
        {
            if (j->fID > highest)
            {
                highest = j->fID;
            }
        }
    }

    return highest;
}

void IFFResMap::DoStream(ReconBuffer* r, int version)
{
    r->Recon32(&fFragSize, 1);
    DoContainerStream(static_cast<eastl::vector<IFFResList, eastl::allocator>&>(*this), begin(), r, version);
}

IFFResFile2::IFFResFile2()
{
    fResMap = NULL;
    fLastNewBlockOffset = -1;
    fMapOffset = 0;
    fChanged = false;
    fOptimizeTarget = false;
    fSuspendedName = NULL;
}

IFFResFile2::~IFFResFile2()
{
    if (IFFResFile2::ValidFile())
    {
        IFFResFile2::Close();
    }
}

int IFFResFile2::Open(const StringBuffer& path)
{
    IFFHeader temheader;
    IFFResNode* newspot;
    int theoffset;
    int err;

    if (ValidFile())
    {
        return kResErrAlreadyOpen;
    }

    int mapOffset = 0;
    do
    {
        err = MemFile::Open(path);
        if (err == 0)
        {
            unsigned char header[kUniqueHeaderSize];
            int size = kUniqueHeaderSize;
            err = MemFile::SetPos(0);
            if (err == 0)
            {
                err = MemFile::ReadBlock(header, &size);
            }

            if (err == 0)
            {
                for (int i = 0; i < kUniqueHeaderSize; i++)
                {
                    if (sUniqueHeader[i] != '*' && sUniqueHeader[i] != header[i])
                    {
                        err = kResErrBadFormat;
                        break;
                    }
                }

                if (err == 0)
                {
                    signed short version = ((header[kMajorVersionPos] - '0') << 8) | (header[kMinorVersionPos] - '0');
                    if (version != kIFFVersion2_0)
                    {
                        if (version == kIFFVersion2_5)
                        {
                            mapOffset = header[kMapOffsetPos] << 24;
                            mapOffset |= header[kMapOffsetPos + 1] << 16;
                            mapOffset |= header[kMapOffsetPos + 2] << 8;
                            mapOffset |= header[kMapOffsetPos + 3];
                            fMapOffset = mapOffset;
                        }
                        else
                        {
                            err = kResErrBadFormat;
                        }
                    }
                }
            }

            if (err != 0)
            {
                MemFile::Close();
            }
        }
    } while (0);

    if (err != 0)
    {
        return err;
    }

    fResMap = new IFFResMap;
    if (mapOffset != 0)
    {
        if (GetBlockHeader(&temheader, mapOffset) == 0 && !(temheader.fFlags & kIFFFlagFreeBlock) &&
            temheader.fType == 'rsmp')
        {
            newspot = fResMap->MakeNewNode(temheader.fType);
            newspot->fID = temheader.fID;
            newspot->fFlags = temheader.fFlags;
            newspot->fFileoffset = mapOffset;
            newspot->fName = StackString<64>(temheader.fName);
            newspot->fHandle = NULL;

            int err = LoadNode(newspot, NULL, temheader.fType);
            Memory::HandleNode* h = newspot->fHandle;
            if (err == 0 && h != NULL)
            {
                newspot->fHandle = NULL;
                ReconLoadObject(fResMap, h, 'rsmp', NULL);
                Memory::HFree(h);
                newspot = fResMap->GetNode('rsmp', 0, NULL);
                if (newspot)
                {
                    fResMap->RemoveAllNodes();
                    mapOffset = 0;
                }
            }
            else
            {
                mapOffset = 0;
            }
        }
        else
        {
            mapOffset = 0;
            err = kResErrAlreadyOpen;
        }
    }

    if (err != 0)
    {
        return err;
    }

    if (mapOffset == 0)
    {
        theoffset = kUniqueHeaderSize;
        while (GetBlockHeader(&temheader, theoffset) == 0)
        {
            if (temheader.fSize < kIFFHeaderSize || temheader.fSize > kMaxBlockSize)
            {
                break;
            }

            if (temheader.fFlags & kIFFFlagFreeBlock)
            {
                fResMap->AddToFragSize(temheader.fSize);
            }
            else
            {
                newspot = fResMap->MakeNewNode(temheader.fType);
                if (newspot)
                {
                    newspot->fID = temheader.fID;
                    newspot->fFlags = temheader.fFlags;
                    newspot->fSavedFlags = temheader.fFlags;
                    newspot->fFileoffset = theoffset;
                    newspot->fName = StackString<64>(temheader.fName);
                    newspot->fHandle = NULL;
                }
            }
            theoffset += temheader.fSize;
        }
    }

    fResMap->RemoveAllNodesOfType('BHAV');
    fResMap->RemoveAllNodesOfType('TREE');
    fResMap->RemoveAllNodesOfType('POSI');
    fResMap->RemoveAllNodesOfType('TPRP');
    fResMap->RemoveAllNodesOfType('rsmp');

    fChanged = false;
    return 0;
}

int IFFResFile2::Create(const StringBuffer& name)
{
    if (ValidFile())
    {
        return kResErrAlreadyOpen;
    }

    int err = MemFile::Create(name);
    if (err != 0)
    {
        return err;
    }

    MemFile temp;
    temp.Open(name);
    err = WriteHeader(&temp, 0);
    temp.Close();
    return err;
}

int IFFResFile2::WriteHeader(MemFile* file, int mapOffset)
{
    int err;
    unsigned char header[kUniqueHeaderSize];
    if (fMapOffset != 0)
    {
        int old = fMapOffset;
        fMapOffset = 0;
        err = InvalBlockHeader(old);
        fMapOffset = old;

        if (err != 0)
        {
            return err;
        }
    }

    for (int i = 0; i < kUniqueHeaderSize; i++)
    {
        header[i] = sUniqueHeader[i];
    }
    header[kMajorVersionPos] = '2';
    header[kMinorVersionPos] = '5';
    header[kMapOffsetPos] = mapOffset >> 24;
    header[kMapOffsetPos + 1] = mapOffset >> 16;
    header[kMapOffsetPos + 2] = mapOffset >> 8;
    header[kMapOffsetPos + 3] = mapOffset;

    int size = kUniqueHeaderSize;
    err = file->SetPos(0);
    if (err != 0)
    {
        return err;
    }

    err = file->WriteBlock(header, &size);
    if (err != 0)
    {
        return err;
    }

    MemFile::Flush();
    fMapOffset = mapOffset;
    if (file == static_cast<MemFile*>(this))
    {
        fChanged = true;
    }

    return 0;
}

int IFFResFile2::Delete(const StringBuffer& name)
{
    if (ValidFile())
    {
        return kResErrAlreadyOpen;
    }
    return MemFile::Delete(name);
}

int IFFResFile2::Close()
{
    CHECK_FILE_OPEN(return GetError());

    int err = 0;
    if (Writable() && fChanged)
    {
        Update();
        err = fLastError;
    }

    if (err == 0 && Writable() && fMapOffset == 0 && fChanged && !fOptimizeTarget &&
        fResMap->GetFragSize() >= kDefragThreshold)
    {
        err = Defrag();
    }

    if (Writable() && err == 0 && fChanged)
    {
        fResMap->RemoveAllNodesOfType('rsmp');
        if (fResMap->GetNode('rsmp', 0, NULL) == NULL)
        {
            Memory::HandleNode* h = ReconSaveObject(fResMap, 'rsmp', 0);
            if (h != NULL)
            {
                StackString<64> n("");
                Add(h, 'rsmp', 0, n, true);
                if (fLastError == 0)
                {
                    Write(h);
                    if (fLastError == 0)
                    {
                        IFFResNode* node = fResMap->GetNode('rsmp', 0, NULL);
                        if (node != NULL && node->fFileoffset != -1)
                        {
                            WriteHeader(this, node->fFileoffset);
                        }
                    }
                }
            }
        }
    }

    fResMap->FreeAllHandles();
    fResMap->RemoveAllNodes();
    SAFE_DELETE(fResMap);

    err = MemFile::Close();
    SetError(err);
    return err;
}

int IFFResFile2::CloseForReopen()
{
    fSuspendedName = new StackString<kMaxPathLength>;
    MemFile::GetFileName(*fSuspendedName);
    int err = Close();
    return err;
}

int IFFResFile2::Reopen()
{
    StackString<kMaxPathLength> name(*fSuspendedName);
    delete fSuspendedName;
    int err = 0;
    fSuspendedName = NULL;
    if (name.length() == 0)
    {
        return kResErrFailed;
    }

    err = Open(name);
    fLastNewBlockOffset = 0;
    return err;
}

void IFFResFile2::Update()
{
    int err;
    IFFResMap* c;
    int numtypes;
    char path[kMaxPathLength];

    CHECK_FILE_OPEN(return);

    c = fResMap;
    err = 0;
    numtypes = c->CountTypes();
    for (; numtypes >= 1; numtypes--)
    {
        unsigned int type = c->GetIndexedType(numtypes);
        int numres = c->CountNodes(type);
        for (; numres >= 1; numres--)
        {
            IFFResNode* res = c->GetIndNode(type, numres, NULL);
            if (res->fFileoffset == -1)
            {
                Write(res->fHandle);
                if (err == 0)
                {
                    err = GetError();
                }
            }
        }
    }

    if (err == 0)
    {
        err = MemFile::Flush();
    }
    SetError(err);
}

bool IFFResFile2::Writable() { return MemFile::Writable(); }

void IFFResFile2::GetFileName(StringBuffer& name) { MemFile::GetFileName(name); }

bool IFFResFile2::ValidFile() { return MemFile::ValidFile(); }

signed short IFFResFile2::CountTypes()
{
    CHECK_FILE_OPEN(return 0);

    return fResMap->CountTypes();
}

int IFFResFile2::GetIndType(short index)
{
    CHECK_FILE_OPEN(return 0);

    int type = fResMap->GetIndexedType(index);
    if (type == 0)
    {
        SetError(kResErrTypeNotFound);
    }

    return type;
}

signed short IFFResFile2::Count(int type)
{
    CHECK_FILE_OPEN(return 0);

    return fResMap->CountNodes(type);
}

Memory::HandleNode* IFFResFile2::GetByIDAndLanguage(int type, short id, char langCode, void (*Swizzler)(void*, int))
{
    CHECK_FILE_OPEN(return NULL);

    IFFResNode* rc = fResMap->GetNodeWithLanguage(type, id, langCode, Swizzler);
    if (rc == NULL)
    {
        if (!ValidFile())
        {
            SetError(kResErrNotOpen);
        }
        else
        {
            SetError(kResErrResourceNotFound);
        }

        return NULL;
    }

    SetError(LoadNode(rc, Swizzler, type));
    return rc->fHandle;
}

Memory::HandleNode* IFFResFile2::GetByID(int type, short id, void (*Swizzler)(void*, int))
{ return GetByIDAndLanguage(type, id, 0, Swizzler); }

Memory::HandleNode* IFFResFile2::GetByName(int type, const StringBuffer& name, void (*Swizzler)(void*, int))
{
    IFFResNode* spot;
    CHECK_FILE_OPEN(return NULL);

    if (name.length() == 0)
    {
        SetError(kResErrHandleNotFound);
        return NULL;
    }

    spot = fResMap->GetNode(type, StackString<64>(name), Swizzler);
    if (spot)
    {
        SetError(LoadNode(spot, Swizzler, type));
        return spot->fHandle;
    }

    SetError(kResErrHandleNotFound);
    return NULL;
}

Memory::HandleNode* IFFResFile2::GetByIndex(int type, short index, void (*Swizzler)(void*, int))
{
    CHECK_FILE_OPEN(return NULL);

    IFFResNode* rc = fResMap->GetIndNode(type, index, Swizzler);
    if (rc == NULL)
    {
        if (!ValidFile())
        {
            SetError(kResErrNotOpen);
        }
        else
        {
            SetError(kResErrResourceNotFound);
        }

        return NULL;
    }

    SetError(LoadNode(rc, Swizzler, type));
    return rc->fHandle;
}

void IFFResFile2::GetName(Memory::HandleNode* res, StringBuffer& name)
{
    unsigned int type;
    CHECK_FILE_OPEN(return);

    IFFResNode* rc = fResMap->GetNode(res, &type, NULL);
    if (rc)
    {
        name.copy(rc->fName);
    }
    else
    {
        name.erase();
        SetError(kResErrResourceNotFound);
    }
}

char IFFResFile2::GetLanguage(Memory::HandleNode* res)
{
    unsigned int type;
    CHECK_FILE_OPEN(return 0);

    IFFResNode* rc = fResMap->GetNode(res, &type, NULL);
    if (rc)
    {
        return ::GetLanguage(rc->fFlags);
    }

    SetError(kResErrResourceNotFound);
    return 0;
}

int IFFResFile2::GetResType(Memory::HandleNode* res)
{
    unsigned int type;
    CHECK_FILE_OPEN(return 0);

    IFFResNode* rc = fResMap->GetNode(res, &type, NULL);
    if (rc)
    {
        return type;
    }

    SetError(kResErrResourceNotFound);
    return 0;
}

void IFFResFile2::GetID(Memory::HandleNode* res, short* id)
{
    unsigned int type;
    CHECK_FILE_OPEN(return);

    IFFResNode* rc = fResMap->GetNode(res, &type, NULL);
    if (rc)
    {
        *id = rc->fID;
    }
    else
    {
        SetError(kResErrResourceNotFound);
    }
}

void IFFResFile2::GetIndex(Memory::HandleNode*, short* index)
{
    CHECK_FILE_OPEN(return);

    SetError(kResErrNotSupported);
    *index = 0;
}

void IFFResFile2::FindUniqueName(int resType, StringBuffer& name)
{
    IFFResNode* spot;
    CHECK_FILE_OPEN(return);

    StackString<64> startname;
    startname.copy(name);
    int modifier = 0;
    bool unique = false;
    while (!unique)
    {
        unique = true;
        spot = fResMap->GetNode(resType, StackString<64>(name), NULL);
        if (spot)
        {
            unique = false;
            name.copy(startname);
            name.appendNum(modifier);
            modifier++;
        }
    }
}

signed short IFFResFile2::FindUniqueID(int rType)
{
    CHECK_FILE_OPEN(return 0);

    signed short highestid = fResMap->GetHighestID(rType, kUniqueIDBase);
    return highestid + 1;
}

void IFFResFile2::Detach(Memory::HandleNode* res)
{
    unsigned int type;
    CHECK_FILE_OPEN(return);

    IFFResNode* rc = fResMap->GetNode(res, &type, NULL);
    if (rc)
    {
        if (rc->fFileoffset == -1)
        {
            Write(res);
        }

        rc->fHandle = NULL;
        rc->fFlags = rc->fSavedFlags;
        SetError(0);
    }
    else
    {
        SetError(kResErrHandleNotFound);
    }
}

void IFFResFile2::Load(Memory::HandleNode*)
{
    CHECK_FILE_OPEN(return);

    SetError(kResErrNotSupported);
}

bool IFFResFile2::IsLittleEndian(Memory::HandleNode* res)
{
    unsigned int type;
    CHECK_FILE_OPEN(return true);

    IFFResNode* rc = fResMap->GetNode(res, &type, NULL);
    if (rc)
    {
        SetError(0);
        return (rc->fFlags & kIFFFlagLittleEndian) != 0;
    }

    SetError(kResErrHandleNotFound);
    return true;
}

void IFFResFile2::SetID(Memory::HandleNode* res, short id)
{
    StackString<64> oldName;
    GetName(res, oldName);
    char lang = GetLanguage(res);
    if (fLastError == 0)
    {
        SetInfo(res, id, oldName, lang);
    }
}

void IFFResFile2::AddWithLanguage(Memory::HandleNode* theHandle,
                                  int rType,
                                  short rID,
                                  const StringBuffer& rName,
                                  char langCode,
                                  bool littleEndian)
{
    CHECK_FILE_OPEN(return);

    if (!ValidFile())
    {
        SetError(kResErrNotOpen);
        return;
    }

    if (!Writable())
    {
        SetError(kResErrNotWritable);
        return;
    }

    IFFResNode* spot = fResMap->GetNodeWithLanguage(rType, rID, langCode, NULL);
    if (spot)
    {
        if (spot->fHandle == theHandle)
        {
            spot->fHandle = NULL;
        }
        int err = LowLevelRemove(spot);
        if (err)
        {
            SetError(err);
            return;
        }

        MemFile::Flush();
    }
    else
    {
        spot = fResMap->MakeNewNode(rType);
    }

    spot->fID = rID;
    if (littleEndian)
    {
        spot->fFlags = kIFFFlagLittleEndian;
    }
    else
    {
        spot->fFlags = 0;
    }
    SetLanguage(&spot->fFlags, langCode);
    spot->fSavedFlags = 0;
    spot->fHandle = theHandle;
    spot->fName.copy(rName);
    spot->fFileoffset = -1;
}

void IFFResFile2::Add(Memory::HandleNode* h, int type, short id, const StringBuffer& name, bool littleEndian)
{ AddWithLanguage(h, type, id, name, 0, littleEndian); }

void IFFResFile2::Write(Memory::HandleNode* res)
{
    int size;
    unsigned int type;
    IFFHeader newheader;
    CHECK_FILE_OPEN(return);

    if (!ValidFile())
    {
        SetError(kResErrNotOpen);
        return;
    }

    if (!Writable())
    {
        SetError(kResErrNotWritable);
        return;
    }

    IFFResNode* rc = fResMap->GetNode(res, &type, NULL);
    if (!rc)
    {
        SetError(kResErrHandleNotFound);
        return;
    }

    SetError(0);
    size = Memory::HGetSize(res);
    if (rc->fFileoffset != -1)
    {
        GetBlockHeader(&newheader, rc->fFileoffset);
        if (newheader.fSize != size + kIFFHeaderSize)
        {
            InvalBlockHeader(rc->fFileoffset);
            NewBlockHeader(&newheader, size, &rc->fFileoffset);
        }
    }
    else
    {
        NewBlockHeader(&newheader, size, &rc->fFileoffset);
    }

    newheader.fType = type;
    newheader.fID = rc->fID;
    newheader.fFlags = rc->fFlags;
    newheader.SetName(rc->fName);

    int err = SetBlockHeader(&newheader, rc->fFileoffset);
    if (err)
    {
        SetError(err);
        return;
    }

    err = MemFile::SetPos(rc->fFileoffset + kIFFHeaderSize);
    if (err)
    {
        SetError(err);
        return;
    }

    unsigned char* data = Memory::HLock(res);
    err = MemFile::WriteBlock(data, &size);
    Memory::HUnlock(res);
    if (err)
    {
        SetError(err);
        return;
    }

    if (err == 0)
    {
        rc->fSavedFlags = rc->fFlags;
    }

    MemFile::Flush();
}

void IFFResFile2::Remove(Memory::HandleNode* res)
{
    unsigned int type;
    CHECK_FILE_OPEN(return);

    if (!Writable())
    {
        SetError(kResErrNotWritable);
        return;
    }

    IFFResNode* spot = fResMap->GetNode(res, &type, NULL);
    if (spot)
    {
        int err = LowLevelRemove(spot);
        if (err)
        {
            SetError(err);
        }
        else
        {
            fResMap->RemoveNode(spot);
        }
    }
    else
    {
        SetError(kResErrHandleNotFound);
    }

    MemFile::Flush();
}

void IFFResFile2::SetInfo(Memory::HandleNode* res, short id, const StringBuffer& name, char)
{
    unsigned int type;
    IFFHeader header;
    CHECK_FILE_OPEN(return);

    IFFResNode* spot = fResMap->GetNode(res, &type, NULL);
    if (spot)
    {
        bool changed = false;
        if (spot->fID != id)
        {
            changed = true;
            spot->fID = id;
        }
        if (name.compare(spot->fName))
        {
            spot->fName.copy(name);
            changed = true;
        }

        if (changed && spot->fFileoffset != -1)
        {
            int err = GetBlockHeader(&header, spot->fFileoffset);
            if (err == 0)
            {
                header.fID = spot->fID;
                header.SetName(spot->fName);
                SetBlockHeader(&header, spot->fFileoffset);
            }
            SetError(err);
        }
    }
    else
    {
        SetError(kResErrHandleNotFound);
    }

    MemFile::Flush();
}

int IFFResFile2::LoadNode(IFFResNode* rc, void (*Swizzle)(void*, int), int type)
{
    IFFHeader header;
    if (rc->fHandle == NULL)
    {
        int err = GetBlockHeader(&header, rc->fFileoffset);
        if (err)
        {
            return err;
        }

        int size = header.fSize - kIFFHeaderSize;
        if (size < 0 || size > kMaxBlockSize)
        {
            return -1;
        }
        if (header.fType != type)
        {
            return -1;
        }

        rc->fHandle = Memory::HAlloc_nodbg(size);
        if (!rc->fHandle)
        {
            return Memory::Error();
        }

        err = MemFile::SetPos(rc->fFileoffset + kIFFHeaderSize);
        if (err)
        {
            return err;
        }

        unsigned char* data = Memory::HLock(rc->fHandle);
        if (!data)
        {
            return Memory::Error();
        }

        err = MemFile::ReadBlock(data, &size);
        if (err)
        {
            Memory::HFree(rc->fHandle);
            rc->fHandle = NULL;
            return err;
        }

        bool bigEndian = (rc->fSavedFlags & kIFFFlagLittleEndian) == 0;
        if (bigEndian != kIsBigEndian && Swizzle)
        {
            Swizzle(data, size);
            if (kIsBigEndian)
            {
                rc->fFlags &= ~kIFFFlagLittleEndian;
            }
            else
            {
                rc->fFlags |= kIFFFlagLittleEndian;
            }
        }
        Memory::HUnlock(rc->fHandle);
    }

    return 0;
}

int IFFResFile2::LowLevelRemove(IFFResNode* spot)
{
    if (spot->fFileoffset != -1)
    {
        int err = InvalBlockHeader(spot->fFileoffset);
        if (err)
        {
            return err;
        }
    }

    if (spot->fHandle)
    {
        Memory::HFree(spot->fHandle);
    }
    spot->fHandle = NULL;

    return 0;
}

int IFFResFile2::InvalBlockHeader(int fileoffset)
{
    IFFHeader header;
    int err = GetBlockHeader(&header, fileoffset);
    if (err)
    {
        return err;
    }

    header.fFlags |= kIFFFlagFreeBlock;
    header.fType = 'XXXX';
    fResMap->AddToFragSize(header.fSize);
    return SetBlockHeader(&header, fileoffset);
}

int IFFResFile2::NewBlockHeader(IFFHeader* header, unsigned int datasize, int* fileoffset)
{
    int err;
    int filesize;

    fChanged = true;
    if (fMapOffset != 0)
    {
        err = WriteHeader(this, 0);
        if (err)
        {
            return err;
        }
    }

    int newsize = datasize + kIFFHeaderSize;
    if (fLastNewBlockOffset > 0)
    {
        *fileoffset = fLastNewBlockOffset;
    }
    else
    {
        *fileoffset = kUniqueHeaderSize;
    }

    IFFHeader nextheader;
    while (GetBlockHeader(header, *fileoffset) == 0)
    {
        fLastNewBlockOffset = *fileoffset;
        if (header->fFlags & kIFFFlagFreeBlock)
        {
            bool diff = false;
            while (GetBlockHeader(&nextheader, *fileoffset + header->fSize) == 0 &&
                   (nextheader.fFlags & kIFFFlagFreeBlock))
            {
                diff = true;
                header->fSize += nextheader.fSize;
            }
            if (diff)
            {
                err = SetBlockHeader(header, *fileoffset);
                if (err)
                {
                    return err;
                }
            }

            if (header->fSize == newsize)
            {
                fResMap->AddToFragSize(-newsize);
                return 0;
            }

            if (header->fSize >= newsize + kIFFHeaderSize)
            {
                nextheader.fType = 'XXXX';
                nextheader.fSize = header->fSize - newsize;
                nextheader.fFlags = kIFFFlagFreeBlock;
                err = SetBlockHeader(&nextheader, *fileoffset + newsize);
                if (err)
                {
                    return err;
                }

                header->fSize = newsize;
                err = SetBlockHeader(header, *fileoffset);
                if (err)
                {
                    return err;
                }

                fResMap->AddToFragSize(-newsize);
                return 0;
            }
        }
        *fileoffset += header->fSize;
    }

    err = MemFile::GetFileSize(&filesize);
    if (err)
    {
        return err;
    }

    fLastNewBlockOffset = *fileoffset;
    header->fType = 'XXXX';
    header->fSize = newsize;
    header->fFlags = kIFFFlagFreeBlock;
    header->SetName(StackString<64>(NULL));
    return SetBlockHeader(header, *fileoffset);
}

int IFFResFile2::GetBlockHeader(IFFHeader* header, int fileoffset)
{
    int size = kIFFHeaderSize;
    int err = MemFile::SetPos(fileoffset);
    if (err)
    {
        return err;
    }

    err = MemFile::ReadBlock(header, &size);
    if (err)
    {
        return err;
    }

    header->Swizzle();
    return 0;
}

int IFFResFile2::SetBlockHeader(IFFHeader* header, int fileoffset)
{
    int err;
    fChanged = true;
    if (fMapOffset != 0)
    {
        err = WriteHeader(this, 0);
        if (err)
        {
            return err;
        }
    }

    err = MemFile::SetPos(fileoffset);
    if (err)
    {
        return err;
    }

    int size = kIFFHeaderSize;
    header->Swizzle();
    err = MemFile::WriteBlock(header, &size);
    header->Swizzle();
    return err;
}

int IFFResFile2::MoveBlock(unsigned int theoffset,
                           unsigned int vacSize,
                           unsigned int blockSize,
                           unsigned char* temBuffer)
{
    int src;
    if (vacSize == 0)
    {
        return 0;
    }

    src = theoffset;
    int dest = theoffset - vacSize;
    int remainingSize = blockSize;
    while (remainingSize > 0)
    {
        int currentSize = kDefragBufferSize;
        if (remainingSize < currentSize)
        {
            currentSize = remainingSize;
        }

        int err = MemFile::SetPos(src);
        if (err)
        {
            return err;
        }

        err = MemFile::ReadBlock(temBuffer, &currentSize);
        if (err)
        {
            return err;
        }

        err = MemFile::SetPos(dest);
        if (err)
        {
            return err;
        }

        err = MemFile::WriteBlock(temBuffer, &currentSize);
        if (err)
        {
            return err;
        }

        src += currentSize;
        dest += currentSize;
        remainingSize -= currentSize;
    }

    return 0;
}

int IFFResFile2::Defrag()
{
    IFFHeader header;
    unsigned int theoffset;
    unsigned int vacSize;
    unsigned char* temBuffer = new unsigned char[kDefragBufferSize];
    if (temBuffer == NULL)
    {
        return kResErrOutOfMemory;
    }

    theoffset = kUniqueHeaderSize;
    vacSize = 0;
    while (GetBlockHeader(&header, theoffset) == 0)
    {
        if (header.fFlags & kIFFFlagFreeBlock)
        {
            vacSize += header.fSize;
        }
        else if (header.fType == 'rsmp')
        {
            vacSize += header.fSize;
        }
        else
        {
            int err = MoveBlock(theoffset, vacSize, header.fSize, temBuffer);
            if (err)
            {
                return err; // POTENTIAL RETAIL BUG: leaks temBuffer
            }

            bool updated = fResMap->UpdateOffset(theoffset, vacSize);
            E_ASSERT(updated);
        }
        theoffset += header.fSize;
    }

    delete[] temBuffer;
    MemFile::SetFileSize(theoffset - vacSize);
    fLastNewBlockOffset = -1;
    fResMap->SetFragSize(0);
    return 0;
}

int IFFBehResFile::Open(const StringBuffer& path)
{
    bool isBehaviorFilePresent;
    IFFHeader temheader;
    IFFResNode* newspot;
    int theoffset;
    int err;

    if (ValidFile())
    {
        return kResErrAlreadyOpen;
    }

    isBehaviorFilePresent = false;
    int mapOffset = 0;
    do
    {
        StackString<kMaxFileNameLength> nameOnly;
        StackString<kMaxExtensionLength> ext;
        ExtractExtension(path, nameOnly, ext);
        nameOnly.append(".xml", -1);

        err = MemFile::Open(path);
        if (err)
        {
            err = MemFile::Open(nameOnly);
        }
        else
        {
            isBehaviorFilePresent = true;
        }

        if (err == 0)
        {
            unsigned char header[kUniqueHeaderSize];
            int size = kUniqueHeaderSize;
            err = MemFile::SetPos(0);
            if (err == 0)
            {
                err = MemFile::ReadBlock(header, &size);
            }

            if (err == 0)
            {
                for (int i = 0; i < kUniqueHeaderSize; i++)
                {
                    if (sUniqueHeader[i] != '*' && sUniqueHeader[i] != header[i])
                    {
                        err = kResErrBadFormat;
                        break;
                    }
                }

                if (err == 0)
                {
                    signed short version = ((header[kMajorVersionPos] - '0') << 8) | (header[kMinorVersionPos] - '0');
                    if (version != kIFFVersion2_0)
                    {
                        if (version == kIFFVersion2_5)
                        {
                            mapOffset = header[kMapOffsetPos] << 24;
                            mapOffset |= header[kMapOffsetPos + 1] << 16;
                            mapOffset |= header[kMapOffsetPos + 2] << 8;
                            mapOffset |= header[kMapOffsetPos + 3];
                            fMapOffset = mapOffset;
                        }
                        else
                        {
                            err = kResErrBadFormat;
                        }
                    }
                }
            }

            if (err != 0)
            {
                MemFile::Close();
            }
        }
    } while (0);

    if (err != 0)
    {
        return err;
    }

    fResMap = new IFFResMap;
    if (mapOffset != 0)
    {
        if (GetBlockHeader(&temheader, mapOffset) == 0 && !(temheader.fFlags & kIFFFlagFreeBlock) &&
            temheader.fType == 'rsmp')
        {
            newspot = fResMap->MakeNewNode(temheader.fType);
            newspot->fID = temheader.fID;
            newspot->fFlags = temheader.fFlags;
            newspot->fFileoffset = mapOffset;
            newspot->fName = StackString<64>(temheader.fName);
            newspot->fHandle = NULL;

            int err = LoadNode(newspot, NULL, temheader.fType);
            Memory::HandleNode* h = newspot->fHandle;
            if (err == 0 && h != NULL)
            {
                newspot->fHandle = NULL;
                ReconLoadObject(fResMap, h, 'rsmp', NULL);
                Memory::HFree(h);
                newspot = fResMap->GetNode('rsmp', 0, NULL);
                if (newspot)
                {
                    fResMap->RemoveAllNodes();
                    mapOffset = 0;
                }
            }
            else
            {
                mapOffset = 0;
            }
        }
        else
        {
            mapOffset = 0;
            err = kResErrAlreadyOpen;
        }
    }

    if (err != 0)
    {
        return err;
    }

    if (mapOffset == 0)
    {
        theoffset = kUniqueHeaderSize;
        while (GetBlockHeader(&temheader, theoffset) == 0)
        {
            if (temheader.fSize < kIFFHeaderSize || temheader.fSize > kMaxBlockSize)
            {
                break;
            }

            if (temheader.fFlags & kIFFFlagFreeBlock)
            {
                fResMap->AddToFragSize(temheader.fSize);
            }
            else
            {
                newspot = fResMap->MakeNewNode(temheader.fType);
                if (newspot)
                {
                    newspot->fID = temheader.fID;
                    newspot->fFlags = temheader.fFlags;
                    newspot->fSavedFlags = temheader.fFlags;
                    newspot->fFileoffset = theoffset;
                    newspot->fName = StackString<64>(temheader.fName);
                    newspot->fHandle = NULL;
                }
            }
            theoffset += temheader.fSize;
        }
    }

    if (Writable() && !isBehaviorFilePresent)
    {
        RefreshBufferWithBehavior();
    }

    fResMap->RemoveAllNodesOfType('rsmp');
    fChanged = false;
    return 0;
}

unsigned int IFFBehResFile::IFFNodeSize(unsigned short nodes, unsigned int resType)
{
    unsigned int treeSize = 0;
    IFFHeader header;
    for (unsigned short i = 1; i <= nodes; i++)
    {
        IFFResNode* rc = fResMap->GetIndNode(resType, i, NULL);
        if (rc && GetBlockHeader(&header, rc->fFileoffset) == 0)
        {
            treeSize += header.fSize;
        }
    }

    return treeSize;
}

void IFFBehResFile::RefreshBufferWithBehavior()
{
    static const int kNumResTypes = 4;
    unsigned int resTypeArray[kNumResTypes] = { 'BHAV', 'TREE', 'POSI', 'TPRP' };
    int resTypeCount = fResMap->CountTypes();
    eastl::vector<unsigned int, eastl::allocator> removeResTypes;

    for (int i = 1; i <= resTypeCount; i++)
    {
        unsigned int resType = fResMap->GetIndexedType(i);
        bool matchType = false;
        for (int j = 0; j < kNumResTypes; j++)
        {
            if (resType == resTypeArray[j])
            {
                matchType = true;
                break;
            }
        }

        if (!matchType)
        {
            removeResTypes.push_back(resType);
        }
    }

    for (unsigned int* removeIter = removeResTypes.begin(); removeIter != removeResTypes.end(); removeIter++)
    {
        fResMap->RemoveAllNodesOfType(*removeIter);
    }
    removeResTypes.clear();

    unsigned int behBuffSize = 0;
    for (int i = 0; i < kNumResTypes; i++)
    {
        unsigned int res = resTypeArray[i];
        unsigned short nodeCount = fResMap->CountNodes(res);
        behBuffSize += IFFNodeSize(nodeCount, res);
    }

    int err = MemFile::SetPos(kUniqueHeaderSize);
    unsigned char* buff =
        (unsigned char*)MainHeap()->MallocAlignedWrapper(behBuffSize + kUniqueHeaderSize, kBufferAlign, 0, 0);

    unsigned char fileheader[kUniqueHeaderSize];
    for (int i = 0; i < kUniqueHeaderSize; i++)
    {
        fileheader[i] = sUniqueHeader[i];
    }
    fileheader[kMajorVersionPos] = '2';
    fileheader[kMinorVersionPos] = '5';
    fileheader[kMapOffsetPos] = 0;
    fileheader[kMapOffsetPos + 1] = 0;
    fileheader[kMapOffsetPos + 2] = 0;
    fileheader[kMapOffsetPos + 3] = 0;
    memcpy(buff, fileheader, sizeof(fileheader));

    int offset = kUniqueHeaderSize;
    IFFHeader header;
    for (int i = 0; i < kNumResTypes; i++)
    {
        unsigned int res = resTypeArray[i];
        int nodeCount = fResMap->CountNodes(res);
        for (unsigned short j = 1; j <= nodeCount; j++)
        {
            IFFResNode* rc = fResMap->GetIndNode(res, j, NULL);
            if (!rc)
            {
                continue;
            }

            err = LoadNode(rc, NULL, res);
            if (err || !rc->fHandle)
            {
                continue;
            }

            err = GetBlockHeader(&header, rc->fFileoffset);
            if (err)
            {
                continue;
            }

            header.Swizzle();
            memcpy(buff + offset, &header, kIFFHeaderSize);
            rc->fFileoffset = offset;
            offset += kIFFHeaderSize;
            memcpy(buff + offset, rc->fHandle->ptr, rc->fHandle->allocSize);
            offset += rc->fHandle->allocSize;
        }
    }

    err = MemFile::SetFileSize(0);
    err = MemFile::WriteBlock(buff, &offset);
    MainHeap()->Free(buff);

    StackString<kMaxFileNameLength> name;
    StackString<kMaxFileNameLength> nameOnly;
    StackString<kMaxExtensionLength> ext;
    GetFileName(name);
    ExtractExtension(name, nameOnly, ext);
    nameOnly.append(".xml", -1);

    MemFile::SetFileName(nameOnly);
    err = MemFile::Flush();
    fResMap->RemoveAllNodes();
    err = MemFile::Close();
    err = Open(nameOnly);
}
