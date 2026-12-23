#include "target/game/simulator/core/objresfile.h"
#include "globs.h"
#include "objectfolder.h"
#include "treetab.h"

const char* ObjResFile::GetXmlExtension() { return ".xml"; }

void ObjResFile::DeleteResFile(StdResFile* file) { delete file; }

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
