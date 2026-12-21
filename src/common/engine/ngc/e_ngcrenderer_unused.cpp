#include "common/engine/ngc/e_ngcrenderer.h"

void ENgcRenderer::TriFan(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::TriList(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::LineStrip(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::PointList(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::SpriteList(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::SendGSDisplayList(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::CallbackParam(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::Callback(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::GEList(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::RecalcMatrices(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::SetMipMap(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::Vertex(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
    m_pc += 3;
}

void ENgcRenderer::PointListPacked(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
    m_pc += 3;
}

void ENgcRenderer::NoOp(EDLEntry*) {}

void ENgcRenderer::VerifyMpg(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::ParticleList(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::ParticleListRot(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::LineStreakList(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
    m_pc += 4;
}

void ENgcRenderer::SetAlpha(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::CopyScreenToTexture(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}
