#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTSTRINGMEMBERS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTSTRINGMEMBERS_H

#include <string.h>

struct StringMembers
{
    char* szName;
    int nIndex;
};

enum StringMemberId
{
    StringMember_length = 1,
    StringMember_charAt = 2,
    StringMember_charCodeAt = 3,
    StringMember_concat = 4,
    StringMember_fromCharCode = 5,
    StringMember_indexOf = 6,
    StringMember_lastIndexOf = 7,
    StringMember_slice = 8,
    StringMember_split = 9,
    StringMember_substr = 10,
    StringMember_substring = 11,
    StringMember_toLowerCase = 12,
    StringMember_toUpperCase = 13,
};

class StringMembersIndex
{
public:
    static StringMembers* in_word_set(const char* str, unsigned int len);

    static unsigned int hash(const char* str, unsigned int len)
    {
        unsigned char asso_values[] = {
            23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23,
            23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23,
            23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23,
            23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 0,  23, 10, 0,  0,
            10, 0,  23, 23, 0,  23, 23, 23, 23, 23, 14, 0,  0,  23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23,
            23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23,
            23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23,
            23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23,
            23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23,
            23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23,
        };
        return len + asso_values[(unsigned char)str[len - 1]] + asso_values[(unsigned char)str[0]];
    }
};

StringMembers* StringMembersIndex::in_word_set(const char* str, unsigned int len)
{
    static StringMembers wordlist[] = {
        { "split", StringMember_split },
        { "charAt", StringMember_charAt },
        { "concat", StringMember_concat },
        { "indexOf", StringMember_indexOf },
        { "substring", StringMember_substring },
        { "charCodeAt", StringMember_charCodeAt },
        { "lastIndexOf", StringMember_lastIndexOf },
        { "slice", StringMember_slice },
        { "length", StringMember_length },
        { "substr", StringMember_substr },
        { "toLowerCase", StringMember_toLowerCase },
        { "toUpperCase", StringMember_toUpperCase },
        { "fromCharCode", StringMember_fromCharCode },
    };
    static signed char lookup[] = {
        -1, -1, -1, -1, -1, 0, -26, 3, -1, 4, 5, 6, -12, -2, -1, 7, 8, -1, -3, -2, 9, -32, 12,
    };

    if (len <= 12 && len >= 5)
    {
        int key = hash(str, len);
        if (key <= 22 && key >= 0)
        {
            int index = lookup[key];
            if (index >= 0)
            {
                const char* s = wordlist[index].szName;
                if (*str == *s && !strcmp(str + 1, s + 1))
                {
                    return &wordlist[index];
                }
            }
            else if (index < -13)
            {
                int offset = -1 - 13 - index;
                StringMembers* wordptr = &wordlist[13 + lookup[offset]];
                StringMembers* wordendptr = wordptr + -lookup[offset + 1];
                while (wordptr < wordendptr)
                {
                    const char* s = wordptr->szName;
                    if (*str == *s && !strcmp(str + 1, s + 1))
                    {
                        return wordptr;
                    }
                    wordptr++;
                }
            }
        }
    }

    return NULL;
}

#endif
