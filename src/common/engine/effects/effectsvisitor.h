#ifndef COMMON_ENGINE_EFFECTS_EFFECTSVISITOR_H
#define COMMON_ENGINE_EFFECTS_EFFECTSVISITOR_H

namespace Effects
{
    class Effect;
}
namespace Effects
{
    class FastParticleEmitter;
}
namespace Effects
{
    class EffectsSequencer;
}

namespace Effects
{
    class EffectsVisitor
    {
    public:
        virtual ~EffectsVisitor() {}
        virtual bool Visit(Effects::Effect&) = 0;
        virtual bool Visit(Effects::FastParticleEmitter& emitter) = 0;
        virtual bool Visit(Effects::EffectsSequencer&) = 0;
        EffectsVisitor() {}
    };
} // namespace Effects

#endif
