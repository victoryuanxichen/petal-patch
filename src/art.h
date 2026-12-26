// All artwork is drawn in code and cached as bitmaps for the current cell size.
#pragma once
#include <memory>

#include "win.h"

struct Theme {
    Gdiplus::ARGB backTop, backBottom;  // window background
    Gdiplus::ARGB leafTop, leafBottom;  // covered cell
    Gdiplus::ARGB sprig, vein;          // leaves drawn on covered cells
    Gdiplus::ARGB soil, soilEdge;       // opened cell
    Gdiplus::ARGB hit;                  // the cell that ended the game
    Gdiplus::ARGB panel, panelHot;      // new-game button
    COLORREF text, panelText;
    Gdiplus::ARGB numbers[8];
};
const Theme& theme(bool night);

class Art {
public:
    enum Id {
        Leaf0, Leaf1, Leaf2, LeafHot, LeafDown, Soil, SoilHit,
        Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8,
        Pin, Question, Flower0, Flower1, Flower2, Cross, Focus, Count
    };
    void build(int cell, bool night);
    void draw(Gdiplus::Graphics& g, Id id, int x, int y) const;
    // Scaled about the centre of the cell.
    void draw(Gdiplus::Graphics& g, Id id, int x, int y, float scale) const;
    void clear();

private:
    int cell_ = 0;
    bool night_ = false;
    std::unique_ptr<Gdiplus::Bitmap> sprite_[Count];
};
