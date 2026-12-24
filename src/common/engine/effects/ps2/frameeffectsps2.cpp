#include "common/engine/effects/ps2/frameeffectsps2.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/ps2/e_ps2graphics.h"

namespace
{
    ETexture* GetPrevFrameTexture() { return _ps2Gfx.GetFrameBufferTexture(E_PS2_DISPLAY_BUFFER); }

    void DrawMotionBlur(ERC* prc, const MotionBlurSettings& settings)
    {
        E3DWindow window;
        window.SetRenderSurface(NULL, E_PS2_DRAW_BUFFER);
        window.Select(prc);

        prc->ZTest(false, E_ZTEST_ALWAYS, 0, 0);
        prc->AlphaTest(false, E_ALPHATEST_GEQUAL, 0.5f, 0);
        prc->EnableRasterModes(E_RASTER_ALPHABLEND, 0);
        prc->SetCombineMode(E_COMBINE_MODULATE, 0);
        prc->SetBlendMode(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_FIX, E_BLEND_DST, settings.m_previousFrameBlendAmount,
                          0);
        prc->Texture(GetPrevFrameTexture(), 0);

        EVec2 textureUpperLeft = _ps2Gfx.GetFrameBufferTextureCoordinate(EVec2(0.0f, 0.0f));
        EVec2 textureLowerRight = _ps2Gfx.GetFrameBufferTextureCoordinate(EVec2(1.0f, 1.0f));
        EVec2 offset(settings.m_colorOffset, 0.0f);
        prc->Rect(EVec2(0.0f, 0.0f) - offset, EVec2(1.0f, 1.0f) - offset, textureUpperLeft, textureLowerRight,
                  EVec4(1.0f, 0.0f, 0.0f, 1.0f), 0.0f);
        prc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), textureUpperLeft, textureLowerRight,
                  EVec4(0.0f, 1.0f, 0.0f, 1.0f), 0.0f);
        prc->Rect(EVec2(0.0f, 0.0f) + offset, EVec2(1.0f, 1.0f) + offset, textureUpperLeft, textureLowerRight,
                  EVec4(0.0f, 0.0f, 1.0f, 1.0f), 0.0f);
    }

    void DrawBloom(ERC* prc, const BloomSettings& settings)
    {
        E3DWindow window;
        window.SetRenderSurface(NULL, E_PS2_DRAW_BUFFER);
        window.Select(prc);

        prc->ZTest(false, E_ZTEST_ALWAYS, 0, 0);
        prc->AlphaTest(false, E_ALPHATEST_GEQUAL, 0.5f, 0);
        prc->EnableRasterModes(E_RASTER_ALPHABLEND, 0);
        prc->SetCombineMode(E_COMBINE_MODULATE, 0);
        prc->Texture(_ps2Gfx.GetFrameBufferTexture(E_PS2_DRAW_BUFFER), 0);

        EVec2 upperLeft(0.0f, 0.0f);
        EVec2 lowerRight(1.0f, 1.0f);
        for (int i = 0; i < BloomSettings::kNumBloomFrames; i++)
        {
            float blend = settings.m_bloomAmp * settings.m_bloomFrameBlends[i][0];
            prc->SetBlendMode(E_BLEND_SRC, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_DST, blend, 0);
            prc->Rect(upperLeft, lowerRight, upperLeft, lowerRight, EVec4(settings.m_frameAmp), 0.0f);
        }
    }

    void DrawDepthOfField(ERC* prc, const DepthOfFieldSettings& settings)
    {
        E3DWindow window;
        window.SetRenderSurface(NULL, E_PS2_DRAW_BUFFER);
        window.Select(prc);

        prc->ZTest(true, E_ZTEST_GEQUAL, 0, 0);
        prc->AlphaTest(false, E_ALPHATEST_GEQUAL, 0.5f, 0);
        prc->EnableRasterModes(E_RASTER_ALPHABLEND, 0);
        prc->SetCombineMode(E_COMBINE_MODULATE, 0);
        prc->SetBlendMode(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_FIX, E_BLEND_DST, settings.m_blurFactor, 0);
        prc->Texture(GetPrevFrameTexture(), 0);

        EVec2 textureUpperLeft = _ps2Gfx.GetFrameBufferTextureCoordinate(EVec2(0.0f, 0.0f));
        EVec2 textureLowerRight = _ps2Gfx.GetFrameBufferTextureCoordinate(EVec2(1.0f, 1.0f));
        prc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), textureUpperLeft, textureLowerRight,
                  EVec4(settings.m_tint, 1.0f), 0.0f);
    }
} // namespace

void MotionBlurPS2::Draw(ERC*) {}

void BloomPS2::Draw(ERC*) {}

void DepthOfFieldPS2::Draw(ERC*) {}

void DrawPrevFrameBufferToScreen()
{
    ERC* prc = _pGfx->Open(RC_IMMEDIATE);
    prc->ZTest(false, E_ZTEST_ALWAYS, 0, 0);
    prc->AlphaTest(false, E_ALPHATEST_GEQUAL, 0.5f, 0);
    prc->EnableRasterModes(0, 0);
    prc->SetBlendMode(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST, 0.0f, 0);
    prc->Texture(GetPrevFrameTexture(), 0);

    EVec2 upperLeft(0.0f, 0.0f);
    EVec2 lowerRight(1.0f, 1.0f);
    prc->Rect(upperLeft, lowerRight, upperLeft, lowerRight, EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
    _pGfx->Close(prc);
}
