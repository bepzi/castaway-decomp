#ifndef TARGET_GAME_SIMULATOR_CORE_QUICKRESFILE_H
#define TARGET_GAME_SIMULATOR_CORE_QUICKRESFILE_H

#include "target/game/simulator/core/resfile.h"

namespace Memory
{
    struct HandleNode;
}
class StringBuffer;

class QuickResFile : public iResFile
{
public:
    virtual ~QuickResFile();
    virtual void* _dyncastimpl(SCID id)
    {
        if (id == SCID_QuickResFile)
        {
            return this;
        }
        return ((iResFile*)this)->_dyncastimpl(id);
    }
    virtual int Create(const StringBuffer&);
    virtual int Delete(const StringBuffer&);
    virtual int Open(const StringBuffer&);
    virtual int CloseForReopen();
    virtual int Reopen();
    virtual int Close();
    virtual void Update();
    virtual bool Writable();
    virtual void GetFileName(StringBuffer& name);
    virtual bool ValidFile();
    virtual signed short CountTypes();
    virtual int GetIndType(short);
    virtual signed short Count(int);
    virtual Memory::HandleNode* GetByID(int, short, void (*)(void*, int));
    virtual Memory::HandleNode* GetByName(int, const StringBuffer&, void (*)(void*, int));
    virtual Memory::HandleNode* GetByIndex(int, short, void (*)(void*, int));
    virtual Memory::HandleNode* GetByIDAndLanguage(int, short, char, void (*)(void*, int));
    virtual void GetName(Memory::HandleNode*, StringBuffer& name);
    virtual int GetResType(Memory::HandleNode*);
    virtual void GetID(Memory::HandleNode*, short* id);
    virtual void GetIndex(Memory::HandleNode*, short* index);
    virtual char GetLanguage(Memory::HandleNode*);
    virtual void FindUniqueName(int, StringBuffer& name);
    virtual signed short FindUniqueID(int);
    virtual void Detach(Memory::HandleNode*);
    virtual void Load(Memory::HandleNode*);
    virtual bool IsLittleEndian(Memory::HandleNode*);
    virtual void SetID(Memory::HandleNode*, short);
    virtual void Add(Memory::HandleNode*, int, short, const StringBuffer&, bool);
    virtual void AddWithLanguage(Memory::HandleNode*, int, short, const StringBuffer&, char, bool);
    virtual void Write(Memory::HandleNode*);
    virtual void Remove(Memory::HandleNode*);
    virtual void SetInfo(Memory::HandleNode*, short, const StringBuffer&, char);
    virtual void GetString(StringBuffer& str, short resID, short index);
    QuickResFile();
};

#endif
