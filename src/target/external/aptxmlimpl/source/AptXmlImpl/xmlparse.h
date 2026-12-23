#ifndef TARGET_EXTERNAL_APTXMLIMPL_SOURCE_APTXMLIMPL_XMLPARSE_H
#define TARGET_EXTERNAL_APTXMLIMPL_SOURCE_APTXMLIMPL_XMLPARSE_H

extern "C" const unsigned char* XmlSkip(const unsigned char* pXmlData);
extern "C" const unsigned char* XmlNextChild(const unsigned char* pXmlData);
extern "C" int XmlGetNodeName(const unsigned char* pXmlData, char* pBuf, int iSizeBuf);
extern "C" int XmlGetNodeValue(const unsigned char* pXmlData, char* pBuf, int iSizeBuf);
extern "C" int XmlGetAttribName(const unsigned char* pXmlData, int iIndex, char* pKeyBuf, int iSizeBuf);
extern "C" int XmlGetAttribValue(const unsigned char* pXmlData, int iIndex, char* pValBuf, int iSizeBuf);
extern "C" int XmlContentGetString(const unsigned char* pXmlData,
                                   unsigned char* pBuffer,
                                   int iLength,
                                   const unsigned char* pDefault);

#endif
