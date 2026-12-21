#include "target/game/simulator/core/commander.h"

Commander* Commander::sList;
int Commander::sId;
Globs* globs;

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
            break;
        }
    }
}

bool Commander::DoCommand(short, int) { return false; }

bool GlobalDispatch(short command, int info)
{
    bool respondedTo = false;
    Commander* next = Commander::sList;
    while (next)
    {
        Commander* cmd = next;
        next = cmd->fNext;
        if (cmd->DoCommand(command, info))
        {
            respondedTo = true;
        }
    }
    return respondedTo;
}
