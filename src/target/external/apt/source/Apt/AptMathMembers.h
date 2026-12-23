#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTMATHMEMBERS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTMATHMEMBERS_H

#include <string.h>

struct MathMembers
{
    char* szName;
    int nIndex;
};

enum MathMemberId
{
    MathMember_sin = 1,
    MathMember_cos = 2,
    MathMember_atan2 = 3,
    MathMember_round = 4,
    MathMember_min = 5,
    MathMember_max = 6,
    MathMember_abs = 7,
    MathMember_acos = 8,
    MathMember_asin = 9,
    MathMember_atan = 10,
    MathMember_ceil = 11,
    MathMember_exp = 12,
    MathMember_floor = 13,
    MathMember_log = 14,
    MathMember_pow = 15,
    MathMember_random = 16,
    MathMember_sqrt = 17,
    MathMember_tan = 18,
};

class MathMembersIndex
{
public:
    static MathMembers* in_word_set(const char* str, unsigned int len);

    static unsigned int hash(const char* str, unsigned int len)
    {
        unsigned char asso_values[] = {
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 5,  50,
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 20, 50, 5,  5,  10, 0,  30,
            50, 50, 50, 50, 0,  10, 25, 50, 0,  50, 0,  0,  15, 50, 50, 0,  5,  50, 50, 50, 50, 50, 50, 50, 50, 50,
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
        };
        return len + asso_values[(unsigned char)str[len - 1]] + asso_values[(unsigned char)str[0]];
    }
};

MathMembers* MathMembersIndex::in_word_set(const char* str, unsigned int len)
{
    static MathMembers wordlist[] = {
        { "pow", MathMember_pow },       { "floor", MathMember_floor }, { "cos", MathMember_cos },
        { "ceil", MathMember_ceil },     { "round", MathMember_round }, { "exp", MathMember_exp },
        { "random", MathMember_random }, { "max", MathMember_max },     { "sqrt", MathMember_sqrt },
        { "abs", MathMember_abs },       { "acos", MathMember_acos },   { "sin", MathMember_sin },
        { "atan2", MathMember_atan2 },   { "log", MathMember_log },     { "min", MathMember_min },
        { "tan", MathMember_tan },       { "asin", MathMember_asin },   { "atan", MathMember_atan },
    };
    static signed char lookup[] = {
        -1, -1, -1, 0,  -1, 1,  -1, -1, 2,  3,  4,  -1, -1, 5,  -1, -1, 6,  -1, 7,  8,  -1, -1, -1, 9,  10,
        -1, -1, -1, 11, -1, 12, -1, -1, 13, -1, -1, -1, -1, 14, -1, -1, -1, -1, 15, -1, -1, -1, -2, -2, -66,
    };

    if (len <= 6 && len >= 3)
    {
        int key = hash(str, len);
        if (key <= 49 && key >= 0)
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
            else if (index < -18)
            {
                int offset = -1 - 18 - index;
                MathMembers* wordptr = &wordlist[18 + lookup[offset]];
                MathMembers* wordendptr = wordptr + -lookup[offset + 1];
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
