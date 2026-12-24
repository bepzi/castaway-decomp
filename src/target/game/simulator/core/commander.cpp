#include "target/game/simulator/core/commander.h"

Commander* Commander::sList = NULL;
int Commander::sId = 0;
bool gTraceCommands = false;

Commander::Commander()
{
    fWhat = 0;
    fNext = sList;
    fId = sId++;
    sList = this;
}

Commander::~Commander()
{
    for (Commander** remove = &sList; *remove; remove = &(*remove)->fNext)
    {
        if (*remove == this)
        {
            *remove = (*remove)->fNext;
            return;
        }
    }
}

bool Commander::DoCommand(short, int) { return false; }

bool GlobalDispatch(short command, int info)
{
    bool respondedTo = false;
    Commander* next;
    for (Commander* cmd = Commander::sList; cmd; cmd = next)
    {
        next = cmd->fNext;
        if (cmd->DoCommand(command, info))
        {
            respondedTo = true;
        }
    }

    return respondedTo;
}
