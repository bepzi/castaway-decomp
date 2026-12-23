#ifndef TARGET_GAME_SIMULATOR_CORE_RESFILE_H
#define TARGET_GAME_SIMULATOR_CORE_RESFILE_H

enum SCID
{
    SCID_ObjResFile = 0xC,
    SCID_StdResFile = 0xD,
    SCID_SeqResFile = 0xE,
    SCID_ChainResFile = 0xF,
    SCID_iResFile = 0x10,
    SCID_QuickResFile = 0x11
};

enum ResFileError
{
    kResErrDeleteFailed = -39,
    kResErrFileNotFound = -40,
    kResErrCreateFailed = -42,
    kResErrFileExists = -43,
    kResErrNotWritable = -45,
    kResErrBufferFull = -46,
    kResErrAlreadyOpen = -47,
    kResErrEndOfFile = -48,
    kResErrNotOpen = -49,
    kResErrFailed = -50,
    kResErrLanguageNotSupported = -91,
    kResErrTypeNotAllowed = -92,
    kResErrBadFormat = -93,
    kResErrNoWritableFile = -94,
    kResErrNotSupported = -95,
    kResErrResourceNotFound = -98,
    kResErrHandleNotFound = -99,
    kResErrTypeNotFound = -100,
    kResErrOutOfMemory = -200
};

namespace Memory
{
    struct HandleNode;
}
struct ResFile;
class StringBuffer;

class iResFile
{
public:
    enum OpenFlags
    {
        kJustOpen = 0,
        kCreate = 1,
        kOverwrite = 2,
        kReset = 3
    };

protected:
    iResFile* fNextFile;
    int fLastError;
    const ResFile* mpResFileData;

public:
    virtual ~iResFile();
    virtual void* _dyncastimpl(SCID id)
    {
        if (id == SCID_iResFile)
        {
            return this;
        }
        return NULL;
    }
    virtual int Create(const StringBuffer&) = 0;
    virtual int Delete(const StringBuffer&) = 0;
    virtual int Open(const StringBuffer&) = 0;
    virtual int CloseForReopen() = 0;
    virtual int Reopen() = 0;
    virtual int Close() = 0;
    virtual void Update() = 0;
    virtual bool Writable() = 0;
    virtual void GetFileName(StringBuffer&) = 0;
    virtual bool ValidFile() = 0;
    virtual signed short CountTypes() = 0;
    virtual int GetIndType(short) = 0;
    virtual signed short Count(int) = 0;
    virtual Memory::HandleNode* GetByID(int, short, void (*)(void*, int)) = 0;
    virtual Memory::HandleNode* GetByName(int, const StringBuffer&, void (*)(void*, int)) = 0;
    virtual Memory::HandleNode* GetByIndex(int, short, void (*)(void*, int)) = 0;
    virtual Memory::HandleNode* GetByIDAndLanguage(int rType, short rID, char lang, void (*loader)(void*, int));
    virtual void GetName(Memory::HandleNode*, StringBuffer&) = 0;
    virtual int GetResType(Memory::HandleNode*) = 0;
    virtual void GetID(Memory::HandleNode*, short*) = 0;
    virtual void GetIndex(Memory::HandleNode*, short*) = 0;
    virtual char GetLanguage(Memory::HandleNode* theHandle);
    virtual void FindUniqueName(int, StringBuffer&) = 0;
    virtual signed short FindUniqueID(int) = 0;
    virtual void Detach(Memory::HandleNode*) = 0;
    virtual void Load(Memory::HandleNode*) = 0;
    virtual bool IsLittleEndian(Memory::HandleNode*) = 0;
    virtual void SetID(Memory::HandleNode*, short) = 0;
    virtual void Add(Memory::HandleNode*, int, short, const StringBuffer&, bool) = 0;
    virtual void AddWithLanguage(Memory::HandleNode* theHandle,
                                 int rType,
                                 short rID,
                                 const StringBuffer&,
                                 char,
                                 bool littleEndian);
    virtual void Write(Memory::HandleNode*) = 0;
    virtual void Remove(Memory::HandleNode*) = 0;
    virtual void SetInfo(Memory::HandleNode*, short, const StringBuffer&, char) = 0;
    const ResFile* GetResFileData() const { return mpResFileData; }
    void Link();
    void Unlink();
    iResFile();
    int GetError();
    void SetError(int lastError);
    void Release(Memory::HandleNode* res);
    int Open(const StringBuffer& path, iResFile::OpenFlags openFlags);
    void SetResFileData(const ResFile* pData) { mpResFileData = pData; }

    static iResFile* sFileList;
};

#endif
