// All artwork is drawn in code and cached as bitmaps for the current cell size.
#pragma once
#include <memory>

#include "win.h"

struct Theme {
    Gdiplus::ARGB backTop, backBottom;    // window background
    Gdiplus::ARGB waterTop, waterBottom;  // covered cell
    Gdiplus::ARGB foam;                   // wave strokes on covered cells
    Gdiplus::ARGB sand, sandEdge;         // opened cell
    Gdiplus::ARGB hit;                    // the cell that ended the game
    Gdiplus::ARGB panel, panelHot;        // new-game button
    COLORREF text, panelText;
    Gdiplus::ARGB numbers[8];
};
const Theme& theme(bool night);

class Art {
public:
    enum Id {
        Water0, Water1, Water2, WaterHot, WaterDown, Sand, SandHit,
        Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8,
        Buoy, Question, Urchin, Cross, Focus, Count
    };
    void build(int cell, bool night);
    void draw(Gdiplus::Graphics& g, Id id, int x, int y) const;
    // Scaled about the centre of the cell, then shifted down by dy pixels.
    void draw(Gdiplus::Graphics& g, Id id, int x, int y, float scale, float dy = 0) const;
    void clear();

private:
    int cell_ = 0;
    bool night_ = false;
    std::unique_ptr<Gdiplus::Bitmap> sprite_[Count];
};
