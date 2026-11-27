#pragma once
#include "actors/GameObject.hpp"
#include <memory>

namespace pistachio {
class Player;
class Pickup : public GameObject {
public:
    ~Pickup() override = default;
    void update(UpdateContext& context) final;
    void render(Canvas& canvas) const final;
    bool collected() const { return collected_; }
    bool expired() const { return position().y > 900; }
    int score() const { return score_; }
    Color color() const { return color_; }
protected:
    Pickup(Vec position, Vec size, std::string_view art, std::string_view label, Color color,
           int amount, Vec impulse = {});
    virtual int apply(Player& player) const = 0;
    int amount() const { return amount_; }
private:
    std::string_view art_, label_;
    Color color_;
    int amount_, score_{};
    Vec velocity_, recovery_;
    float age_{};
    bool collected_{}, physicsDriven_, settled_{};
};

class PistachioPickup final : public Pickup {
public:
    PistachioPickup(Vec position, Vec impulse = {}, bool golden = false);
private:
    int apply(Player& player) const override;
    bool golden_;
};

std::unique_ptr<Pickup> makePickup(std::string_view id, Vec position, int amount);
}
