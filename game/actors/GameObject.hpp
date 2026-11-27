#pragma once
#include "world/Types.hpp"

namespace pistachio {
class Canvas;
struct UpdateContext;
class GameObject {
public:
    GameObject(Vec position, Vec size) : position_(position), size_(size) {}
    virtual ~GameObject() = default;
    Vec position() const { return position_; }
    Rect bounds() const { return {position_.x, position_.y, size_.x, size_.y}; }
    virtual void update(UpdateContext& context) = 0;
    virtual void render(Canvas& canvas) const = 0;
protected:
    void setPosition(Vec position) { position_ = position; }
private:
    Vec position_;
    Vec size_;
};
}
