#include "target/game/simulator/core/objresfile.h"
#include "globs.h"
#include "objectfolder.h"
#include "treetab.h"

StdResFile* ObjResFile::OpenXmlFile(StdResFile* file, StringBuffer& name)
{
    name.append(".xml", -1);
    if (file->Open(name) != 0)
    {
        delete file;
        return NULL;
    }
    return file;
}

ObjResFile::~ObjResFile() { GetObjectFolder()->DeletingResFile(this); }

int ObjResFile::Open(const StringBuffer& name)
{
    int result = StdResFile::Open(name);
    if (result == 0)
    {
        GetObjectFolder()->CreatingResFile(this);
    }
    return result;
}
