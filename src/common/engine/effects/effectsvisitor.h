#ifndef COMMON_ENGINE_EFFECTS_EFFECTSVISITOR_H
#define COMMON_ENGINE_EFFECTS_EFFECTSVISITOR_H

namespace Effects
{
    class Effect;
    class FastParticleEmitter;
    class EffectsSequencer;

    class EffectsVisitor
    {
    public:
        EffectsVisitor() {}
        virtual ~EffectsVisitor() {}
        virtual bool Visit(Effects::Effect&) = 0;
        virtual bool Visit(Effects::FastParticleEmitter& emitter) = 0;
        virtual bool Visit(Effects::EffectsSequencer&) = 0;
    };
} // namespace Effects

#endif
