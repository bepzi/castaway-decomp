#include "target/game/simulator/core/quickresfile.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/globs.h"
#include "common/engine/resource/e_rquickdata.h"
#include "common/engine/resource/resfile.h"
#include "target/game/simulator/core/tfindres.h"
#include "target/game/simulator/utility/stringbuffer.h"

QuickResFile::QuickResFile() {}

QuickResFile::~QuickResFile() { GetObjectFolder()->DeletingResFile(this); }

int QuickResFile::Create(const StringBuffer&) { return -95; }

int QuickResFile::Delete(const StringBuffer&) { return -95; }

int QuickResFile::Open(const StringBuffer&)
{
    GetObjectFolder()->CreatingResFile(this);
    return 0;
}

int QuickResFile::CloseForReopen() { return 0; }

int QuickResFile::Reopen() { return 0; }

int QuickResFile::Close() { return 0; }

void QuickResFile::Update() {}

bool QuickResFile::Writable() { return false; }

void QuickResFile::GetFileName(StringBuffer& name)
{
    name.erase();
    if (mpResFileData)
    {
        ERQuickdata* db = GetObjectFolder()->GetObjectsDatabase();
        if (db)
        {
            const char* rowName = db->GetRowName<ResFile>(mpResFileData);
            if (rowName)
            {
                name.copy(rowName);
            }
        }
    }
}

bool QuickResFile::ValidFile() { return mpResFileData != NULL; }

signed short QuickResFile::CountTypes() { return 0; }

int QuickResFile::GetIndType(short) { return 0; }

signed short QuickResFile::Count(int) { return 0; }

Memory::HandleNode* QuickResFile::GetByID(int, short, void (*)(void*, int)) { return NULL; }

Memory::HandleNode* QuickResFile::GetByName(int, const StringBuffer&, void (*)(void*, int)) { return NULL; }

Memory::HandleNode* QuickResFile::GetByIndex(int, short, void (*)(void*, int)) { return NULL; }

Memory::HandleNode* QuickResFile::GetByIDAndLanguage(int, short, char, void (*)(void*, int)) { return NULL; }

void QuickResFile::GetName(Memory::HandleNode*, StringBuffer& name) { name.erase(); }

int QuickResFile::GetResType(Memory::HandleNode*) { return 0; }

void QuickResFile::GetID(Memory::HandleNode*, short* id) { *id = 0; }

void QuickResFile::GetIndex(Memory::HandleNode*, short* index) { *index = 0; }

char QuickResFile::GetLanguage(Memory::HandleNode*) { return 0; }

void QuickResFile::FindUniqueName(int, StringBuffer& name) { name.erase(); }

signed short QuickResFile::FindUniqueID(int) { return 0; }

void QuickResFile::Detach(Memory::HandleNode*) {}

void QuickResFile::Load(Memory::HandleNode*) {}

bool QuickResFile::IsLittleEndian(Memory::HandleNode*) { return false; }

void QuickResFile::SetID(Memory::HandleNode*, short) {}

void QuickResFile::Add(Memory::HandleNode*, int, short, const StringBuffer&, bool) {}

void QuickResFile::AddWithLanguage(Memory::HandleNode*, int, short, const StringBuffer&, char, bool) {}

void QuickResFile::Write(Memory::HandleNode*) {}

void QuickResFile::Remove(Memory::HandleNode*) {}

void QuickResFile::SetInfo(Memory::HandleNode*, short, const StringBuffer&, char) {}

void QuickResFile::GetString(StringBuffer& str, short resID, short index)
{
    str.erase();
    if (mpResFileData)
    {
        const AStringSet* pStringSet = FindRes(mpResFileData->stringSet.begin(), mpResFileData->stringSet.end(), resID);
        if (pStringSet)
        {
            if (index >= 1 && index <= pStringSet->size())
            {
                const char* ptr = (*pStringSet)[index - 1];
                if (ptr)
                {
                    str.append(ptr, -1);
                }
            }
        }
    }
}
