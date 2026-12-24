#ifndef TARGET_GAME_SIMULATOR_UTILITY_STRSET_H
#define TARGET_GAME_SIMULATOR_UTILITY_STRSET_H

#include "common/base/core/e_locstring.h"
#include "common/engine/resource/e_redithtreeset.h"
#include "target/game/simulator/core/namespaceselector.h"

class StringBuffer;

static const unsigned int kIID_StringSet = 0x6BC37BC5;

class StringSet : public IObjectDataResource
{
public:
    virtual ~StringSet() {}
    virtual void Copy(StringSet*) = 0;
    virtual int Count(char) = 0;
    virtual int size() = 0;
    virtual char* GetString(int, char) = 0;
    virtual ELocString GetLocString(int index) = 0;
    virtual char* GetNativeString(int, char*) = 0;
    virtual void SetString(int, const char*, char) = 0;
    virtual void SetString(int, const unsigned short*, char) = 0;
    virtual void InsertString(int, const char*, char) = 0;
    virtual void RemoveString(int, char) = 0;
    virtual char* GetDescription(int, char) = 0;
    virtual void SetDescription(int, const char*, char) = 0;
    virtual void GetName(StringBuffer*) const = 0;
    virtual void SetName(const StringBuffer*) = 0;
    virtual void SetInfo(unsigned int fileID, short resID, unsigned int type, bool cst, char nLanguage) = 0;
    virtual void SetLocInfo(unsigned int fileID, short resID, unsigned int type, bool cst, char nLanguage) = 0;
    virtual int LoadRes(unsigned int fileID, short resID) = 0;
    virtual int LoadLocRes(unsigned int fileID, short resID) = 0;
    virtual int Save(unsigned int fileID, short resID) = 0;
    virtual int LoadDef(bool, bool) = 0;
    virtual int Save() = 0;
    virtual signed short GetID() = 0;
    static StringSet* CreateInstance();
    static StringSet* CreateLocInstance();
    static void DestroyInstance(StringSet* p);
    StringSet() {}
};

#endif
