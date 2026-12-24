#ifndef TARGET_GAME_SIMULATOR_UTILITY_FILELIST_H
#define TARGET_GAME_SIMULATOR_UTILITY_FILELIST_H

#include <EASTL/allocator.h>
#include <EASTL/functional.h>
#include <EASTL/map.h>

struct ResFile;
class iResFile;
class StringBuffer;

struct FileRec
{
    int usecount;
    iResFile* file;
};

class FileList
{
public:
    iResFile* Find(const ResFile* pResFile);
    int GetUseCount(const ResFile* pResFile);
    void AddRef(iResFile* file);
    bool ReleaseRef(iResFile* file);

protected:
    eastl::map<const ResFile*, FileRec, eastl::less<const ResFile*>, eastl::allocator> fFiles;
};

template <class T>
class FileAllocator : public FileList
{
public:
    typedef eastl::map<const ResFile*, FileRec, eastl::less<const ResFile*>, eastl::allocator>::const_iterator
        const_iterator;

    T* Find(const ResFile* pResFile) { return (T*)FileList::Find(pResFile); }
    T* Get(const ResFile* pResFile)
    {
        T* file = Find(pResFile);
        if (!file)
        {
            file = new T;
            file->SetResFileData(pResFile);
            file->iResFile::Open(*(const StringBuffer*)NULL, T::kJustOpen);
            if (!file->ValidFile())
            {
                delete file;
                return 0;
            }
        }

        AddRef(file);
        return file;
    }
    bool Release(T* file)
    {
        if (ReleaseRef(file))
        {
            if (file->ValidFile())
            {
                file->Close();
            }
            delete file;
            return true;
        }
        return false;
    }
    int size() { return fFiles.size(); }
    const_iterator begin() { return fFiles.begin(); }
    const_iterator end() { return fFiles.end(); }
};

class QuickResFile;

class QuickFileAllocator : public FileAllocator<QuickResFile>
{
};

#endif
