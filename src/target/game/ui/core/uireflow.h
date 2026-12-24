#ifndef TARGET_GAME_UI_CORE_UIREFLOW_H
#define TARGET_GAME_UI_CORE_UIREFLOW_H

class UIReflow
{
public:
    UIReflow();
    ~UIReflow();
    void SetFocus(const char* pWID);
    void ResetZ(const char* pWID, int z);
    void ResetAlpha(const char* pWID, unsigned int alpha);
    void ResetStringVar(const char* pWID, const char* strVar);
    void ResetColorOverride(const char* pWID, unsigned int color);
    void Reflow_TextAlign(const char* align);
    void ResetSize(const char* pWID, int h, int w);
    void ResetPosition(const char* pWID, int x, int y);
    void ResetVisibility(const char* pWID, bool bOn);
    void ResetFontSizeOverride(const char* pWID, unsigned int fontSizeOverride);
    void ResetSwfAnimation(const char* pWID, const char* animation);
    void ResetSwfFileName(const char* pWID, const char* swfFileName);
    void AddToBlock(const char* pItem);
    void ReallocateBlock();
    void OpenTweenBlock(const char* id, unsigned int duration, unsigned int method, const char* setVariableCallback);
    void SubmitTweenBlock();
    void Tween_X(int x);
    void Tween_Y(int y);
    void Tween_Z(int z);
    void Tween_H(unsigned int h);
    void Tween_W(unsigned int w);
    void Tween_XScale(int scale);
    void Tween_YScale(int scale);
    void Tween_Rotation(float degrees);
    void Tween_Alpha(unsigned int alpha);
    void Tween_ColorOverride(unsigned int color);
    void Tween_ColorOnlyOverride(unsigned int color);
    void Tween_FontSizeOverride(unsigned int size);
    void OpenReflowBlock();
    void SubmitReflowBlock();
    void Reflow_Id(const char* id);
    void Reflow_X(int x);
    void Reflow_Y(int y);
    void Reflow_Z(int z);
    void Reflow_H(unsigned int h);
    void Reflow_W(unsigned int w);
    void Reflow_XScale(int scale);
    void Reflow_YScale(int scale);
    void Reflow_Rotation(float degrees);
    void Reflow_Visibility(bool on);
    void Reflow_Alpha(unsigned int alpha);
    void Reflow_Action(const char* strVar);
    void Reflow_ColorOverride(unsigned int color);
    void Reflow_ColorOnlyOverride(unsigned int color);
    void Reflow_FontSizeOverride(unsigned int size);
    void Reflow_SwfAnimation(const char* animation);
    void Debug_PrintBlock(char* pBlock);

private:
    char* m_pReflowBlock;
    char* m_pReflow;
    int m_reflowBlockSizeMultiplier;
    unsigned int m_sizeReflowBlockAllocation;
    unsigned int m_reflowSizeAccumulator;
    bool m_recordWidgetXML;
};

#endif
