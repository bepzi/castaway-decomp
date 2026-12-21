#ifndef TARGET_GAME_SIMULATOR_QDATA_PROPREF_H
#define TARGET_GAME_SIMULATOR_QDATA_PROPREF_H

struct PropRef
{
    unsigned int GetCorrectID(bool useChild) const
    {
        unsigned int retval;
        if (useChild)
        {
            if (childID != 0)
            {
                retval = childID;
            }
            else
            {
                retval = id;
            }
        }
        else
        {
            retval = id;
        }
        return retval;
    }

    unsigned int id;
    unsigned int childID;
    unsigned int uMemoryCost;
    unsigned char showInWindow;
};

#endif
