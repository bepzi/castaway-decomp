#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTKEYMEMBERS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTKEYMEMBERS_H

#include <string.h>

struct KeyMembers
{
    char* szName;
    int nIndex;
};

enum KeyMemberId
{
    KeyMember_BACKSPACE = 1,
    KeyMember_CAPSLOCK = 2,
    KeyMember_CONTROL = 3,
    KeyMember_DELETEKEY = 4,
    KeyMember_DOWN = 5,
    KeyMember_END = 6,
    KeyMember_ENTER = 7,
    KeyMember_ESCAPED = 8,
    KeyMember_HOME = 9,
    KeyMember_INSERT = 10,
    KeyMember_LEFT = 11,
    KeyMember_PGDN = 12,
    KeyMember_PGUP = 13,
    KeyMember_RIGHT = 14,
    KeyMember_SHIFT = 15,
    KeyMember_SPACE = 16,
    KeyMember_TAB = 17,
    KeyMember_UP = 18,
    KeyMember_isDown = 100,
    KeyMember_isToggled = 101,
    KeyMember_getCode = 102,
    KeyMember_getController = 103,
    KeyMember_addListener = 104,
    KeyMember_removeListener = 105,
    KeyMember_getAnalogStickInfo = 106,
    KeyMember_getAscii = 107,
};

class KeyMembersIndex
{
public:
    static KeyMembers* in_word_set(const char* str, unsigned int len);
    static unsigned int hash(const char* str, unsigned int len)
    {
        unsigned char asso_values[] = {
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 0,  50, 0,  50, 0,  5,  25, 0,  10, 50, 30, 0,  50,
            20, 0,  0,  50, 50, 5,  15, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 0,  0,  50, 50,
            50, 0,  50, 50, 50, 50, 50, 0,  50, 50, 0,  25, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
            50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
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
};

KeyMembers* KeyMembersIndex::in_word_set(const char* str, unsigned int len)
{
    static unsigned char lengthtable[] = {
        2, 3, 4, 5, 7, 8, 9, 5, 11, 7, 13, 14, 5, 18, 4, 7, 3, 4, 5, 6, 4, 6, 9, 9, 8, 4,
    };
    static KeyMembers wordlist[] = {
        { "UP", KeyMember_UP },
        { "TAB", KeyMember_TAB },
        { "HOME", KeyMember_HOME },
        { "SPACE", KeyMember_SPACE },
        { "getCode", KeyMember_getCode },
        { "getAscii", KeyMember_getAscii },
        { "DELETEKEY", KeyMember_DELETEKEY },
        { "SHIFT", KeyMember_SHIFT },
        { "addListener", KeyMember_addListener },
        { "ESCAPED", KeyMember_ESCAPED },
        { "getController", KeyMember_getController },
        { "removeListener", KeyMember_removeListener },
        { "RIGHT", KeyMember_RIGHT },
        { "getAnalogStickInfo", KeyMember_getAnalogStickInfo },
        { "LEFT", KeyMember_LEFT },
        { "CONTROL", KeyMember_CONTROL },
        { "END", KeyMember_END },
        { "DOWN", KeyMember_DOWN },
        { "ENTER", KeyMember_ENTER },
        { "INSERT", KeyMember_INSERT },
        { "PGUP", KeyMember_PGUP },
        { "isDown", KeyMember_isDown },
        { "isToggled", KeyMember_isToggled },
        { "BACKSPACE", KeyMember_BACKSPACE },
        { "CAPSLOCK", KeyMember_CAPSLOCK },
        { "PGDN", KeyMember_PGDN },
    };
    static signed char lookup[] = {
        -1, -1, 0,  1,  2,  3,  -1, 4,  5,  6,  7,  8,  9,  10, 11, 12, -1, -1, 13, 14, -1, -1, 15, 16, 17,
        18, 19, -1, -1, 20, -1, 21, -1, -1, 22, -1, -1, -1, -1, 23, -1, -1, -1, 24, -1, -1, -1, -1, -1, 25,
    };

    if (len <= 18 && len >= 2)
    {
        int key = hash(str, len);
        if (key <= 49 && key >= 0)
        {
            int index = lookup[key];
            if (index >= 0)
            {
                if (len == lengthtable[index])
                {
                    const char* s = wordlist[index].szName;
                    if (*str == *s && !memcmp(str + 1, s + 1, len - 1))
                    {
                        return &wordlist[index];
                    }
                }
            }
        }
    }

    return NULL;
}

#endif
