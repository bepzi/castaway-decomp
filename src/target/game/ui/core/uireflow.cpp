#include "common/base/e_standard_heap.h"
#include "target/game/ui/core/uireflow.h"
#include "target/game/aptviewer.h"
#include "target/game/aptauxpceorgl.h"
#include "common/base/stdio/ea_printf.h"
#include <string.h>

static const int kReflowBlockSize = 4096;
static const int kMaxDebugLineLength = 95;
static const unsigned int kAlphaMask = 0xFF;
static const int kAlphaBits = 8;

UIReflow::UIReflow()
{
    m_pReflowBlock = NULL;
    m_pReflow = NULL;
    m_reflowBlockSizeMultiplier = 0;
    m_sizeReflowBlockAllocation = 0;
    m_reflowSizeAccumulator = 0;
    m_recordWidgetXML = false;
}

UIReflow::~UIReflow()
{
    if (m_pReflowBlock)
    {
        MainHeap()->Free(m_pReflowBlock);
        m_pReflowBlock = NULL;
    }
}

void UIReflow::SetFocus(const char* pWID)
{
    if (m_pReflow)
    {
        return;
    }

    char pChar[128];
    strcpy(pChar, pWID);
    _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "SetFocus", pChar);
}

void UIReflow::ResetSize(const char* pWID, int h, int w)
{
    if (m_pReflow)
    {
        return;
    }

    char pChar[512];
    char pTemp[128];
    strcpy(pChar, "<re>");
    strcat(pChar, "<id>");
    strcat(pChar, pWID);
    strcat(pChar, "</id>");

    strcat(pChar, "<h>");
    Sprintf(pTemp, "%d", h);
    strcat(pChar, pTemp);
    strcat(pChar, "</h>");

    strcat(pChar, "<w>");
    Sprintf(pTemp, "%d", w);
    strcat(pChar, pTemp);
    strcat(pChar, "</w>");

    strcat(pChar, "</re>");
    _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "Reflow", pChar);
}

void UIReflow::ResetPosition(const char* pWID, int x, int y)
{
    if (m_pReflow)
    {
        return;
    }

    char pChar[512];
    char pTemp[128];
    strcpy(pChar, "<re>");
    strcat(pChar, "<id>");
    strcat(pChar, pWID);
    strcat(pChar, "</id>");

    strcat(pChar, "<x>");
    Sprintf(pTemp, "%d", x);
    strcat(pChar, pTemp);
    strcat(pChar, "</x>");

    strcat(pChar, "<y>");
    Sprintf(pTemp, "%d", y);
    strcat(pChar, pTemp);
    strcat(pChar, "</y>");

    strcat(pChar, "</re>");
    _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "Reflow", pChar);
}

void UIReflow::ResetZ(const char* pWID, int z)
{
    if (m_pReflow)
    {
        return;
    }

    char pChar[512];
    char pTemp[128];
    strcpy(pChar, "<re>");
    strcat(pChar, "<id>");
    strcat(pChar, pWID);
    strcat(pChar, "</id>");

    strcat(pChar, "<z>");
    Sprintf(pTemp, "%d", z);
    strcat(pChar, pTemp);
    strcat(pChar, "</z>");

    strcat(pChar, "</re>");
    _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "Reflow", pChar);
}

void UIReflow::ResetVisibility(const char* pWID, bool bOn)
{
    if (m_pReflow)
    {
        return;
    }

    char pChar[512];
    char pTemp[128];
    strcpy(pChar, "<re>");
    strcat(pChar, "<id>");
    strcat(pChar, pWID);
    strcat(pChar, "</id>");

    strcat(pChar, "<v>");
    Sprintf(pTemp, "%d", bOn);
    strcat(pChar, pTemp);
    strcat(pChar, "</v>");

    strcat(pChar, "</re>");
    _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "Reflow", pChar);
}

void UIReflow::ResetAlpha(const char* pWID, unsigned int alpha)
{
    if (m_pReflow)
    {
        return;
    }

    char pChar[512];
    char pTemp[128];
    strcpy(pChar, "<re>");
    strcat(pChar, "<id>");
    strcat(pChar, pWID);
    strcat(pChar, "</id>");

    strcat(pChar, "<a>");
    Sprintf(pTemp, "%d", alpha * 100 / 255);
    strcat(pChar, pTemp);
    strcat(pChar, "</a>");

    strcat(pChar, "</re>");
    _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "Reflow", pChar);
}

void UIReflow::ResetStringVar(const char* pWID, const char* strVar)
{
    if (m_pReflow)
    {
        return;
    }

    char pChar[512];
    strcpy(pChar, "<re>");
    strcat(pChar, "<id>");
    strcat(pChar, pWID);
    strcat(pChar, "</id>");

    strcat(pChar, "<stv>");
    strcat(pChar, strVar);
    strcat(pChar, "</stv>");

    strcat(pChar, "</re>");
    _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "Reflow", pChar);
}

void UIReflow::ResetColorOverride(const char* pWID, unsigned int color)
{
    if (m_pReflow)
    {
        return;
    }

    char pChar[512];
    char pTemp[128];
    strcpy(pChar, "<re>");
    strcat(pChar, "<id>");
    strcat(pChar, pWID);
    strcat(pChar, "</id>");

    unsigned int rgb = color >> kAlphaBits;
    unsigned int alpha = color & kAlphaMask;
    strcat(pChar, "<co>");
    strcat(pChar, "0x");
    Sprintf(pTemp, "%6.6x", rgb);
    strcat(pChar, pTemp);
    strcat(pChar, "</co>");

    strcat(pChar, "<a>");
    Sprintf(pTemp, "%d", alpha * 100 / 255);
    strcat(pChar, pTemp);
    strcat(pChar, "</a>");

    strcat(pChar, "</re>");
    _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "Reflow", pChar);
}

void UIReflow::ResetFontSizeOverride(const char* pWID, unsigned int fontSizeOverride)
{
    if (m_pReflow)
    {
        return;
    }

    char pChar[512];
    char pTemp[128];
    strcpy(pChar, "<re>");
    strcat(pChar, "<id>");
    strcat(pChar, pWID);
    strcat(pChar, "</id>");

    strcat(pChar, "<fo>");
    Sprintf(pTemp, "%d", fontSizeOverride);
    strcat(pChar, pTemp);
    strcat(pChar, "</fo>");

    strcat(pChar, "</re>");
    _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "Reflow", pChar);
}

void UIReflow::ResetSwfAnimation(const char* pWID, const char* animation)
{
    if (m_pReflow)
    {
        return;
    }

    char pChar[512];
    strcpy(pChar, "<re>");
    strcat(pChar, "<id>");
    strcat(pChar, pWID);
    strcat(pChar, "</id>");

    strcat(pChar, "<sa>");
    strcat(pChar, animation);
    strcat(pChar, "</sa>");

    strcat(pChar, "</re>");
    _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "Reflow", pChar);
}

void UIReflow::ResetSwfFileName(const char* pWID, const char* swfFileName)
{
    if (m_pReflow)
    {
        return;
    }

    char pChar[512];
    strcpy(pChar, "<re>");
    strcat(pChar, "<id>");
    strcat(pChar, pWID);
    strcat(pChar, "</id>");

    strcat(pChar, "<sf>");
    strcat(pChar, swfFileName);
    strcat(pChar, "</sf>");

    strcat(pChar, "</re>");
    _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "Reflow", pChar);
}

void UIReflow::AddToBlock(const char* pItem)
{
    if (m_pReflowBlock && m_pReflow)
    {
        int len = strlen(pItem);
        m_reflowSizeAccumulator += len;
        if (m_reflowSizeAccumulator >= m_sizeReflowBlockAllocation)
        {
            ReallocateBlock();
        }

        strcpy(m_pReflow, pItem);
        m_pReflow += len;
    }
}

void UIReflow::ReallocateBlock()
{
    if (!m_pReflowBlock)
    {
        return;
    }

    m_reflowBlockSizeMultiplier++;
    m_sizeReflowBlockAllocation = m_reflowBlockSizeMultiplier * kReflowBlockSize;

    char* pTemp = (char*)MainHeap()->MallocWrapper(m_sizeReflowBlockAllocation, 0);
    strcpy(pTemp, m_pReflowBlock);
    MainHeap()->Free(m_pReflowBlock);
    m_pReflowBlock = pTemp;

    int len = strlen(pTemp);
    m_pReflow = m_pReflowBlock + len;
}

void UIReflow::OpenTweenBlock(const char* id,
                              unsigned int duration,
                              unsigned int method,
                              const char* setVariableCallback)
{
    if (m_pReflowBlock)
    {
        return;
    }

    m_reflowBlockSizeMultiplier = 1;
    m_sizeReflowBlockAllocation = kReflowBlockSize;
    m_pReflowBlock = (char*)MainHeap()->MallocWrapper(m_sizeReflowBlockAllocation, 0);
    m_pReflow = m_pReflowBlock;
    m_reflowSizeAccumulator = 0;
    if (!m_pReflowBlock)
    {
        return;
    }

    char pChar[128];
    AddToBlock("<tw>");
    AddToBlock("<id>");
    AddToBlock(id);
    AddToBlock("</id>");

    AddToBlock("<d>");
    Sprintf(pChar, "%d", duration);
    AddToBlock(pChar);
    AddToBlock("</d>");

    AddToBlock("<m>");
    Sprintf(pChar, "%d", method);
    AddToBlock(pChar);
    AddToBlock("</m>");

    AddToBlock("<cb>");
    AddToBlock(setVariableCallback);
    AddToBlock("</cb>");
}

void UIReflow::SubmitTweenBlock()
{
    if (!m_pReflowBlock)
    {
        return;
    }

    AddToBlock("</tw>");
    _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "Tween", m_pReflowBlock);
    MainHeap()->Free(m_pReflowBlock);
    m_pReflowBlock = NULL;
    m_pReflow = NULL;
}

void UIReflow::Tween_X(int x)
{
    char pChar[128];
    AddToBlock("<x>");
    Sprintf(pChar, "%d", x);
    AddToBlock(pChar);
    AddToBlock("</x>");
}

void UIReflow::Tween_Y(int y)
{
    char pChar[128];
    AddToBlock("<y>");
    Sprintf(pChar, "%d", y);
    AddToBlock(pChar);
    AddToBlock("</y>");
}

void UIReflow::Tween_Z(int z)
{
    char pChar[128];
    AddToBlock("<z>");
    Sprintf(pChar, "%d", z);
    AddToBlock(pChar);
    AddToBlock("</z>");
}

void UIReflow::Tween_H(unsigned int h)
{
    char pChar[128];
    AddToBlock("<h>");
    Sprintf(pChar, "%d", h);
    AddToBlock(pChar);
    AddToBlock("</h>");
}

void UIReflow::Tween_W(unsigned int w)
{
    char pChar[128];
    AddToBlock("<w>");
    Sprintf(pChar, "%d", w);
    AddToBlock(pChar);
    AddToBlock("</w>");
}

void UIReflow::Tween_XScale(int scale)
{
    char pChar[128];
    AddToBlock("<xs>");
    Sprintf(pChar, "%d", scale);
    AddToBlock(pChar);
    AddToBlock("</xs>");
}

void UIReflow::Tween_YScale(int scale)
{
    char pChar[128];
    AddToBlock("<ys>");
    Sprintf(pChar, "%d", scale);
    AddToBlock(pChar);
    AddToBlock("</ys>");
}

void UIReflow::Tween_Rotation(float degrees)
{
    char pChar[128];
    AddToBlock("<r>");
    Sprintf(pChar, "%0.1f", degrees);
    AddToBlock(pChar);
    AddToBlock("</r>");
}

void UIReflow::Tween_Alpha(unsigned int alpha)
{
    char pChar[128];
    AddToBlock("<a>");
    Sprintf(pChar, "%d", alpha * 100 / 255);
    AddToBlock(pChar);
    AddToBlock("</a>");
}

void UIReflow::Tween_ColorOverride(unsigned int color)
{
    char pChar[128];
    unsigned int rgb = color >> kAlphaBits;
    unsigned int alpha = color & kAlphaMask;
    AddToBlock("<co>");
    AddToBlock("0x");
    Sprintf(pChar, "%6.6x", rgb);
    AddToBlock(pChar);
    AddToBlock("</co>");
    Tween_Alpha(alpha);
}

void UIReflow::Tween_ColorOnlyOverride(unsigned int color)
{
    char pChar[128];
    AddToBlock("<co>");
    AddToBlock("0x");
    Sprintf(pChar, "%6.6x", color);
    AddToBlock(pChar);
    AddToBlock("</co>");
}

void UIReflow::Tween_FontSizeOverride(unsigned int size)
{
    char pChar[128];
    AddToBlock("<fo>");
    Sprintf(pChar, "%d", size);
    AddToBlock(pChar);
    AddToBlock("</fo>");
}

void UIReflow::OpenReflowBlock()
{
    if (m_pReflowBlock)
    {
        return;
    }

    m_reflowBlockSizeMultiplier = 1;
    m_sizeReflowBlockAllocation = kReflowBlockSize;
    m_pReflowBlock = (char*)MainHeap()->MallocWrapper(m_sizeReflowBlockAllocation, 0);
    m_pReflow = m_pReflowBlock;
    m_reflowSizeAccumulator = 0;
    if (m_pReflowBlock)
    {
        AddToBlock("<re>");
    }
}

void UIReflow::SubmitReflowBlock()
{
    if (!m_pReflowBlock)
    {
        return;
    }

    AddToBlock("</re>");
    _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "Reflow", m_pReflowBlock);
    if (m_recordWidgetXML)
    {
        Debug_PrintBlock(m_pReflowBlock);
    }

    MainHeap()->Free(m_pReflowBlock);
    m_pReflowBlock = NULL;
    m_pReflow = NULL;
}

void UIReflow::Reflow_Id(const char* id)
{
    AddToBlock("<id>");
    AddToBlock(id);
    AddToBlock("</id>");
}

void UIReflow::Reflow_X(int x) { Tween_X(x); }

void UIReflow::Reflow_Y(int y) { Tween_Y(y); }

void UIReflow::Reflow_Z(int z) { Tween_Z(z); }

void UIReflow::Reflow_H(unsigned int h) { Tween_H(h); }

void UIReflow::Reflow_W(unsigned int w) { Tween_W(w); }

void UIReflow::Reflow_XScale(int scale) { Tween_XScale(scale); }

void UIReflow::Reflow_YScale(int scale) { Tween_YScale(scale); }

void UIReflow::Reflow_Rotation(float degrees) { Tween_Rotation(degrees); }

void UIReflow::Reflow_Visibility(bool on)
{
    char pChar[128];
    AddToBlock("<v>");
    Sprintf(pChar, "%d", on ? 1 : 0);
    AddToBlock(pChar);
    AddToBlock("</v>");
}

void UIReflow::Reflow_Alpha(unsigned int alpha) { Tween_Alpha(alpha); }

void UIReflow::Reflow_Action(const char* strVar)
{
    AddToBlock("<ga>");
    AddToBlock(strVar);
    AddToBlock("</ga>");
}

void UIReflow::Reflow_ColorOverride(unsigned int color) { Tween_ColorOverride(color); }

void UIReflow::Reflow_ColorOnlyOverride(unsigned int color) { Tween_ColorOnlyOverride(color); }

void UIReflow::Reflow_FontSizeOverride(unsigned int size) { Tween_FontSizeOverride(size); }

void UIReflow::Reflow_SwfAnimation(const char* animation)
{
    AddToBlock("<sa>");
    AddToBlock(animation);
    AddToBlock("</sa>");
}

void UIReflow::Reflow_TextAlign(const char* align)
{
    AddToBlock("<ta>");
    AddToBlock(align);
    AddToBlock("</ta>");
}

void UIReflow::Debug_PrintBlock(char* pBlock)
{
    if (!pBlock)
    {
        return;
    }

    char* pReflowBlock = pBlock;
    int outLen = strlen(pReflowBlock);
    while (outLen > 0)
    {
        unsigned short lineSize = kMaxDebugLineLength;
        if ((unsigned short)strlen(pReflowBlock) < kMaxDebugLineLength)
        {
            lineSize = strlen(pReflowBlock);
        }

        char lineString[kMaxDebugLineLength + 1];
        memset(lineString, 0, lineSize + 1);
        strncpy(lineString, pReflowBlock, lineSize);

        for (unsigned short i = 0; i < (unsigned short)strlen(lineString); i++)
        {
            if (lineString[i] == '<')
            {
                lineString[i] = '{';
            }
            else if (lineString[i] == '>')
            {
                lineString[i] = '}';
            }
        }

        pReflowBlock += lineSize;
        outLen -= lineSize;
    }
}
