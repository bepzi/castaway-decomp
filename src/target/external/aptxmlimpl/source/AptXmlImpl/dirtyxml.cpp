#include "target/game/AptXmlInterfaces.h"
#include "target/external/aptxmlimpl/source/AptXmlImpl/dirtyxml.h"
#include "target/external/aptxmlimpl/source/AptXmlImpl/xmlparse.h"

enum XmlNodeTypeE
{
    XML_INVALID_NODE = 0,
    XML_ELEMENT_NODE = 1,
    XML_ATTRIBUTE_NODE = 2,
    XML_TEXT_NODE = 3,
    XML_CDATA_SECTION_NODE = 4,
    XML_ENTITY_REFERENCE_NODE = 5,
    XML_ENTITY_NONE = 6,
    XML_PROCESSING_INSTRUCTION_NODE = 7,
    XML_COMMENT_NODE = 8,
    XML_DOCUMENT_NODE = 9,
    XML_DOCUMENT_TYPE_NODE = 10,
    XML_DOCUMENT_FRAGMENT_NODE = 11,
    XML_NOTATION_NODE = 12,

    XML_NUMNODETYPES
};

class CDirtyXmlNode : public IAptXmlNode
{
public:
    virtual ~CDirtyXmlNode();
    virtual void appendChild(IAptXmlNode*);
    virtual AptXmlAttributePair getFirstAttribute();
    virtual AptXmlAttributePair getNextAttribute();
    virtual void setAttribute(const char*, const char*);
    virtual IAptXmlNode* getFirstChildNode();
    virtual IAptXmlNode* getNextChildNode();
    virtual void cloneNode(int);
    virtual IAptXmlNode* firstChild();
    virtual int hasChildNodes();
    virtual void insertBefore(IAptXmlNode*, IAptXmlNode*);
    virtual IAptXmlNode* lastChild();
    virtual IAptXmlNode* nextSibling();
    virtual char* nodeName();
    virtual void setNodeName(const char*);
    virtual int nodeType();
    virtual char* nodeValue();
    virtual void setNodeValue(const char*);
    virtual IAptXmlNode* parentNode();
    virtual IAptXmlNode* previousSibling();
    virtual void removeNode();
    virtual char* toString();

    const unsigned char* m_pXmlData;
    XmlNodeTypeE m_eNodeType;
    CDirtyXmlNode* m_pParent;
    int m_iNumChildren;
    int m_iCurChild;
    int m_iCurAttrib;
    CDirtyXmlNode** m_pChildArray;
};

class CDirtyXml : public CDirtyXmlNode, public IAptXml
{
public:
    virtual ~CDirtyXml();
    virtual void appendChild(IAptXmlNode*);
    virtual AptXmlAttributePair getFirstAttribute();
    virtual AptXmlAttributePair getNextAttribute();
    virtual void setAttribute(const char*, const char*);
    virtual IAptXmlNode* getFirstChildNode();
    virtual IAptXmlNode* getNextChildNode();
    virtual void cloneNode(int);
    virtual IAptXmlNode* firstChild();
    virtual int hasChildNodes();
    virtual void insertBefore(IAptXmlNode*, IAptXmlNode*);
    virtual IAptXmlNode* lastChild();
    virtual IAptXmlNode* nextSibling();
    virtual char* nodeName();
    virtual void setNodeName(const char*);
    virtual int nodeType();
    virtual char* nodeValue();
    virtual void setNodeValue(const char*);
    virtual IAptXmlNode* parentNode();
    virtual IAptXmlNode* previousSibling();
    virtual void removeNode();
    virtual char* toString();
    virtual char* contentType();
    virtual void setContentType(const char*);
    virtual IAptXmlNode* createElement(const char*);
    virtual IAptXmlNode* createTextNode(const char*);
    virtual char* docTypeDecl();
    virtual void setDocTypeDecl(const char*);
    virtual int getBytesTotal();
    virtual int getBytesLoaded();
    virtual void setIgnoreWhite(int);
    virtual int isIgnoreWhite();
    virtual void load(const char*);
    virtual int isLoaded();
    virtual void parseXml(const char* pSourceString);
    virtual void send(const char*);
    virtual void sendAndLoad(const char*, IAptXml*);
    virtual int status();
};

static char _DirtyXml_strRetnBuf0[128];
static char _DirtyXml_strRetnBuf1[128];

static CDirtyXmlNode* _ParseNode(CDirtyXmlNode* pNode, const unsigned char* pXmlData)
{
    XmlNodeTypeE eType = (*pXmlData == '<') ? XML_ELEMENT_NODE : XML_TEXT_NODE;
    if (pNode == NULL)
    {
        pNode = new CDirtyXmlNode;
    }
    pNode->m_eNodeType = eType;
    pNode->m_pXmlData = pXmlData;
    return pNode;
}

static int _ParseNumChildNodes(const unsigned char* pXmlData)
{
    int iNumChildren = 0;
    unsigned char strTemp[2];
    const unsigned char* pXmlData2 = XmlNextChild(pXmlData);
    if (pXmlData2)
    {
        iNumChildren = 1;
        while ((pXmlData2 = XmlSkip(pXmlData2)) != NULL)
        {
            if (pXmlData2[0] == '<' && pXmlData2[1] == '/')
            {
                break;
            }
            iNumChildren++;
        }
    }
    else if (XmlContentGetString(pXmlData, strTemp, sizeof(strTemp), (const unsigned char*)"") > 0)
    {
        iNumChildren = 1;
    }

    return iNumChildren;
}

static void _ParseChildNodes(CDirtyXmlNode** pNodeArray, int iNodeCount, const unsigned char* pXmlData)
{
    int iChild;
    unsigned char strTemp[2];
    const unsigned char* pXmlData2 = XmlNextChild(pXmlData);
    if (pXmlData2)
    {
        pNodeArray[0] = _ParseNode(NULL, pXmlData2);
        for (iChild = 1; iChild < iNodeCount; iChild++)
        {
            pXmlData2 = XmlSkip(pXmlData2);
            pNodeArray[iChild] = _ParseNode(NULL, pXmlData2);
        }
    }
    else if (XmlContentGetString(pXmlData, strTemp, sizeof(strTemp), (const unsigned char*)"") > 0)
    {
        pXmlData2 = (const unsigned char*)strchr((const char*)pXmlData, '>');
        pXmlData2++;
        pNodeArray[0] = _ParseNode(NULL, pXmlData2);
    }
}

static void _ParseLevel(CDirtyXmlNode* pNode, const unsigned char* pXmlData)
{
    if ((pNode->m_iNumChildren = _ParseNumChildNodes(pXmlData)) > 0)
    {
        pNode->m_pChildArray = new CDirtyXmlNode*[pNode->m_iNumChildren];
        _ParseChildNodes(pNode->m_pChildArray, pNode->m_iNumChildren, pXmlData);
    }
}

static void _Parse(CDirtyXmlNode* pParent, CDirtyXmlNode* pNode, const unsigned char* pXmlData)
{
    pNode->m_pParent = pParent;
    _ParseLevel(pNode, pXmlData);
    for (int iChild = 0; iChild < pNode->m_iNumChildren; iChild++)
    {
        _Parse(pNode, pNode->m_pChildArray[iChild], pNode->m_pChildArray[iChild]->m_pXmlData);
    }
}

IAptXml* CDirtyXmlImpl::createNewAptXml(const char* pUrl)
{
    CDirtyXml* pXml = new CDirtyXml;
    if (pUrl && *pUrl)
    {
        pXml->parseXml(pUrl);
    }
    else
    {
        pXml->m_pXmlData = NULL;
    }
    return pXml;
}

CDirtyXmlNode::~CDirtyXmlNode()
{
    if (m_iNumChildren > 0)
    {
        for (int iChild = 0; iChild < m_iNumChildren; iChild++)
        {
            delete m_pChildArray[iChild];
        }
        delete[] m_pChildArray;
    }
}

void CDirtyXmlNode::appendChild(IAptXmlNode*) {}

AptXmlAttributePair CDirtyXmlNode::getFirstAttribute()
{
    m_iCurAttrib = 0;
    return getNextAttribute();
}

AptXmlAttributePair CDirtyXmlNode::getNextAttribute()
{
    AptXmlAttributePair AttribPair;
    AttribPair.pKey = NULL;
    AttribPair.pValue = NULL;
    if (XmlGetAttribName(m_pXmlData, m_iCurAttrib, _DirtyXml_strRetnBuf0, sizeof(_DirtyXml_strRetnBuf0)) > 0 &&
        XmlGetAttribValue(m_pXmlData, m_iCurAttrib, _DirtyXml_strRetnBuf1, sizeof(_DirtyXml_strRetnBuf1)) > 0)
    {
        AttribPair.pKey = _DirtyXml_strRetnBuf0;
        AttribPair.pValue = _DirtyXml_strRetnBuf1;
        m_iCurAttrib++;
    }
    return AttribPair;
}

void CDirtyXmlNode::setAttribute(const char*, const char*) {}

IAptXmlNode* CDirtyXmlNode::getFirstChildNode()
{
    m_iCurChild = 0;
    CDirtyXmlNode* pXmlNode = (CDirtyXmlNode*)getNextChildNode();
    return pXmlNode;
}

IAptXmlNode* CDirtyXmlNode::getNextChildNode()
{
    CDirtyXmlNode* pXmlNode = NULL;
    if (m_iCurChild < m_iNumChildren)
    {
        pXmlNode = m_pChildArray[m_iCurChild++];
    }
    return pXmlNode;
}

void CDirtyXmlNode::cloneNode(int) {}

IAptXmlNode* CDirtyXmlNode::firstChild()
{
    CDirtyXmlNode* pXmlNode = NULL;
    if (m_iNumChildren > 0)
    {
        pXmlNode = m_pChildArray[0];
    }
    return pXmlNode;
}

int CDirtyXmlNode::hasChildNodes() { return m_iNumChildren > 0; }

void CDirtyXmlNode::insertBefore(IAptXmlNode*, IAptXmlNode*) {}

IAptXmlNode* CDirtyXmlNode::lastChild()
{
    CDirtyXmlNode* pXmlNode = NULL;
    if (m_iNumChildren > 0)
    {
        pXmlNode = m_pChildArray[m_iNumChildren - 1];
    }
    return pXmlNode;
}

IAptXmlNode* CDirtyXmlNode::nextSibling()
{
    CDirtyXmlNode* pSibling = NULL;
    if (m_pParent)
    {
        for (int iNode = 0; iNode < m_pParent->m_iNumChildren - 1; iNode++)
        {
            if (m_pParent->m_pChildArray[iNode] == this)
            {
                pSibling = m_pParent->m_pChildArray[iNode + 1];
            }
        }
    }
    return pSibling;
}

char* CDirtyXmlNode::nodeName()
{
    char* pNodeName = NULL;
    if (m_eNodeType == XML_ELEMENT_NODE &&
        XmlGetNodeName(m_pXmlData, _DirtyXml_strRetnBuf0, sizeof(_DirtyXml_strRetnBuf0)) > 0)
    {
        pNodeName = _DirtyXml_strRetnBuf0;
    }
    return pNodeName;
}

void CDirtyXmlNode::setNodeName(const char*) {}

int CDirtyXmlNode::nodeType() { return m_eNodeType; }

char* CDirtyXmlNode::nodeValue()
{
    char* pNodeValue = NULL;
    if (m_eNodeType == XML_TEXT_NODE &&
        XmlGetNodeValue(m_pXmlData, _DirtyXml_strRetnBuf0, sizeof(_DirtyXml_strRetnBuf0)) > 0)
    {
        pNodeValue = _DirtyXml_strRetnBuf0;
    }
    return pNodeValue;
}

void CDirtyXmlNode::setNodeValue(const char*) {}

IAptXmlNode* CDirtyXmlNode::parentNode() { return m_pParent; }

IAptXmlNode* CDirtyXmlNode::previousSibling()
{
    CDirtyXmlNode* pSibling = NULL;
    if (m_pParent)
    {
        for (int iNode = 1; iNode < m_pParent->m_iNumChildren; iNode++)
        {
            if (m_pParent->m_pChildArray[iNode] == this)
            {
                pSibling = m_pParent->m_pChildArray[iNode - 1];
            }
        }
    }
    return pSibling;
}

void CDirtyXmlNode::removeNode() {}

char* CDirtyXmlNode::toString() { return NULL; }

void CDirtyXml::appendChild(IAptXmlNode* p0) { CDirtyXmlNode::appendChild(p0); }

AptXmlAttributePair CDirtyXml::getFirstAttribute() { return CDirtyXmlNode::getFirstAttribute(); }

AptXmlAttributePair CDirtyXml::getNextAttribute() { return CDirtyXmlNode::getNextAttribute(); }

void CDirtyXml::setAttribute(const char* p0, const char* p1) { CDirtyXmlNode::setAttribute(p0, p1); }

IAptXmlNode* CDirtyXml::getFirstChildNode() { return CDirtyXmlNode::getFirstChildNode(); }

IAptXmlNode* CDirtyXml::getNextChildNode() { return CDirtyXmlNode::getNextChildNode(); }

void CDirtyXml::cloneNode(int p0) { CDirtyXmlNode::cloneNode(p0); }

IAptXmlNode* CDirtyXml::firstChild() { return CDirtyXmlNode::firstChild(); }

int CDirtyXml::hasChildNodes() { return CDirtyXmlNode::hasChildNodes(); }

void CDirtyXml::insertBefore(IAptXmlNode* p0, IAptXmlNode* p1) { CDirtyXmlNode::insertBefore(p0, p1); }

IAptXmlNode* CDirtyXml::lastChild() { return CDirtyXmlNode::lastChild(); }

IAptXmlNode* CDirtyXml::nextSibling() { return CDirtyXmlNode::nextSibling(); }

char* CDirtyXml::nodeName() { return CDirtyXmlNode::nodeName(); }

void CDirtyXml::setNodeName(const char* p0) { CDirtyXmlNode::setNodeName(p0); }

int CDirtyXml::nodeType() { return CDirtyXmlNode::nodeType(); }

char* CDirtyXml::nodeValue() { return CDirtyXmlNode::nodeValue(); }

void CDirtyXml::setNodeValue(const char* p0) { CDirtyXmlNode::setNodeValue(p0); }

IAptXmlNode* CDirtyXml::parentNode() { return CDirtyXmlNode::parentNode(); }

IAptXmlNode* CDirtyXml::previousSibling() { return CDirtyXmlNode::previousSibling(); }

void CDirtyXml::removeNode() { CDirtyXmlNode::removeNode(); }

char* CDirtyXml::toString() { return CDirtyXmlNode::toString(); }

CDirtyXml::~CDirtyXml()
{
    if (m_pXmlData)
    {
        delete[] m_pXmlData;
    }
}

char* CDirtyXml::contentType() { return NULL; }

void CDirtyXml::setContentType(const char*) {}

IAptXmlNode* CDirtyXml::createElement(const char*) { return NULL; }

IAptXmlNode* CDirtyXml::createTextNode(const char*) { return NULL; }

char* CDirtyXml::docTypeDecl() { return NULL; }

void CDirtyXml::setDocTypeDecl(const char*) {}

int CDirtyXml::getBytesTotal() { return 0; }

int CDirtyXml::getBytesLoaded() { return 0; }

void CDirtyXml::setIgnoreWhite(int) {}

int CDirtyXml::isIgnoreWhite() { return 1; }

void CDirtyXml::load(const char*) {}

int CDirtyXml::isLoaded() { return 1; }

void CDirtyXml::parseXml(const char* pSourceString)
{
    m_pXmlData = (const unsigned char*)new char[strlen(pSourceString) + 1];
    strcpy((char*)m_pXmlData, pSourceString);
    m_pChildArray = new CDirtyXmlNode*[1];
    m_pChildArray[0] = _ParseNode(NULL, m_pXmlData);
    m_iNumChildren = 1;
    _Parse(this, m_pChildArray[0], m_pXmlData);
}

void CDirtyXml::send(const char*) {}

void CDirtyXml::sendAndLoad(const char*, IAptXml*) {}

int CDirtyXml::status() { return 1; }
