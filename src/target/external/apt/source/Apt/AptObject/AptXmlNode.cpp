#include "target/external/apt/source/Apt/AptObject/AptXmlNode.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptObject/AptXmlAttributes.h"
#include "target/game/AptXmlInterfaces.h"
#include "target/external/apt/source/Apt/AptXmlMembers.h"
#include "target/external/apt/source/Apt/_Apt.inl"

AptNativeFunction* AptXmlNode::psMethod_appendChild = NULL;
AptNativeFunction* AptXmlNode::psMethod_cloneNode = NULL;
AptNativeFunction* AptXmlNode::psMethod_hasChildNodes = NULL;
AptNativeFunction* AptXmlNode::psMethod_insertBefore = NULL;
AptNativeFunction* AptXmlNode::psMethod_removeNode = NULL;
AptNativeFunction* AptXmlNode::psMethod_toString = NULL;

AptXmlNode::AptXmlNode(AptVirtualFunctionTable_Indices eType, IAptXmlNode* pIXmlNodeParam)
    : AptObject(eType, AptNativeHash::DEFAULT_SIZE)
{
    pIXmlNode = pIXmlNodeParam;
    paChildNodes = NULL;
}

void AptXmlNode::PreDestroy() { pIXmlNode = NULL; }

AptXmlNode::~AptXmlNode()
{
    pIXmlNode = NULL;
    paChildNodes = NULL;
}

void AptXmlNode::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_appendChild, 118);
    APT_RELEASE_NATIVE(psMethod_cloneNode, 119);
    APT_RELEASE_NATIVE(psMethod_hasChildNodes, 120);
    APT_RELEASE_NATIVE(psMethod_insertBefore, 121);
    APT_RELEASE_NATIVE(psMethod_removeNode, 122);
    APT_RELEASE_NATIVE(psMethod_toString, 123);
}

bool AptXmlNode::objectMemberSet(AptValue* const pContext, const EAStringC* const pName, AptValue* const pValue)
{
    if (pContext->isXmlNode())
    {
        AptXmlNode* pXmlNode = pContext->c_xmlnode();
        if (pName->EqualNoCase("NodeName"))
        {
            if (pValue->isString())
            {
                EAStringC sBuf;
                pValue->toString(sBuf);
                if (pXmlNode->pIXmlNode)
                {
                    pXmlNode->pIXmlNode->setNodeName(sBuf.ConstRawPtr());
                }
            }
        }
        else if (pName->EqualNoCase("NodeValue"))
        {
            if (pValue->isString())
            {
                EAStringC sBuf;
                pValue->toString(sBuf);
                if (pXmlNode->pIXmlNode)
                {
                    pXmlNode->pIXmlNode->setNodeValue(sBuf.ConstRawPtr());
                }
            }
        }
    }

    return true;
}

AptValue* AptXmlNode::objectMemberLookup(AptValue* const pContext, const AptNativeString* const pName) const
{
    XmlMembers* pProp = pContext ? XmlMemberIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    AptXmlNode* pXmlNode = c_xmlnode();
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case XmlMember_appendChild:
                APT_NATIVE_METHOD(psMethod_appendChild, sMethod_appendChild, 206);

            case XmlMember_attributes:
            {
                AptXmlAttributes* pXmlAttr = new AptXmlAttributes(AptVFT_XmlAttributes, pXmlNode->pIXmlNode);
                if (pXmlNode->pIXmlNode)
                {
                    AptXmlAttributePair XmlAttribPair = pXmlNode->pIXmlNode->getFirstAttribute();
                    while (XmlAttribPair.pKey && XmlAttribPair.pValue)
                    {
                        AptString* pAttribValue = AptString::Create();
                        pAttribValue->cpy(XmlAttribPair.pValue);
                        EAStringC strKey(XmlAttribPair.pKey);
                        pXmlAttr->Set(&strKey, pAttribValue);
                        XmlAttribPair = pXmlNode->pIXmlNode->getNextAttribute();
                    }
                }

                if (pXmlAttr)
                {
                    return pXmlAttr;
                }
                return gpUndefinedValue;
            }

            case XmlMember_childNodes:
                if (pXmlNode->pIXmlNode)
                {
                    AptArray* paChildNodes = new AptArray();
                    if (!paChildNodes)
                    {
                        break;
                    }

                    IAptXmlNode* pChildNode = pXmlNode->pIXmlNode->getFirstChildNode();
                    int iArrIndex = 0;
                    while (pChildNode)
                    {
                        AptXmlNode* pNode = new AptXmlNode(AptVFT_XmlNode, pChildNode);
                        paChildNodes->set(iArrIndex++, pNode);
                        pChildNode = pXmlNode->pIXmlNode->getNextChildNode();
                    }

                    return paChildNodes;
                }
                return gpUndefinedValue;

            case XmlMember_cloneNode:
                APT_NATIVE_METHOD(psMethod_cloneNode, sMethod_cloneNode, 267);

            case XmlMember_firstChild:
                if (pXmlNode->pIXmlNode)
                {
                    IAptXmlNode* pFirstChildNode = pXmlNode->pIXmlNode->firstChild();
                    if (pFirstChildNode)
                    {
                        AptXmlNode* pChildNode = new AptXmlNode(AptVFT_XmlNode, pFirstChildNode);
                        if (pChildNode->getIsDefined())
                        {
                            return pChildNode;
                        }
                        break;
                    }
                    return gpUndefinedValue;
                }
                return gpUndefinedValue;

            case XmlMember_hasChildNodes:
                APT_NATIVE_METHOD(psMethod_hasChildNodes, sMethod_hasChildNodes, 293);
            case XmlMember_insertBefore:
                APT_NATIVE_METHOD(psMethod_insertBefore, sMethod_insertBefore, 297);

            case XmlMember_lastChild:
                if (pXmlNode->pIXmlNode)
                {
                    IAptXmlNode* pLastChildNode = pXmlNode->pIXmlNode->lastChild();
                    if (pLastChildNode)
                    {
                        AptXmlNode* pChildNode = new AptXmlNode(AptVFT_XmlNode, pLastChildNode);
                        if (pChildNode->getIsDefined())
                        {
                            return pChildNode;
                        }
                        break;
                    }
                    return gpUndefinedValue;
                }
                return gpUndefinedValue;

            case XmlMember_nextSibling:
                if (pXmlNode->pIXmlNode)
                {
                    IAptXmlNode* pNextSiblingNode = pXmlNode->pIXmlNode->nextSibling();
                    if (pNextSiblingNode)
                    {
                        AptXmlNode* pChildNode = new AptXmlNode(AptVFT_XmlNode, pNextSiblingNode);
                        if (pChildNode->getIsDefined())
                        {
                            return pChildNode;
                        }
                        break;
                    }
                    return gpUndefinedValue;
                }
                return gpUndefinedValue;

            case XmlMember_nodeName:
            {
                AptString* pString = AptString::Create();
                pString->cpy(*StringPool::GetString(SC_null));
                if (pXmlNode->pIXmlNode)
                {
                    char* szNodeName = pXmlNode->pIXmlNode->nodeName();
                    if (szNodeName)
                    {
                        pString->cpy(szNodeName);
                    }
                }
                return pString;
            }

            case XmlMember_nodeType:
                if (pXmlNode->pIXmlNode)
                {
                    return AptInteger::Create(pXmlNode->pIXmlNode->nodeType());
                }
                return gpUndefinedValue;

            case XmlMember_nodeValue:
            {
                AptString* pString = AptString::Create();
                pString->cpy(*StringPool::GetString(SC_null));
                if (pXmlNode->pIXmlNode)
                {
                    char* szNodeValue = pXmlNode->pIXmlNode->nodeValue();
                    if (szNodeValue)
                    {
                        pString->cpy(szNodeValue);
                    }
                }
                return pString;
            }

            case XmlMember_parentNode:
            {
                AptXmlNode* pParentAptXmlNode = (AptXmlNode*)gpUndefinedValue;
                if (pXmlNode->pIXmlNode)
                {
                    IAptXmlNode* pParentNode = pXmlNode->pIXmlNode->parentNode();
                    if (pParentNode)
                    {
                        pParentAptXmlNode = new AptXmlNode(AptVFT_XmlNode, pParentNode);
                        if (pParentAptXmlNode->getIsDefined())
                        {
                            return pParentAptXmlNode;
                        }
                    }
                }
                return pParentAptXmlNode;
            }

            case XmlMember_previousSibling:
                if (pXmlNode->pIXmlNode)
                {
                    IAptXmlNode* pPreviousSiblingNode = pXmlNode->pIXmlNode->previousSibling();
                    if (pPreviousSiblingNode)
                    {
                        AptXmlNode* pChildNode = new AptXmlNode(AptVFT_XmlNode, pPreviousSiblingNode);
                        if (pChildNode->getIsDefined())
                        {
                            return pChildNode;
                        }
                        break;
                    }
                    return gpUndefinedValue;
                }
                return gpUndefinedValue;

            case XmlMember_removeNode:
                APT_NATIVE_METHOD(psMethod_removeNode, sMethod_removeNode, 430);
            case XmlMember_toString:
                APT_NATIVE_METHOD(psMethod_toString, sMethod_toString, 434);
        }
    }

    return NULL;
}

AptValue* AptXmlNode::sMethod_appendChild(AptValue*, int) { return gpUndefinedValue; }

AptValue* AptXmlNode::sMethod_cloneNode(AptValue*, int) { return gpUndefinedValue; }

AptValue* AptXmlNode::sMethod_hasChildNodes(AptValue* pThis, int)
{
    if (!pThis->isXmlNode())
    {
        return AptBoolean::Create(false);
    }

    AptXmlNode* pXmlNode = pThis->c_xmlnode();
    if (pXmlNode->pIXmlNode)
    {
        int bHasChildNodes = pXmlNode->pIXmlNode->hasChildNodes();
        return AptBoolean::Create(bHasChildNodes);
    }
    return AptBoolean::Create(false);
}

AptValue* AptXmlNode::sMethod_insertBefore(AptValue*, int) { return gpUndefinedValue; }

AptValue* AptXmlNode::sMethod_removeNode(AptValue*, int) { return gpUndefinedValue; }

AptValue* AptXmlNode::sMethod_toString(AptValue* pThis, int)
{
    if (!pThis->isXmlNode())
    {
        return gpUndefinedValue;
    }

    AptXmlNode* pXmlNode = pThis->c_xmlnode();
    AptString* pString = AptString::Create();
    pString->cpy(*StringPool::GetString(SC_null));
    if (pXmlNode->pIXmlNode)
    {
        char* szToString = pXmlNode->pIXmlNode->toString();
        if (szToString)
        {
            pString->cpy(szToString);
        }
    }

    return pString;
}
