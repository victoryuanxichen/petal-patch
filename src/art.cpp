#include "art.h"

#include <cmath>
#include <string>

using namespace Gdiplus;

namespace {
const Theme kDay = {
    0xFFF3F9E6, 0xFFCBE5B4, 0xFF86C558, 0xFF529A3F, 0xFFA9DB78, 0xFF6FB04C, 0xFFFBF6E4, 0xFFDDD9B4, 0xFFFFC9BE,
    0xFFFFFFFF, 0xFFFFF6CF, RGB(38, 74, 34), RGB(38, 74, 34),
    {0xFF7A6A1E, 0xFF2E8B57, 0xFFD0562F, 0xFF7B4FB0, 0xFFB23A6B, 0xFF2C78A8, 0xFF4A4A3A, 0xFF85765C}};
const Theme kNight = {
    0xFF14231B, 0xFF1D3526, 0xFF3F7A4A, 0xFF2A5A38, 0xFF5B9C5E, 0xFF356940, 0xFF1E2E25, 0xFF33493A, 0xFF7A4038,
    0xFF274534, 0xFF325842, RGB(222, 238, 214), RGB(222, 238, 214),
    {0xFFE8D27A, 0xFF7FDBA0, 0xFFFFA27F, 0xFFCBADF7, 0xFFF796BE, 0xFF8CCBF2, 0xFFE8E8DC, 0xFFBDB09A}};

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

// A pointed leaf of the given length, growing from (x, y) at an angle in degrees.
void leaf(Graphics& g, REAL x, REAL y, REAL len, REAL angle, Color fill, Color vein) {
    const GraphicsState saved = g.Save();
    g.TranslateTransform(x, y);
    g.RotateTransform(angle);
    GraphicsPath p;
    p.AddBezier(0.f, 0.f, len * .25f, -len * .42f, len * .75f, -len * .32f, len, 0.f);
    p.AddBezier(len, 0.f, len * .75f, len * .32f, len * .25f, len * .42f, 0.f, 0.f);
    SolidBrush b(fill);
    g.FillPath(&b, &p);
    Pen v(vein, std::max(1.f, len * .07f));
    g.DrawLine(&v, len * .08f, 0.f, len * .8f, 0.f);
    g.Restore(saved);
}

void hedge(Graphics& g, REAL s, const Theme& t, int variant, int light) {
    GraphicsPath p;
    const REAL in = std::max(1.f, s * .035f);
    roundRect(p, in, in, s - 2 * in, s - 2 * in, s * .22f);
    LinearGradientBrush b(PointF(0, 0), PointF(0, s), lighten(t.leafTop, light), lighten(t.leafBottom, light));
    g.FillPath(&b, &p);
    // x, y, angle: a different pair of leaves on each variant
    static const REAL at[3][2][3] = {{{.24f, .44f, -38}, {.50f, .76f, -8}},
                                     {{.74f, .34f, 158}, {.30f, .80f, -30}},
                                     {{.28f, .26f, 22}, {.76f, .78f, 200}}};
    const Color fill = lighten(t.sprig, light), vein = lighten(t.vein, light);
    for (const auto& q : at[variant]) leaf(g, q[0] * s, q[1] * s, s * .30f, q[2], fill, vein);
}

void soil(Graphics& g, REAL s, ARGB fill, ARGB edge) {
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

// A paper pinwheel on a stick.
void pinwheel(Graphics& g, REAL s) {
    const REAL cx = s * .5f, cy = s * .40f, r = s * .31f;
    Pen stick(Color(255, 122, 78, 40), std::max(1.5f, s * .07f));
    stick.SetEndCap(LineCapRound);
    g.DrawLine(&stick, cx, cy, cx, s * .90f);
    SolidBrush red(Color(255, 240, 84, 72)), redBack(Color(255, 192, 52, 56)), gold(Color(255, 255, 208, 70)),
        goldBack(Color(255, 226, 160, 36)), hub(Color(255, 255, 255, 255));
    for (int i = 0; i < 4; ++i) {
        const GraphicsState saved = g.Save();
        g.TranslateTransform(cx, cy);
        g.RotateTransform(90.f * i + 12);
        PointF front[3] = {{0, 0}, {0, -r}, {r * .92f, -r * .62f}}, fold[3] = {{0, 0}, {r * .92f, -r * .62f}, {r * .56f, -r * .06f}};
        g.FillPolygon(i % 2 ? &gold : &red, front, 3);
        g.FillPolygon(i % 2 ? &goldBack : &redBack, fold, 3);
        g.Restore(saved);
    }
    g.FillEllipse(&hub, cx - s * .055f, cy - s * .055f, s * .11f, s * .11f);
}

void petals(Graphics& g, REAL cx, REAL cy, int n, REAL turn, REAL from, REAL length, REAL width, Color c) {
    SolidBrush b(c);
    for (int i = 0; i < n; ++i) {
        const GraphicsState saved = g.Save();
        g.TranslateTransform(cx, cy);
        g.RotateTransform(360.f * i / n + turn);
        g.FillEllipse(&b, from, -width / 2, length, width);
        g.Restore(saved);
    }
}

void disc(Graphics& g, REAL cx, REAL cy, REAL r, Color c) {
    SolidBrush b(c);
    g.FillEllipse(&b, cx - r, cy - r, 2 * r, 2 * r);
}

void flower(Graphics& g, REAL s, int kind) {
    const REAL c = s / 2;
    const Color green(255, 92, 158, 72), greenDark(255, 62, 118, 52);
    if (kind == 0) {  // coral blossom
        for (REAL a : {30.f, 150.f, 270.f}) leaf(g, c, c, s * .44f, a, green, greenDark);
        petals(g, c, c, 5, -90, s * .02f, s * .36f, s * .30f, Color(255, 255, 128, 112));
        petals(g, c, c, 5, -90, s * .06f, s * .20f, s * .10f, Color(255, 255, 184, 160));
        disc(g, c, c, s * .10f, Color(255, 255, 226, 110));
        disc(g, c, c, s * .045f, Color(255, 232, 160, 48));
    } else if (kind == 1) {  // violet tulip
        Pen stem(greenDark, std::max(1.5f, s * .06f));
        g.DrawLine(&stem, c, s * .5f, c, s * .92f);
        leaf(g, c, s * .90f, s * .36f, -36, green, greenDark);
        leaf(g, c, s * .90f, s * .36f, -144, green, greenDark);
        leaf(g, s * .5f, s * .62f, s * .50f, -122, Color(255, 142, 98, 214), Color(255, 142, 98, 214));
        leaf(g, s * .5f, s * .62f, s * .50f, -58, Color(255, 142, 98, 214), Color(255, 142, 98, 214));
        leaf(g, s * .5f, s * .64f, s * .54f, -90, Color(255, 184, 146, 244), Color(255, 214, 188, 255));
    } else {  // blue star with an amber heart
        for (REAL a : {-20.f, 100.f, 220.f}) leaf(g, c, c, s * .45f, a, green, greenDark);
        petals(g, c, c, 9, 20, s * .05f, s * .36f, s * .13f, Color(255, 70, 142, 214));
        petals(g, c, c, 9, 0, s * .04f, s * .27f, s * .11f, Color(255, 150, 206, 248));
        disc(g, c, c, s * .10f, Color(255, 255, 176, 58));
        disc(g, c, c, s * .05f, Color(255, 255, 224, 140));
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
            case Leaf0: case Leaf1: case Leaf2: hedge(g, s, t, i - Leaf0, (i - Leaf0) * 4 - 4); break;
            case LeafHot: hedge(g, s, t, 0, 24); break;
            case LeafDown: hedge(g, s, t, 0, -26); break;
            case Soil: soil(g, s, t.soil, t.soilEdge); break;
            case SoilHit: soil(g, s, t.hit, t.hit); break;
            case Pin: pinwheel(g, s); break;
            case Flower0: case Flower1: case Flower2: flower(g, s, i - Flower0); break;
            case Question: glyph(g, s, L'?', Color(255, 255, 250, 232), .62f); break;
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

void Art::draw(Graphics& g, Id id, int x, int y, float scale) const {
    const REAL s = cell_ * scale, o = (cell_ - s) / 2;
    g.DrawImage(sprite_[id].get(), RectF(x + o, y + o, s, s));
}
