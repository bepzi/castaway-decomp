#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTTEXTFORMATMEMBERS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTTEXTFORMATMEMBERS_H

#include <string.h>

struct TextFormatMembers
{
    char* szName;
    int nIndex;
};

enum TextFormatMemberId
{
    TextFormatMember_align = 1,
    TextFormatMember_blockIndent = 2,
    TextFormatMember_bold = 3,
    TextFormatMember_bullet = 4,
    TextFormatMember_color = 5,
    TextFormatMember_font = 6,
    TextFormatMember_indent = 7,
    TextFormatMember_italic = 8,
    TextFormatMember_leading = 9,
    TextFormatMember_leftMargin = 10,
    TextFormatMember_rightMargin = 11,
    TextFormatMember_tabStops = 12,
    TextFormatMember_target = 13,
    TextFormatMember_size = 14,
    TextFormatMember_underline = 15,
    TextFormatMember_url = 16,
};

class TextFormatMembersIndex
{
public:
    static TextFormatMembers* in_word_set(const char* str, unsigned int len);

    static unsigned int hash(const char* str, unsigned int len)
    {
        unsigned char asso_values[] = {
            37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
            37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
            37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 10, 37, 37, 37, 0,
            37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 5,  15, 10, 0,  37, 10, 5,
            37, 10, 37, 37, 0,  37, 0,  0,  37, 37, 0,  0,  0,  0,  37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
            37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
            37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
            37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
            37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
            37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37, 37,
        };
        int hval = len;
        switch (hval)
        {
            default:
            case 8:
                hval += asso_values[(unsigned char)str[7]];
            case 7:
            case 6:
                hval += asso_values[(unsigned char)str[5]];
            case 5:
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

TextFormatMembers* TextFormatMembersIndex::in_word_set(const char* str, unsigned int len)
{
    static TextFormatMembers wordlist[] = {
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "url", 16 },
        { "size", 14 },
        { "", 0 },
        { "target", 13 },
        { "leading", 9 },
        { "tabStops", 12 },
        { "underline", 15 },
        { "align", 1 },
        { "rightMargin", 11 },
        { "", 0 },
        { "", 0 },
        { "font", 6 },
        { "color", 5 },
        { "indent", 7 },
        { "", 0 },
        { "", 0 },
        { "bold", 3 },
        { "leftMargin", 10 },
        { "bullet", 4 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "italic", 8 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "blockIndent", 2 },
    };

    if (len <= 11 && len >= 3)
    {
        int key = hash(str, len);
        if (key <= 36 && key >= 0)
        {
            const char* s = wordlist[key].szName;
            if (*str == *s && !strcmp(str + 1, s + 1))
                return &wordlist[key];
        }
    }

    return NULL;
}

#endif
