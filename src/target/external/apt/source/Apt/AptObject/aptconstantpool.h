#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTCONSTANTPOOL_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTCONSTANTPOOL_H


class AptValue;

struct AptConstantPool
{
    int nItems;
    AptValue** apItems;
};

#endif
