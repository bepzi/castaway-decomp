#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTARRAYMEMBERS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTARRAYMEMBERS_H

#include <string.h>

struct ArrayMembers
{
    char* szName;
    int nIndex;
};

enum ArrayMemberId
{
    ArrayMember_length = 1,
    ArrayMember_concat = 2,
    ArrayMember_join = 3,
    ArrayMember_pop = 4,
    ArrayMember_push = 5,
    ArrayMember_shift = 6,
    ArrayMember_unshift = 7,
    ArrayMember_reverse = 8,
    ArrayMember_sort = 9,
    ArrayMember_splice = 10,
    ArrayMember_slice = 11,
    ArrayMember_sortOn = 12,
    ArrayMember_toString = 13,
};

class ArrayMembersIndex
{
public:
    static ArrayMembers* in_word_set(const char* str, unsigned int len);

    static unsigned int hash(const char* str, unsigned int len)
    {
        unsigned char asso_values[] = {
            28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28,
            28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28,
            28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28,
            28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 5,  28, 15, 28, 0,
            10, 28, 5,  28, 0,  28, 0,  28, 0,  28, 5,  0,  0,  0,  28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28,
            28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28,
            28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28,
            28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28,
            28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28,
            28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28,
        };
        return asso_values[(unsigned char)str[0]] + len + asso_values[(unsigned char)str[len - 1]];
    }
};

ArrayMembers* ArrayMembersIndex::in_word_set(const char* str, unsigned int len)
{
    static ArrayMembers wordlist[] = {
        { "", 0 },        { "", 0 },        { "", 0 },          { "pop", 4 },     { "sort", 9 },   { "shift", 6 },
        { "sortOn", 12 }, { "unshift", 7 }, { "toString", 13 }, { "join", 3 },    { "", 0 },       { "concat", 2 },
        { "", 0 },        { "", 0 },        { "push", 5 },      { "", 0 },        { "length", 1 }, { "", 0 },
        { "", 0 },        { "", 0 },        { "slice", 11 },    { "splice", 10 }, { "", 0 },       { "", 0 },
        { "", 0 },        { "", 0 },        { "", 0 },          { "reverse", 8 },
    };

    if (len <= 8 && len >= 3)
    {
        int key = hash(str, len);
        if (key <= 27 && key >= 0)
        {
            const char* s = wordlist[key].szName;
            if (*str == *s && !strcmp(str + 1, s + 1))
                return &wordlist[key];
        }
    }

    return NULL;
}

#endif
