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
        return len + asso_values[(unsigned char)str[len - 1]] + asso_values[(unsigned char)str[0]];
    }
};

LoadVarsMembers* LoadVarsMembersIndex::in_word_set(const char* str, unsigned int len)
{
    static LoadVarsMembers wordlist[] = {
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "load", LoadVarsMember_load },
        { "", 0 },
        { "loaded", LoadVarsMember_loaded },
        { "", 0 },
        { "toString", LoadVarsMember_toString },
        { "send", LoadVarsMember_send },
        { "", 0 },
        { "contentType", LoadVarsMember_contentType },
        { "", 0 },
        { "getBytesTotal", LoadVarsMember_getBytesTotal },
        { "getBytesLoaded", LoadVarsMember_getBytesLoaded },
        { "", 0 },
        { "sendAndLoad", LoadVarsMember_sendAndLoad },
    };

    if (len <= 14 && len >= 4)
    {
        int key = hash(str, len);
        if (key <= 16 && key >= 0)
        {
            const char* s = wordlist[key].szName;
            if (*str == *s && !strcmp(str + 1, s + 1))
            {
                return &wordlist[key];
            }
        }
    }

    return NULL;
}

#endif
