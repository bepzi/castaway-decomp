#ifndef TARGET_GAME_SIMULATOR_UTILITY_CTGFILE_H
#define TARGET_GAME_SIMULATOR_UTILITY_CTGFILE_H

class CTGFile;
class CTGFileManager
{
public:
    CTGFileManager();
    ~CTGFileManager();
    CTGFile* OpenFile(const char* name, bool bWritable);
    void ReleaseFile(CTGFile* f);
    bool CreateFile(const char*);
    bool DeleteFile(const char*);
    bool FileExists(const char* name);
    int GetFileSize(const char* name);

    static CTGFileManager sTheMgr;
};

class CTGFile
{
public:
    virtual ~CTGFile();
    virtual int Read(void*, int) = 0;
    virtual int Write(void*, int) = 0;
    virtual bool Seek(int) = 0;
    virtual int Tell() = 0;
    virtual int GetSize() = 0;
    virtual bool SetSize(int) = 0;
    virtual bool IsWritable() = 0;
    virtual bool ReadBytes(unsigned char*, int) = 0;
    virtual bool WriteBytes(unsigned char*, int) = 0;
    virtual bool ReadByte(unsigned char*) = 0;
    virtual bool WriteByte(unsigned char b) = 0;
    virtual bool ReadInteger(int*) = 0;
    virtual bool WriteInteger(int i) = 0;
    virtual bool ReadFloat(float*) = 0;
    virtual bool WriteFloat(float f) = 0;
    virtual bool ReadString(char*, int) = 0;
    virtual bool WriteString(const char* buf) = 0;
    virtual bool Flush() = 0;
    virtual bool FlushCache() = 0;
    virtual char* GetName() = 0;
    CTGFile() {}
};

inline CTGFileManager* GetCTGFileManager() { return &CTGFileManager::sTheMgr; }

#endif
