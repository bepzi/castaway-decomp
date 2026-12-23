#ifndef COMMON_ENGINE_PS2_E_PS2RENDERLOG_H
#define COMMON_ENGINE_PS2_E_PS2RENDERLOG_H

class EPs2RenderLog
{
public:
    EPs2RenderLog();

private:
    int m_unknown0;
    int m_unknown4;
    int m_unknown8;
    int m_unknown12;
    int m_unknown16;
    int m_unknown20;
    int m_unknown24;
    int m_unknown28[3];
};

extern EPs2RenderLog _ps2RenderLog;

#endif
