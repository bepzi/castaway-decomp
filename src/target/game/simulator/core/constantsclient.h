#ifndef TARGET_GAME_SIMULATOR_CORE_CONSTANTSCLIENT_H
#define TARGET_GAME_SIMULATOR_CORE_CONSTANTSCLIENT_H

class ConstantsClient
{
public:
    virtual unsigned int GetFileID() = 0;
    virtual signed short GetID() = 0;
    virtual void UpdateConstants() = 0;
};

#endif
