#ifndef TARGET_EXTERNAL_APTXMLIMPL_SOURCE_APTXMLIMPL_XMLPARSE_H
#define TARGET_EXTERNAL_APTXMLIMPL_SOURCE_APTXMLIMPL_XMLPARSE_H

struct tm;

extern "C" const unsigned char* XmlSkip(const unsigned char* pXmlData);
extern "C" const unsigned char* XmlFind(const unsigned char* pXmlData, const char* pName);
extern "C" const unsigned char* XmlNextChild(const unsigned char* pXmlData);
extern "C" int XmlGetNodeName(const unsigned char* pXmlData, char* pBuf, int iSizeBuf);
extern "C" int XmlGetNodeValue(const unsigned char* pXmlData, char* pBuf, int iSizeBuf);
extern "C" int XmlGetAttribName(const unsigned char* pXmlData, int iIndex, char* pKeyBuf, int iSizeBuf);
extern "C" int XmlGetAttribValue(const unsigned char* pXmlData, int iIndex, char* pValBuf, int iSizeBuf);
extern "C" int XmlContentGetString(const unsigned char* pXmlData,
                                   unsigned char* pBuffer,
                                   int iLength,
                                   const unsigned char* pDefault);
extern "C" int XmlAttribGetString(const unsigned char* pXmlData,
                                  const char* pAttrib,
                                  char* pBuffer,
                                  int iLength,
                                  const char* pDefault);
extern "C" int XmlContentGetBinary(const unsigned char* pXmlData, unsigned char* pBuffer, int iLength);
extern "C" void XmlContentGetDate(const unsigned char* pXmlData, struct tm* pTime, unsigned int uDefault);

#endif
