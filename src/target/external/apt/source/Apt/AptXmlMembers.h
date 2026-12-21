#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTXMLMEMBERS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTXMLMEMBERS_H

#include <string.h>


struct XmlMembers
{
    char* szName;
    int nIndex;
};


enum XmlMemberId
{
    XmlMember_appendChild = 1,
    XmlMember_attributes = 2,
    XmlMember_childNodes = 3,
    XmlMember_cloneNode = 4,
    XmlMember_firstChild = 5,
    XmlMember_hasChildNodes = 6,
    XmlMember_insertBefore = 7,
    XmlMember_lastChild = 8,
    XmlMember_nextSibling = 9,
    XmlMember_nodeName = 10,
    XmlMember_nodeType = 11,
    XmlMember_nodeValue = 12,
    XmlMember_parentNode = 13,
    XmlMember_previousSibling = 14,
    XmlMember_removeNode = 15,
    XmlMember_toString = 16,
    XmlMember_contentType = 100,
    XmlMember_createElement = 101,
    XmlMember_createTextNode = 102,
    XmlMember_docTypeDecl = 103,
    XmlMember_getBytesTotal = 104,
    XmlMember_getBytesLoaded = 105,
    XmlMember_ignoreWhite = 106,
    XmlMember_load = 107,
    XmlMember_loaded = 108,
    XmlMember_parseXml = 109,
    XmlMember_send = 110,
    XmlMember_sendAndLoad = 111,
    XmlMember_status = 112,
};


class XmlMemberIndex
{
public:
    static XmlMembers* in_word_set(const char* str, unsigned int len);
    static unsigned int hash(const char* str, unsigned int len);
};

#endif
