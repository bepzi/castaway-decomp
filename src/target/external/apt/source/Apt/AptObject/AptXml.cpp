#include "target/external/apt/source/Apt/AptObject/AptXml.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptObject/AptXmlNode.h"
#include "target/game/AptXmlInterfaces.h"
#include "target/external/apt/source/Apt/AptXmlMembers.h"
#include "target/external/apt/source/Apt/_Apt.inl"

AptNativeFunction* AptXml::psMethod_getBytesTotal = NULL;
AptNativeFunction* AptXml::psMethod_getBytesLoaded = NULL;
AptNativeFunction* AptXml::psMethod_load = NULL;
AptNativeFunction* AptXml::psMethod_parseXml = NULL;

AptXml::~AptXml() {}

void AptXml::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_getBytesTotal, 81);
    APT_RELEASE_NATIVE(psMethod_getBytesLoaded, 82);
    APT_RELEASE_NATIVE(psMethod_load, 84);
    APT_RELEASE_NATIVE(psMethod_parseXml, 85);
}

AptXml::AptXml() : AptXmlNode(AptVFT_Xml, NULL) {}

AptXml::AptXml(AptValue* pszSource) : AptXmlNode(AptVFT_Xml, NULL)
{
    IAptXml* pNewAptXml;
    if (pszSource->isString())
    {
        pNewAptXml = gpAptXmlImpl->createNewAptXml(pszSource->c_string()->GetInternalString()->c_str());
    }
    else
    {
        pNewAptXml = gpAptXmlImpl->createNewAptXml(NULL);
    }

    if (pNewAptXml)
    {
        pIXmlNode = pNewAptXml;
    }
}

void AptXml::PreDestroy() { SAFE_DELETE(pIXmlNode); }

AptValue* AptXml::objectMemberLookup(AptValue* const pContext, const AptNativeString* const pName) const
{
    pContext->setVtblIndex(AptVFT_XmlNode);
    AptValue* pValueFromXmlNode = AptXmlNode::objectMemberLookup(pContext, pName);
    pContext->setVtblIndex(AptVFT_Xml);
    if (pValueFromXmlNode && pValueFromXmlNode->getIsDefined())
    {
        return pValueFromXmlNode;
    }

    XmlMembers* pProp = pContext ? XmlMemberIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        AptXmlNode* pXml = c_xml();
        IAptXml* pIXml = (IAptXml*)pXml->pIXmlNode;
        switch (pProp->nIndex)
        {
            case XmlMember_contentType:
            {
                AptString* pString = AptString::Create();
                pString->cpy(*StringPool::GetString(SC_null));
                if (pXml->pIXmlNode)
                {
                    char* szNodeValue = pIXml->contentType();
                    if (szNodeValue)
                    {
                        pString->cpy(szNodeValue);
                    }
                }
                return pString;
            }

            case XmlMember_docTypeDecl:
            {
                AptString* pString = AptString::Create();
                pString->cpy(*StringPool::GetString(SC_null));
                if (pXml->pIXmlNode)
                {
                    char* szDocTypeDecl = pIXml->docTypeDecl();
                    if (szDocTypeDecl)
                    {
                        pString->cpy(szDocTypeDecl);
                    }
                }
                return pString;
            }

            case XmlMember_getBytesTotal:
                APT_NATIVE_METHOD(psMethod_getBytesTotal, sMethod_getBytesTotal, 242);
            case XmlMember_getBytesLoaded:
                APT_NATIVE_METHOD(psMethod_getBytesLoaded, sMethod_getBytesLoaded, 246);
            case XmlMember_ignoreWhite:
                return AptBoolean::Create(pIXml->isIgnoreWhite());
            case XmlMember_load:
                APT_NATIVE_METHOD(psMethod_load, sMethod_load, 254);
            case XmlMember_loaded:
                return AptBoolean::Create(pIXml->isLoaded());
            case XmlMember_parseXml:
                APT_NATIVE_METHOD(psMethod_parseXml, sMethod_parseXml, 264);
            case XmlMember_status:
                return AptInteger::Create(pIXml->status());
        }
    }

    return NULL;
}

AptValue* AptXml::sMethod_getBytesTotal(AptValue* pThis, int)
{
    int iBytesTotal = 0;
    if (pThis->isXml())
    {
        AptXmlNode* pXml = pThis->c_xml();
        IAptXml* pIXml = (IAptXml*)pXml->pIXmlNode;
        if (pIXml)
        {
            iBytesTotal = pIXml->getBytesTotal();
        }
    }
    return AptInteger::Create(iBytesTotal);
}

AptValue* AptXml::sMethod_getBytesLoaded(AptValue* pThis, int)
{
    int iBytesLoaded = 0;
    if (pThis->isXml())
    {
        AptXmlNode* pXml = pThis->c_xml();
        IAptXml* pIXml = (IAptXml*)pXml->pIXmlNode;
        if (pIXml)
        {
            iBytesLoaded = pIXml->getBytesLoaded();
        }
    }
    return AptInteger::Create(iBytesLoaded);
}

AptValue* AptXml::sMethod_load(AptValue* pThis, int nArgs)
{
    if (nArgs < 1)
    {
        return gpUndefinedValue;
    }

    if (pThis->isXml())
    {
        AptValue* pUrl = gAptActionInterpreter.stackAt(0);
        if (pUrl->isString())
        {
            EAStringC sBuf;
            pUrl->toString(sBuf);
            IAptXml* pIXml = (IAptXml*)pThis->c_xml()->pIXmlNode;
            if (pIXml)
            {
                pIXml->load(sBuf.ConstRawPtr());
            }
        }
    }

    return gpUndefinedValue;
}

AptValue* AptXml::sMethod_parseXml(AptValue* pThis, int nArgs)
{
    if (nArgs < 1)
    {
        return gpUndefinedValue;
    }

    if (pThis->isXml())
    {
        AptValue* pSource = gAptActionInterpreter.stackAt(0);
        if (pSource->isString())
        {
            EAStringC sBuf;
            pSource->toString(sBuf);
            AptXmlNode* pXml = pThis->c_xml();
            IAptXml* pIXml = (IAptXml*)pXml->pIXmlNode;
            if (pIXml)
            {
                pIXml->parseXml(sBuf.ConstRawPtr());
            }
        }
    }

    return gpUndefinedValue;
}
