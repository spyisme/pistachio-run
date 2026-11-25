#include "systems/PhysicsSystem.hpp"
#include <cmath>

namespace pistachio {
Motion PhysicsSystem::move(Rect body, Vec velocity, float dt, const std::vector<Rect>& solids,
                           const std::vector<Rect>* ledges) const {
    Motion result{{body.x, body.y}, velocity, false, false};
    if (dt <= 0) return result;
    auto horizontal = velocity.x * dt;
    for (const Rect solid : solids) {
        if (body.y >= solid.bottom() || body.bottom() <= solid.y) continue;
        if (horizontal > 0 && body.right() <= solid.x)
            horizontal = std::min(horizontal, solid.x - body.right());
        else if (horizontal < 0 && body.x >= solid.right())
            horizontal = std::max(horizontal, solid.right() - body.x);
    }
    body.x += horizontal;
    result.wall = horizontal != velocity.x * dt;
    if (result.wall) result.velocity.x = 0;
    auto vertical = velocity.y * dt;
    if (vertical > 0 && ledges) {
        for (const Rect ledge : *ledges)
            if (body.x < ledge.right() && body.right() > ledge.x && body.bottom() <= ledge.y + .01f)
                vertical = std::min(vertical, std::max(0.f, ledge.y - body.bottom()));
    }
    for (const Rect solid : solids) {
        if (body.x >= solid.right() || body.right() <= solid.x) continue;
        if (vertical > 0 && body.bottom() <= solid.y)
            vertical = std::min(vertical, solid.y - body.bottom());
        else if (vertical < 0 && body.y >= solid.bottom())
            vertical = std::max(vertical, solid.bottom() - body.y);
    }
    body.y += vertical;
    if (vertical != velocity.y * dt) {
        result.grounded = velocity.y > 0;
        result.velocity.y = 0;
    }
    result.position = {body.x, body.y};
    return result;
}
}
