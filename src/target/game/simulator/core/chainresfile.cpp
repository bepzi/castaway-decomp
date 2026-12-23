#include "target/game/simulator/core/chainresfile.h"
#include "target/game/simulator/core/mtobject.h"

ChainResFile::ChainResFile() {}

ChainResFile::~ChainResFile() {}

void ChainResFile::AddFile(iResFile* file)
{
    for (int ct = 0; ct < kMaxFiles; ct++)
    {
        if (!fFiles[ct].file)
        {
            fFiles[ct].file = file;
            fFiles[ct].prohibited = true;
            fFiles[ct].types.erase(fFiles[ct].types.begin(), fFiles[ct].types.end());
            break;
        }
    }
}

void ChainResFile::RemoveFile(const iResFile* file)
{
    bool found;
    do
    {
        found = false;
        for (int ct = 0; ct < kMaxFiles; ct++)
        {
            if (!found && fFiles[ct].file == file)
            {
                fFiles[ct].file = NULL;
                found = true;
            }

            if (found)
            {
                if (ct < kMaxFiles - 1)
                {
                    fFiles[ct] = fFiles[ct + 1];
                }
                else
                {
                    fFiles[ct].file = NULL;
                }
            }
        }
    } while (found);
}

signed short ChainResFile::CountFiles()
{
    int ct = 0;
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        ct++;
    }
    return ct;
}

iResFile* ChainResFile::GetFile(short index)
{
    int ct = 0;
    iResFile* found = NULL;
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        if (ct == index)
        {
            found = fFiles[_ct].file;
            break;
        }

        ct++;
    }

    return found;
}

int ChainResFile::Close()
{
    int err = 0;
    iResFile::SetError(0);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        int temErr = fFiles[_ct].file->Close();
        if (temErr)
        {
            err = temErr;
        }
    }

    return err;
}

int ChainResFile::CloseForReopen()
{
    int err = 0;
    iResFile::SetError(0);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        int temErr = fFiles[_ct].file->CloseForReopen();
        if (temErr)
        {
            err = temErr;
        }
    }

    return err;
}

int ChainResFile::Reopen()
{
    int err = 0;
    iResFile::SetError(0);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        int temErr = fFiles[_ct].file->Reopen();
        if (temErr)
        {
            err = temErr;
        }
    }

    return err;
}

void ChainResFile::Update()
{
    int err = 0;
    iResFile::SetError(0);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        if (fFiles[_ct].file->Writable())
        {
            fFiles[_ct].file->Update();
            int temErr = fFiles[_ct].file->GetError();
            if (temErr && !err)
            {
                err = temErr;
            }
        }
    }

    iResFile::SetError(err);
}

bool ChainResFile::Writable()
{
    iResFile::SetError(0);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        if (fFiles[_ct].file->Writable())
        {
            return true;
        }
    }
    return false;
}

bool ChainResFile::ValidFile()
{
    iResFile::SetError(0);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        if (fFiles[_ct].file->ValidFile())
        {
            return true;
        }
    }
    return false;
}

char ChainResFile::GetLanguage(Memory::HandleNode* res)
{
    iResFile::SetError(0);
    iResFile::SetError(kResErrHandleNotFound);
    char lang = 0;
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        lang = fFiles[_ct].file->GetLanguage(res);
        iResFile::SetError(fFiles[_ct].file->GetError());
        if (!fFiles[_ct].file->GetError())
        {
            break;
        }
    }

    return lang;
}

signed short ChainResFile::CountTypes()
{
    iResFile::SetError(0);
    eastl::vector<int, eastl::allocator> typeVector;
    BuildTypeVector(typeVector);
    return typeVector.size();
}

void ChainResFile::BuildTypeVector(eastl::vector<int, eastl::allocator>& typeVec)
{
    short typeCount;
    int type;
    int* i;
    bool found;

    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file != NULL; _ct++)
    {
        typeCount = fFiles[_ct].file->CountTypes();
        if (fFiles[_ct].file->GetError())
        {
            SetError(fFiles[_ct].file->GetError());
            typeCount = 0;
        }

        while (typeCount != 0)
        {
            type = fFiles[_ct].file->GetIndType(typeCount);
            found = false;
            for (i = typeVec.begin(); i != typeVec.end(); i++)
            {
                if (*i == type)
                {
                    found = true;
                    break;
                }
            }

            if (!found)
            {
                typeVec.push_back(type);
            }
            typeCount--;
        }
    }
}

int ChainResFile::GetIndType(short index)
{
    iResFile::SetError(0);
    eastl::vector<int, eastl::allocator> typeVec;
    BuildTypeVector(typeVec);
    if (index > 0 && index <= (int)typeVec.size())
    {
        return typeVec[index - 1];
    }
    return 0;
}

signed short ChainResFile::Count(int type)
{
    iResFile::SetError(0);
    int total = 0;
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        total += fFiles[_ct].file->Count(type);
        if (fFiles[_ct].file->GetError())
        {
            iResFile::SetError(fFiles[_ct].file->GetError());
            return 0;
        }
    }

    return total;
}

Memory::HandleNode* ChainResFile::GetByIDAndLanguage(int type, short id, char langCode, void (*Swizzler)(void*, int))
{
    iResFile::SetError(0);
    Memory::HandleNode* res = NULL;
    iResFile::SetError(kResErrResourceNotFound);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        res = fFiles[_ct].file->GetByIDAndLanguage(type, id, langCode, Swizzler);
        if (res)
        {
            break;
        }

        iResFile::SetError(fFiles[_ct].file->GetError());
    }

    if (res)
    {
        iResFile::SetError(0);
    }

    return res;
}

Memory::HandleNode* ChainResFile::GetByID(int type, short id, void (*cb)(void*, int))
{ return GetByIDAndLanguage(type, id, 0, cb); }

Memory::HandleNode* ChainResFile::GetByName(int type, const StringBuffer& name, void (*Swizzler)(void*, int))
{
    iResFile::SetError(0);
    Memory::HandleNode* res = NULL;
    iResFile::SetError(kResErrResourceNotFound);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        res = fFiles[_ct].file->GetByName(type, name, Swizzler);
        if (res)
        {
            break;
        }

        iResFile::SetError(fFiles[_ct].file->GetError());
    }

    if (res)
    {
        iResFile::SetError(0);
    }

    return res;
}

Memory::HandleNode* ChainResFile::GetByIndex(int type, short index, void (*Swizzler)(void*, int))
{
    iResFile::SetError(0);
    Memory::HandleNode* res = NULL;
    iResFile::SetError(kResErrResourceNotFound);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        short curCount = fFiles[_ct].file->Count(type);
        if (fFiles[_ct].file->GetError())
        {
            iResFile::SetError(fFiles[_ct].file->GetError());
            break;
        }

        if (index <= curCount)
        {
            res = fFiles[_ct].file->GetByIndex(type, index, Swizzler);
            iResFile::SetError(fFiles[_ct].file->GetError());
            break;
        }

        index = index - curCount;
        if (index < 1)
        {
            break;
        }
    }

    if (res)
    {
        iResFile::SetError(0);
    }

    return res;
}

void ChainResFile::GetName(Memory::HandleNode* res, StringBuffer& name)
{
    iResFile::SetError(0);
    iResFile::SetError(kResErrHandleNotFound);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        fFiles[_ct].file->GetName(res, name);
        iResFile::SetError(fFiles[_ct].file->GetError());
        if (!fFiles[_ct].file->GetError())
        {
            break;
        }
    }
}

int ChainResFile::GetResType(Memory::HandleNode* res)
{
    iResFile::SetError(0);
    int theType = 0;
    iResFile::SetError(kResErrHandleNotFound);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        theType = fFiles[_ct].file->GetResType(res);
        iResFile::SetError(fFiles[_ct].file->GetError());
        if (!fFiles[_ct].file->GetError())
        {
            break;
        }
    }

    return theType;
}

void ChainResFile::GetID(Memory::HandleNode* res, short* id)
{
    iResFile::SetError(0);
    iResFile::SetError(kResErrHandleNotFound);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        fFiles[_ct].file->GetID(res, id);
        iResFile::SetError(fFiles[_ct].file->GetError());
        if (!fFiles[_ct].file->GetError())
        {
            break;
        }
    }
}

bool ChainResFile::IsLittleEndian(Memory::HandleNode* res)
{
    bool isLittleEndian;
    iResFile::SetError(0);
    iResFile::SetError(kResErrHandleNotFound);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        isLittleEndian = fFiles[_ct].file->IsLittleEndian(res);
        if (!fFiles[_ct].file->GetError())
        {
            iResFile::SetError(0);
            return isLittleEndian;
        }
    }

    return false;
}

void ChainResFile::GetIndex(Memory::HandleNode* res, short* index)
{
    iResFile::SetError(0);
    iResFile::SetError(kResErrHandleNotFound);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        fFiles[_ct].file->GetIndex(res, index);
        iResFile::SetError(fFiles[_ct].file->GetError());
        if (!fFiles[_ct].file->GetError())
        {
            break;
        }
    }
}

void ChainResFile::FindUniqueName(int resType, StringBuffer& name)
{
    iResFile::SetError(0);
    if (name.length() == 0)
    {
        name.append("anonymous 0", -1);
    }
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        fFiles[_ct].file->FindUniqueName(resType, name);
    }
}

signed short ChainResFile::FindUniqueID(int rType)
{
    iResFile::SetError(0);
    if (!fFiles[0].file)
    {
        return 0;
    }

    return fFiles[0].file->FindUniqueID(rType);
}

void ChainResFile::Detach(Memory::HandleNode* res)
{
    iResFile::SetError(0);
    iResFile::SetError(kResErrHandleNotFound);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        fFiles[_ct].file->Detach(res);
        iResFile::SetError(fFiles[_ct].file->GetError());
        if (!fFiles[_ct].file->GetError())
        {
            break;
        }
    }
}

void ChainResFile::Load(Memory::HandleNode*) { iResFile::SetError(kResErrNotSupported); }

void ChainResFile::SetID(Memory::HandleNode* res, short id)
{
    iResFile::SetError(0);
    iResFile::SetError(kResErrHandleNotFound);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        fFiles[_ct].file->SetID(res, id);
        iResFile::SetError(fFiles[_ct].file->GetError());
        if (!fFiles[_ct].file->GetError())
        {
            break;
        }
    }
}

void ChainResFile::Add(Memory::HandleNode* theHandle,
                       int rType,
                       short rID,
                       const StringBuffer& rName,
                       bool littleEndian)
{ AddWithLanguage(theHandle, rType, rID, rName, 0, littleEndian); }

void ChainResFile::AddWithLanguage(Memory::HandleNode* theHandle,
                                   int rType,
                                   short rID,
                                   const StringBuffer& rName,
                                   char langCode,
                                   bool littleEndian)
{
    iResFile::SetError(0);
    Memory::HandleNode* oldRes = GetByIDAndLanguage(rType, rID, langCode, NULL);
    if (oldRes)
    {
        if (oldRes == theHandle)
        {
            Detach(oldRes);
            oldRes = GetByIDAndLanguage(rType, rID, langCode, NULL);
        }

        Remove(oldRes);
        if (iResFile::GetError())
        {
            return;
        }
    }

    iResFile::SetError(kResErrNoWritableFile);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        bool allowed = true;
        bool typeFound = false;
        for (unsigned int* i = fFiles[_ct].types.begin(); i != fFiles[_ct].types.end(); i++)
        {
            if (*i == rType)
            {
                typeFound = true;
                break;
            }
        }

        if (fFiles[_ct].prohibited)
        {
            if (typeFound)
            {
                allowed = false;
            }
        }
        else if (!typeFound)
        {
            allowed = false;
        }

        if (!allowed)
        {
            iResFile::SetError(kResErrTypeNotAllowed);
        }
        else if (fFiles[_ct].file->Writable())
        {
            fFiles[_ct].file->AddWithLanguage(theHandle, rType, rID, rName, langCode, littleEndian);
            iResFile::SetError(fFiles[_ct].file->GetError());
            return;
        }
    }
}

void ChainResFile::Write(Memory::HandleNode* res)
{
    iResFile::SetError(0);
    iResFile::SetError(kResErrHandleNotFound);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        if (!fFiles[_ct].file->Writable())
        {
            continue;
        }

        fFiles[_ct].file->Write(res);
        iResFile::SetError(fFiles[_ct].file->GetError());
        if (!fFiles[_ct].file->GetError())
        {
            break;
        }
    }
}

void ChainResFile::Remove(Memory::HandleNode* res)
{
    iResFile::SetError(0);
    iResFile::SetError(kResErrHandleNotFound);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        if (!fFiles[_ct].file->Writable())
        {
            continue;
        }

        fFiles[_ct].file->Remove(res);
        iResFile::SetError(fFiles[_ct].file->GetError());
        if (!fFiles[_ct].file->GetError())
        {
            break;
        }
    }
}

void ChainResFile::SetInfo(Memory::HandleNode* res, short id, const StringBuffer& name, char langCode)
{
    iResFile::SetError(0);
    iResFile::SetError(kResErrHandleNotFound);
    for (int _ct = 0; _ct < kMaxFiles && fFiles[_ct].file; _ct++)
    {
        if (!fFiles[_ct].file->Writable())
        {
            continue;
        }

        fFiles[_ct].file->SetInfo(res, id, name, langCode);
        iResFile::SetError(fFiles[_ct].file->GetError());
        if (!fFiles[_ct].file->GetError())
        {
            break;
        }
    }
}

void ChainResFile::AddProhibitedType(const iResFile* file, unsigned int type)
{
    for (int ct = 0; ct < kMaxFiles; ct++)
    {
        if (fFiles[ct].file != file)
        {
            continue;
        }

        if (fFiles[ct].types.size() == 0 || fFiles[ct].prohibited)
        {
            fFiles[ct].prohibited = true;
            fFiles[ct].types.push_back(type);
        }
        break;
    }
}

void ChainResFile::AddExclusiveType(const iResFile* file, unsigned int type)
{
    for (int ct = 0; ct < kMaxFiles; ct++)
    {
        if (fFiles[ct].file != file)
        {
            continue;
        }

        if (fFiles[ct].types.size() == 0 || !fFiles[ct].prohibited)
        {
            fFiles[ct].prohibited = false;
            fFiles[ct].types.push_back(type);
        }
        break;
    }
}

bool ChainResFile::TypeWritable(unsigned int type)
{
    for (int ct = 0; ct < kMaxFiles; ct++)
    {
        ChainMemberFile* f = &fFiles[ct];
        if (!f->file)
        {
            break;
        }

        bool hasType = false;
        for (unsigned int* i = f->types.begin(); i != f->types.end(); i++)
        {
            if (*i == type)
            {
                hasType = true;
            }
        }

        if (hasType && !f->prohibited && f->file->Writable())
        {
            return true;
        }
        if (!hasType && f->prohibited && f->file->Writable())
        {
            return true;
        }
    }

    return false;
}

bool IsLeaderRelMatrix(cXMTObject* obj)
{ return &obj->GetFirstMultiTileObject()->GetRelMatrix() == &obj->GetRelMatrix(); }
