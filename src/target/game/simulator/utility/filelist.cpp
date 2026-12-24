#include "target/game/simulator/utility/filelist.h"
#include "target/game/simulator/core/resfile.h"
#include <EASTL/internal/red_black_tree.h>
#include <EASTL/map.h>
#include <EASTL/utility.h>
#include <EASTL/functional.h>
#include "common/base/core/e_debug.h"

iResFile* FileList::Find(const ResFile* pResFile)
{
    eastl::map<const ResFile*, FileRec, eastl::less<const ResFile*>, eastl::allocator>::iterator i =
        fFiles.find(pResFile);
    if (i != fFiles.end())
    {
        return (*i).second.file;
    }
    return NULL;
}

int FileList::GetUseCount(const ResFile* pResFile)
{
    eastl::map<const ResFile*, FileRec, eastl::less<const ResFile*>, eastl::allocator>::iterator i =
        fFiles.find(pResFile);
    if (i != fFiles.end())
    {
        return (*i).second.usecount;
    }
    return 0;
}

void FileList::AddRef(iResFile* file)
{
    const ResFile* pResFile = file->GetResFileData();
    eastl::map<const ResFile*, FileRec, eastl::less<const ResFile*>, eastl::allocator>::iterator i =
        fFiles.find(pResFile);
    if (i != fFiles.end())
    {
        E_ASSERT((*i).second.file == file);
        (*i).second.usecount++;
    }
    else
    {
        FileRec newRec;
        newRec.usecount = 1;
        newRec.file = file;
        fFiles[pResFile] = newRec;
    }
}

bool FileList::ReleaseRef(iResFile* file)
{
    const ResFile* pResFile = file->GetResFileData();
    eastl::map<const ResFile*, FileRec, eastl::less<const ResFile*>, eastl::allocator>::iterator i =
        fFiles.find(pResFile);
    if (i != fFiles.end())
    {
        if (--(*i).second.usecount == 0)
        {
            fFiles.erase(i);
            return true;
        }
        return false;
    }
    return false;
}
