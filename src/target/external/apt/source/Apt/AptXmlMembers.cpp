#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptXmlMembers.h"
#include <string.h>
#include "target/external/apt/source/Apt/_Apt.inl"

inline unsigned int XmlMemberIndex::hash(const char* str, unsigned int len)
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

XmlMembers* XmlMemberIndex::in_word_set(const char* str, unsigned int len)
{
    static XmlMembers wordlist[] = {
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "send", XmlMember_send },
        { "", 0 },
        { "status", XmlMember_status },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "nextSibling", XmlMember_nextSibling },
        { "insertBefore", XmlMember_insertBefore },
        { "getBytesTotal", XmlMember_getBytesTotal },
        { "getBytesLoaded", XmlMember_getBytesLoaded },
        { "", 0 },
        { "appendChild", XmlMember_appendChild },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "firstChild", XmlMember_firstChild },
        { "sendAndLoad", XmlMember_sendAndLoad },
        { "", 0 },
        { "", 0 },
        { "cloneNode", XmlMember_cloneNode },
        { "childNodes", XmlMember_childNodes },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "attributes", XmlMember_attributes },
        { "ignoreWhite", XmlMember_ignoreWhite },
        { "", 0 },
        { "", 0 },
        { "lastChild", XmlMember_lastChild },
        { "load", XmlMember_load },
        { "", 0 },
        { "loaded", XmlMember_loaded },
        { "hasChildNodes", XmlMember_hasChildNodes },
        { "", 0 },
        { "", 0 },
        { "removeNode", XmlMember_removeNode },
        { "", 0 },
        { "createElement", XmlMember_createElement },
        { "createTextNode", XmlMember_createTextNode },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "parseXml", XmlMember_parseXml },
        { "nodeType", XmlMember_nodeType },
        { "", 0 },
        { "", 0 },
        { "contentType", XmlMember_contentType },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "docTypeDecl", XmlMember_docTypeDecl },
        { "", 0 },
        { "toString", XmlMember_toString },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "nodeName", XmlMember_nodeName },
        { "", 0 },
        { "parentNode", XmlMember_parentNode },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "nodeValue", XmlMember_nodeValue },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "", 0 },
        { "previousSibling", XmlMember_previousSibling },
    };

    if (len <= 15 && len >= 4)
    {
        int key = hash(str, len);
        if (key <= 76 && key >= 0)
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
