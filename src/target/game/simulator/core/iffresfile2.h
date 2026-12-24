#ifndef TARGET_GAME_SIMULATOR_CORE_IFFRESFILE2_H
#define TARGET_GAME_SIMULATOR_CORE_IFFRESFILE2_H

#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/utility/memfile.h"
#include "target/game/simulator/core/resfile.h"

struct IFFHeader;
class IFFResMap;
class IFFResNode;
class MemFile;
namespace Memory
{
    struct HandleNode;
}

class IFFResFile2 : public iResFile, public MemFile
{
public:
    virtual int Create(const StringBuffer& name);
    virtual int Delete(const StringBuffer& name);
    virtual int Open(const StringBuffer& path);
    virtual int CloseForReopen();
    virtual int Reopen();
    virtual int Close();
    virtual void Update();
    virtual bool Writable();
    virtual void GetFileName(StringBuffer& name);
    virtual bool ValidFile();
    virtual signed short CountTypes();
    virtual int GetIndType(short index);
    virtual signed short Count(int type);
    virtual Memory::HandleNode* GetByID(int type, short id, void (*Swizzler)(void*, int));
    virtual Memory::HandleNode* GetByName(int type, const StringBuffer& name, void (*Swizzler)(void*, int));
    virtual Memory::HandleNode* GetByIndex(int type, short index, void (*Swizzler)(void*, int));
    virtual Memory::HandleNode* GetByIDAndLanguage(int type, short id, char langCode, void (*Swizzler)(void*, int));
    virtual void GetName(Memory::HandleNode* res, StringBuffer& name);
    virtual int GetResType(Memory::HandleNode* res);
    virtual void GetID(Memory::HandleNode* res, short* id);
    virtual void GetIndex(Memory::HandleNode*, short* index);
    virtual char GetLanguage(Memory::HandleNode* res);
    virtual void FindUniqueName(int resType, StringBuffer& name);
    virtual signed short FindUniqueID(int rType);
    virtual void Detach(Memory::HandleNode* res);
    virtual void Load(Memory::HandleNode*);
    virtual bool IsLittleEndian(Memory::HandleNode* res);
    virtual void SetID(Memory::HandleNode* res, short id);
    virtual void Add(Memory::HandleNode* h, int type, short id, const StringBuffer& name, bool littleEndian);
    virtual void AddWithLanguage(Memory::HandleNode* theHandle,
                                 int rType,
                                 short rID,
                                 const StringBuffer& rName,
                                 char langCode,
                                 bool littleEndian);
    virtual void Write(Memory::HandleNode* res);
    virtual void Remove(Memory::HandleNode* res);
    virtual void SetInfo(Memory::HandleNode* res, short id, const StringBuffer& name, char);
    virtual ~IFFResFile2();
    IFFResFile2();
    void SetOptimizeTarget() { fOptimizeTarget = true; }
    int WriteHeader(MemFile* file, int mapOffset);
    int LoadNode(IFFResNode* rc, void (*Swizzle)(void*, int), int type);
    int LowLevelRemove(IFFResNode* spot);
    int InvalBlockHeader(int fileoffset);
    int NewBlockHeader(IFFHeader* header, unsigned int datasize, int* fileoffset);
    int GetBlockHeader(IFFHeader* header, int fileoffset);
    int SetBlockHeader(IFFHeader* header, int fileoffset);
    int MoveBlock(unsigned int theoffset, unsigned int vacSize, unsigned int blockSize, unsigned char* temBuffer);
    int Defrag();

    friend class IFFBehResFile;

private:
    IFFResMap* fResMap;
    int fLastNewBlockOffset;
    int fMapOffset;
    bool fChanged;
    bool fOptimizeTarget;
    StackString<kMaxPathLength>* fSuspendedName;
};

class IFFBehResFile : public IFFResFile2
{
public:
    virtual int Open(const StringBuffer& path);
    unsigned int IFFNodeSize(unsigned short nodes, unsigned int resType);
    void RefreshBufferWithBehavior();
};

#endif
