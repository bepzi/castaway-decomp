#include "target/external/apt/source/Apt/AptTextFormatMembers.h"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/include/apt/AptValue/AptString.inl"
#include "target/external/apt/source/Apt/AptValue/AptInteger.inl"
#include "target/external/apt/source/Apt/AptValue/AptBoolean.inl"
#include "target/external/apt/source/Apt/AptValue/AptFloat.inl"
#include "target/external/apt/source/Apt/string/StringPool.inl"
#include "target/external/apt/source/Apt/string/EAString.inl"

AptValue* AptTextFormat::objectMemberLookup(AptValue* pContext, const EAStringC* const pName) const
{
    TextFormatMembers* pProp = pContext ? TextFormatMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case TextFormatMember_align:
            {
                AptString* pTemp = AptString::Create();
                switch (eAlignment)
                {
                    case AptStringAlignment_Left:
                        pTemp->cpy(StringPool::GetString(SC_left));
                        break;
                    case AptStringAlignment_Right:
                        pTemp->cpy(StringPool::GetString(SC_right));
                        break;
                    case AptStringAlignment_Center:
                        pTemp->cpy(StringPool::GetString(SC_center));
                        break;
                    case AptStringAlignment_None:
                        return gpUndefinedValue;
                    default:
                        return gpUndefinedValue;
                }

                return pTemp;
            }

            case TextFormatMember_bold:
            {
                if ((nFontStyle & AptFontStyle_BoldSet) != AptFontStyle_BoldSet)
                {
                    return gpUndefinedValue;
                }

                bool bIsBold = false;
                if ((nFontStyle & AptFontStyle_Bold) == AptFontStyle_Bold)
                {
                    bIsBold = true;
                }
                return AptBoolean::Create(bIsBold);
            }

            case TextFormatMember_color:
                if (nColor == -1)
                {
                    return gpUndefinedValue;
                }
                return AptInteger::Create(nColor & 0xFFFFFF);

            case TextFormatMember_font:
            {
                if (pFontName.IsEmpty())
                {
                    return gpUndefinedValue;
                }

                AptString* pString = AptString::Create();
                pString->cpy((const char*)pFontName);
                return pString;
            }

            case TextFormatMember_indent:
                if (nIndent == -1)
                {
                    return gpUndefinedValue;
                }
                return AptInteger::Create(nIndent);

            case TextFormatMember_italic:
            {
                if ((nFontStyle & AptFontStyle_ItalicSet) != AptFontStyle_ItalicSet)
                {
                    return gpUndefinedValue;
                }

                bool bIsItalic = false;
                if ((nFontStyle & AptFontStyle_Italic) == AptFontStyle_Italic)
                {
                    bIsItalic = true;
                }
                return AptBoolean::Create(bIsItalic);
            }

            case TextFormatMember_leftMargin:
                if (nLeftMargin == -1)
                {
                    return gpUndefinedValue;
                }
                return AptInteger::Create(nLeftMargin);
            case TextFormatMember_rightMargin:
                if (nRightMargin == -1)
                {
                    return gpUndefinedValue;
                }
                return AptInteger::Create(nRightMargin);
            case TextFormatMember_size:
                if (-1.0f == fSize)
                {
                    return gpUndefinedValue;
                }
                return AptFloat::Create(fSize);

            case TextFormatMember_underline:
            {
                if ((nFontStyle & AptFontStyle_UnderlineSet) != AptFontStyle_UnderlineSet)
                {
                    return gpUndefinedValue;
                }

                bool bIsUnderline = false;
                if ((nFontStyle & AptFontStyle_Underline) == AptFontStyle_Underline)
                {
                    bIsUnderline = true;
                }
                return AptBoolean::Create(bIsUnderline);
            }
        }
    }

    return NULL;
}

bool AptTextFormat::objectMemberSet(AptValue* pContext, const EAStringC* const pName, AptValue* const pValue)
{
    TextFormatMembers* pProp = pContext ? TextFormatMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case TextFormatMember_align:
            {
                EAStringC szBuf;
                pValue->toString(szBuf);
                if (szBuf == "left" || szBuf == "true")
                {
                    eAlignment = AptStringAlignment_Left;
                }
                else if (szBuf == "center")
                {
                    eAlignment = AptStringAlignment_Center;
                }
                else if (szBuf == "right")
                {
                    eAlignment = AptStringAlignment_Right;
                }
                else if (szBuf == "false" || szBuf == "none")
                {
                    eAlignment = AptStringAlignment_None;
                }

                return true;
            }

            case TextFormatMember_color:
                nColor = pValue->toInteger() & 0xFFFFFF;
                return true;
            case TextFormatMember_font:
                pValue->toString(pFontName);
                return true;
            case TextFormatMember_blockIndent:
                return true;

            case TextFormatMember_bold:
            {
                EAStringC szBuf;
                pValue->toString(szBuf);
                if (szBuf == "true")
                {
                    nFontStyle |= AptFontStyle_BoldSet;
                    nFontStyle |= AptFontStyle_Bold;
                }
                if (szBuf == "false")
                {
                    nFontStyle |= AptFontStyle_BoldSet;
                    if ((nFontStyle & AptFontStyle_Bold) == AptFontStyle_Bold)
                    {
                        nFontStyle ^= AptFontStyle_Bold;
                    }
                }

                return true;
            }

            case TextFormatMember_bullet:
                return true;
            case TextFormatMember_indent:
                nIndent = pValue->toInteger();
                return true;

            case TextFormatMember_italic:
            {
                EAStringC szBuf;
                pValue->toString(szBuf);
                if (szBuf == "true")
                {
                    nFontStyle |= AptFontStyle_ItalicSet;
                    nFontStyle |= AptFontStyle_Italic;
                }
                else if (szBuf == "false")
                {
                    nFontStyle |= AptFontStyle_ItalicSet;
                    if ((nFontStyle & AptFontStyle_Italic) == AptFontStyle_Italic)
                    {
                        nFontStyle ^= AptFontStyle_Italic;
                    }
                }
                else
                {
                    nFontStyle |= AptFontStyle_Italic;
                    nFontStyle ^= AptFontStyle_Italic;
                }

                return true;
            }

            case TextFormatMember_leading:
                return true;
            case TextFormatMember_leftMargin:
                nLeftMargin = pValue->toInteger();
                return true;
            case TextFormatMember_rightMargin:
                nRightMargin = pValue->toInteger();
                return true;
            case TextFormatMember_tabStops:
            case TextFormatMember_target:
                return true;

            case TextFormatMember_underline:
            {
                EAStringC szBuf;
                pValue->toString(szBuf);
                if (szBuf == "true")
                {
                    nFontStyle |= AptFontStyle_UnderlineSet;
                    nFontStyle |= AptFontStyle_Underline;
                }
                else if (szBuf == "false")
                {
                    nFontStyle |= AptFontStyle_UnderlineSet;
                    if ((nFontStyle & AptFontStyle_Underline) == AptFontStyle_Underline)
                    {
                        nFontStyle ^= AptFontStyle_Underline;
                    }
                }
                else
                {
                    // RETAIL BUG: ^ toggles the underline bit where italic's branch clears it.
                    nFontStyle |= AptFontStyle_UnderlineSet;
                    nFontStyle ^= AptFontStyle_Underline;
                }

                return true;
            }

            case TextFormatMember_url:
                return true;
            case TextFormatMember_size:
                fSize = pValue->toFloat();
                return true;
        }
    }

    return false;
}
