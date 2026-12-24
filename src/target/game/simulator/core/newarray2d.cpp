#include "target/game/simulator/core/newarray2d.h"
#include "common/base/core/e_debug.h"

#include "target/game/simulator/core/resfile.h"
#include "target/game/simulator/core/recon.h"
#include "target/game/simulator/utility/mhandle.h"
#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/utility/swizzle.h"
#include "common/base/e_standard_heap.h"
#include "common/base/stdio/ea_printf.h"
#include <string.h>

void* _Default2dArrayAlloc(unsigned int size);
_c2DArray* _c2DArray::sArrayList = NULL;
void* (*_c2DArray::m_pfnAlloc)(unsigned int) = (void* (*)(unsigned int))_Default2dArrayAlloc;
void _Default2dArrayFree(void* p);
void (*_c2DArray::m_pfnFree)(void*) = (void (*)(void*))_Default2dArrayFree;
static void (*sCurEntrySwizzle)(void*, int);

static const int kMinRepeatRun = 8;
static const int kRunLengthMask = 0x7FFF;
static const int kRepeatRunFlag = 0x8000;

void* _Default2dArrayAlloc(unsigned int size) { return MainHeap()->MallocWrapper(size, 0); }

void _Default2dArrayFree(void* p) { MainHeap()->Free(p); }

int _c2DArray::ReadFromDisk(iResFile* pFile, int rType, short id, void (*swizzle)(void*, int))
{
    int size;
    Memory::HandleNode* tmphandle;
    unsigned char* data;

    sCurEntrySwizzle = swizzle;
    tmphandle = pFile->GetByID(rType, id, Swizzle);
    if (tmphandle == NULL)
    {
        return pFile->GetError();
    }

    data = Memory::HLock(tmphandle);
    signed short* header = (signed short*)data;
    size = header[0];

    if (size != 0)
    {
        signed short xsize = header[1];
        signed short ysize = header[2];
        fEntrySize = size;
        if (!SetSize(xsize, ysize))
        {
            return -1;
        }

        void* dataStart = data + xsize * 4 + 8;
        unsigned int dataSize = size * xsize * ysize;
        if (dataSize)
        {
            memcpy(*(void**)fData, dataStart, dataSize);
        }

        pFile->Release(tmphandle);
        return 0;
    }

    ReconBuffer rb(data, Memory::HGetSize(tmphandle), ReconBuffer::kReading, false);
    DoStream(&rb, false);
    return 0;
}

void _c2DArray::Swizzle(void*, int) {}

_c2DArray::_c2DArray(int entrySize, int xSize, int ySize, const BString& name)
{
    fData = NULL;
    fEntrySize = entrySize;
    fySize = -1;
    fxSize = -1;
    AddArray(this);
    SetName(name);
    SetSize(xSize, ySize);
    ClearBytes(0);
}

_c2DArray::~_c2DArray()
{
    if (fData)
    {
        GetFreeFn()(fData);
    }

    RemoveArray(this);
    fData = NULL;
    fEntrySize = 0;
    fySize = -1;
    fxSize = -1;
}

void _c2DArray::AddArray(_c2DArray* arr)
{
    arr->fNextArray = sArrayList;
    sArrayList = arr;
}

void _c2DArray::RemoveArray(const _c2DArray* arr)
{
    for (_c2DArray** srch = &sArrayList; *srch; srch = &(*srch)->fNextArray)
    {
        if (*srch == arr)
        {
            *srch = arr->fNextArray;
            return;
        }
    }
}

int _c2DArray::WriteToDisk(iResFile* pFile, int rType, short id, bool enableCompression)
{
    int size = fxSize * fySize * fEntrySize + 64;
    Memory::HandleNode* h = Memory::HAlloc_nodbg(size);
    if (h == NULL)
    {
        return kResErrOutOfMemory;
    }

    unsigned char* data = Memory::HLock(h);
    ReconBuffer rb2(data, size, ReconBuffer::kWriting, false);
    DoStream(&rb2, enableCompression);
    Memory::HUnlock(h);
    Memory::HSetSize_nodbg(h, rb2.GetPosition());

    StackString<64> resName;
    resName.copy(fName.c_str());
    pFile->Add(h, rType, id, resName, !kIsBigEndian);

    int err = pFile->GetError();
    if (err != 0)
    {
        Memory::HFree(h);
    }
    else
    {
        pFile->Write(h);
        err = pFile->GetError();
    }

    return err;
}

void _c2DArray::ClearBytes(signed char value)
{
    if (fxSize <= 0 || fySize <= 0)
    {
        return;
    }

    memset(*(void**)fData, value, fxSize * fySize * fEntrySize);
}

bool _c2DArray::SetSize(int newxSize, int newySize)
{
    E_ASSERT(newxSize >= 0);
    E_ASSERT(newySize >= 0);
    E_ASSERT(fEntrySize > 0);

    if (newySize == fySize && newxSize == fxSize && fData)
    {
        return true;
    }

    if (fData)
    {
        GetFreeFn()(fData);
    }

    fySize = newySize;
    fxSize = newxSize;
    if (newxSize <= 0 || newySize <= 0)
    {
        fData = NULL;
        return true;
    }

    int dataSize = newxSize * newySize * fEntrySize + newxSize * 4;
    fData = GetAllocFn()(dataSize);
    E_ASSERT(fData);
    if (fData)
    {
        ((char**)fData)[0] = (char*)fData + fxSize * 4;
        for (int count = 1; count < fxSize; count++)
        {
            ((char**)fData)[count] = ((char**)fData)[count - 1] + fySize * fEntrySize;
        }
    }

    return fData != NULL;
}

void _c2DArray::DoStream(ReconBuffer* r, bool compressionEnabledForWriting)
{
    int xSize;
    E_ASSERT(r->IsCounting());

    signed short placeHolder = 0;
    r->Recon16(&placeHolder, 1);
    signed short version = 0;
    r->Recon16(&version, 1);

    xSize = fxSize;
    int ySize = fySize;
    r->ReconInt(&xSize, 1);
    r->ReconInt(&ySize, 1);
    r->ReconInt(&fEntrySize, 1);
    int compressed = compressionEnabledForWriting;
    r->ReconInt(&compressed, 1);
    if (r->IsReading() && !SetSize(xSize, ySize))
    {
        return;
    }

    signed char* current = *(signed char**)fData;
    signed char* end = ((signed char**)fData)[fxSize - 1] + fySize * fEntrySize;

    if (compressed == 0)
    {
        r->Recon8(current, end - current);
        return;
    }

    if (r->IsWriting())
    {
        while (current < end)
        {
            signed char* test = current;
            int repCnt = 0;
            int size;
            bool isRepeatRun;

            while (test < end)
            {
                for (repCnt = 1; test + repCnt < end && test[repCnt] == test[0]; repCnt++) {}
                if (repCnt >= kMinRepeatRun)
                {
                    break;
                }

                test += repCnt;
            }

            if (test == current)
            {
                size = repCnt;
                isRepeatRun = true;
            }
            else
            {
                size = test - current;
                isRepeatRun = false;
            }

            if (size > kRunLengthMask)
            {
                size = kRunLengthMask;
            }

            signed short token = size | (isRepeatRun ? kRepeatRunFlag : 0);
            r->Recon16(&token, 1);
            if (isRepeatRun)
            {
                r->Recon8(current, 1);
            }
            else
            {
                r->Recon8(current, size);
            }

            if (r->GetPosition() & 1)
            {
                signed char dummy = 0;
                r->Recon8(&dummy, 1);
            }

            current += size;
        }
    }
    else
    {
        while (current < end)
        {
            signed short token;
            r->Recon16(&token, 1);

            bool isRepeatRun = (token & kRepeatRunFlag) != 0;
            unsigned short size = token & kRunLengthMask;
            if (isRepeatRun)
            {
                r->Recon8(current, 1);
                for (int i = 1; i < size; i++)
                {
                    current[i] = *current;
                }
            }
            else
            {
                r->Recon8(current, size);
            }

            if (r->GetPosition() & 1)
            {
                signed char dummy;
                r->Recon8(&dummy, 1);
            }

            current += size;
        }
    }
}

void _c2DArray::CopyFrom(const BString& name) { CopyFrom(GetArray(name)); }

void _c2DArray::CopyFrom(const _c2DArray* src)
{
    if (!src || src->fEntrySize != fEntrySize || fxSize != src->fxSize || fySize != src->fySize)
    {
        return;
    }

    int howmuch = fxSize * fySize * fEntrySize;
    if (howmuch > 0)
    {
        memmove(*(void**)fData, *(void**)src->fData, howmuch);
    }
}

void _c2DArray::GetName(BString& name) const { name = fName; }

void _c2DArray::FreeData()
{
    if (fData)
    {
        GetFreeFn()(fData);
        fData = NULL;
    }
}

_c2DArray* _c2DArray::GetArray(const BString& name)
{
    for (_c2DArray* srch = sArrayList; srch; srch = srch->fNextArray)
    {
        if (srch->fName == name)
        {
            return srch;
        }
    }
    return NULL;
}

_c2DArray* _c2DArray::GetLargestArray()
{
    _c2DArray* largest = NULL;
    int maxSize = 0;
    for (_c2DArray* srch = sArrayList; srch; srch = srch->fNextArray)
    {
        int size = srch->fxSize * srch->fySize * srch->fEntrySize + srch->fxSize * 4;
        if (!largest || size > maxSize)
        {
            largest = srch;
            maxSize = size;
        }
    }
    return largest;
}

int _c2DArray::GetTotalMemory()
{
    int total = 0;
    for (_c2DArray* srch = sArrayList; srch; srch = srch->fNextArray)
    {
        total += sizeof(*srch) + srch->fxSize * srch->fySize * srch->fEntrySize;
    }
    return total;
}

void _c2DArray::SetName(const BString& name)
{
    int cnt;
    bool found;
    char appendedName[512];

    RemoveArray(this);
    fName = name;

    cnt = 0;
    do
    {
        if (fName.length() == 0)
        {
            found = true;
        }
        else if (GetArray(fName) != NULL)
        {
            found = true;
        }
        else
        {
            found = false;
        }

        if (found)
        {
            Sprintf(appendedName, "%s%d", name.c_str(), cnt);
            fName = appendedName;
            cnt++;
        }
    } while (found);

    AddArray(this);
}
