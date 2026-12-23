#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTDATEMEMBERS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTDATEMEMBERS_H

#include <string.h>

struct DateMembers
{
    char* szName;
    int nIndex;
};

enum DateMemberId
{
    DateMember_getDate = 1,
    DateMember_getDay = 2,
    DateMember_getFullYear = 3,
    DateMember_getHours = 4,
    DateMember_getMilliseconds = 5,
    DateMember_getMinutes = 6,
    DateMember_getMonth = 7,
    DateMember_getSeconds = 8,
    DateMember_getTime = 9,
    DateMember_getTimezoneOffset = 10,
    DateMember_getUTCDate = 11,
    DateMember_getUTCDay = 12,
    DateMember_getUTCFullYear = 13,
    DateMember_getUTCHours = 14,
    DateMember_getUTCMilliseconds = 15,
    DateMember_getUTCMinutes = 16,
    DateMember_getUTCMonth = 17,
    DateMember_getUTCSeconds = 18,
    DateMember_getYear = 19,
    DateMember_setDate = 20,
    DateMember_setFullYear = 21,
    DateMember_setHours = 22,
    DateMember_setMilliseconds = 23,
    DateMember_setMinutes = 24,
    DateMember_setMonth = 25,
    DateMember_setSeconds = 26,
    DateMember_setTime = 27,
    DateMember_setUTCDate = 28,
    DateMember_setUTCFullYear = 29,
    DateMember_setUTCHours = 30,
    DateMember_setUTCMilliseconds = 31,
    DateMember_setUTCMinutes = 32,
    DateMember_setUTCMonth = 33,
    DateMember_setUTCSeconds = 34,
    DateMember_setYear = 35,
    DateMember_toString = 36,
    DateMember_UTC = 37,
};

class DateMembersIndex
{
public:
    static DateMembers* in_word_set(const char* str, unsigned int len);

    static unsigned int hash(const char* str, unsigned int len)
    {
        unsigned char asso_values[] = {
            58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58,
            58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58,
            58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 0,  58, 58, 58, 58, 58, 58, 58, 58, 58, 58,
            58, 58, 58, 58, 58, 58, 58, 0,  58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 30, 58, 15,
            30, 58, 58, 58, 58, 58, 58, 58, 58, 58, 5,  0,  25, 58, 58, 58, 58, 0,  58, 58, 58, 58, 58, 58, 58, 58,
            58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58,
            58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58,
            58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58,
            58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58,
            58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58, 58,
        };
        return len + asso_values[(unsigned char)str[len - 1]] + asso_values[(unsigned char)str[0]];
    }
};

DateMembers* DateMembersIndex::in_word_set(const char* str, unsigned int len)
{
    static DateMembers wordlist[] = {
        { "UTC", DateMember_UTC },
        { "setHours", DateMember_setHours },
        { "setMinutes", DateMember_setMinutes },
        { "setSeconds", DateMember_setSeconds },
        { "setUTCHours", DateMember_setUTCHours },
        { "setYear", DateMember_setYear },
        { "setUTCMinutes", DateMember_setUTCMinutes },
        { "setUTCSeconds", DateMember_setUTCSeconds },
        { "setMilliseconds", DateMember_setMilliseconds },
        { "setFullYear", DateMember_setFullYear },
        { "setUTCMilliseconds", DateMember_setUTCMilliseconds },
        { "setUTCFullYear", DateMember_setUTCFullYear },
        { "getDay", DateMember_getDay },
        { "getHours", DateMember_getHours },
        { "getUTCDay", DateMember_getUTCDay },
        { "getMinutes", DateMember_getMinutes },
        { "getSeconds", DateMember_getSeconds },
        { "getUTCHours", DateMember_getUTCHours },
        { "getYear", DateMember_getYear },
        { "getUTCMinutes", DateMember_getUTCMinutes },
        { "getUTCSeconds", DateMember_getUTCSeconds },
        { "getMilliseconds", DateMember_getMilliseconds },
        { "getFullYear", DateMember_getFullYear },
        { "getUTCMilliseconds", DateMember_getUTCMilliseconds },
        { "getUTCFullYear", DateMember_getUTCFullYear },
        { "setDate", DateMember_setDate },
        { "setTime", DateMember_setTime },
        { "setMonth", DateMember_setMonth },
        { "setUTCDate", DateMember_setUTCDate },
        { "setUTCMonth", DateMember_setUTCMonth },
        { "toString", DateMember_toString },
        { "getDate", DateMember_getDate },
        { "getTime", DateMember_getTime },
        { "getMonth", DateMember_getMonth },
        { "getUTCDate", DateMember_getUTCDate },
        { "getUTCMonth", DateMember_getUTCMonth },
        { "getTimezoneOffset", DateMember_getTimezoneOffset },
    };
    static signed char lookup[] = {
        -1, -1, -1,  0,  -1,  -1,  -35, -2, 1,   -1, -44, 4,  5,   -84, -1, 8,   9,  -1,  10, 11,
        -1, 12, -1,  13, 14,  -82, 17,  18, -73, -1, 21,  22, -1,  23,  24, -18, -2, -80, 27, -1,
        28, 29, -12, -2, -22, -2,  -31, -2, 30,  -1, -6,  -2, -88, 33,  -1, 34,  35, 36,
    };

    if (len <= 18 && len >= 3)
    {
        int key = hash(str, len);
        if (key <= 57 && key >= 0)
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
            else if (index < -37)
            {
                int offset = -1 - 37 - index;
                DateMembers* wordptr = &wordlist[37 + lookup[offset]];
                DateMembers* wordendptr = wordptr + -lookup[offset + 1];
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
