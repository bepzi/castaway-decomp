#include <EASTL/vector.h>
#include "common/base/core/e_string.h"
#include "common/engine/effects/frameeffects.h"
#include "common/engine/resource/e_rquickdata.h"
#include "common/base/core/e_array.h"
#include "common/base/core/e_vec3.h"
#include "common/engine/graphics/e_shaderdef.h"
#include "common/engine/resource/e_ranim.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"
#include "common/engine/effects/frameeffectsmanager.h"
#include "common/engine/resource/frameeffectsbloomdataelement.h"
#include "common/engine/resource/frameeffectsmotionblurdataelement.h"
#include "common/engine/resource/frameeffectsdepthoffielddataelement.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/simulator/core/motive_enums.h"

namespace
{
    static const char* kFrameEffectDisableStr = "disable";
    static const char* kNoteValueSeparator = ":";
} // namespace

#include "target/game/cas/ezodiac.h"
#include "target/game/simulator/core/motivecurvemap.h"
#include "target/game/animeventhandlersupport.h"

namespace
{
    void OverrideMotionBlurSettingsFromTokens(FrameEffectsMotionBlurDataElement* pBlur,
                                              const EString* tokens,
                                              int numTokens)
    {
        for (int i = 0; i < numTokens - 1; i += 2)
        {
            if (tokens[i].CompareNoCase("colorOffset") == 0)
            {
                pBlur->colorOffset = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("previousFrameBlendAmount") == 0)
            {
                pBlur->previousFrameBlendAmount = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("downSampleLevel") == 0)
            {
                pBlur->downSampleLevel = AtoI(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("fadeInTime") == 0)
            {
                pBlur->fadeInTime = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("fadeOutTime") == 0)
            {
                pBlur->fadeOutTime = AtoF(tokens[i + 1]);
            }
        }
    }
} // namespace

namespace
{
    void OverrideBloomSettingsFromTokens(FrameEffectsBloomDataElement* pBloom, const EString* tokens, int numTokens)
    {
        for (int i = 0; i < numTokens - 1; i += 2)
        {
            if (tokens[i].CompareNoCase("frameAmp") == 0)
            {
                pBloom->frameAmp = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("bloomThreshold") == 0)
            {
                pBloom->bloomThreshold = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("bloomAmp") == 0)
            {
                pBloom->bloomAmp = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("bloomFrameBlends00") == 0)
            {
                pBloom->bloomFrameBlends00 = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("bloomFrameBlends01") == 0)
            {
                pBloom->bloomFrameBlends01 = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("bloomFrameBlends10") == 0)
            {
                pBloom->bloomFrameBlends10 = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("bloomFrameBlends11") == 0)
            {
                pBloom->bloomFrameBlends11 = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("bloomFrameBlends20") == 0)
            {
                pBloom->bloomFrameBlends20 = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("bloomFrameBlends21") == 0)
            {
                pBloom->bloomFrameBlends21 = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("bloomFrameBlends30") == 0)
            {
                pBloom->bloomFrameBlends30 = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("bloomFrameBlends31") == 0)
            {
                pBloom->bloomFrameBlends31 = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("fadeInTime") == 0)
            {
                pBloom->fadeInTime = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("fadeOutTime") == 0)
            {
                pBloom->fadeOutTime = AtoF(tokens[i + 1]);
            }
        }
    }
} // namespace

namespace
{
    void OverrideDOFSettingsFromTokens(FrameEffectsDepthOfFieldDataElement* pDOF, const EString* tokens, int numTokens)
    {
        for (int i = 0; i < numTokens - 1; i += 2)
        {
            if (tokens[i].CompareNoCase("downSampleLevel") == 0)
            {
                pDOF->downSampleLevel = AtoI(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("tintR") == 0)
            {
                pDOF->tintR = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("tintG") == 0)
            {
                pDOF->tintG = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("tintB") == 0)
            {
                pDOF->tintB = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("blurFactor") == 0)
            {
                pDOF->blurFactor = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("fadeInTime") == 0)
            {
                pDOF->fadeInTime = AtoF(tokens[i + 1]);
            }
            else if (tokens[i].CompareNoCase("fadeOutTime") == 0)
            {
                pDOF->fadeOutTime = AtoF(tokens[i + 1]);
            }
        }
    }
} // namespace

void HandleBloomEvent(const EAnimNote& event, FrameEffectsManager* feManager)
{
    if (feManager)
    {
        ERQuickdata* pObjectData = GetObjectFolder()->GetObjectsDatabase();
        const ERQTable<FrameEffectsBloomDataElement>* pTable;
        pObjectData->GetTable("FrameEffectsBloomDataElement", &pTable);
        if (pTable)
        {
            Bloom* bloomObj = feManager->BloomObject();
            if (bloomObj)
            {
                if (event.m_value.CompareNoCase(kFrameEffectDisableStr) == 0)
                {
                    bloomObj->Enable(false);
                }
                else
                {
                    TArray<EString, TArrayDefaultAllocator> valTokens;
                    int numTokens = const_cast<EString&>(event.m_value).Tokenize(kNoteValueSeparator, valTokens);
                    if (numTokens > 0)
                    {
                        const FrameEffectsBloomDataElement* pBloomRow;
                        pObjectData->GetRow(pTable, valTokens[0], &pBloomRow);
                        const FrameEffectsBloomDataElement* pBloom = pBloomRow;
                        if (pBloom)
                        {
                            FrameEffectsBloomDataElement overrideBloom;
                            if (numTokens > 1)
                            {
                                overrideBloom = *pBloom;
                                OverrideBloomSettingsFromTokens(&overrideBloom, &valTokens[1], numTokens - 1);
                                pBloom = &overrideBloom;
                            }
                            bloomObj->SetFadeInTime(pBloom->fadeInTime);
                            bloomObj->SetFadeOutTime(pBloom->fadeOutTime);
                            BloomSettings bloomSettings;
                            bloomSettings.m_bloomAmp = pBloom->bloomAmp;
                            bloomSettings.m_bloomThreshold = pBloom->bloomThreshold;
                            bloomSettings.m_frameAmp = pBloom->frameAmp;
                            bloomSettings.m_bloomFrameBlends[0][0] = pBloom->bloomFrameBlends00;
                            bloomSettings.m_bloomFrameBlends[0][1] = pBloom->bloomFrameBlends01;
                            bloomSettings.m_bloomFrameBlends[1][0] = pBloom->bloomFrameBlends10;
                            bloomSettings.m_bloomFrameBlends[1][1] = pBloom->bloomFrameBlends11;
                            bloomSettings.m_bloomFrameBlends[2][0] = pBloom->bloomFrameBlends20;
                            bloomSettings.m_bloomFrameBlends[2][1] = pBloom->bloomFrameBlends20;
                            bloomSettings.m_bloomFrameBlends[3][0] = pBloom->bloomFrameBlends30;
                            bloomSettings.m_bloomFrameBlends[3][1] = pBloom->bloomFrameBlends31;
                            bloomObj->SetTargetSettings(bloomSettings);
                            bloomObj->Enable(true);
                        }
                    }
                }
            }
        }
    }
}

void HandleMotionBlurEvent(const EAnimNote& event, FrameEffectsManager* feManager)
{
    if (feManager)
    {
        ERQuickdata* pObjectData = GetObjectFolder()->GetObjectsDatabase();
        const ERQTable<FrameEffectsMotionBlurDataElement>* pTable;
        pObjectData->GetTable("FrameEffectsMotionBlurDataElement", &pTable);
        if (pTable)
        {
            MotionBlur* blurObj = feManager->MotionBlurObject();
            if (blurObj)
            {
                if (event.m_value.CompareNoCase(kFrameEffectDisableStr) == 0)
                {
                    blurObj->Enable(false);
                }
                else
                {
                    TArray<EString, TArrayDefaultAllocator> valTokens;
                    int numTokens = const_cast<EString&>(event.m_value).Tokenize(kNoteValueSeparator, valTokens);
                    if (numTokens > 0)
                    {
                        const FrameEffectsMotionBlurDataElement* pBlurRow;
                        pObjectData->GetRow(pTable, valTokens[0], &pBlurRow);
                        const FrameEffectsMotionBlurDataElement* pBlur = pBlurRow;
                        if (pBlur)
                        {
                            FrameEffectsMotionBlurDataElement overrideBlur;
                            if (numTokens > 1)
                            {
                                overrideBlur = *pBlur;
                                OverrideMotionBlurSettingsFromTokens(&overrideBlur, &valTokens[1], numTokens - 1);
                                pBlur = &overrideBlur;
                            }
                            blurObj->SetFadeInTime(pBlur->fadeInTime);
                            blurObj->SetFadeOutTime(pBlur->fadeOutTime);
                            MotionBlurSettings blurSettings;
                            blurSettings.m_colorOffset = pBlur->colorOffset;
                            blurSettings.m_downSampleLevel = pBlur->downSampleLevel;
                            blurSettings.m_previousFrameBlendAmount = pBlur->previousFrameBlendAmount;
                            blurObj->SetTargetSettings(blurSettings);
                            blurObj->Enable(true);
                        }
                    }
                }
            }
        }
    }
}

void HandleDepthOfFieldEvent(const EAnimNote& event, FrameEffectsManager* feManager)
{
    if (feManager)
    {
        ERQuickdata* pObjectData = GetObjectFolder()->GetObjectsDatabase();
        const ERQTable<FrameEffectsDepthOfFieldDataElement>* pTable;
        pObjectData->GetTable("FrameEffectsDepthOfFieldDataElement", &pTable);
        if (pTable)
        {
            DepthOfField* dofObj = feManager->DepthOfFieldObject();
            if (dofObj)
            {
                if (event.m_value.CompareNoCase(kFrameEffectDisableStr) == 0)
                {
                    dofObj->Enable(false);
                }
                else
                {
                    TArray<EString, TArrayDefaultAllocator> valTokens;
                    int numTokens = const_cast<EString&>(event.m_value).Tokenize(kNoteValueSeparator, valTokens);
                    if (numTokens > 0)
                    {
                        const FrameEffectsDepthOfFieldDataElement* pDOFRow;
                        pObjectData->GetRow(pTable, valTokens[0], &pDOFRow);
                        const FrameEffectsDepthOfFieldDataElement* pDOF = pDOFRow;
                        if (pDOF)
                        {
                            FrameEffectsDepthOfFieldDataElement overrideDOFObj;
                            if (numTokens > 1)
                            {
                                overrideDOFObj = *pDOF;
                                OverrideDOFSettingsFromTokens(&overrideDOFObj, &valTokens[1], numTokens - 1);
                                pDOF = &overrideDOFObj;
                            }
                            dofObj->SetFadeInTime(pDOF->fadeInTime);
                            dofObj->SetFadeOutTime(pDOF->fadeOutTime);
                            DepthOfFieldSettings dofSettings;
                            dofSettings.m_downSampleLevel = pDOF->downSampleLevel;
                            dofSettings.m_tint = EVec3(pDOF->tintR, pDOF->tintG, pDOF->tintB);
                            dofSettings.m_blurFactor = pDOF->blurFactor;
                            dofObj->SetTargetSettings(dofSettings);
                            dofObj->Enable(true);
                        }
                    }
                }
            }
        }
    }
}
