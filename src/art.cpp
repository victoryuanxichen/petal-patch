#include "art.h"

#include <cmath>
#include <string>

using namespace Gdiplus;

namespace {
const Theme kDay = {
    0xFFF4F7F1, 0xFFDCEBE6, 0xFF3C9C98, 0xFF2A7C80, 0x70E4FFF8, 0xFFF5E6C8, 0xFFE2CDA2, 0xFFF08A70,
    0xFFFFFFFF, 0xFFFFF3DC, RGB(28, 66, 74), RGB(28, 66, 74),
    {0xFF80612F, 0xFF18766B, 0xFFC04A2B, 0xFF633F97, 0xFF97305F, 0xFF25609C, 0xFF3B3B3B, 0xFF6E6259}};
const Theme kNight = {
    0xFF0F1D2B, 0xFF14293A, 0xFF2C617D, 0xFF214A64, 0x508FE0F0, 0xFF1A3042, 0xFF284459, 0xFF8E3B3B,
    0xFF1F3B50, 0xFF2B4E68, RGB(214, 232, 236), RGB(214, 232, 236),
    {0xFFE5C48A, 0xFF6FD6C0, 0xFFFF9A7A, 0xFFC2A3F5, 0xFFF58FBC, 0xFF84BDF7, 0xFFE6E6E6, 0xFFB3A79C}};

void roundRect(GraphicsPath& p, REAL x, REAL y, REAL w, REAL h, REAL r) {
    const REAL d = 2 * r;
    p.AddArc(x, y, d, d, 180, 90);
    p.AddArc(x + w - d, y, d, d, 270, 90);
    p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    p.AddArc(x, y + h - d, d, d, 90, 90);
    p.CloseFigure();
}

Color lighten(ARGB c, int by) {
    const Color k(c);
    auto f = [by](int v) { return static_cast<BYTE>(std::clamp(v + by, 0, 255)); };
    return Color(k.GetA(), f(k.GetR()), f(k.GetG()), f(k.GetB()));
}

void water(Graphics& g, REAL s, const Theme& t, int variant, int light) {
    GraphicsPath p;
    const REAL in = std::max(1.f, s * 0.035f);
    roundRect(p, in, in, s - 2 * in, s - 2 * in, s * 0.17f);
    LinearGradientBrush b(PointF(0, 0), PointF(0, s), lighten(t.waterTop, light), lighten(t.waterBottom, light));
    g.FillPath(&b, &p);
    Pen foam(Color(t.foam), std::max(1.f, s * 0.045f));
    foam.SetStartCap(LineCapRound);
    foam.SetEndCap(LineCapRound);
    static const REAL at[3][4] = {{.20f, .34f, .50f, .70f}, {.42f, .28f, .18f, .64f}, {.24f, .62f, .46f, .30f}};
    for (int k = 0; k < 2; ++k) {
        const REAL x = at[variant][k * 2] * s, y = at[variant][k * 2 + 1] * s, u = s * 0.11f;
        PointF pts[4] = {{x, y}, {x + u * .7f, y - u * .8f}, {x + u * 1.3f, y + u * .8f}, {x + u * 2.2f, y}};
        g.DrawBezier(&foam, pts[0], pts[1], pts[2], pts[3]);
    }
}

void sand(Graphics& g, REAL s, ARGB fill, ARGB edge) {
    GraphicsPath p;
    const REAL in = std::max(1.f, s * 0.035f);
    roundRect(p, in, in, s - 2 * in, s - 2 * in, s * 0.10f);
    SolidBrush b((Color(fill)));
    g.FillPath(&b, &p);
    Pen pen(Color(edge), 1);
    g.DrawPath(&pen, &p);
}

void glyph(Graphics& g, REAL s, wchar_t ch, Color color, REAL size) {
    FontFamily family(L"Segoe UI");
    const FontFamily* f = family.IsAvailable() ? &family : FontFamily::GenericSansSerif();
    GraphicsPath p;
    p.AddString(&ch, 1, f, FontStyleBold, s * size, PointF(0, 0), StringFormat::GenericTypographic());
    RectF r;
    p.GetBounds(&r);
    Matrix m;
    m.Translate((s - r.Width) / 2 - r.X, (s - r.Height) / 2 - r.Y);
    p.Transform(&m);
    SolidBrush b(color);
    g.FillPath(&b, &p);
}

// A round float with a mast and a lamp.
void buoy(Graphics& g, REAL s) {
    SolidBrush ripple(Color(110, 255, 255, 255)), orange(Color(255, 255, 122, 48)), white(Color(255, 255, 248, 236)),
        lamp(Color(255, 255, 214, 74));
    const Color dark(255, 92, 44, 20);
    Pen edge(dark, std::max(1.f, s * .03f)), mast(dark, std::max(1.5f, s * .055f));
    g.FillEllipse(&ripple, s * .12f, s * .70f, s * .76f, s * .18f);
    g.DrawLine(&mast, s * .5f, s * .22f, s * .5f, s * .40f);
    g.FillEllipse(&lamp, s * .41f, s * .10f, s * .18f, s * .18f);
    g.DrawEllipse(&edge, s * .41f, s * .10f, s * .18f, s * .18f);
    const RectF ball(s * .25f, s * .33f, s * .50f, s * .50f);
    g.FillEllipse(&orange, ball);
    GraphicsPath band;  // the slice of the ball between two latitudes
    band.AddArc(ball, -14, 40);
    band.AddArc(ball, 154, 40);
    band.CloseFigure();
    g.FillPath(&white, &band);
    g.DrawEllipse(&edge, ball);
}

void urchin(Graphics& g, REAL s, bool night) {
    const REAL c = s / 2, pi = 3.14159265f;
    constexpr int spines = 17;
    PointF pts[spines * 2];
    for (int i = 0; i < spines * 2; ++i) {
        const REAL r = s * (i % 2 ? .21f : (i % 4 ? .43f : .36f)), a = pi * i / spines - pi / 2;
        pts[i] = PointF(c + r * std::cos(a), c + r * std::sin(a));
    }
    SolidBrush spine(night ? Color(255, 178, 140, 226) : Color(255, 62, 34, 88));
    g.FillPolygon(&spine, pts, spines * 2);
    LinearGradientBrush shell(PointF(0, c - s * .22f), PointF(0, c + s * .22f), Color(255, 146, 92, 184), Color(255, 88, 48, 124));
    g.FillEllipse(&shell, c - s * .21f, c - s * .21f, s * .42f, s * .42f);
    SolidBrush dot(Color(220, 244, 204, 232));
    for (int i = 0; i < 5; ++i) {
        const REAL a = 2 * pi * i / 5 - pi / 2, r = s * .022f + .4f;
        g.FillEllipse(&dot, c + s * .12f * std::cos(a) - r, c + s * .12f * std::sin(a) - r, 2 * r, 2 * r);
    }
}
}  // namespace

const Theme& theme(bool night) { return night ? kNight : kDay; }

void Art::clear() {
    for (auto& b : sprite_) b.reset();
    cell_ = 0;
}

void Art::build(int cell, bool night) {
    if (cell == cell_ && night == night_) return;
    cell_ = cell;
    night_ = night;
    const Theme& t = theme(night);
    const REAL s = static_cast<REAL>(cell);
    for (int i = 0; i < Count; ++i) {
        sprite_[i] = std::make_unique<Bitmap>(cell, cell, PixelFormat32bppPARGB);
        Graphics g(sprite_[i].get());
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        switch (i) {
            case Water0: case Water1: case Water2: water(g, s, t, i - Water0, (i - Water0) * 4 - 4); break;
            case WaterHot: water(g, s, t, 0, 26); break;
            case WaterDown: water(g, s, t, 0, -26); break;
            case Sand: sand(g, s, t.sand, t.sandEdge); break;
            case SandHit: sand(g, s, t.hit, t.hit); break;
            case Buoy: buoy(g, s); break;
            case Question: glyph(g, s, L'?', Color(255, 255, 250, 232), .62f); break;
            case Urchin: urchin(g, s, night); break;
            case Cross: {
                Pen p(Color(255, 214, 40, 40), std::max(2.f, s * .09f));
                p.SetStartCap(LineCapRound);
                p.SetEndCap(LineCapRound);
                g.DrawLine(&p, s * .2f, s * .2f, s * .8f, s * .8f);
                g.DrawLine(&p, s * .8f, s * .2f, s * .2f, s * .8f);
                break;
            }
            case Focus: {
                GraphicsPath p;
                const REAL w = std::max(2.f, s * .08f);
                roundRect(p, w / 2, w / 2, s - w, s - w, s * .17f);
                Pen pen(Color(255, 255, 176, 32), w);
                g.DrawPath(&pen, &p);
                break;
            }
            default: glyph(g, s, static_cast<wchar_t>(L'1' + i - Num1), Color(t.numbers[i - Num1]), .66f);
        }
    }
}

void Art::draw(Graphics& g, Id id, int x, int y) const { g.DrawImage(sprite_[id].get(), x, y, cell_, cell_); }

void Art::draw(Graphics& g, Id id, int x, int y, float scale, float dy) const {
    const REAL s = cell_ * scale, o = (cell_ - s) / 2;
    g.DrawImage(sprite_[id].get(), RectF(x + o, y + o + dy, s, s));
}
