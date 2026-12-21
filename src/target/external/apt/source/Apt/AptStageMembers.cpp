#include "target/external/apt/source/Apt/AptStageMembers.h"
#include <string.h>

StageMembers* StageMembersIndex::in_word_set(const char* str, unsigned int len)
{
    static unsigned char lengthtable[] = {
        5, 6, 9, 5, 11, 14,
    };
    static StageMembers wordlist[] = {
        { "align", 1 }, { "height", 2 },        { "scaleMode", 4 },
        { "width", 3 }, { "addListener", 100 }, { "removeListener", 101 },
    };
    static signed char lookup[] = {
        -1, -1, -1, -1, -1, 0, 1, -1, -1, 2, 3, 4, -1, -1, 5,
    };
    if (len <= 14 && len >= 5)
    {
        int key = hash(str, len);
        if (key <= 14 && key >= 0)
        {
            int index = lookup[key];
            if (index >= 0)
            {
                if (len == lengthtable[index])
                {
                    const char* s = wordlist[index].szName;
                    if (*str == *s && !memcmp(str + 1, s + 1, len - 1))
                        return &wordlist[index];
                }
            }
        }
    }
    return NULL;
}

unsigned int StageMembersIndex::hash(const char* str, unsigned int len)
{
    unsigned char asso_values[] = {
        15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
        15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
        15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 0,  15,
        15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 0,  0,  0,  15, 0,
        15, 0,  15, 15, 0,  15, 15, 0,  15, 15, 15, 15, 5,  15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
        15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
        15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
        15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
        15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
        15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15,
    };
    int hval = len;
    switch (hval)
    {
        default:
        case 8:
            hval += asso_values[(unsigned char)str[7]];
        case 7:
        case 6:
        case 5:
        case 4:
            hval += asso_values[(unsigned char)str[3]];
        case 3:
        case 2:
            hval += asso_values[(unsigned char)str[1]];
            break;
    }
    return hval;
}
