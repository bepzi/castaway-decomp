#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTTEXTMEMBERS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTTEXTMEMBERS_H

#include <string.h>

struct TextMembers
{
    char* szName;
    int nIndex;
};

enum TextMemberId
{
    TextMember_autoSize = 1,
    TextMember_background = 2,
    TextMember_backgroundColor = 3,
    TextMember_border = 4,
    TextMember_borderColor = 5,
    TextMember_hscroll = 6,
    TextMember_length = 7,
    TextMember_maxChars = 8,
    TextMember_maxscroll = 9,
    TextMember_multiline = 10,
    TextMember_scroll = 11,
    TextMember_text = 12,
    TextMember_textColor = 13,
    TextMember_textHeight = 14,
    TextMember_textWidth = 15,
    TextMember_type = 16,
    TextMember_variable = 17,
    TextMember_wordWrap = 18,
    TextMember_height = 19,
    TextMember_width = 20,
    TextMember_mouseWheelEnabled = 21,
};

class TextMembersIndex
{
public:
    static TextMembers* in_word_set(const char* str, unsigned int len);

    static unsigned int hash(const char* str, unsigned int len)
    {
        unsigned char asso_values[] = {
            30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30,
            30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30,
            30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30,
            30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 5,  30, 0,  0,  15, 30, 0,  30, 30,
            0,  30, 30, 30, 5,  0,  5,  0,  30, 30, 15, 0,  0,  10, 5,  15, 30, 25, 30, 30, 30, 30, 30, 30, 30, 30,
            30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30,
            30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30,
            30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30,
            30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30,
            30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30,
        };
        int hval = len;
        switch (hval)
        {
            default:
            case 9:
                hval += asso_values[(unsigned char)str[8]];
            case 8:
            case 7:
            case 6:
            case 5:
            case 4:
            case 3:
            case 2:
                hval += asso_values[(unsigned char)str[1]];
            case 1:
                hval += asso_values[(unsigned char)str[0]];
                break;
        }
        return hval;
    }
};

TextMembers* TextMembersIndex::in_word_set(const char* str, unsigned int len)
{
    static TextMembers wordlist[] = {
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "text", TextMember_text },
        { "", 0 },
        { "border", TextMember_border },
        { "hscroll", TextMember_hscroll },
        { "maxChars", TextMember_maxChars },
        { "textWidth", TextMember_textWidth },
        { "textHeight", TextMember_textHeight },
        { "length", TextMember_length },
        { "_height", TextMember_height },
        { "variable", TextMember_variable },
        { "maxscroll", TextMember_maxscroll },
        { "background", TextMember_background },
        { "borderColor", TextMember_borderColor },
        { "mouseWheelEnabled", TextMember_mouseWheelEnabled },
        { "autoSize", TextMember_autoSize },
        { "multiline", TextMember_multiline },
        { "backgroundColor", TextMember_backgroundColor },
        { "scroll", TextMember_scroll },
        { "", 0 },
        { "wordWrap", TextMember_wordWrap },
        { "textColor", TextMember_textColor },
        { "", 0 },
        { "_width", TextMember_width },
        { "", 0 },
        { "", 0 },
        { "type", TextMember_type },
    };

    if (len <= 17 && len >= 4)
    {
        int key = hash(str, len);
        if (key <= 29 && key >= 0)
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
