// Turns places and sizes measured in a 1920x1080 screenshot into the game's current resolution.
#pragma once

namespace cq {

struct Screen {
    float width = 1920, height = 1080;
    bool edges = true;          // on wide screens: hints stand at the edge, or (false) inside the middle 16:9

    float Scale() const {
        const float across = width / 1920, down = height / 1080;
        return across < down ? across : down;
    }
    float Px(float size) const { return size * Scale(); }
    int Font(int size) const { const int px = static_cast<int>(Px(static_cast<float>(size)) + 0.5f); return px < 1 ? 1 : px; }
    // The hints hang from the bottom right corner. Both give pixels.
    float X(float x) const { return edges ? width - Px(1920 - x) : width / 2 + Px(x - 960); }
    float Y(float y) const { return height - Px(1080 - y); }
};

}  // namespace cq
