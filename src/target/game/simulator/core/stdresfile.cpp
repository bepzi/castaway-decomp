#include "target/game/simulator/core/stdresfile.h"
#include "target/game/simulator/core/seqresfile.h"

int StdResFile::Open(const StringBuffer& inName)
{
    int err = SeqResFile::Open(inName);
    if (err != 0)
    {
        return err;
    }

    iResFile* spiffFile = NULL;
    iResFile* iffFile = NULL;
    int count = CountFiles() - 1;
    while (count >= 0)
    {
        StackString<kMaxPathLength> fileName;
        StackString<kMaxPathLength> bareName;
        StackString<kMaxPathLength> extension;

        iResFile* file = GetFile(count);
        file->GetFileName(fileName);
        ExtractExtension(fileName, bareName, extension);

        if (extension.compareNoCase(StackString<5>(".spf")) == 0)
        {
            spiffFile = file;
        }
        else if (extension.compareNoCase(StackString<5>(".xml")) == 0)
        {
            iffFile = file;
        }
        count--;
    }

    if (spiffFile && iffFile)
    {
        AddProhibitedType(iffFile, 'SPR#');
        AddProhibitedType(iffFile, 'DGRP');
        AddProhibitedType(iffFile, 'PALT');
        AddProhibitedType(iffFile, 'BMP_');
        AddProhibitedType(iffFile, 'SPR2');
        AddExclusiveType(spiffFile, 'SPR#');
        AddExclusiveType(spiffFile, 'DGRP');
        AddExclusiveType(spiffFile, 'PALT');
        AddExclusiveType(spiffFile, 'BMP_');
        AddExclusiveType(spiffFile, 'SPR2');
    }

    return 0;
}

int EdithResFile::Open(const StringBuffer& inName)
{
    int err = SeqResFile::Open(inName);
    if (err != 0)
    {
        return err;
    }
    return 0;
}

void* DynCastSeqResFile(SeqResFile* file, SCID id) { return file->_dyncastimpl(id); }
