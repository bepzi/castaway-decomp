#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECTS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECTS_H

#include <string.h>

struct Objects
{
    char* szName;
    int nIndex;
};

enum ObjectId
{
    Object_target = 1,
    Object_this = 2,
    Object_root = 3,
    Object_Key = 4,
    Object_Math = 5,
    Object_level0 = 6,
    Object_level1 = 7,
    Object_level2 = 8,
    Object_level3 = 9,
    Object_level4 = 10,
    Object_level5 = 11,
    Object_level6 = 12,
    Object_level7 = 13,
    Object_level8 = 14,
    Object_level9 = 15,
    Object_parent = 16,
    Object_extern = 17,
    Object_super = 18,
    Object_global = 19,
    Object_Mouse = 20,
    Object_level10 = 21,
    Object_level11 = 22,
    Object_level12 = 23,
    Object_level13 = 24,
    Object_level14 = 25,
    Object_level15 = 26,
    Object_level16 = 27,
    Object_level17 = 28,
    Object_level18 = 29,
    Object_level19 = 30,
    Object_level20 = 31,
    Object_level21 = 32,
    Object_level22 = 33,
    Object_level23 = 34,
    Object_level24 = 35,
    Object_String = 36,
    Object_Stage = 37,
};

class ObjectIndex
{
public:
    static Objects* in_word_set(const char* str, unsigned int len);

    static unsigned int hash(const char* str, unsigned int len)
    {
        unsigned char asso_values[] = {
            38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
            38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 5,  0,  15, 20,
            25, 30, 23, 8,  13, 18, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 0,  38, 5,
            38, 38, 38, 38, 38, 0,  38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 0,  38, 38, 10, 38, 38, 0,  38, 10,
            38, 38, 38, 38, 0,  38, 0,  38, 38, 38, 5,  25, 9,  38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
            38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
            38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
            38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
            38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
            38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38, 38,
        };
        int hval = len;
        switch (hval)
        {
            default:
            case 7:
                hval += asso_values[(unsigned char)str[6]];
            case 6:
            case 5:
                hval += asso_values[(unsigned char)str[4]];
            case 4:
            case 3:
            case 2:
            case 1:
                hval += asso_values[(unsigned char)str[0]];
                break;
        }
        return hval;
    }
};

Objects* ObjectIndex::in_word_set(const char* str, unsigned int len)
{
    static Objects wordlist[] = {
        { "Key", Object_Key },          { "Stage", Object_Stage },      { "String", Object_String },
        { "_level1", Object_level1 },   { "_level10", Object_level10 }, { "_level19", Object_level19 },
        { "_level18", Object_level18 }, { "_level17", Object_level17 }, { "_level16", Object_level16 },
        { "_level15", Object_level15 }, { "_level14", Object_level14 }, { "_level13", Object_level13 },
        { "_level12", Object_level12 }, { "_level11", Object_level11 }, { "Math", Object_Math },
        { "Mouse", Object_Mouse },      { "extern", Object_extern },    { "_level0", Object_level0 },
        { "this", Object_this },        { "_root", Object_root },       { "_level7", Object_level7 },
        { "_parent", Object_parent },   { "_global", Object_global },   { "_level8", Object_level8 },
        { "_level2", Object_level2 },   { "_level20", Object_level20 }, { "_level24", Object_level24 },
        { "_level23", Object_level23 }, { "_level22", Object_level22 }, { "_level21", Object_level21 },
        { "_level9", Object_level9 },   { "_target", Object_target },   { "_level3", Object_level3 },
        { "_level6", Object_level6 },   { "_level4", Object_level4 },   { "super", Object_super },
        { "_level5", Object_level5 },
    };
    static signed char lookup[] = {
        -1,  -1, -1, 0,  -1,  1,  2,  3,  -56, 14,  15, 16, 17, 18, 19, 20, 21, 22, -33,
        -10, 23, -1, 24, -66, -1, 30, 31, 32,  -12, -5, 33, -1, 34, -1, -1, 35, -1, 36,
    };

    if (len <= 8 && len >= 3)
    {
        int key = hash(str, len);
        if (key <= 37 && key >= 0)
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
                Objects* wordptr = &wordlist[37 + lookup[offset]];
                Objects* wordendptr = wordptr + -lookup[offset + 1];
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
