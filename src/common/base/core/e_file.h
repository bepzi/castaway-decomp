#ifndef COMMON_BASE_CORE_E_FILE_H
#define COMMON_BASE_CORE_E_FILE_H

#include <stddef.h>
#include <EABase/eabase.h>
#include "target/game/e_simsdataman_enums.h"
#include "common/base/e_standard_heap.h"

class EFile;
class EStorable;
class EString;

class EFile
{
public:
    enum AccessMode
    {
        AM_RANDOM_ACCESS = 0,
        AM_SEQUENTIAL_SCAN = 1,
        AM_CHECK_ACCESS = 2,
        _AM_COUNT = 3,
        AM_UNSPECIFIED = 0x80000000
    };
    enum DeviceType
    {
        DT_HD0 = 0,
        DT_HD1 = 1,
        DT_HOST = 2,
        DT_DVD = 3,
        DT_MC0 = 4,
        DT_MC1 = 5,
        _DT_COUNT = 6,
        DT_UNSPECIFIED = 0x80000000
    };
    enum ErrorCode
    {
        ER_NONE = 0,
        ER_EOF = 1,
        ER_INVALID_HANDLE = 2,
        ER_INVALID_ARGUMENT = 3,
        ER_IO_FAULT = 4,
        ER_OUTOFMEMORY = 5,
        ER_ACCESS_DENIED = 6,
        ER_FILE_EXISTS = 7,
        ER_FILE_NOT_FOUND = 8,
        ER_DEVICE_NOT_FOUND = 9,
        ER_WRITE_PROTECT = 10,
        ER_TOO_MANY_OPEN_FILES = 11,
        ER_DEVICE_FULL = 12,
        ER_UNKNOWN = 13,

        _ER_COUNT
    };
    enum IOMode
    {
        IOM_MODE_NULL = 0,
        IOM_READ = 1 << 0,
        IOM_WRITE = 1 << 1,
        IOM_READ_WRITE = IOM_READ | IOM_WRITE,
        IOM_APPEND = 1 << 2,
        IOM_WRITE_APPEND = IOM_WRITE | IOM_APPEND,
        IOM_READ_WRITE_APPEND = IOM_READ | IOM_WRITE | IOM_APPEND,
        _IOM_COUNT = 8,
        IOM_USER_MASK = 255,
        IOM_DESTROY = 1 << 16,
        IOM_UNSPECIFIED = 0x80000000
    };
    enum SeekType
    {
        ST_SET = 0,
        ST_CURRENT = 1,
        ST_END = 2,
        _ST_COUNT = 3,
        ST_UNSPECIFIED = 0x80000000
    };

public:
    void* operator new(size_t size) { return MainHeap()->MallocWrapper(size, 0); }
    void operator delete(void* p) { MainHeap()->Free(p); }
    virtual ~EFile();
    virtual void Destroy() = 0;
    virtual size_t Read(void*, size_t) = 0;
    virtual size_t Write(const void*, size_t) = 0;
    virtual size_t Seek(int, SeekType) = 0;
    virtual size_t Tell() const = 0;
    virtual bool Flush() = 0;
    virtual ErrorCode GetLastError() const = 0;
    virtual void* GetSystemHandle() const = 0;
    virtual unsigned int GetLSN() { return 0; }
    virtual bool Allocate(unsigned int&) { return false; }
    size_t GetLength() const { return m_length; }
    EFile();
    static void SimulateError(bool bSimulate);
    void SetName(const char* szName);
    size_t Printf(const char* pszFormat, ...);
    EStorable* ReadStructure(unsigned int nObjects);

protected:
    friend EFile& operator>>(EFile& s, EStorable*& pD);

    bool m_streamingStructure;
    EStorable** m_pObjectsToLoad;
    IOMode m_eIOMode;
    AccessMode m_eAccess;
    DeviceType m_eDevice;
    size_t m_length;

private:
    char m_Drive[4];
    char* m_Path;
    char* m_Name;
    char m_Ext[4];

    static bool m_bSimulateError;
};

void SplitPath(const char* path, char* drive, char* dir, char* fname, char* ext);
EFile& operator>>(EFile& f, EString& s);
EFile& operator>>(EFile& s, EStorable& d);
EFile& operator>>(EFile& s, EStorable*& pD);

#endif
