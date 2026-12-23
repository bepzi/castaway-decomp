#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUEFACTORY_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUEFACTORY_H

class AptValue;

class AptValueFactory
{
public:
    static AptValue* CreateString(const char* szValue);
    static AptValue* CreateString();
    static AptValue* CreateUndefined();
};

#endif
