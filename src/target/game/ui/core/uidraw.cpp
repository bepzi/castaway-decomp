#include "target/game/ui/core/uidraw.h"
#include "target/game/ui/targets/k2ytarget.h"
#include "common/base/core/e_array.h"
#include "common/base/core/e_rect.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/resource/e_rflash.h"
#include <EASTL/string.h>
#include <stdlib.h>
#include <string.h>

static const int kTagLength = 3;
static const int kMaxLines = 32;

struct TextLine
{
    const char* pStart;
    const char* pEnd;
    float x;
    float y;
};

UIDrawTable* UIDrawTable::s_pInstance = NULL;
static const char* s_szTagX = "<x>";
static const char* s_szTagY = "<y>";
static const char* s_szTagW = "<w>";
static const char* s_szTagH = "<h>";

UIDrawTable::UIDrawTable() : m_head(NULL), m_tail(NULL), m_freelist(NULL)
{
    DrawTableRecord* prev = NULL;
    for (int i = 0; i < kNumRecords; i++)
    {
        DrawTableRecord* pRecord = new DrawTableRecord;
        if (!m_freelist)
        {
            m_freelist = pRecord;
        }
        else
        {
            prev->next = pRecord;
            pRecord->prev = prev;
        }
        prev = pRecord;
    }
}

UIDrawTable::~UIDrawTable()
{
    UIDrawTable::DrawTableRecord* record = m_freelist;
    if (m_head)
    {
        m_tail->next = m_freelist;
        m_freelist->prev = m_tail;
        record = m_head;
    }

    do
    {
        UIDrawTable::DrawTableRecord* next = record->next;
        delete record;
        record = next;
    } while (record);
}

void UIDrawTable::AddRecord(UIDrawTable::DrawTablePriority priority, CBFunctor1<ERC*>& ftor, const char* name)
{
    DrawTableRecord* newRecord = m_freelist;
    m_freelist = newRecord->next;
    if (m_freelist)
    {
        m_freelist->prev = NULL;
    }

    newRecord->entry.priority = priority;
    newRecord->entry.ftor = &ftor;
    newRecord->entry.name = name;

    if (!m_head)
    {
        m_head = newRecord;
        newRecord->prev = NULL;
        m_tail = newRecord;
        newRecord->next = NULL;
        return;
    }

    DrawTableRecord* record = m_head;
    bool done = false;
    do
    {
        if (record->entry.priority < priority)
        {
            newRecord->prev = record->prev;
            if (record->prev)
            {
                record->prev->next = newRecord;
            }
            else
            {
                m_head = newRecord;
                newRecord->prev = NULL;
            }
            newRecord->next = record;
            record->prev = newRecord;
            done = true;
        }
        else if (!record->next)
        {
            record->next = newRecord;
            newRecord->prev = record;
            m_tail = newRecord;
            newRecord->next = NULL;
            done = true;
        }

        record = record->next;
    } while (!done && record);
}

void UIDrawTable::RemoveRecord(UIDrawTable::DrawTableRecord* record)
{
    if (record->prev)
    {
        record->prev->next = record->next;
    }
    if (record->next)
    {
        record->next->prev = record->prev;
    }
    if (m_head == record)
    {
        m_head = record->next;
    }
    if (m_tail == record)
    {
        m_tail = record->prev;
    }
    record->next = record->prev = NULL;

    if (!m_freelist)
    {
        m_freelist = record;
    }
    else
    {
        record->next = m_freelist;
        m_freelist->prev = record;
        m_freelist = record;
    }

    m_freelist->entry.priority = eDefaultPriority;
    m_freelist->entry.ftor = NULL;
    m_freelist->entry.name = NULL;
}

bool UIDrawTable::InstallEntry(UIDrawTable::DrawTablePriority priority, CBFunctor1<ERC*>& ftor, const char* name)
{
    if (m_freelist)
    {
        for (DrawTableRecord* record = m_head; record; record = record->next)
        {
            if (record->entry.ftor == &ftor)
            {
                return false;
            }
        }

        AddRecord(priority, ftor, name);
        return true;
    }
    return false;
}

bool UIDrawTable::UnInstallEntry(CBFunctor1<ERC*>& ftor)
{
    DrawTableRecord* record = m_head;
    while (record)
    {
        DrawTableRecord* next = record->next;
        if (record->entry.ftor == &ftor)
        {
            RemoveRecord(record);
            return true;
        }
        record = next;
    }
    return false;
}

void UIDrawTable::ExecuteDrawsPreFlash(ERC* prc)
{
    DrawTableRecord* record = m_head;
    while (record)
    {
        DrawTableRecord* next = record->next;
        if (record->entry.priority > eFlashPriority_Reserved)
        {
            (*record->entry.ftor)(prc);
        }
        record = next;
    }
}

void UIDrawTable::ExecuteDrawsPostFlash(ERC* prc)
{
    DrawTableRecord* record = m_head;
    while (record)
    {
        DrawTableRecord* next = record->next;
        if (record->entry.priority <= eFlashPriority_Reserved)
        {
            (*record->entry.ftor)(prc);
        }
        record = next;
    }
}

int GetTagValue(const char* szText, const char* szTag)
{
    const char* pTag = strstr(szText, szTag);
    if (pTag != NULL)
    {
        return atoi(pTag + kTagLength);
    }
    return 0;
}

bool IsDigit(char c) { return c >= '0' && c <= '9'; }

bool IsSpace(char c) { return c == ' '; }

template <class T>
const char* ParseTextBox(const char* szText, TRect<T>& box)
{
    T x = (T)GetTagValue(szText, s_szTagX);
    T y = (T)GetTagValue(szText, s_szTagY);
    T w = (T)GetTagValue(szText, s_szTagW);
    T h = (T)GetTagValue(szText, s_szTagH);
    box.Set(x, y, x + w, y + h);

    while (*szText == '<')
    {
        szText += kTagLength;
        while (IsDigit(*szText))
        {
            szText++;
        }
    }
    while (IsSpace(*szText))
    {
        szText++;
    }
    return szText;
}

void DrawTextBox(ERC* prc, ERFont* pFont, const char* szText, TArray<TextLine, TArrayDefaultAllocator>& lines)
{
    EVec4 vTextColor(1.0f, 1.0f, 1.0f, 1.0f);
    EVec4 vShadowColor(0.0f, 0.0f, 0.0f, 1.0f);
    EVec2 vShadowOffset(1.0f, 1.0f);

    TRect<float> box(0.0f, 0.0f, 0.0f, 0.0f);
    const char* pText = ParseTextBox(szText, box);
    const char* p = pText;
    const char* pLineEnds[kMaxLines];
    int numLines = 0;

    EWindow* pWin = EWindow::GetCurrent3DWindow();
    eastl::string line;
    while (*p && numLines < kMaxLines)
    {
        const char* pWord = p;
        while (*p && !IsSpace(*p))
        {
            p++;
        }
        while (IsSpace(*p))
        {
            p++;
        }

        eastl::string test(line);
        test.append(pWord, p);
        if (!line.empty() && pFont->GetStringSize(test.c_str(), pWin, false).x > box.Width())
        {
            pLineEnds[numLines++] = pWord;
            line.assign(pWord, p);
        }
        else
        {
            line.swap(test);
        }
    }
    if (numLines < kMaxLines)
    {
        pLineEnds[numLines++] = p;
    }

    float fLineSpacing = pFont->GetLineSpacing(pWin, false);
    int maxLines = (int)(box.Height() / fLineSpacing);
    if (numLines > maxLines)
    {
        numLines = maxLines;
    }
    lines.SetSize(numLines, 0);

    EVec2 vPos(box.left, box.top);
    for (int i = 0; i < numLines; i++)
    {
        line.assign(pText, pLineEnds[i]);
        pFont->SetColor(vShadowColor);
        pFont->Draw(prc, line.c_str(), vPos + vShadowOffset, E_FAX_LEFT, E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR,
                    NULL, false);
        pFont->SetColor(vTextColor);
        pFont->Draw(prc, line.c_str(), vPos, E_FAX_LEFT, E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, false);
        lines[i].pStart = pText;
        lines[i].pEnd = pLineEnds[i];
        lines[i].x = vPos.x;
        lines[i].y = vPos.y;
        pText = pLineEnds[i];
        vPos.y += fLineSpacing;
    }
}
