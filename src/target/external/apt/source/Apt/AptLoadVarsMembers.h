#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTLOADVARSMEMBERS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTLOADVARSMEMBERS_H

#include <string.h>

struct LoadVarsMembers
{
    char* szName;
    int nIndex;
};

enum LoadVarsMemberId
{
    LoadVarsMember_load = 1,
    LoadVarsMember_send = 2,
    LoadVarsMember_sendAndLoad = 3,
    LoadVarsMember_getBytesTotal = 4,
    LoadVarsMember_getBytesLoaded = 5,
    LoadVarsMember_loaded = 6,
    LoadVarsMember_toString = 7,
    LoadVarsMember_contentType = 8,
};

class LoadVarsMembersIndex
{
public:
    static LoadVarsMembers* in_word_set(const char* str, unsigned int len);

    static unsigned int hash(const char* str, unsigned int len)
    {
        unsigned char asso_values[] = {
            17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
            17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
            17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
            17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 0,  0,  0,  17, 0,
            17, 17, 17, 17, 0,  17, 17, 17, 17, 17, 17, 5,  0,  17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
            17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
            17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
            17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
            17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
            17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
        };
        return asso_values[(unsigned char)str[0]] + len + asso_values[(unsigned char)str[len - 1]];
    }
};

LoadVarsMembers* LoadVarsMembersIndex::in_word_set(const char* str, unsigned int len)
{
    static LoadVarsMembers wordlist[] = {
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "load", 1 },
        { "", 0 },
        { "loaded", 6 },
        { "", 0 },
        { "toString", 7 },
        { "send", 2 },
        { "", 0 },
        { "contentType", 8 },
        { "", 0 },
        { "getBytesTotal", 4 },
        { "getBytesLoaded", 5 },
        { "", 0 },
        { "sendAndLoad", 3 },
    };

    if (len <= 14 && len >= 4)
    {
        int key = hash(str, len);
        if (key <= 16 && key >= 0)
        {
            const char* s = wordlist[key].szName;
            if (*str == *s && !strcmp(str + 1, s + 1))
                return &wordlist[key];
        }
    }

    return NULL;
}

#endif
