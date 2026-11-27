#pragma once
#include "core/Types.hpp"
#include <string>
#include <vector>

namespace pistachio {
class Canvas;
enum class Effect { Punch, Slash, Muzzle, Impact, Chocolate, Collect, Crate };
class ParticleSystem {
public:
    void emitEffect(Effect effect, Vec center, Color color, float size = 30.f, int facing = 1);
    void score(Vec position, int points, Color color);
    void update(float dt);
    void render(Canvas& canvas) const;
private:
    struct Particle { Vec position, velocity; Color color; float time, duration, size; };
    struct Flash { Effect effect; Vec center; Color color; float time, duration, size; int facing; };
    struct Caption { Vec position; int points; Color color; float time; };
    std::vector<Particle> particles_;
    std::vector<Flash> flashes_;
    std::vector<Caption> captions_;
    unsigned nextPattern_{};
};
}
