#ifndef TARGET_GAME_SIMULATOR_CORE_SEQRESFILE_H
#define TARGET_GAME_SIMULATOR_CORE_SEQRESFILE_H

#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/core/chainresfile.h"

class StringBuffer;
class iResFile;

class SeqResFile : public ChainResFile
{
public:
    struct OpenSpec;
    struct OpenSpec
    {
        int fileType;
        StackString<8> extension;
    };

    virtual ~SeqResFile();
    virtual void* _dyncastimpl(SCID id)
    {
        if (id == SCID_SeqResFile)
        {
            return this;
        }
        return ((iResFile*)this)->_dyncastimpl(id);
    }
    virtual int Create(const StringBuffer& inName);
    virtual int Delete(const StringBuffer& inName);
    virtual int Open(const StringBuffer& inName);
    virtual int Close();
    virtual void GetFileName(StringBuffer& name);
    int CreateIResFile(iResFile* resFile,
                       const StringBuffer& inName,
                       int ct,
                       int& createCnt,
                       StackString<32>** createdStr);
    int OpenIResFile(iResFile* resFile, const StringBuffer& inName, int ct, bool& success);
    int DeleteIResFile(iResFile* resFile, const StringBuffer& inName, int ct);

private:
    OpenSpec fOpenSpecs[9];
};

#endif
