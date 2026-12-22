#include <ctype.h>
#include <string.h>

const char* GetSpecialName(int n)
{
    if (n == 0)
        return "\n";
    if (n == 1)
        return "constructor";
    if (n == 2)
        return "destructor";
    if (n == 3)
        return "operator -=";
    if (n == 4)
        return "operator -";
    if (n == 5)
        return "operator +=";
    if (n == 6)
        return "operator +";
    if (n == 7)
        return "operator =";
    if (n == 8)
        return "operator ==";
    if (n == 9)
        return "operator *";
    if (n == 10)
        return "operator ~";
    if (n == 11)
        return "operator ++";
    if (n == 12)
        return "operator --";
    if (n == 13)
        return "operator >>";
    if (n == 14)
        return "operator <<";
    if (n == 15)
        return "operator <";
    if (n == 16)
        return "operator >";
    if (n == 17)
        return "operator ->";
    if (n == 18)
        return "operator delete";
    if (n == 19)
        return "operator delete[]";
    if (n == 20)
        return "operator new";
    if (n == 21)
        return "operator new[]";
    if (n == 22)
        return "operator ()";
    if (n == 23)
        return "operator []";
    if (n == 24)
        return "operator ";
    return NULL;
}

static char* BuildArgString(char* pzDest, char* pzArg, int bAddComma)
{
    if (bAddComma)
    {
        *pzDest++ = ',';
    }

    while (*pzArg)
    {
        if (*pzArg < 0)
        {
            int nLen = (unsigned char)pzArg[1];
            pzArg += 2;
            memcpy(pzDest, pzArg, nLen);
            pzDest += nLen;
            *pzDest = 0;
            pzArg += nLen;
            continue;
        }

        const char* pzAdd = NULL;
        switch (*pzArg)
        {
            case '%':
                pzAdd = "const&";
                break;
            case ',':
                pzAdd = ", ";
                break;
            case 'f':
                pzAdd = "float";
                break;
            case 'v':
                pzAdd = "void";
                break;
            case 'i':
                pzAdd = "int";
                break;
            case 'l':
                pzAdd = "long";
                break;
            case 'c':
                pzAdd = "char";
                break;
            case 'b':
                pzAdd = "bool";
                break;
            case 's':
                pzAdd = "short";
                break;
            case 'x':
                pzAdd = "long long";
                break;
            case 'd':
                pzAdd = "double";
                break;
            case 'e':
                pzAdd = "...";
                break;
            case 'R':
                pzAdd = "&";
                break;
            case 'P':
                pzAdd = "*";
                break;
            case 'C':
                pzAdd = "const ";
                break;
            case 'U':
                pzAdd = "unsigned ";
                break;
            case 'A':
            {
                int i;
                for (i = 0; pzArg[i] && (isdigit(pzArg[i]) || pzArg[i] == 'A' || pzArg[i] == '_'); i++) {}
                if (pzArg[i] == 'R' || pzArg[i] == 'P')
                {
                    *pzDest++ = '(';
                    for (; pzArg[i]; i++)
                    {
                        if (pzArg[i] == 'R')
                        {
                            *pzDest++ = '&';
                        }
                        if (pzArg[i] == 'P')
                        {
                            *pzDest++ = '*';
                        }
                        pzArg[i] = '.';
                    }
                    *pzDest++ = ')';
                }

                *pzDest++ = '[';
                if (*++pzArg == '.')
                {
                    pzArg++;
                }
                while (isdigit(*pzArg))
                {
                    *pzDest++ = *pzArg++;
                }
                *pzDest = ']';
                *++pzDest = 0;
                continue;
            }
        }

        if (pzAdd)
        {
            const char* pzAdd1 = NULL;
            const char* pzAdd2 = NULL;
            if (islower(*pzArg))
            {
                if (pzArg[1] == 'U')
                {
                    pzAdd1 = "unsigned ";
                    pzArg++;
                }
                if (pzArg[1] == 'C')
                {
                    pzAdd2 = "const ";
                    pzArg++;
                }
            }

            if (pzAdd2)
            {
                strcpy(pzDest, pzAdd2);
                pzDest += strlen(pzDest);
            }

            if (pzAdd1)
            {
                strcpy(pzDest, pzAdd1);
                pzDest += strlen(pzDest);
            }

            strcpy(pzDest, pzAdd);
            pzDest += strlen(pzDest);
        }
        pzArg++;
    }

    if (pzDest[-1] == ' ')
    {
        pzDest--;
    }
    return pzDest;
}

const char* GetEmptyName() { return ""; }
