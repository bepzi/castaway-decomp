#ifndef TARGET_GAME_SIMULATOR_UTILITY_STRSETIMPL_H
#define TARGET_GAME_SIMULATOR_UTILITY_STRSETIMPL_H

#include "target/game/simulator/objectdata/behaviortree_enums.h"
#include "common/base/core/e_locstring.h"
#include "target/game/simulator/objectdata/objectdataid.h"
#include "target/game/simulator/utility/strset.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/resfile.h"
#include "target/game/simulator/core/tfindres.h"
#include "common/engine/resource/resfile.h"

struct AStringSet;
class ObjectDataID;
class StringBuffer;
class StringSet;
struct WStringSet;
class iResFile;

class QuickStringSet : public StringSet
{
public:
    virtual ~QuickStringSet();
    virtual void Copy(StringSet*) {}
    virtual int Count(char)
    {
        if (m_pStringSet)
            return m_pStringSet->size();
        if (m_pWStringSet)
            return m_pWStringSet->size();
        return 0;
    }
    virtual int size() { return Count(0); }
    virtual char* GetString(int index, char)
    {
        if (m_pStringSet)
        {
            if (index < 1 || index > m_pStringSet->size())
                return NULL;
            return (char*)(*m_pStringSet)[index - 1];
        }
        return NULL;
    }
    virtual ELocString GetLocString(int index)
    {
        if (m_pWStringSet)
        {
            if (index < 1 || index > m_pWStringSet->size())
                return m_defLocString;
            return (*m_pWStringSet)[index - 1];
        }
        return m_defLocString;
    }
    virtual char* GetNativeString(int, char*) { return NULL; }
    virtual void SetString(int, const char*, char) {}
    virtual void SetString(int, const unsigned short*, char) {}
    virtual void InsertString(int, const char*, char) {}
    virtual void RemoveString(int, char) {}
    virtual char* GetDescription(int, char) { return NULL; }
    virtual void SetDescription(int, const char*, char) {}
    virtual void GetName(StringBuffer* p0) const { p0->erase(); }
    virtual void SetName(const StringBuffer*) {}
    virtual void SetInfo(unsigned int fileID, short resID, unsigned int type, bool cst, char nLanguage)
    { SetInfo(GetObjectFolder()->GetFileByID(fileID), resID, type, cst, nLanguage); }
    virtual void SetLocInfo(unsigned int fileID, short resID, unsigned int type, bool cst, char nLanguage)
    { SetLocInfo(GetObjectFolder()->GetFileByID(fileID), resID, type, cst, nLanguage); }
    virtual int LoadRes(unsigned int fileID, short resID)
    { return LoadRes(GetObjectFolder()->GetFileByID(fileID), resID); }
    virtual int LoadLocRes(unsigned int fileID, short resID)
    { return LoadLocRes(GetObjectFolder()->GetFileByID(fileID), resID); }
    virtual int Save(unsigned int fileID, short resID) { return Save(GetObjectFolder()->GetFileByID(fileID), resID); }
    void SetInfo(iResFile* file, short resID, unsigned int type, bool cst, char nLanguage)
    {
        const ResFile* pResFile;
        m_pWStringSet = NULL;
        m_pStringSet = NULL;
        if (file && (pResFile = file->GetResFileData()))
        {
            m_pStringSet = FindRes(pResFile->stringSet.begin(), pResFile->stringSet.end(), resID);
            if (m_pStringSet)
            {
                return;
            }
        }
    }
    void SetLocInfo(iResFile* file, short resID, unsigned int type, bool cst, char nLanguage)
    {
        const ResFile* pResFile;
        if (file)
        {
            m_pWStringSet = NULL;
            m_pStringSet = NULL;
            if ((pResFile = file->GetResFileData()))
            {
                m_pWStringSet = FindRes(pResFile->locStringSet.begin(), pResFile->locStringSet.end(), resID);
            }
        }
    }
    int LoadRes(iResFile* file, short resID)
    {
        int err;
        SetInfo(file, resID, 'STR#', false, -1);
        err = LoadDef(false, true);
        if (err)
        {
            SetInfo(file, resID, 'CST\0', true, -1);
            err = LoadDef(false, true);
        }
        return err;
    }
    int LoadLocRes(iResFile* file, short resID)
    {
        SetLocInfo(file, resID, 'STR#', false, -1);
        return -(int)!m_pWStringSet;
    }
    int Save(iResFile*, short) { return 0; }
    virtual int LoadDef(bool, bool) { return 0; }
    virtual int Save() { return 0; }
    virtual signed short GetID()
    {
        if (m_pStringSet)
        {
            return m_pStringSet->resID;
        }
        return 0;
    }
    virtual ObjectDataID GetDataID() const { return ObjectDataID::ObjectDataID(-1, 0); }
    virtual bool LoadFromDataID(const ObjectDataID& id)
    {
        short resID = id.GetResourceID();
        return LoadRes(id.GetNamespaceID(), resID) == 0;
    }
    virtual bool LoadFromIndex(unsigned int, int) { return false; }
    virtual bool SaveDataByID(const ObjectDataID&) { return false; }
    virtual bool GetResourceName(StringBuffer&) const { return false; }
    virtual bool SetResourceName(const StringBuffer&) { return false; }
    virtual tObjectDataType GetDataSourceType() const { return kObjectDataTypeQuickData; }
    virtual bool LoadOnlyNameAndIDFromIndex(unsigned int, int) { return false; }
    virtual bool QueryInterface(unsigned int iid, void** ppvObject)
    {
        if (!ppvObject)
            return false;

        switch (iid)
        {
            case kIID_StringSet:
                AddRef();
                *ppvObject = this;
                return true;
            case kIID_IConsoleUnknown:
                AddRef();
                *ppvObject = this;
                return true;
        }
        return false;
    }
    virtual unsigned int AddRef() { return ++mRefCount; }
    virtual unsigned int Release()
    {
        if (--mRefCount != 0)
            return mRefCount;
        delete this;
        return 0;
    }
    static StringSet* CreateInstance();
    static StringSet* CreateLocInstance();
    QuickStringSet();

    const WStringSet* m_pWStringSet;
    const AStringSet* m_pStringSet;
    ELocString m_defLocString;

private:
    unsigned int mRefCount;

    static unsigned short* s_nullPointer;
};

#endif
