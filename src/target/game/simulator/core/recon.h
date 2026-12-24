#ifndef TARGET_GAME_SIMULATOR_CORE_RECON_H
#define TARGET_GAME_SIMULATOR_CORE_RECON_H

#include <EABase/eabase.h>

class BString;
class BString2;
namespace Memory
{
    struct HandleNode;
}
class Precision;
class ReconBuffer;
class ReconObject;
class Scheme;
class StringBuffer;
class StringBuffer2;
class StringSet;
class iResFile;

class Precision
{
public:
    void SignExtend(int* value);
    int GetBitCount();
    bool Fits(int intVal);
    Precision(int bitCount);
    Precision();

private:
    int fBitCount;
    int fMask;
};

class ReconBuffer
{
public:
    enum Mode
    {
        kReading = 0,
        kWriting = 1,
        kCounting = 2
    };

public:
    bool IsSizing();
    bool IsReading() { return fMode == kReading; }
    bool IsWriting() { return fMode == kWriting; }
    bool IsCounting() { return fMode == kCounting; }
    int GetPosition() { return fPosition; }
    static void SetDumpFile(const char* name);
    ReconBuffer(void* data, int size, ReconBuffer::Mode mode, bool swizzle);
    ReconBuffer();
    ~ReconBuffer();
    void EnableStringTable(unsigned int fileID, short resID, char language);
    void EnableCompression();
    void ReconCmprInt(int* value, Scheme* sch);
    void ReconBits(int bitCount, int* bitVal);
    void PadBits();
    void Recon8(signed char* value, int numelems);
    void ReconBool(bool* value);
    void Recon16(short* value, int numelems);
    void ReconInt(int* value, int numelems);
    void Recon32(int* value, int numelems);
    void ReconFloat(float* value, int numelems);
    void ReconMark();
    void ReadToNextMark();
    void ReconString(BString& str);
    void ReconString(BString2& str);
    void ReconString(StringBuffer& str);
    void ReconString(StringBuffer2& str);

private:
    void* fData;
    int fSize;
    int fPosition;
    ReconBuffer::Mode fMode;
    bool fSwizzle;
    bool fUsesStringTable;
    bool fCmprsOn;
    StringSet* fStrings;
    int fLastStringIndex;
    int fBits;
    int fNextMask;
    int fMarkPos;
};

class ReconBuilder
{
public:
    Memory::HandleNode* Compact(ReconObject* recon, int version);
    int Compact(ReconObject* recon, int version, iResFile* pFile, short id);
    int Reconstitute(ReconObject* recon, iResFile* pFile, short id, int* version);
    void Reconstitute(ReconObject* recon, Memory::HandleNode* hmem, int* version);
    static void Swizzle(void* recon, int);
#if defined(EA_SYSTEM_BIG_ENDIAN)
    void SwapFourByteNumber(unsigned int* pNumber);
#endif
};

class ReconObject
{
public:
    virtual ~ReconObject();
    virtual void DoStream(ReconBuffer*, int);
    virtual int GetType();
};

template <class T>
class SimpleReconObject : public ReconObject
{
public:
    SimpleReconObject(T* obj, int type)
    {
        fObj = obj;
        fType = type;
    }
    virtual void DoStream(ReconBuffer* r, int version) { fObj->DoStream(r, version); }
    virtual int GetType() { return fType; }

private:
    T* fObj;
    int fType;
};

template <class T>
int ReconLoadObject(T* obj, iResFile* file, int type, short id, int* version)
{
    SimpleReconObject<T> recon(obj, type);
    ReconBuilder rb;
    return rb.Reconstitute(&recon, file, id, version);
}

template <class T>
void ReconLoadObject(T* obj, Memory::HandleNode* mem, int type, int* version)
{
    SimpleReconObject<T> recon(obj, type);
    ReconBuilder rb;
    rb.Reconstitute(&recon, mem, version);
}

template <class T>
int ReconSaveObject(T* obj, iResFile* file, int type, short id, int version)
{
    SimpleReconObject<T> recon(obj, type);
    ReconBuilder rb;
    return rb.Compact(&recon, version, file, id);
}

template <class T>
Memory::HandleNode* ReconSaveObject(T* obj, int type, int version)
{
    SimpleReconObject<T> recon(obj, type);
    ReconBuilder rb;
    return rb.Compact(&recon, version);
}

class Scheme
{
public:
    Precision* GetPrecision(int i);
    int GetSize(int intVal);
    Scheme(int bcnt0, int bcnt1, int bcnt2, int bcnt3);

private:
    Precision precsn[4];
};

#endif
