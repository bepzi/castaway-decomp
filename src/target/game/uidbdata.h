#ifndef TARGET_GAME_UIDBDATA_H
#define TARGET_GAME_UIDBDATA_H

struct UIDBData
{
    enum eUIDBDataType
    {
        eUIDBInt = 'i',
        eUIDBFloat = 'f',
        eUIDBString = 's',
        eUIDBNone = 0
    };

    char* name;
    UIDBData::eUIDBDataType type;

    union
    {
        int idata;
        float fdata;
        unsigned short* sdata;
    };
};

#endif
