#include "target/game/simulator/core/seqresfile.h"

#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/iffresfile2.h"
#include "target/game/simulator/utility/fileutils.h"

enum OpenSpecFileType
{
    kOpenSpecNone = 0,
    kOpenSpecIFF = 2,
    kOpenSpecIFFBeh3 = 3,
    kOpenSpecIFFBeh4 = 4
};

static const int kErrNoMatchingSpec = -250;
static const int kMaxCreatedFiles = 8;

static int TryCatExtension(StackString<kMaxPathLength>& origPath, SeqResFile::OpenSpec* openSpec)
{
    if (openSpec->fileType == kOpenSpecNone)
    {
        return 0;
    }
    if (openSpec->extension.length() < 2 || openSpec->extension.charAt(0) != '.')
    {
        return 0;
    }

    StackString<kMaxPathLength> myExt(openSpec->extension);
    StackString<kMaxPathLength> ext;
    StackString<kMaxPathLength> barePath;
    ExtractExtension(origPath, barePath, ext);
    if (ext.length() > 0)
    {
        return ext.compareNoCase(myExt) == 0;
    }

    StackString<kMaxPathLength> bareName;
    ExtractFileName(barePath, bareName);
    if (bareName.length() == 0)
    {
        return 0;
    }

    origPath.copy(barePath);
    origPath.append(myExt, -1);
    return 1;
}

SeqResFile::~SeqResFile()
{
    int count = CountFiles();
    while (--count >= 0)
    {
        iResFile* del = GetFile(count);
        RemoveFile(del);
        delete del;
    }
}

int SeqResFile::CreateIResFile(iResFile* resFile,
                               const StringBuffer& inName,
                               int ct,
                               int& createCnt,
                               StackString<32>** createdStr)
{
    int lastErr = kErrNoMatchingSpec;
    if (resFile)
    {
        StackString<kMaxPathLength> name;
        name.copy(inName);

        int temErr = kErrNoMatchingSpec;
        if (TryCatExtension(name, &fOpenSpecs[ct]))
        {
            temErr = resFile->Create(name);
        }

        if (temErr)
        {
            lastErr = temErr;
        }
        else
        {
            (*createdStr)[createCnt++].copy(fOpenSpecs[ct].extension);
        }

        delete resFile;
        if (lastErr == kResErrFileExists)
        {
            return lastErr;
        }
    }

    return lastErr;
}

int SeqResFile::OpenIResFile(iResFile* resFile, const StringBuffer& inName, int ct, bool& success)
{
    int lastErr = kErrNoMatchingSpec;
    if (resFile)
    {
        StackString<kMaxPathLength> name;
        name.copy(inName);

        int temErr = kErrNoMatchingSpec;
        if (TryCatExtension(name, &fOpenSpecs[ct]))
        {
            temErr = resFile->Open(name);
        }

        E_ASSERT((temErr && !resFile->ValidFile()) || (!temErr && resFile->ValidFile()));

        if (temErr)
        {
            lastErr = temErr;
            delete resFile;
        }
        else
        {
            AddFile(resFile);
            success = true;
        }
    }

    return lastErr;
}

int SeqResFile::DeleteIResFile(iResFile* resFile, const StringBuffer& inName, int ct)
{
    int lastErr = kErrNoMatchingSpec;
    if (resFile)
    {
        StackString<kMaxPathLength> name;
        name.copy(inName);

        int temErr = kErrNoMatchingSpec;
        if (TryCatExtension(name, &fOpenSpecs[ct]))
        {
            temErr = resFile->Delete(name);
        }

        if (temErr)
        {
            lastErr = temErr;
        }

        delete resFile;
        if (lastErr == kResErrNoWritableFile || lastErr == kResErrNotWritable)
        {
            return lastErr;
        }
    }

    return lastErr;
}

int SeqResFile::Create(const StringBuffer& inName)
{
    int lastErr = kErrNoMatchingSpec;
    StackString<32> created[kMaxCreatedFiles];
    int createCnt = 0;
    for (int ct = 0; fOpenSpecs[ct].fileType; ct++)
    {
        bool extCreated = false;
        for (int t = 0; t < createCnt; t++)
        {
            StackString<32> ext;
            ext.copy(fOpenSpecs[ct].extension);
            if (created[t].compareNoCase(ext) == 0)
            {
                extCreated = true;
                break;
            }
        }

        if (extCreated)
        {
            continue;
        }

        iResFile* temFile = NULL;
        switch (fOpenSpecs[ct].fileType)
        {
            case kOpenSpecIFF:
                temFile = (iResFile*)new IFFResFile2();
                break;
            case kOpenSpecIFFBeh3:
                temFile = (iResFile*)new IFFBehResFile();
                break;
            case kOpenSpecIFFBeh4:
                temFile = (iResFile*)new IFFBehResFile();
                break;
        }

        // POTENTIAL RETAIL BUG: wrong pointer type
        lastErr = CreateIResFile(temFile, inName, ct, createCnt, (StackString<32>**)created);
    }

    return createCnt ? 0 : lastErr;
}

int SeqResFile::Delete(const StringBuffer& inName)
{
    int lastErr = kErrNoMatchingSpec;
    bool success = false;
    for (int ct = 0; fOpenSpecs[ct].fileType; ct++)
    {
        iResFile* temFile = NULL;
        switch (fOpenSpecs[ct].fileType)
        {
            case kOpenSpecIFF:
                temFile = (iResFile*)new IFFResFile2();
                break;
            case kOpenSpecIFFBeh3:
                temFile = (iResFile*)new IFFBehResFile();
                break;
            case kOpenSpecIFFBeh4:
                temFile = (iResFile*)new IFFBehResFile();
                break;
        }

        lastErr = DeleteIResFile(temFile, inName, ct);
    }

    // POTENTIAL RETAIL BUG: success is never set
    return success ? 0 : lastErr;
}

int SeqResFile::Open(const StringBuffer& inName)
{
    int lastErr = kErrNoMatchingSpec;
    Close();

    bool success = false;
    for (int ct = 0; fOpenSpecs[ct].fileType; ct++)
    {
        iResFile* temFile = NULL;
        switch (fOpenSpecs[ct].fileType)
        {
            case kOpenSpecIFF:
                temFile = (iResFile*)new IFFResFile2();
                break;
            case kOpenSpecIFFBeh3:
                temFile = (iResFile*)new IFFBehResFile();
                break;
            case kOpenSpecIFFBeh4:
                temFile = (iResFile*)new IFFBehResFile();
                break;
        }

        lastErr = OpenIResFile(temFile, inName, ct, success);
        if (fOpenSpecs[ct].fileType == kOpenSpecIFF)
        {
            AddProhibitedType(temFile, 'BHAV');
            AddProhibitedType(temFile, 'POSI');
            AddProhibitedType(temFile, 'TREE');
            AddProhibitedType(temFile, 'TPRP');
        }
    }

    return success ? 0 : lastErr;
}

int SeqResFile::Close()
{
    int err = ChainResFile::Close();
    while (CountFiles())
    {
        iResFile* del = GetFile(0);
        RemoveFile(del);
        delete del;
    }
    return err;
}

void SeqResFile::GetFileName(StringBuffer& name)
{
    if (ValidFile())
    {
        StackString<kMaxPathLength> fullName;
        StackString<kMaxPathLength> ext;
        GetFile(0)->GetFileName(fullName);
        ExtractExtension(fullName, name, ext);
    }
}
