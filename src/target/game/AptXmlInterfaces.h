#ifndef TARGET_GAME_APTXMLINTERFACES_H
#define TARGET_GAME_APTXMLINTERFACES_H

#include <stddef.h>
#include "target/external/apt/include/apt/DogmaAllocator.h"
#include "target/external/apt/include/apt/AptSharedPtr.h"

class IAptXml;

class AptXmlAttributePair
{
public:
    AptXmlAttributePair()
    {
        pKey = NULL;
        pValue = NULL;
    }

    char* pKey;
    char* pValue;
};

class IAptXmlNode
{
public:
    virtual ~IAptXmlNode() {}
    virtual void appendChild(IAptXmlNode*) = 0;
    virtual AptXmlAttributePair getFirstAttribute() = 0;
    virtual AptXmlAttributePair getNextAttribute() = 0;
    virtual void setAttribute(const char*, const char*) = 0;
    virtual IAptXmlNode* getFirstChildNode() = 0;
    virtual IAptXmlNode* getNextChildNode() = 0;
    virtual void cloneNode(int) = 0;
    virtual IAptXmlNode* firstChild() = 0;
    virtual int hasChildNodes() = 0;
    virtual void insertBefore(IAptXmlNode*, IAptXmlNode*) = 0;
    virtual IAptXmlNode* lastChild() = 0;
    virtual IAptXmlNode* nextSibling() = 0;
    virtual char* nodeName() = 0;
    virtual void setNodeName(const char*) = 0;
    virtual int nodeType() = 0;
    virtual char* nodeValue() = 0;
    virtual void setNodeValue(const char*) = 0;
    virtual IAptXmlNode* parentNode() = 0;
    virtual IAptXmlNode* previousSibling() = 0;
    virtual void removeNode() = 0;
    virtual char* toString() = 0;
};

class IAptXml : public IAptXmlNode
{
public:
    virtual ~IAptXml() {}
    virtual char* contentType() = 0;
    virtual void setContentType(const char*) = 0;
    virtual IAptXmlNode* createElement(const char*) = 0;
    virtual IAptXmlNode* createTextNode(const char*) = 0;
    virtual char* docTypeDecl() = 0;
    virtual void setDocTypeDecl(const char*) = 0;
    virtual int getBytesTotal() = 0;
    virtual int getBytesLoaded() = 0;
    virtual void setIgnoreWhite(int) = 0;
    virtual int isIgnoreWhite() = 0;
    virtual void load(const char*) = 0;
    virtual int isLoaded() = 0;
    virtual void parseXml(const char*) = 0;
    virtual void send(const char*) = 0;
    virtual void sendAndLoad(const char*, IAptXml*) = 0;
    virtual int status() = 0;
};

class IAptXmlImpl
{
public:
    virtual IAptXml* createNewAptXml(const char* pUrl) = 0;
    void* operator new(size_t nSize) { return gpNonGCPoolManager->Allocate(nSize); }
};

#endif
