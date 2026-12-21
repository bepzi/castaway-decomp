#ifndef TARGET_GAME_SIMULATOR_CORE_OBJRESFILE_H
#define TARGET_GAME_SIMULATOR_CORE_OBJRESFILE_H

#include "target/game/simulator/core/stdresfile.h"

class StringBuffer;

class ObjResFile : public StdResFile
{
public:
    static const char* GetXmlExtension();
    static void DeleteResFile(StdResFile* file);
    virtual ~ObjResFile();
    virtual void* _dyncastimpl(SCID id)
    {
        if (id == SCID_ObjResFile)
            return this;
        return ((iResFile*)this)->_dyncastimpl(id);
    }
    virtual int Open(const StringBuffer& name);
};

#endif
