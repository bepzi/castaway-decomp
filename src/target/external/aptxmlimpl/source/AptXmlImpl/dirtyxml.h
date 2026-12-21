#ifndef TARGET_EXTERNAL_APTXMLIMPL_SOURCE_APTXMLIMPL_DIRTYXML_H
#define TARGET_EXTERNAL_APTXMLIMPL_SOURCE_APTXMLIMPL_DIRTYXML_H

#include "target/game/AptXmlInterfaces.h"

class IAptXml;

class CDirtyXmlImpl : public IAptXmlImpl
{
public:
    virtual IAptXml* createNewAptXml(const char* pUrl);
};

#endif
