#ifndef COMMON_ENGINE_EFFECTS_EFFECT_H
#define COMMON_ENGINE_EFFECTS_EFFECT_H

#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec4.h"

class EMat4;
class ERC;
class EVec3;
namespace Effects
{
    class EffectsVisitor;

    enum EffectFlag
    {
        kEffectFlagPersistent = 1 << 1,
        kEffectFlagUseParentOrientation = 1 << 2,
        kEffectFlagNoEmission = 1 << 4,
        kEffectFlagNoParentTransform = 1 << 7,
        kEffectFlagUseEffectTranslation = 1 << 8,
        kEffectFlagStopped = 1 << 9,
        kEffectFlagUpdate = 1 << 10,
        kEffectFlagRender = 1 << 11,
        kEffectFlagDeleteWhenEmpty = 1 << 12,
        kEffectFlagFinished = 1 << 13
    };

    class Effect
    {
    public:
        struct ClientParams;
        struct ClientParams
        {
            ClientParams()
                : m_sortOffset(0), m_pSortPos(NULL), m_bForegroundEffect(false), m_bUseEmitterPosForAlphaSort(false)
            {
                m_parentTransform.Id();
                m_pSortPos = NULL;
            }
            void SetForegroundEffect(bool b) { m_bForegroundEffect = b; }

            ClientParams& operator=(const ClientParams& o)
            {
                if (this != &o)
                {
                    m_sortOffset = o.m_sortOffset;
                    m_pSortPos = o.m_pSortPos;
                    m_bForegroundEffect = o.m_bForegroundEffect;
                    m_bUseEmitterPosForAlphaSort = o.m_bUseEmitterPosForAlphaSort;
                    m_parentTransform = o.m_parentTransform;
                }
                return *this;
            }

            void SetSortPos(const EVec3* pSortPos) { m_pSortPos = pSortPos; }

            EMat4 m_parentTransform;
            signed short m_sortOffset;
            const EVec3* m_pSortPos;
            bool m_bForegroundEffect;
            bool m_bUseEmitterPosForAlphaSort;
        } __attribute__((aligned(8)));

        virtual ~Effect() {}
        virtual void Update(float currentDT, EVec3& ambientColor) = 0;
        virtual void Render(ERC*) = 0;
        virtual void Stop() = 0;
        virtual bool Accept(Effects::EffectsVisitor&) = 0;
        void SetEffectFlags(unsigned int flags, bool bSet)
        {
            if (bSet)
            {
                m_effectFlags |= flags;
            }
            else
            {
                m_effectFlags &= ~flags;
            }
        }
        bool GetEffectFlag(unsigned int flag) { return m_effectFlags & flag; }
        EVec3& GetWorldPos() { return m_combinedMatrix[3]; }
        Effects::Effect::ClientParams& GetClientParams() { return m_clientParams; }
        Effect();
        Effect(const Effects::Effect::ClientParams& params);
        void DefaultInit();
        void SetParentTransform(const EMat4& m);

    private:
        Effects::Effect::ClientParams m_clientParams;

    public:
        EMat4 m_effectToWorld;

    protected:
        EMat4 m_combinedMatrix;
        EVec4 m_terrainColor;
        EVec4 m_terrainColorSphere;
        EVec4 m_previousPos;
        EMat4 m_parentTransform;
        int m_effectFlags;
    };

    void HideActiveEffects();
} // namespace Effects

#endif
