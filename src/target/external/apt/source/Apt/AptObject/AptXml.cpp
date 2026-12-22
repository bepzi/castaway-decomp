#include "target/external/apt/source/Apt/AptObject/AptXml.h"
#include "target/external/apt/source/Apt/AptObject/AptXmlNode.h"
#include "target/external/apt/source/Apt/AptObject/AptNativeFunction.h"
#include "target/external/apt/source/Apt/AptValue/AptValue.inl"

#include "target/external/apt/source/Apt/AptObject/AptXmlNode.h"
#include "target/game/AptXmlInterfaces.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptActionInterpreter.inl"
#include "target/external/apt/source/Apt/AptValue/AptBoolean.inl"
#include "target/external/apt/source/Apt/AptValue/AptInteger.inl"
#include "target/external/apt/include/apt/AptValue/AptString.h"
#include "target/external/apt/source/Apt/string/StringPool.inl"
#include "target/external/apt/source/Apt/AptXmlMembers.h"
#include "common/base/e_standard_macros.h"
#include "target/external/apt/source/Apt/string/EAString.inl"

AptNativeFunction* AptXml::psMethod_getBytesTotal;
AptNativeFunction* AptXml::psMethod_getBytesLoaded;
AptNativeFunction* AptXml::psMethod_load;
AptNativeFunction* AptXml::psMethod_parseXml;

AptXml::~AptXml() {}

void AptXml::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_getBytesTotal, SOURCE_LINE(81));
    APT_RELEASE_NATIVE(psMethod_getBytesLoaded, SOURCE_LINE(82));
    APT_RELEASE_NATIVE(psMethod_load, SOURCE_LINE(84));
    APT_RELEASE_NATIVE(psMethod_parseXml, SOURCE_LINE(85));
}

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
                APT_NATIVE_METHOD(psMethod_getBytesTotal, sMethod_getBytesTotal, SOURCE_LINE(242));
            case XmlMember_getBytesLoaded:
                APT_NATIVE_METHOD(psMethod_getBytesLoaded, sMethod_getBytesLoaded, SOURCE_LINE(246));
            case XmlMember_ignoreWhite:
                return AptBoolean::Create(pIXml->isIgnoreWhite());
            case XmlMember_load:
                APT_NATIVE_METHOD(psMethod_load, sMethod_load, SOURCE_LINE(254));
            case XmlMember_loaded:
                return AptBoolean::Create(pIXml->isLoaded());
            case XmlMember_parseXml:
                APT_NATIVE_METHOD(psMethod_parseXml, sMethod_parseXml, SOURCE_LINE(264));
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
            AptXmlNode* pXml = pThis->c_xml();
            IAptXml* pIXml = (IAptXml*)pXml->pIXmlNode;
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
