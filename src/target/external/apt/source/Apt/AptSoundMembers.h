#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTSOUNDMEMBERS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTSOUNDMEMBERS_H

#include <string.h>

struct SoundMembers
{
    char* szName;
    int nIndex;
};

enum SoundMemberId
{
    SoundMember_attachSound = 1,
    SoundMember_start = 2,
    SoundMember_stop = 3,
};

class SoundMembersIndex
{
public:
    static SoundMembers* in_word_set(const char* str, unsigned int len);

    static unsigned int hash(const char* str, unsigned int len)
    {
        unsigned char asso_values[] = {
            12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
            12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
            12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
            12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 0,  12, 12, 0,  12, 12, 12,
            12, 12, 12, 12, 12, 12, 12, 12, 0,  12, 12, 0,  0,  12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
            12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
            12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
            12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
            12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
            12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
        };
        return len + asso_values[(unsigned char)str[len - 1]] + asso_values[(unsigned char)str[0]];
    }
};

SoundMembers* SoundMembersIndex::in_word_set(const char* str, unsigned int len)
{
    static SoundMembers wordlist[] = {
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "stop", SoundMember_stop },
        { "start", SoundMember_start },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "attachSound", SoundMember_attachSound },
    };

    if (len <= 11 && len >= 4)
    {
        int key = hash(str, len);
        if (key <= 11 && key >= 0)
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
