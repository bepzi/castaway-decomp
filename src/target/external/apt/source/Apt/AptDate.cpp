#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include "target/external/apt/source/Apt/AptObject/AptNativeFunction.h"
#include "target/external/apt/source/Apt/AptDateMembers.h"
#include "target/external/apt/source/Apt/AptValue/AptValue.inl"
#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/AptValue/AptInteger.inl"
#include "AptActionInterpreter.inl"
#include "target/external/apt/include/apt/AptValue/AptString.h"
#include "target/external/apt/include/apt/AptValue/AptString.inl"
#include "target/external/apt/source/Apt/string/EAString.inl"

AptNativeFunction* AptDate::psMethod_getDate;
AptNativeFunction* AptDate::psMethod_getDay;
AptNativeFunction* AptDate::psMethod_getFullYear;
AptNativeFunction* AptDate::psMethod_getHours;
AptNativeFunction* AptDate::psMethod_getMilliseconds;
AptNativeFunction* AptDate::psMethod_getMinutes;
AptNativeFunction* AptDate::psMethod_getMonth;
AptNativeFunction* AptDate::psMethod_getSeconds;
AptNativeFunction* AptDate::psMethod_getTime;
AptNativeFunction* AptDate::psMethod_getTimezoneOffset;
AptNativeFunction* AptDate::psMethod_getUTCDate;
AptNativeFunction* AptDate::psMethod_getUTCDay;
AptNativeFunction* AptDate::psMethod_getUTCFullYear;
AptNativeFunction* AptDate::psMethod_getUTCHours;
AptNativeFunction* AptDate::psMethod_getUTCMilliseconds;
AptNativeFunction* AptDate::psMethod_getUTCMinutes;
AptNativeFunction* AptDate::psMethod_getUTCMonth;
AptNativeFunction* AptDate::psMethod_getUTCSeconds;
AptNativeFunction* AptDate::psMethod_getYear;
AptNativeFunction* AptDate::psMethod_setDate;
AptNativeFunction* AptDate::psMethod_setFullYear;
AptNativeFunction* AptDate::psMethod_setHours;
AptNativeFunction* AptDate::psMethod_setMilliseconds;
AptNativeFunction* AptDate::psMethod_setMinutes;
AptNativeFunction* AptDate::psMethod_setMonth;
AptNativeFunction* AptDate::psMethod_setSeconds;
AptNativeFunction* AptDate::psMethod_setTime;
AptNativeFunction* AptDate::psMethod_setUTCDate;
AptNativeFunction* AptDate::psMethod_setUTCFullYear;
AptNativeFunction* AptDate::psMethod_setUTCHours;
AptNativeFunction* AptDate::psMethod_setUTCMilliseconds;
AptNativeFunction* AptDate::psMethod_setUTCMinutes;
AptNativeFunction* AptDate::psMethod_setUTCMonth;
AptNativeFunction* AptDate::psMethod_setUTCSeconds;
AptNativeFunction* AptDate::psMethod_setYear;
AptNativeFunction* AptDate::psMethod_toString;
AptNativeFunction* AptDate::psMethod_UTC;

bool AptDate::dateIsYearLeap(int nYear)
{
    bool bIsLeap = false;
    if (nYear % 4 == 0)
    {
        if (nYear % 100 != 0)
        {
            return true;
        }
        bIsLeap = nYear % 400 == 0;
    }
    return bIsLeap;
}

int AptDate::dateGetNumDaysInMonth(int nMonth, int nYear)
{
    int nNumDays = 31;
    switch (nMonth)
    {
        case 0:
        case 2:
        case 4:
        case 6:
        case 7:
        case 9:
        case 11:
            nNumDays = 31;
            break;
        case 1:
            if (dateIsYearLeap(nYear))
            {
                nNumDays = 29;
            }
            else
            {
                nNumDays = 28;
            }
            break;
        case 3:
        case 5:
        case 8:
        case 10:
            nNumDays = 30;
            break;
    }

    return nNumDays;
}

void AptDate::setDates(AptSysClock* mTM1, AptSysClock* mTM2, int hd)
{
    int date;
    int month;
    int year = mTM1->Year;
    mTM2->Year = year;
    month = mTM1->Month;
    mTM2->Month = month;
    date = mTM1->Date;
    mTM2->Date = date;

    mTM2->Hour = mTM1->Hour - hd;
    int tmp = mTM1->Hour - hd;
    if (tmp > 23)
    {
        mTM2->Hour = mTM2->Hour % 24;
        if (++mTM2->Date > dateGetNumDaysInMonth(month, year))
        {
            mTM2->Date = 1;
            mTM2->Month++;
            if (mTM2->Month > 11)
            {
                mTM2->Month = 0;
                mTM2->Year++;
            }
        }
    }
    else if (tmp < 0)
    {
        mTM2->Hour = 24 - hd;
        mTM2->Date = date - 1;
        if (mTM2->Date < 1)
        {
            mTM2->Month = month - 1;
            if (mTM2->Month < 0)
            {
                mTM2->Month = 11;
                mTM2->Year = year - 1;
            }
            mTM2->Date = dateGetNumDaysInMonth(mTM2->Month, mTM2->Year);
        }
    }

    mTM2->Minute = mTM1->Minute;
    mTM2->Second = mTM1->Second;
    mTM2->Hundredths = mTM1->Hundredths;
}

int AptDate::getDayOfWeek(int year, int month, int day)
{
    int nTmp1;
    int nTmp2;
    int nCentury;
    int aCentury[4] = { 3, 2, 0, 5 };
    int nDoomsMonth = month + 1;

    if (year / 100 < 19)
    {
        nTmp2 = 4 - abs(year / 100 - 19) % 4;
    }
    else
    {
        nTmp2 = abs(year / 100 - 19) % 4;
    }
    nCentury = aCentury[nTmp2];
    nTmp1 = year - year % 100;

    if (month == 1)
    {
        nDoomsMonth = dateIsYearLeap(year) ? 29 : 28;
    }
    else if (month % 2 == 0)
    {
        if (month == 8)
        {
            nDoomsMonth = 5;
        }
        else if (month == 4)
        {
            nDoomsMonth = 9;
        }
        else if (month == 6)
        {
            nDoomsMonth = 11;
        }
        else if (month == 10)
        {
            nDoomsMonth = 7;
        }
        else if (month == 2)
        {
            nDoomsMonth = 7;
        }
        else if (month == 0)
        {
            nDoomsMonth = dateIsYearLeap(year) ? 32 : 31;
        }
    }

    if (nCentury < 0 || nDoomsMonth < 0)
    {
        return -1;
    }

    if (nDoomsMonth > day)
    {
        day = nDoomsMonth + (7 - (nDoomsMonth - day) % 7);
    }

    int nYear = year - nTmp1;
    nTmp1 = day - nDoomsMonth;
    nTmp1 %= 7;
    nTmp2 = (int)floorf((float)nYear / 4.0f) + (nCentury + nYear);
    nTmp2 %= 7;
    return (nTmp1 + nTmp2) % 7;
}

void AptDate::toString(EAStringC& sDate)
{
    char days[7][4] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    // RETAIL BUG (possibly intentional): July is "Jly", as retail has it (retail-bugs.md 15)
    char mon[12][4] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jly", "Aug", "Sep", "Oct", "Nov", "Dec" };
    char szTemp[4];

    sDate = EAStringC(days[getDayOfWeek(mTM.Year, mTM.Month, mTM.Date)]);
    sDate += " ";
    sDate += mon[mTM.Month];
    sDate += " ";
    sprintf(szTemp, "%d", mTM.Date);
    sDate += szTemp;
    sDate += " ";

    sprintf(szTemp, "%02d", mTM.Hour);
    sDate += szTemp;
    sDate += ":";
    sprintf(szTemp, "%02d", mTM.Minute);
    sDate += szTemp;
    sDate += ":";
    sprintf(szTemp, "%02d", mTM.Second);
    sDate += szTemp;

    sDate += " GMT";
    sDate += hourDiff < 0 ? "-" : "+";
    sprintf(szTemp, "%02d", abs(hourDiff));
    sDate += szTemp;
    sDate += "00 ";

    // POTENTIAL RETAIL BUG: overflows szTemp
    sprintf(szTemp, "%d", mTM.Year);
    sDate += szTemp;
}

AptValue* AptDate::sMethod_getDate(AptValue* pThis, int) { return AptInteger::Create(pThis->c_date()->mTM.Date); }

AptValue* AptDate::sMethod_getDay(AptValue* pThis, int)
{
    return AptInteger::Create(pThis->c_date()->getDayOfWeek(pThis->c_date()->mTM.Year, pThis->c_date()->mTM.Month,
                                                            pThis->c_date()->mTM.Date));
}

AptValue* AptDate::sMethod_getFullYear(AptValue* pThis, int) { return AptInteger::Create(pThis->c_date()->mTM.Year); }

AptValue* AptDate::sMethod_getHours(AptValue* pThis, int) { return AptInteger::Create(pThis->c_date()->mTM.Hour); }

AptValue* AptDate::sMethod_getMilliseconds(AptValue* pThis, int)
{ return AptInteger::Create(pThis->c_date()->mTM.Hundredths); }

AptValue* AptDate::sMethod_getMinutes(AptValue* pThis, int) { return AptInteger::Create(pThis->c_date()->mTM.Minute); }

AptValue* AptDate::sMethod_getMonth(AptValue* pThis, int) { return AptInteger::Create(pThis->c_date()->mTM.Month); }

AptValue* AptDate::sMethod_getSeconds(AptValue* pThis, int) { return AptInteger::Create(pThis->c_date()->mTM.Second); }

AptValue* AptDate::sMethod_getTime(AptValue* pThis, int) { return AptInteger::Create(0); }

AptValue* AptDate::sMethod_getTimezoneOffset(AptValue* pThis, int)
{ return AptInteger::Create(abs(pThis->c_date()->hourDiff) * 60); }

AptValue* AptDate::sMethod_getUTCDate(AptValue* pThis, int) { return AptInteger::Create(pThis->c_date()->mTMU.Date); }

AptValue* AptDate::sMethod_getUTCDay(AptValue* pThis, int)
{
    return AptInteger::Create(pThis->c_date()->getDayOfWeek(pThis->c_date()->mTMU.Year, pThis->c_date()->mTMU.Month,
                                                            pThis->c_date()->mTMU.Date));
}

AptValue* AptDate::sMethod_getUTCFullYear(AptValue* pThis, int)
{ return AptInteger::Create(pThis->c_date()->mTMU.Year); }

AptValue* AptDate::sMethod_getUTCHours(AptValue* pThis, int) { return AptInteger::Create(pThis->c_date()->mTMU.Hour); }

AptValue* AptDate::sMethod_getUTCMilliseconds(AptValue* pThis, int)
{ return AptInteger::Create(pThis->c_date()->mTMU.Hundredths); }

AptValue* AptDate::sMethod_getUTCMinutes(AptValue* pThis, int)
{ return AptInteger::Create(pThis->c_date()->mTMU.Minute); }

AptValue* AptDate::sMethod_getUTCMonth(AptValue* pThis, int) { return AptInteger::Create(pThis->c_date()->mTMU.Month); }

AptValue* AptDate::sMethod_getUTCSeconds(AptValue* pThis, int)
{ return AptInteger::Create(pThis->c_date()->mTMU.Second); }

AptValue* AptDate::sMethod_getYear(AptValue* pThis, int)
{ return AptInteger::Create(pThis->c_date()->mTM.Year - 1900); }

AptValue* AptDate::sMethod_setDate(AptValue* pThis, int nParams)
{
    if (nParams < 1)
        return gpUndefinedValue;
    pThis->c_date()->mTM.Date = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTM, &pThis->c_date()->mTMU, pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setFullYear(AptValue* pThis, int nParams)
{
    if (nParams < 1)
        return gpUndefinedValue;

    pThis->c_date()->mTM.Year = gAptActionInterpreter.stackAt(0)->toInteger();
    if (nParams > 1)
    {
        pThis->c_date()->mTM.Month = gAptActionInterpreter.stackAt(1)->toInteger();
    }
    if (nParams > 2)
    {
        pThis->c_date()->mTM.Date = gAptActionInterpreter.stackAt(2)->toInteger();
    }

    pThis->c_date()->setDates(&pThis->c_date()->mTM, &pThis->c_date()->mTMU, pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setHours(AptValue* pThis, int nParams)
{
    if (nParams < 1)
        return gpUndefinedValue;
    pThis->c_date()->mTM.Hour = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTM, &pThis->c_date()->mTMU, pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setMilliseconds(AptValue* pThis, int nParams)
{
    if (nParams < 1)
        return gpUndefinedValue;
    pThis->c_date()->mTM.Hundredths = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTM, &pThis->c_date()->mTMU, pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setMinutes(AptValue* pThis, int nParams)
{
    if (nParams < 1)
        return gpUndefinedValue;
    pThis->c_date()->mTM.Minute = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTM, &pThis->c_date()->mTMU, pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setMonth(AptValue* pThis, int nParams)
{
    if (nParams < 1)
        return gpUndefinedValue;
    pThis->c_date()->mTM.Month = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTM, &pThis->c_date()->mTMU, pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setSeconds(AptValue* pThis, int nParams)
{
    if (nParams < 1)
        return gpUndefinedValue;
    pThis->c_date()->mTM.Second = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTM, &pThis->c_date()->mTMU, pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setTime(AptValue*, int) { return AptInteger::Create(0); }

AptValue* AptDate::sMethod_setUTCDate(AptValue* pThis, int nParams)
{
    if (nParams < 1)
        return gpUndefinedValue;
    pThis->c_date()->mTMU.Date = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTMU, &pThis->c_date()->mTM, -pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setUTCFullYear(AptValue* pThis, int nParams)
{
    if (nParams < 1)
        return gpUndefinedValue;

    pThis->c_date()->mTMU.Year = gAptActionInterpreter.stackAt(0)->toInteger();
    if (nParams > 1)
    {
        pThis->c_date()->mTMU.Month = gAptActionInterpreter.stackAt(1)->toInteger();
    }
    if (nParams > 2)
    {
        pThis->c_date()->mTMU.Date = gAptActionInterpreter.stackAt(2)->toInteger();
    }

    pThis->c_date()->setDates(&pThis->c_date()->mTMU, &pThis->c_date()->mTM, -pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setUTCHours(AptValue* pThis, int nParams)
{
    if (nParams < 1)
        return gpUndefinedValue;
    pThis->c_date()->mTMU.Hour = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTMU, &pThis->c_date()->mTM, -pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setUTCMilliseconds(AptValue* pThis, int nParams)
{
    if (nParams < 1)
        return gpUndefinedValue;
    pThis->c_date()->mTMU.Hundredths = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTMU, &pThis->c_date()->mTM, -pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setUTCMinutes(AptValue* pThis, int nParams)
{
    if (nParams < 1)
        return gpUndefinedValue;
    pThis->c_date()->mTMU.Minute = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTMU, &pThis->c_date()->mTM, -pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setUTCMonth(AptValue* pThis, int nParams)
{
    if (nParams < 1)
        return gpUndefinedValue;
    pThis->c_date()->mTMU.Month = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTMU, &pThis->c_date()->mTM, -pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setUTCSeconds(AptValue* pThis, int nParams)
{
    if (nParams < 1)
        return gpUndefinedValue;
    pThis->c_date()->mTMU.Second = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTMU, &pThis->c_date()->mTM, -pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setYear(AptValue* pThis, int nParams)
{
    if (nParams < 1)
        return gpUndefinedValue;
    pThis->c_date()->mTM.Year = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTM, &pThis->c_date()->mTMU, pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_toString(AptValue* pThis, int)
{
    AptString* newDate = AptString::Create();
    EAStringC tmp;
    pThis->c_date()->toString(tmp);
    newDate->cpy(tmp.ConstRawPtr());
    return newDate;
}

AptValue* AptDate::sMethod_UTC(AptValue*, int) { return gpUndefinedValue; }

AptValue* AptDate::objectMemberLookup(AptValue* const pContext, const AptNativeString* const pName) const
{
    DateMembers* pProp = pContext ? DateMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case DateMember_getDate:
                APT_NATIVE_METHOD(psMethod_getDate, sMethod_getDate, SOURCE_LINE(669));
            case DateMember_getDay:
                APT_NATIVE_METHOD(psMethod_getDay, sMethod_getDay, SOURCE_LINE(673));
            case DateMember_getFullYear:
                APT_NATIVE_METHOD(psMethod_getFullYear, sMethod_getFullYear, SOURCE_LINE(677));
            case DateMember_getHours:
                APT_NATIVE_METHOD(psMethod_getHours, sMethod_getHours, SOURCE_LINE(681));
            case DateMember_getMilliseconds:
                APT_NATIVE_METHOD(psMethod_getMilliseconds, sMethod_getMilliseconds, SOURCE_LINE(685));
            case DateMember_getMinutes:
                APT_NATIVE_METHOD(psMethod_getMinutes, sMethod_getMinutes, SOURCE_LINE(689));
            case DateMember_getMonth:
                APT_NATIVE_METHOD(psMethod_getMonth, sMethod_getMonth, SOURCE_LINE(693));
            case DateMember_getSeconds:
                APT_NATIVE_METHOD(psMethod_getSeconds, sMethod_getSeconds, SOURCE_LINE(697));
            case DateMember_getTime:
                APT_NATIVE_METHOD(psMethod_getTime, sMethod_getTime, SOURCE_LINE(701));
            case DateMember_getTimezoneOffset:
                APT_NATIVE_METHOD(psMethod_getTimezoneOffset, sMethod_getTimezoneOffset, SOURCE_LINE(705));
            case DateMember_getUTCDate:
                APT_NATIVE_METHOD(psMethod_getUTCDate, sMethod_getUTCDate, SOURCE_LINE(709));
            case DateMember_getUTCDay:
                APT_NATIVE_METHOD(psMethod_getUTCDay, sMethod_getUTCDay, SOURCE_LINE(713));
            case DateMember_getUTCFullYear:
                APT_NATIVE_METHOD(psMethod_getUTCFullYear, sMethod_getUTCFullYear, SOURCE_LINE(717));
            case DateMember_getUTCHours:
                APT_NATIVE_METHOD(psMethod_getUTCHours, sMethod_getUTCHours, SOURCE_LINE(721));
            case DateMember_getUTCMilliseconds:
                APT_NATIVE_METHOD(psMethod_getUTCMilliseconds, sMethod_getUTCMilliseconds, SOURCE_LINE(725));
            case DateMember_getUTCMinutes:
                APT_NATIVE_METHOD(psMethod_getUTCMinutes, sMethod_getUTCMinutes, SOURCE_LINE(729));
            case DateMember_getUTCMonth:
                APT_NATIVE_METHOD(psMethod_getUTCMonth, sMethod_getUTCMonth, SOURCE_LINE(733));
            case DateMember_getUTCSeconds:
                APT_NATIVE_METHOD(psMethod_getUTCSeconds, sMethod_getUTCSeconds, SOURCE_LINE(737));
            case DateMember_getYear:
                APT_NATIVE_METHOD(psMethod_getYear, sMethod_getYear, SOURCE_LINE(741));
            case DateMember_setDate:
                APT_NATIVE_METHOD(psMethod_setDate, sMethod_setDate, SOURCE_LINE(745));
            case DateMember_setFullYear:
                APT_NATIVE_METHOD(psMethod_setFullYear, sMethod_setFullYear, SOURCE_LINE(749));
            case DateMember_setHours:
                APT_NATIVE_METHOD(psMethod_setHours, sMethod_setHours, SOURCE_LINE(753));
            case DateMember_setMilliseconds:
                APT_NATIVE_METHOD(psMethod_setMilliseconds, sMethod_setMilliseconds, SOURCE_LINE(757));
            case DateMember_setMinutes:
                APT_NATIVE_METHOD(psMethod_setMinutes, sMethod_setMinutes, SOURCE_LINE(761));
            case DateMember_setMonth:
                APT_NATIVE_METHOD(psMethod_setMonth, sMethod_setMonth, SOURCE_LINE(765));
            case DateMember_setSeconds:
                APT_NATIVE_METHOD(psMethod_setSeconds, sMethod_setSeconds, SOURCE_LINE(769));
            case DateMember_setTime:
                APT_NATIVE_METHOD(psMethod_setTime, sMethod_setTime, SOURCE_LINE(773));
            case DateMember_setUTCDate:
                APT_NATIVE_METHOD(psMethod_setUTCDate, sMethod_setUTCDate, SOURCE_LINE(777));
            case DateMember_setUTCFullYear:
                APT_NATIVE_METHOD(psMethod_setUTCFullYear, sMethod_setUTCFullYear, SOURCE_LINE(781));
            case DateMember_setUTCHours:
                APT_NATIVE_METHOD(psMethod_setUTCHours, sMethod_setUTCHours, SOURCE_LINE(785));
            case DateMember_setUTCMilliseconds:
                APT_NATIVE_METHOD(psMethod_setUTCMilliseconds, sMethod_setUTCMilliseconds, SOURCE_LINE(789));
            case DateMember_setUTCMinutes:
                APT_NATIVE_METHOD(psMethod_setUTCMinutes, sMethod_setUTCMinutes, SOURCE_LINE(793));
            case DateMember_setUTCMonth:
                APT_NATIVE_METHOD(psMethod_setUTCMonth, sMethod_setUTCMonth, SOURCE_LINE(797));
            case DateMember_setUTCSeconds:
                APT_NATIVE_METHOD(psMethod_setUTCSeconds, sMethod_setUTCSeconds, SOURCE_LINE(801));
            case DateMember_setYear:
                APT_NATIVE_METHOD(psMethod_setYear, sMethod_setYear, SOURCE_LINE(805));
            case DateMember_toString:
                APT_NATIVE_METHOD(psMethod_toString, sMethod_toString, SOURCE_LINE(809));
            case DateMember_UTC:
                APT_NATIVE_METHOD(psMethod_UTC, sMethod_UTC, SOURCE_LINE(813));
        }
    }

    return NULL;
}

void AptDate::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_getDate, SOURCE_LINE(888));
    APT_RELEASE_NATIVE(psMethod_getDay, SOURCE_LINE(889));
    APT_RELEASE_NATIVE(psMethod_getFullYear, SOURCE_LINE(890));
    APT_RELEASE_NATIVE(psMethod_getHours, SOURCE_LINE(891));
    APT_RELEASE_NATIVE(psMethod_getMilliseconds, SOURCE_LINE(892));
    APT_RELEASE_NATIVE(psMethod_getMinutes, SOURCE_LINE(893));
    APT_RELEASE_NATIVE(psMethod_getMonth, SOURCE_LINE(894));
    APT_RELEASE_NATIVE(psMethod_getSeconds, SOURCE_LINE(895));
    APT_RELEASE_NATIVE(psMethod_getTime, SOURCE_LINE(896));
    APT_RELEASE_NATIVE(psMethod_getTimezoneOffset, SOURCE_LINE(897));
    APT_RELEASE_NATIVE(psMethod_getUTCDate, SOURCE_LINE(898));
    APT_RELEASE_NATIVE(psMethod_getUTCDay, SOURCE_LINE(899));
    APT_RELEASE_NATIVE(psMethod_getUTCFullYear, SOURCE_LINE(900));
    APT_RELEASE_NATIVE(psMethod_getUTCHours, SOURCE_LINE(901));
    APT_RELEASE_NATIVE(psMethod_getUTCMilliseconds, SOURCE_LINE(902));
    APT_RELEASE_NATIVE(psMethod_getUTCMinutes, SOURCE_LINE(903));
    APT_RELEASE_NATIVE(psMethod_getUTCMonth, SOURCE_LINE(904));
    APT_RELEASE_NATIVE(psMethod_getUTCSeconds, SOURCE_LINE(905));
    APT_RELEASE_NATIVE(psMethod_getYear, SOURCE_LINE(906));
    APT_RELEASE_NATIVE(psMethod_setDate, SOURCE_LINE(907));
    APT_RELEASE_NATIVE(psMethod_setFullYear, SOURCE_LINE(908));
    APT_RELEASE_NATIVE(psMethod_setHours, SOURCE_LINE(909));
    APT_RELEASE_NATIVE(psMethod_setMilliseconds, SOURCE_LINE(910));
    APT_RELEASE_NATIVE(psMethod_setMinutes, SOURCE_LINE(911));
    APT_RELEASE_NATIVE(psMethod_setMonth, SOURCE_LINE(912));
    APT_RELEASE_NATIVE(psMethod_setSeconds, SOURCE_LINE(913));
    APT_RELEASE_NATIVE(psMethod_setTime, SOURCE_LINE(914));
    APT_RELEASE_NATIVE(psMethod_setUTCDate, SOURCE_LINE(915));
    APT_RELEASE_NATIVE(psMethod_setUTCFullYear, SOURCE_LINE(916));
    APT_RELEASE_NATIVE(psMethod_setUTCHours, SOURCE_LINE(917));
    APT_RELEASE_NATIVE(psMethod_setUTCMilliseconds, SOURCE_LINE(918));
    APT_RELEASE_NATIVE(psMethod_setUTCMinutes, SOURCE_LINE(919));
    APT_RELEASE_NATIVE(psMethod_setUTCMonth, SOURCE_LINE(920));
    APT_RELEASE_NATIVE(psMethod_setUTCSeconds, SOURCE_LINE(921));
    APT_RELEASE_NATIVE(psMethod_setYear, SOURCE_LINE(922));
    APT_RELEASE_NATIVE(psMethod_toString, SOURCE_LINE(923));
    APT_RELEASE_NATIVE(psMethod_UTC, SOURCE_LINE(924));
}
