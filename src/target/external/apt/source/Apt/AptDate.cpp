#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/_Apt.inl"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include "target/external/apt/source/Apt/AptDateMembers.h"

AptNativeFunction* AptDate::psMethod_getDate = NULL;
AptNativeFunction* AptDate::psMethod_getDay = NULL;
AptNativeFunction* AptDate::psMethod_getFullYear = NULL;
AptNativeFunction* AptDate::psMethod_getHours = NULL;
AptNativeFunction* AptDate::psMethod_getMilliseconds = NULL;
AptNativeFunction* AptDate::psMethod_getMinutes = NULL;
AptNativeFunction* AptDate::psMethod_getMonth = NULL;
AptNativeFunction* AptDate::psMethod_getSeconds = NULL;
AptNativeFunction* AptDate::psMethod_getTime = NULL;
AptNativeFunction* AptDate::psMethod_getTimezoneOffset = NULL;
AptNativeFunction* AptDate::psMethod_getUTCDate = NULL;
AptNativeFunction* AptDate::psMethod_getUTCDay = NULL;
AptNativeFunction* AptDate::psMethod_getUTCFullYear = NULL;
AptNativeFunction* AptDate::psMethod_getUTCHours = NULL;
AptNativeFunction* AptDate::psMethod_getUTCMilliseconds = NULL;
AptNativeFunction* AptDate::psMethod_getUTCMinutes = NULL;
AptNativeFunction* AptDate::psMethod_getUTCMonth = NULL;
AptNativeFunction* AptDate::psMethod_getUTCSeconds = NULL;
AptNativeFunction* AptDate::psMethod_getYear = NULL;
AptNativeFunction* AptDate::psMethod_setDate = NULL;
AptNativeFunction* AptDate::psMethod_setFullYear = NULL;
AptNativeFunction* AptDate::psMethod_setHours = NULL;
AptNativeFunction* AptDate::psMethod_setMilliseconds = NULL;
AptNativeFunction* AptDate::psMethod_setMinutes = NULL;
AptNativeFunction* AptDate::psMethod_setMonth = NULL;
AptNativeFunction* AptDate::psMethod_setSeconds = NULL;
AptNativeFunction* AptDate::psMethod_setTime = NULL;
AptNativeFunction* AptDate::psMethod_setUTCDate = NULL;
AptNativeFunction* AptDate::psMethod_setUTCFullYear = NULL;
AptNativeFunction* AptDate::psMethod_setUTCHours = NULL;
AptNativeFunction* AptDate::psMethod_setUTCMilliseconds = NULL;
AptNativeFunction* AptDate::psMethod_setUTCMinutes = NULL;
AptNativeFunction* AptDate::psMethod_setUTCMonth = NULL;
AptNativeFunction* AptDate::psMethod_setUTCSeconds = NULL;
AptNativeFunction* AptDate::psMethod_setYear = NULL;
AptNativeFunction* AptDate::psMethod_toString = NULL;
AptNativeFunction* AptDate::psMethod_UTC = NULL;

bool AptDate::dateIsYearLeap(int nYear)
{
    bool bIsLeap = false;
    if (nYear % 4 == 0)
    {
        if (nYear % 100 != 0)
        {
            bIsLeap = true;
        }
        else
        {
            bIsLeap = nYear % 400 == 0;
        }
    }

    return bIsLeap;
}

int AptDate::dateGetNumDaysInYear(int nYear) { return dateIsYearLeap(nYear) ? 366 : 365; }

int AptDate::dateGetNumDaysInMonth(int nMonth, int nYear)
{
    int nNumDays = 31;
    switch (nMonth)
    {
        case kMonth_January:
        case kMonth_March:
        case kMonth_May:
        case kMonth_July:
        case kMonth_August:
        case kMonth_October:
        case kMonth_December:
            nNumDays = 31;
            break;

        case kMonth_February:
            if (dateIsYearLeap(nYear))
            {
                nNumDays = 29;
            }
            else
            {
                nNumDays = 28;
            }
            break;

        case kMonth_April:
        case kMonth_June:
        case kMonth_September:
        case kMonth_November:
            nNumDays = 30;
            break;
    }

    return nNumDays;
}

void AptDate::setDates(AptSysClock* mTM1, AptSysClock* mTM2, int hd)
{
    mTM2->Year = mTM1->Year;
    mTM2->Month = mTM1->Month;
    mTM2->Date = mTM1->Date;

    mTM2->Hour = mTM1->Hour - hd;
    if (mTM1->Hour - hd > 23)
    {
        mTM2->Hour %= 24;
        int tmp = dateGetNumDaysInMonth(mTM2->Month, mTM2->Year);
        if (++mTM2->Date > tmp)
        {
            mTM2->Date = 1;
            if (++mTM2->Month > kMonth_December)
            {
                mTM2->Month = kMonth_January;
                mTM2->Year++;
            }
        }
    }
    else if (mTM1->Hour - hd < 0)
    {
        // POTENTIAL RETAIL BUG: leaves mTM1->Hour out
        mTM2->Hour = 24 - hd;
        if (--mTM2->Date < 1)
        {
            if (--mTM2->Month < kMonth_January)
            {
                mTM2->Month = kMonth_December;
                mTM2->Year--;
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
    int nTmp1 = 0;
    int nTmp2;
    int nCentury = -1;
    int nDoomsMonth = month + 1;
    int aCentury[4] = { 3, 2, 0, 5 };

    nTmp2 = year / 100;
    nCentury = aCentury[nTmp2 < 19 ? 4 - abs(nTmp2 - 19) % 4 : abs(nTmp2 - 19) % 4];
    nTmp2 = year - year % 100;

    if (month == kMonth_February)
    {
        nDoomsMonth = dateIsYearLeap(year) ? 29 : 28;
    }
    else if (month % 2 == 0)
    {
        if (month == kMonth_September)
        {
            nDoomsMonth = 5;
        }
        else if (month == kMonth_May)
        {
            nDoomsMonth = 9;
        }
        else if (month == kMonth_July)
        {
            nDoomsMonth = 11;
        }
        else if (month == kMonth_November)
        {
            nDoomsMonth = 7;
        }
        else if (month == kMonth_March)
        {
            nDoomsMonth = 7;
        }
        else if (month == kMonth_January)
        {
            nDoomsMonth = dateIsYearLeap(year) ? 32 : 31;
        }
    }

    if (nCentury < 0 || nDoomsMonth < 0)
    {
        return -1;
    }

    day = nDoomsMonth > day ? nDoomsMonth + (7 - (nDoomsMonth - day) % 7) : day;
    nTmp1 = day - nDoomsMonth;
    nTmp1 %= 7;

    int nYear = year - nTmp2;
    int nYearOffset = nCentury + nYear + (int)floorf(nYear / 4.0f);
    nYearOffset %= 7;
    return (nTmp1 + nYearOffset) % 7;
}

void AptDate::toString(EAStringC& sDate)
{
    char days[7][4] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    // POTENTIAL RETAIL BUG: "Jly"
    char mon[12][4] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jly", "Aug", "Sep", "Oct", "Nov", "Dec" };
    char szTemp[4];

    sDate = days[getDayOfWeek(mTM.Year, mTM.Month, mTM.Date)];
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
    {
        return gpUndefinedValue;
    }
    pThis->c_date()->mTM.Date = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTM, &pThis->c_date()->mTMU, pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setFullYear(AptValue* pThis, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }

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
    {
        return gpUndefinedValue;
    }
    pThis->c_date()->mTM.Hour = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTM, &pThis->c_date()->mTMU, pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setMilliseconds(AptValue* pThis, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    pThis->c_date()->mTM.Hundredths = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTM, &pThis->c_date()->mTMU, pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setMinutes(AptValue* pThis, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    pThis->c_date()->mTM.Minute = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTM, &pThis->c_date()->mTMU, pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setMonth(AptValue* pThis, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    pThis->c_date()->mTM.Month = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTM, &pThis->c_date()->mTMU, pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setSeconds(AptValue* pThis, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    pThis->c_date()->mTM.Second = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTM, &pThis->c_date()->mTMU, pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setTime(AptValue*, int) { return AptInteger::Create(0); }

AptValue* AptDate::sMethod_setUTCDate(AptValue* pThis, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    pThis->c_date()->mTMU.Date = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTMU, &pThis->c_date()->mTM, -pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setUTCFullYear(AptValue* pThis, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }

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
    {
        return gpUndefinedValue;
    }
    pThis->c_date()->mTMU.Hour = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTMU, &pThis->c_date()->mTM, -pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setUTCMilliseconds(AptValue* pThis, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    pThis->c_date()->mTMU.Hundredths = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTMU, &pThis->c_date()->mTM, -pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setUTCMinutes(AptValue* pThis, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    pThis->c_date()->mTMU.Minute = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTMU, &pThis->c_date()->mTM, -pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setUTCMonth(AptValue* pThis, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    pThis->c_date()->mTMU.Month = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTMU, &pThis->c_date()->mTM, -pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setUTCSeconds(AptValue* pThis, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
    pThis->c_date()->mTMU.Second = gAptActionInterpreter.stackAt(0)->toInteger();
    pThis->c_date()->setDates(&pThis->c_date()->mTMU, &pThis->c_date()->mTM, -pThis->c_date()->hourDiff);
    return AptInteger::Create(0);
}

AptValue* AptDate::sMethod_setYear(AptValue* pThis, int nParams)
{
    if (nParams < 1)
    {
        return gpUndefinedValue;
    }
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
                APT_NATIVE_METHOD(psMethod_getDate, sMethod_getDate, 669);
            case DateMember_getDay:
                APT_NATIVE_METHOD(psMethod_getDay, sMethod_getDay, 673);
            case DateMember_getFullYear:
                APT_NATIVE_METHOD(psMethod_getFullYear, sMethod_getFullYear, 677);
            case DateMember_getHours:
                APT_NATIVE_METHOD(psMethod_getHours, sMethod_getHours, 681);
            case DateMember_getMilliseconds:
                APT_NATIVE_METHOD(psMethod_getMilliseconds, sMethod_getMilliseconds, 685);
            case DateMember_getMinutes:
                APT_NATIVE_METHOD(psMethod_getMinutes, sMethod_getMinutes, 689);
            case DateMember_getMonth:
                APT_NATIVE_METHOD(psMethod_getMonth, sMethod_getMonth, 693);
            case DateMember_getSeconds:
                APT_NATIVE_METHOD(psMethod_getSeconds, sMethod_getSeconds, 697);
            case DateMember_getTime:
                APT_NATIVE_METHOD(psMethod_getTime, sMethod_getTime, 701);
            case DateMember_getTimezoneOffset:
                APT_NATIVE_METHOD(psMethod_getTimezoneOffset, sMethod_getTimezoneOffset, 705);
            case DateMember_getUTCDate:
                APT_NATIVE_METHOD(psMethod_getUTCDate, sMethod_getUTCDate, 709);
            case DateMember_getUTCDay:
                APT_NATIVE_METHOD(psMethod_getUTCDay, sMethod_getUTCDay, 713);
            case DateMember_getUTCFullYear:
                APT_NATIVE_METHOD(psMethod_getUTCFullYear, sMethod_getUTCFullYear, 717);
            case DateMember_getUTCHours:
                APT_NATIVE_METHOD(psMethod_getUTCHours, sMethod_getUTCHours, 721);
            case DateMember_getUTCMilliseconds:
                APT_NATIVE_METHOD(psMethod_getUTCMilliseconds, sMethod_getUTCMilliseconds, 725);
            case DateMember_getUTCMinutes:
                APT_NATIVE_METHOD(psMethod_getUTCMinutes, sMethod_getUTCMinutes, 729);
            case DateMember_getUTCMonth:
                APT_NATIVE_METHOD(psMethod_getUTCMonth, sMethod_getUTCMonth, 733);
            case DateMember_getUTCSeconds:
                APT_NATIVE_METHOD(psMethod_getUTCSeconds, sMethod_getUTCSeconds, 737);
            case DateMember_getYear:
                APT_NATIVE_METHOD(psMethod_getYear, sMethod_getYear, 741);
            case DateMember_setDate:
                APT_NATIVE_METHOD(psMethod_setDate, sMethod_setDate, 745);
            case DateMember_setFullYear:
                APT_NATIVE_METHOD(psMethod_setFullYear, sMethod_setFullYear, 749);
            case DateMember_setHours:
                APT_NATIVE_METHOD(psMethod_setHours, sMethod_setHours, 753);
            case DateMember_setMilliseconds:
                APT_NATIVE_METHOD(psMethod_setMilliseconds, sMethod_setMilliseconds, 757);
            case DateMember_setMinutes:
                APT_NATIVE_METHOD(psMethod_setMinutes, sMethod_setMinutes, 761);
            case DateMember_setMonth:
                APT_NATIVE_METHOD(psMethod_setMonth, sMethod_setMonth, 765);
            case DateMember_setSeconds:
                APT_NATIVE_METHOD(psMethod_setSeconds, sMethod_setSeconds, 769);
            case DateMember_setTime:
                APT_NATIVE_METHOD(psMethod_setTime, sMethod_setTime, 773);
            case DateMember_setUTCDate:
                APT_NATIVE_METHOD(psMethod_setUTCDate, sMethod_setUTCDate, 777);
            case DateMember_setUTCFullYear:
                APT_NATIVE_METHOD(psMethod_setUTCFullYear, sMethod_setUTCFullYear, 781);
            case DateMember_setUTCHours:
                APT_NATIVE_METHOD(psMethod_setUTCHours, sMethod_setUTCHours, 785);
            case DateMember_setUTCMilliseconds:
                APT_NATIVE_METHOD(psMethod_setUTCMilliseconds, sMethod_setUTCMilliseconds, 789);
            case DateMember_setUTCMinutes:
                APT_NATIVE_METHOD(psMethod_setUTCMinutes, sMethod_setUTCMinutes, 793);
            case DateMember_setUTCMonth:
                APT_NATIVE_METHOD(psMethod_setUTCMonth, sMethod_setUTCMonth, 797);
            case DateMember_setUTCSeconds:
                APT_NATIVE_METHOD(psMethod_setUTCSeconds, sMethod_setUTCSeconds, 801);
            case DateMember_setYear:
                APT_NATIVE_METHOD(psMethod_setYear, sMethod_setYear, 805);
            case DateMember_toString:
                APT_NATIVE_METHOD(psMethod_toString, sMethod_toString, 809);
            case DateMember_UTC:
                APT_NATIVE_METHOD(psMethod_UTC, sMethod_UTC, 813);
        }
    }

    return NULL;
}

void AptDate::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE(psMethod_getDate, 888);
    APT_RELEASE_NATIVE(psMethod_getDay, 889);
    APT_RELEASE_NATIVE(psMethod_getFullYear, 890);
    APT_RELEASE_NATIVE(psMethod_getHours, 891);
    APT_RELEASE_NATIVE(psMethod_getMilliseconds, 892);
    APT_RELEASE_NATIVE(psMethod_getMinutes, 893);
    APT_RELEASE_NATIVE(psMethod_getMonth, 894);
    APT_RELEASE_NATIVE(psMethod_getSeconds, 895);
    APT_RELEASE_NATIVE(psMethod_getTime, 896);
    APT_RELEASE_NATIVE(psMethod_getTimezoneOffset, 897);
    APT_RELEASE_NATIVE(psMethod_getUTCDate, 898);
    APT_RELEASE_NATIVE(psMethod_getUTCDay, 899);
    APT_RELEASE_NATIVE(psMethod_getUTCFullYear, 900);
    APT_RELEASE_NATIVE(psMethod_getUTCHours, 901);
    APT_RELEASE_NATIVE(psMethod_getUTCMilliseconds, 902);
    APT_RELEASE_NATIVE(psMethod_getUTCMinutes, 903);
    APT_RELEASE_NATIVE(psMethod_getUTCMonth, 904);
    APT_RELEASE_NATIVE(psMethod_getUTCSeconds, 905);
    APT_RELEASE_NATIVE(psMethod_getYear, 906);
    APT_RELEASE_NATIVE(psMethod_setDate, 907);
    APT_RELEASE_NATIVE(psMethod_setFullYear, 908);
    APT_RELEASE_NATIVE(psMethod_setHours, 909);
    APT_RELEASE_NATIVE(psMethod_setMilliseconds, 910);
    APT_RELEASE_NATIVE(psMethod_setMinutes, 911);
    APT_RELEASE_NATIVE(psMethod_setMonth, 912);
    APT_RELEASE_NATIVE(psMethod_setSeconds, 913);
    APT_RELEASE_NATIVE(psMethod_setTime, 914);
    APT_RELEASE_NATIVE(psMethod_setUTCDate, 915);
    APT_RELEASE_NATIVE(psMethod_setUTCFullYear, 916);
    APT_RELEASE_NATIVE(psMethod_setUTCHours, 917);
    APT_RELEASE_NATIVE(psMethod_setUTCMilliseconds, 918);
    APT_RELEASE_NATIVE(psMethod_setUTCMinutes, 919);
    APT_RELEASE_NATIVE(psMethod_setUTCMonth, 920);
    APT_RELEASE_NATIVE(psMethod_setUTCSeconds, 921);
    APT_RELEASE_NATIVE(psMethod_setYear, 922);
    APT_RELEASE_NATIVE(psMethod_toString, 923);
    APT_RELEASE_NATIVE(psMethod_UTC, 924);
}
