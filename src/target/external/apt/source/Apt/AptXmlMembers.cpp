#include "target/external/apt/source/Apt/AptXmlMembers.h"
#include <string.h>

XmlMembers* XmlMemberIndex::in_word_set(const char* str, unsigned int len)
{
    static XmlMembers wordlist[] = {
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "send", 110 },
        { "", 0 },
        { "status", 112 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "nextSibling", 9 },
        { "insertBefore", 7 },
        { "getBytesTotal", 104 },
        { "getBytesLoaded", 105 },
        { "", 0 },
        { "appendChild", 1 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "firstChild", 5 },
        { "sendAndLoad", 111 },
        { "", 0 },
        { "", 0 },
        { "cloneNode", 4 },
        { "childNodes", 3 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "attributes", 2 },
        { "ignoreWhite", 106 },
        { "", 0 },
        { "", 0 },
        { "lastChild", 8 },
        { "load", 107 },
        { "", 0 },
        { "loaded", 108 },
        { "hasChildNodes", 6 },
        { "", 0 },
        { "", 0 },
        { "removeNode", 15 },
        { "", 0 },
        { "createElement", 101 },
        { "createTextNode", 102 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "parseXml", 109 },
        { "nodeType", 11 },
        { "", 0 },
        { "", 0 },
        { "contentType", 100 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "docTypeDecl", 103 },
        { "", 0 },
        { "toString", 16 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "nodeName", 10 },
        { "", 0 },
        { "parentNode", 13 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "nodeValue", 12 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "previousSibling", 14 },
    };

    if (len <= 15 && len >= 4)
    {
        int key = hash(str, len);
        if (key <= 76 && key >= 0)
        {
            const char* s = wordlist[key].szName;
            if (*str == *s && !strcmp(str + 1, s + 1))
                return &wordlist[key];
        }
    }

    return NULL;
}

unsigned int XmlMemberIndex::hash(const char* str, unsigned int len)
{
    unsigned char asso_values[] = {
        77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77,
        77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77,
        77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 10, 10, 77, 77, 77, 77, 77, 77, 77, 10, 77,
        15, 77, 77, 77, 77, 77, 10, 77, 77, 77, 15, 77, 77, 77, 77, 77, 77, 77, 77, 25, 20, 77, 0,  0,  77, 20,
        0,  0,  77, 77, 0,  77, 0,  31, 5,  77, 30, 0,  0,  5,  77, 77, 77, 10, 77, 77, 77, 77, 77, 77, 77, 77,
        77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77,
        77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77,
        77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77,
        77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77,
        77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77, 77,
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
            hval += asso_values[(unsigned char)str[1]];
            break;
    }

    return hval;
}
