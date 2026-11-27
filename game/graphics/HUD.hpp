#pragma once
namespace pistachio {
class Canvas;
class Level;
class HUD {
public:
    void render(Canvas& canvas, const Level& level, float intro, float notice, bool checkpointNotice) const;
};
}
