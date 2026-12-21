#include "target/game/simulator/core/seqresfile.h"

#include "target/game/simulator/core/iffresfile2.h"
#include "target/game/simulator/utility/fileutils.h"
static int TryCatExtension(StackString<kMaxPathLength>& origPath, SeqResFile::OpenSpec* openSpec)
{
    if (openSpec->fileType == 0)
        return 0;
    if (openSpec->extension.length() < 2 || openSpec->extension.charAt(0) != '.')
        return 0;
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
        return 0;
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
    int lastErr = -250;
    if (resFile)
    {
        StackString<kMaxPathLength> name;
        name.copy(inName);
        int temErr = -250;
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
        return lastErr;
    }
    return -250;
}

int SeqResFile::OpenIResFile(iResFile* resFile, const StringBuffer& inName, int ct, bool& success)
{
    bool bad;
    int lastErr = -0xfa;
    if (resFile)
    {
        StackString<kMaxPathLength> name;
        name.copy(inName);
        int temErr = -0xfa;
        if (TryCatExtension(name, &fOpenSpecs[ct]))
        {
            temErr = resFile->Open(name);
        }
        bad = false;
        if (temErr)
        {
            if (!resFile->ValidFile())
            {
                bad = true;
            }
        }
        if (!bad && !temErr)
        {
            resFile->ValidFile();
        }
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
    int lastErr = -0xfa;
    if (resFile)
    {
        StackString<kMaxPathLength> name;
        name.copy(inName);
        int temErr = -0xfa;
        if (TryCatExtension(name, &fOpenSpecs[ct]))
        {
            temErr = resFile->Delete(name);
        }
        if (temErr)
        {
            lastErr = temErr;
        }
        delete resFile;
        return lastErr;
    }
    return -0xfa;
}

int SeqResFile::Create(const StringBuffer& inName)
{
    int lastErr = -0xfa;
    StackString<32> created[8];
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
        if (!extCreated)
        {
            iResFile* temFile = NULL;
            switch (fOpenSpecs[ct].fileType)
            {
                case 2:
                    temFile = (iResFile*)new IFFResFile2();
                    break;
                case 3:
                    temFile = (iResFile*)new IFFBehResFile();
                    break;
                case 4:
                    temFile = (iResFile*)new IFFBehResFile();
                    break;
            }
            lastErr = CreateIResFile(temFile, inName, ct, createCnt, (StackString<32>**)created);
        }
    }
    return createCnt ? 0 : lastErr;
}

int SeqResFile::Delete(const StringBuffer& inName)
{
    int lastErr = -0xfa;
    for (int ct = 0; fOpenSpecs[ct].fileType; ct++)
    {
        iResFile* temFile = NULL;
        switch (fOpenSpecs[ct].fileType)
        {
            case 2:
                temFile = (iResFile*)new IFFResFile2();
                break;
            case 3:
                temFile = (iResFile*)new IFFBehResFile();
                break;
            case 4:
                temFile = (iResFile*)new IFFBehResFile();
                break;
        }
        lastErr = DeleteIResFile(temFile, inName, ct);
    }
    return lastErr;
}

int SeqResFile::Open(const StringBuffer& inName)
{
    int lastErr = -0xfa;
    Close();
    bool success = false;
    for (int ct = 0; fOpenSpecs[ct].fileType; ct++)
    {
        iResFile* temFile = NULL;
        switch (fOpenSpecs[ct].fileType)
        {
            case 2:
                temFile = (iResFile*)new IFFResFile2();
                break;
            case 3:
                temFile = (iResFile*)new IFFBehResFile();
                break;
            case 4:
                temFile = (iResFile*)new IFFBehResFile();
                break;
        }
        lastErr = OpenIResFile(temFile, inName, ct, success);
        if (fOpenSpecs[ct].fileType == 2)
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
