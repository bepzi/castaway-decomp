#ifndef TARGET_GAME_SIMULATOR_CORE_CHAINRESFILE_H
#define TARGET_GAME_SIMULATOR_CORE_CHAINRESFILE_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/core/resfile.h"

namespace Memory
{
    struct HandleNode;
}
class StringBuffer;
class iResFile;

struct ChainMemberFile
{
    ChainMemberFile() : file(NULL), prohibited(false) {}

    iResFile* file;
    eastl::vector<unsigned int, eastl::allocator> types;
    bool prohibited;
};

class ChainResFile : public iResFile
{
public:
    static const int kMaxFiles = 8;

public:
    virtual ~ChainResFile();
    virtual void* _dyncastimpl(SCID id)
    {
        if (id == SCID_ChainResFile)
            return this;
        return ((iResFile*)this)->_dyncastimpl(id);
    }
    virtual int CloseForReopen();
    virtual int Reopen();
    virtual int Close();
    virtual void Update();
    virtual bool Writable();
    virtual bool ValidFile();
    virtual signed short CountTypes();
    virtual int GetIndType(short index);
    virtual signed short Count(int type);
    virtual Memory::HandleNode* GetByID(int type, short id, void (*cb)(void*, int));
    virtual Memory::HandleNode* GetByName(int type, const StringBuffer& name, void (*Swizzler)(void*, int));
    virtual Memory::HandleNode* GetByIndex(int type, short index, void (*Swizzler)(void*, int));
    virtual Memory::HandleNode* GetByIDAndLanguage(int type, short id, char langCode, void (*Swizzler)(void*, int));
    virtual void GetName(Memory::HandleNode* res, StringBuffer& name);
    virtual int GetResType(Memory::HandleNode* res);
    virtual void GetID(Memory::HandleNode* res, short* id);
    virtual void GetIndex(Memory::HandleNode* res, short* index);
    virtual char GetLanguage(Memory::HandleNode* res);
    virtual void FindUniqueName(int resType, StringBuffer& name);
    virtual signed short FindUniqueID(int rType);
    virtual void Detach(Memory::HandleNode* res);
    virtual void Load(Memory::HandleNode*);
    virtual bool IsLittleEndian(Memory::HandleNode* res);
    virtual void SetID(Memory::HandleNode* res, short id);
    virtual void Add(Memory::HandleNode* theHandle, int rType, short rID, const StringBuffer& rName, bool littleEndian);
    virtual void AddWithLanguage(Memory::HandleNode* theHandle,
                                 int rType,
                                 short rID,
                                 const StringBuffer& rName,
                                 char langCode,
                                 bool littleEndian);
    virtual void Write(Memory::HandleNode* res);
    virtual void Remove(Memory::HandleNode* res);
    virtual void SetInfo(Memory::HandleNode* res, short id, const StringBuffer& name, char langCode);
    virtual bool TypeWritable(unsigned int type);
    ChainResFile();
    void AddFile(iResFile* file);
    void RemoveFile(const iResFile* file);
    signed short CountFiles();
    iResFile* GetFile(short index);
    void BuildTypeVector(eastl::vector<int, eastl::allocator>& typeVec);
    void AddProhibitedType(const iResFile* file, unsigned int type);
    void AddExclusiveType(const iResFile* file, unsigned int type);

private:
    ChainMemberFile fFiles[kMaxFiles];
};

#endif
