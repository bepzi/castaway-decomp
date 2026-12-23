#ifndef TARGET_GAME_SIMULATOR_CORE_STDRESFILE_H
#define TARGET_GAME_SIMULATOR_CORE_STDRESFILE_H

#include "target/game/simulator/core/seqresfile.h"

class StringBuffer;

class StdResFile : public SeqResFile
{
public:
    virtual void* _dyncastimpl(SCID id)
    {
        if (id == SCID_StdResFile)
        {
            return this;
        }
        return ((iResFile*)this)->_dyncastimpl(id);
    }
    virtual int Open(const StringBuffer& inName);
};

class EdithResFile : public SeqResFile
{
public:
    virtual int Open(const StringBuffer& inName);
};

#endif
