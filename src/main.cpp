// The window: input, painting, menus and dialogs.
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

#include "win.h"
#include <commctrl.h>
#include <dwmapi.h>

#include "art.h"
#include "board.h"
#include "resource.h"
#include "sound.h"
#include "store.h"
#include "text.h"

namespace {
constexpr UINT_PTR kClockTimer = 1, kFrameTimer = 2;
constexpr int kOpenMs = 150, kPopMs = 220, kBloomMs = 420, kCardMs = 320;
struct Level { int w, h, n; };
constexpr Level kLevels[3] = {{9, 9, 10}, {16, 16, 40}, {30, 16, 99}};

struct Dc {  // memory DC with its bitmap
    HDC dc;
    HBITMAP bmp;
    HGDIOBJ old;
    Dc(HDC ref, int w, int h) : dc(CreateCompatibleDC(ref)), bmp(CreateCompatibleBitmap(ref, w, h)), old(SelectObject(dc, bmp)) {}
    ~Dc() { SelectObject(dc, old), DeleteObject(bmp), DeleteDC(dc); }
};

class Game {
public:
    bool create(HINSTANCE inst, int show);
    HWND window() const { return hwnd_; }
    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l);

private:
    LRESULT handle(UINT m, WPARAM w, LPARAM l);
    const wchar_t* t(Str id) const { return tr(id, set_.english); }
    int dip(int v) const { return MulDiv(v, dpi_, 96); }

    // game flow
    // Counts in the statistics: a preset board, not a replay. A game saved by version 1.0 has another size.
    bool ranked() const {
        if (level_ > 2 || board_.isReplay()) return false;
        const Level& l = kLevels[level_];
        return board_.width() == l.w && board_.height() == l.h && board_.flowers() == l.n;
    }
    bool mayAbandon();
    void start(int level);
    void replay();
    void act(const std::vector<int>& opened, int from);
    void openOrChord(int cell);
    void mark(int cell);
    void finish(int from);
    void quit();
    ULONGLONG elapsed() const { return ms_ + (running_ ? GetTickCount64() - since_ : 0); }
    void runClock(bool on);
    void sound(Sound s) { if (set_.sound) playSound(s); }
    std::wstring seconds(int ms) const;

    // view
    void layout();
    void fitWindow(int cell);
    void paint(HDC dc);
    void paintCell(Gdiplus::Graphics& g, int i, ULONGLONG now);
    void paintHud(HDC dc, Gdiplus::Graphics& g);
    void paintCard(HDC dc, Gdiplus::Graphics& g, ULONGLONG now);
    bool cardShown() const { return wonAt_ && GetTickCount64() >= wonAt_; }
    void animate(int cell, ULONGLONG delay, int length);
    void redraw() { InvalidateRect(hwnd_, nullptr, FALSE); }
    int hit(int x, int y) const;
    bool previewed(int i) const;
    void rebuildMenu();
    void applyLook();
    void command(int id);
    void key(WPARAM k);
    int message(Str body, UINT flags);
    INT_PTR dialog(int id, DLGPROC p);
    static INT_PTR CALLBACK customProc(HWND d, UINT m, WPARAM w, LPARAM l);
    static INT_PTR CALLBACK statsProc(HWND d, UINT m, WPARAM w, LPARAM l);
    void fillStats(HWND d);

    HWND hwnd_ = nullptr;
    HINSTANCE inst_ = nullptr;
    ULONG_PTR gdiplus_ = 0;
    HFONT font_ = nullptr, big_ = nullptr;
    int dpi_ = 96;
    Store store_;
    Settings set_;
    Board board_;
    Art art_;
    std::mt19937 rng_{std::random_device{}()};
    int level_ = 0;  // level of the board on screen

    int cell_ = 36, left_ = 0, top_ = 0;
    RECT button_ = {};
    std::vector<ULONGLONG> anim_;  // start time per cell, 0 when idle
    std::vector<int> animLen_;
    ULONGLONG animEnd_ = 0;
    std::wstring status_;
    ULONGLONG wonAt_ = 0;  // when the "You Won!" card appears, 0 for no card
    std::wstring wonText_;

    ULONGLONG ms_ = 0, since_ = 0;
    bool running_ = false;

    int hot_ = -1, focus_ = 0;
    bool showFocus_ = false, hotButton_ = false, pressButton_ = false;
    bool leftDown_ = false, rightDown_ = false, both_ = false, tracking_ = false;
};

// ---------------------------------------------------------------- game flow

std::wstring Game::seconds(int ms) const {
    wchar_t b[64];
    swprintf(b, 64, t(T_Seconds), ms / 1000, ms % 1000 / 100);
    return b;
}

void Game::runClock(bool on) {
    if (on == running_) return;
    if (on) since_ = GetTickCount64();
    else ms_ = elapsed();
    running_ = on;
}

bool Game::mayAbandon() {
    if (board_.state() != State::Playing) return true;
    const bool counts = ranked();
    if (set_.confirm && message(counts ? T_AskAbandon : T_AskAbandonFree, MB_YESNO | MB_ICONQUESTION) != IDYES) return false;
    if (counts) {
        Stats s = store_.loadStats(level_);
        s.lose();
        store_.saveStats(level_, s);
    }
    return true;
}

void Game::start(int level) {
    const int oldW = board_.width(), oldH = board_.height();
    level_ = set_.level = level;
    const Level l = level < 3 ? kLevels[level] : Level{set_.customW, set_.customH, set_.customN};
    board_.reset(l.w, l.h, l.n);
    running_ = false;
    ms_ = 0;
    status_.clear();
    wonAt_ = 0;
    anim_.assign(board_.size(), 0);
    animLen_.assign(board_.size(), 0);
    animEnd_ = 0;
    hot_ = -1;
    focus_ = board_.index(board_.width() / 2, board_.height() / 2);
    store_.saveGame("", 0, 0);
    store_.saveSettings(set_);
    rebuildMenu();
    if (board_.width() != oldW || board_.height() != oldH) fitWindow(cell_);
    layout();
    redraw();
}

void Game::replay() {
    if (board_.state() == State::Ready || !mayAbandon()) return;
    const std::vector<int> opened = board_.replay();
    running_ = false;
    ms_ = 0;
    status_.clear();
    wonAt_ = 0;
    std::fill(anim_.begin(), anim_.end(), 0);
    store_.saveGame("", 0, 0);
    if (!opened.empty()) act(opened, opened[0]);
    redraw();
}

void Game::animate(int cell, ULONGLONG delay, int length) {
    if (!set_.animate) return;
    const ULONGLONG at = GetTickCount64() + delay;
    anim_[cell] = at;
    animLen_[cell] = length;
    animEnd_ = std::max(animEnd_, at + length);
    SetTimer(hwnd_, kFrameTimer, 15, nullptr);
}

void Game::act(const std::vector<int>& opened, int from) {
    if (opened.empty()) return;
    const int w = board_.width();
    auto distance = [&](int i) { return std::hypot(double(i % w - from % w), double(i / w - from / w)); };
    for (int i : opened) animate(i, static_cast<ULONGLONG>(distance(i) * 16), kOpenMs);
    if (board_.finished()) {
        finish(from);
    } else {
        runClock(true);
        sound(opened.size() > 5 ? Sound::Flood : Sound::Open);
    }
    redraw();
}

void Game::finish(int from) {
    runClock(false);
    const bool won = board_.state() == State::Won;
    const int w = board_.width(), ms = static_cast<int>(std::clamp<ULONGLONG>(ms_, 1, 359999000));
    for (int i = 0; i < board_.size(); ++i) {
        const Cell& c = board_.at(i);
        if (won && c.flower) {
            animate(i, 150 + (i % w + i / w) * 22, kBloomMs);
        } else if (!won && c.flower && c.mark != Mark::Pin && i != board_.steppedAt()) {
            const double d = std::hypot(double(i % w - from % w), double(i / w - from / w));
            animate(i, static_cast<ULONGLONG>(120 + d * 45), kPopMs);
        }
    }
    bool best = false;
    if (ranked()) {
        Stats s = store_.loadStats(level_);
        if (won) {
            SYSTEMTIME st;
            GetLocalTime(&st);
            wchar_t date[32];
            swprintf(date, 32, L"%04d-%02d-%02d", st.wYear, st.wMonth, st.wDay);
            best = s.win(ms, date);
        } else {
            s.lose();
        }
        store_.saveStats(level_, s);
    }
    store_.saveGame("", 0, 0);
    if (won) {
        wchar_t b[96];
        swprintf(b, 96, t(best ? T_Best : T_Won), seconds(ms).c_str());
        status_ = b;
        swprintf(b, 96, t(best ? T_WonBest : T_WonTime), seconds(ms).c_str());
        wonText_ = b;
        // The card waits until every flower has bloomed.
        wonAt_ = set_.animate ? std::max(animEnd_, GetTickCount64()) : GetTickCount64();
        animEnd_ = wonAt_ + kCardMs;
        SetTimer(hwnd_, kFrameTimer, 15, nullptr);
    } else {
        status_ = t(T_Lost);
    }
    sound(won ? Sound::Win : Sound::Oops);
}

void Game::openOrChord(int i) {
    if (i < 0) return;
    const int x = i % board_.width(), y = i / board_.width();
    act(board_.at(i).open ? board_.chord(x, y) : board_.open(x, y, rng_), i);
}

void Game::mark(int i) {
    if (i < 0 || !board_.cycleMark(i % board_.width(), i / board_.width(), set_.question)) return;
    if (board_.at(i).mark == Mark::Pin) animate(i, 0, kPopMs);
    else anim_[i] = 0;
    sound(Sound::Mark);
    redraw();
}

void Game::quit() {
    runClock(false);
    if (board_.state() == State::Playing) store_.saveGame(board_.save(), level_, static_cast<int>(ms_));
    WINDOWPLACEMENT p = {};
    p.length = sizeof p;
    if (GetWindowPlacement(hwnd_, &p)) set_.window = p.rcNormalPosition;
    store_.saveSettings(set_);
}

// -------------------------------------------------------------------- view

void Game::layout() {
    RECT r;
    GetClientRect(hwnd_, &r);
    const int margin = dip(14), hud = dip(60);
    cell_ = std::max(8, std::min((int(r.right) - 2 * margin) / board_.width(), (int(r.bottom) - hud - margin) / board_.height()));
    left_ = (r.right - cell_ * board_.width()) / 2;
    top_ = hud + (r.bottom - hud - margin - cell_ * board_.height()) / 2;
    const int bw = std::min(dip(210), int(r.right) - 2 * dip(92));
    button_ = {(r.right - bw) / 2, dip(9), (r.right + bw) / 2, dip(51)};
    art_.build(cell_, set_.night);
}

void Game::fitWindow(int cell) {
    if (IsZoomed(hwnd_) || IsIconic(hwnd_)) return;
    MONITORINFO mi = {sizeof mi, {}, {}, 0};
    GetMonitorInfoW(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST), &mi);
    RECT frame = {};
    AdjustWindowRectExForDpi(&frame, WS_OVERLAPPEDWINDOW, TRUE, 0, dpi_);
    const int extraW = frame.right - frame.left + 2 * dip(14), extraH = frame.bottom - frame.top + dip(74);
    const int roomW = mi.rcWork.right - mi.rcWork.left, roomH = mi.rcWork.bottom - mi.rcWork.top;
    cell = std::max(cell, dip(30));
    cell = std::min({cell, (roomW - extraW) / board_.width(), (roomH - extraH) / board_.height()});
    const int w = std::max(cell * board_.width() + extraW, dip(400)), h = cell * board_.height() + extraH;
    RECT now;
    GetWindowRect(hwnd_, &now);
    const int x = std::clamp(int(now.left), int(mi.rcWork.left), std::max(int(mi.rcWork.left), int(mi.rcWork.right) - w));
    const int y = std::clamp(int(now.top), int(mi.rcWork.top), std::max(int(mi.rcWork.top), int(mi.rcWork.bottom) - h));
    SetWindowPos(hwnd_, nullptr, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
}

int Game::hit(int x, int y) const {
    if (x < left_ || y < top_) return -1;
    const int cx = (x - left_) / cell_, cy = (y - top_) / cell_;
    return board_.inside(cx, cy) ? board_.index(cx, cy) : -1;
}

// Cells drawn as pressed while a button is held.
bool Game::previewed(int i) const {
    if (hot_ < 0 || !leftDown_ || board_.finished()) return false;
    if (board_.at(i).open || board_.at(i).mark == Mark::Pin) return false;
    if (i == hot_) return true;
    const int w = board_.width();
    return both_ && std::abs(i % w - hot_ % w) <= 1 && std::abs(i / w - hot_ / w) <= 1;
}

void Game::paintCell(Gdiplus::Graphics& g, int i, ULONGLONG now) {
    const int w = board_.width(), x = left_ + i % w * cell_, y = top_ + i / w * cell_;
    const Cell& c = board_.at(i);
    float p = 1;  // animation progress
    if (anim_[i]) {
        p = now <= anim_[i] ? 0.f : std::min(1.f, float(now - anim_[i]) / animLen_[i]);
        if (p >= 1) anim_[i] = 0;
    }
    const Art::Id leaf = static_cast<Art::Id>(Art::Leaf0 + (i * 7 + i / w * 5) % 3);
    const float pop = p >= 1 ? 1.f : p <= 0 ? 0.f : 1 + 2.2f * std::pow(p - 1, 3.f) + 1.2f * (p - 1) * (p - 1);

    const bool shown = c.flower && (c.open || board_.state() == State::Won ||
                                    (board_.state() == State::Lost && c.mark != Mark::Pin));
    if (c.open || shown) {
        art_.draw(g, c.open && c.flower ? Art::SoilHit : Art::Soil, x, y);
        if (c.flower) {
            const Art::Id kind = static_cast<Art::Id>(Art::Flower0 + (i * 5 + i / w * 3) % 3);
            if (p <= 0) {  // not in bloom yet
                art_.draw(g, leaf, x, y);
                if (c.mark == Mark::Pin) art_.draw(g, Art::Pin, x, y);
            } else if (p >= 1) {
                art_.draw(g, kind, x, y);
            } else {
                art_.draw(g, kind, x, y, pop);
            }
        } else {
            if (c.around && p > .3f) art_.draw(g, static_cast<Art::Id>(Art::Num1 + c.around - 1), x, y);
            if (p <= 0) art_.draw(g, leaf, x, y);
            else if (p < 1) art_.draw(g, leaf, x, y, 1 - p);  // the leaves shrink away
        }
        return;
    }
    const bool hot = i == hot_ && !leftDown_ && !board_.finished();
    art_.draw(g, previewed(i) ? Art::LeafDown : hot ? Art::LeafHot : leaf, x, y);
    if (c.mark == Mark::Question) art_.draw(g, Art::Question, x, y);
    if (c.mark == Mark::Pin) {
        if (p >= 1) art_.draw(g, Art::Pin, x, y);
        else art_.draw(g, Art::Pin, x, y, pop);
        if (board_.state() == State::Lost && !c.flower) art_.draw(g, Art::Cross, x, y);
    }
}

void Game::paintHud(HDC dc, Gdiplus::Graphics& g) {
    using namespace Gdiplus;
    const Theme& th = theme(set_.night);
    RECT r;
    GetClientRect(hwnd_, &r);
    const REAL x = REAL(button_.left), y = REAL(button_.top), w = REAL(button_.right - button_.left), h = REAL(button_.bottom - button_.top);
    GraphicsPath p;
    p.AddArc(x, y, h, h, 90, 180);
    p.AddArc(x + w - h, y, h, h, 270, 180);
    p.CloseFigure();
    SolidBrush b(Color(hotButton_ ? th.panelHot : th.panel));
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.FillPath(&b, &p);
    Pen edge(Color(th.leafBottom), REAL(dip(pressButton_ ? 3 : 1)));
    g.DrawPath(&edge, &p);
    g.Flush(FlushIntentionSync);

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, th.panelText);
    const UINT line = DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS;
    SelectObject(dc, font_);
    RECT q = button_;
    InflateRect(&q, -dip(12), 0);
    if (status_.empty()) {
        DrawTextW(dc, t(T_Hint), -1, &q, line);
    } else {
        const int mid = (q.top + q.bottom) / 2;
        RECT a = {q.left, q.top + dip(3), q.right, mid + dip(1)}, c = {q.left, mid - dip(1), q.right, q.bottom - dip(3)};
        DrawTextW(dc, status_.c_str(), -1, &a, line);
        DrawTextW(dc, t(T_Again), -1, &c, line);
    }

    SetTextColor(dc, th.text);
    SelectObject(dc, big_);
    const std::wstring left = std::to_wstring(board_.flowers() - board_.pins());
    RECT a = {dip(14) + dip(30), 0, button_.left, dip(60)};
    DrawTextW(dc, left.c_str(), -1, &a, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    const int s = static_cast<int>(elapsed() / 1000);
    wchar_t clock[32];
    if (s < 3600) swprintf(clock, 32, L"%d:%02d", s / 60, s % 60);
    else swprintf(clock, 32, L"%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
    RECT c = {button_.right, 0, r.right - dip(14), dip(60)};
    DrawTextW(dc, clock, -1, &c, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
}

void Game::paintCard(HDC dc, Gdiplus::Graphics& g, ULONGLONG now) {
    using namespace Gdiplus;
    const Theme& th = theme(set_.night);
    RECT r;
    GetClientRect(hwnd_, &r);
    const float p = set_.animate ? std::min(1.f, float(now - wonAt_) / kCardMs) : 1.f;
    const float pop = 1 + 2.2f * std::pow(p - 1, 3.f) + 1.2f * (p - 1) * (p - 1);  // grows, overshoots a little, settles
    const REAL w = dip(330) * pop, h = dip(176) * pop, x = (r.right - w) / 2, y = (r.bottom - h) / 2;
    if (w < 8 || h < 8) return;
    SolidBrush veil(Color(BYTE(110 * p), 16, 40, 16)), shadow(Color(60, 0, 0, 0)), card(Color(th.panel));
    g.FillRectangle(&veil, 0, 0, int(r.right), int(r.bottom));
    auto fill = [&](Brush& b, REAL dy) {
        const REAL d = 40 * dpi_ / 96.f * pop;
        GraphicsPath q;
        q.AddArc(x, y + dy, d, d, 180, 90);
        q.AddArc(x + w - d, y + dy, d, d, 270, 90);
        q.AddArc(x + w - d, y + dy + h - d, d, d, 0, 90);
        q.AddArc(x, y + dy + h - d, d, d, 90, 90);
        q.CloseFigure();
        g.FillPath(&b, &q);
    };
    fill(shadow, REAL(dip(7)));
    fill(card, 0);
    if (p < 1) return;  // the words appear once the card has settled

    for (int i = 0; i < 5; ++i) {
        const int size = dip(i == 2 ? 46 : i % 2 ? 38 : 30), cx = r.right / 2 + (i - 2) * dip(46);
        art_.draw(g, static_cast<Art::Id>(Art::Flower0 + i % 3), cx - cell_ / 2, int(y) + dip(32) - cell_ / 2, float(size) / cell_);
    }
    FontFamily segoe(L"Segoe UI");
    GraphicsPath words;
    words.AddString(L"You Won!", -1, segoe.IsAvailable() ? &segoe : FontFamily::GenericSansSerif(), FontStyleBold, REAL(dip(46)),
                    PointF(0, 0), StringFormat::GenericTypographic());
    RectF b;
    words.GetBounds(&b);
    Matrix m;
    m.Translate((r.right - b.Width) / 2 - b.X, y + dip(62) - b.Y);
    words.Transform(&m);
    SolidBrush coral(set_.night ? Color(255, 255, 160, 140) : Color(255, 222, 78, 62));
    g.FillPath(&coral, &words);
    g.Flush(FlushIntentionSync);
    SelectObject(dc, font_);
    SetTextColor(dc, th.panelText);
    const UINT line = DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX;
    RECT a = {LONG(x), LONG(y) + dip(110), LONG(x + w), LONG(y) + dip(136)}, c = {LONG(x), LONG(y) + dip(138), LONG(x + w), LONG(y) + dip(164)};
    DrawTextW(dc, wonText_.c_str(), -1, &a, line);
    DrawTextW(dc, t(T_WonHint), -1, &c, line);
}

void Game::paint(HDC target) {
    using namespace Gdiplus;
    RECT r;
    GetClientRect(hwnd_, &r);
    if (r.right <= 0 || r.bottom <= 0) return;
    Dc back(target, r.right, r.bottom);
    {
        Graphics g(back.dc);
        const Theme& th = theme(set_.night);
        LinearGradientBrush bg(Point(0, -1), Point(0, r.bottom + 1), Color(th.backTop), Color(th.backBottom));
        g.FillRectangle(&bg, 0, 0, int(r.right), int(r.bottom));
        const ULONGLONG now = GetTickCount64();
        for (int i = 0; i < board_.size(); ++i) paintCell(g, i, now);
        if (showFocus_) art_.draw(g, Art::Focus, left_ + focus_ % board_.width() * cell_, top_ + focus_ / board_.width() * cell_);
        // Counter icon: a flower, drawn from the same sprite.
        const float want = float(dip(30));
        art_.draw(g, Art::Flower0, dip(14) + int(want - cell_) / 2, dip(30) - cell_ / 2, want / cell_);
        paintHud(back.dc, g);
        if (wonAt_ && now >= wonAt_) paintCard(back.dc, g, now);
    }
    BitBlt(target, 0, 0, r.right, r.bottom, back.dc, 0, 0, SRCCOPY);
}

void Game::applyLook() {
    if (font_) DeleteObject(font_);
    if (big_) DeleteObject(big_);
    const wchar_t* face = set_.english ? L"Segoe UI" : L"Microsoft YaHei UI";
    auto make = [&](int px, int weight) {
        return CreateFontW(-dip(px), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face);
    };
    font_ = make(14, FW_NORMAL);
    big_ = make(22, FW_SEMIBOLD);
    const BOOL dark = set_.night;
    DwmSetWindowAttribute(hwnd_, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof dark);
    SetWindowTextW(hwnd_, t(T_Title));
    rebuildMenu();
    layout();
    redraw();
}

void Game::rebuildMenu() {
    HMENU bar = CreateMenu(), game = CreatePopupMenu(), opt = CreatePopupMenu(), help = CreatePopupMenu();
    auto add = [this](HMENU m, int id, const wchar_t* s, bool on = false) {
        AppendMenuW(m, MF_STRING | (on ? MF_CHECKED : 0), id, s);
    };
    auto rule = [](HMENU m) { AppendMenuW(m, MF_SEPARATOR, 0, nullptr); };
    add(game, IDM_NEW, t(T_New));
    add(game, IDM_REPLAY, t(T_Replay));
    rule(game);
    for (int i = 0; i < 3; ++i) add(game, IDM_LEVEL0 + i, t(static_cast<Str>(T_Level0 + i)));
    add(game, IDM_CUSTOM, t(T_CustomDots));
    CheckMenuRadioItem(game, IDM_LEVEL0, IDM_CUSTOM, IDM_LEVEL0 + level_, MF_BYCOMMAND);
    rule(game);
    add(game, IDM_STATS, t(T_Stats));
    rule(game);
    add(game, IDM_EXIT, t(T_Exit));
    add(opt, IDM_SOUND, t(T_Sound), set_.sound);
    add(opt, IDM_MUSIC, t(T_Music), set_.music);
    add(opt, IDM_ANIMATE, t(T_Animate), set_.animate);
    add(opt, IDM_QUESTION, t(T_Question), set_.question);
    add(opt, IDM_CONFIRM, t(T_Confirm), set_.confirm);
    add(opt, IDM_NIGHT, t(T_Night), set_.night);
    rule(opt);
    add(opt, IDM_CHINESE, L"中文");
    add(opt, IDM_ENGLISH, L"English");
    CheckMenuRadioItem(opt, IDM_CHINESE, IDM_ENGLISH, set_.english ? IDM_ENGLISH : IDM_CHINESE, MF_BYCOMMAND);
    add(help, IDM_HELP, t(T_HowTo));
    add(help, IDM_ABOUT, t(T_About));
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(game), t(T_Game));
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(opt), t(T_Options));
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(help), t(T_Help));
    HMENU old = GetMenu(hwnd_);
    SetMenu(hwnd_, bar);
    if (old) DestroyMenu(old);
}

// ----------------------------------------------------------------- dialogs

// The clock stops while a message or dialog is in front.
int Game::message(Str body, UINT flags) {
    const bool was = running_;
    runClock(false);
    const int r = MessageBoxW(hwnd_, t(body), t(T_Title), flags);
    runClock(was);
    return r;
}

INT_PTR Game::dialog(int id, DLGPROC p) {
    const bool was = running_;
    runClock(false);
    const INT_PTR r = DialogBoxParamW(inst_, MAKEINTRESOURCEW(id), hwnd_, p, reinterpret_cast<LPARAM>(this));
    runClock(was);
    return r;
}

// Opens dialogs over the game window, but never off the screen.
void centre(HWND d) {
    RECT o, r;
    GetWindowRect(GetWindow(d, GW_OWNER), &o);
    GetWindowRect(d, &r);
    MONITORINFO mi = {};
    mi.cbSize = sizeof mi;
    GetMonitorInfoW(MonitorFromRect(&o, MONITOR_DEFAULTTONEAREST), &mi);
    const LONG w = r.right - r.left, h = r.bottom - r.top;
    const LONG x = std::max(mi.rcWork.left, std::min((o.left + o.right - w) / 2, mi.rcWork.right - w));
    const LONG y = std::max(mi.rcWork.top, std::min((o.top + o.bottom - h) / 2, mi.rcWork.bottom - h));
    SetWindowPos(d, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

INT_PTR CALLBACK Game::customProc(HWND d, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_INITDIALOG) {
        SetWindowLongPtrW(d, DWLP_USER, l);
        centre(d);
        const Game& g = *reinterpret_cast<Game*>(l);
        SetWindowTextW(d, g.t(T_Custom));
        SetDlgItemTextW(d, IDC_L1, g.t(T_Width));
        SetDlgItemTextW(d, IDC_L2, g.t(T_Height));
        SetDlgItemTextW(d, IDC_L3, g.t(T_Flowers));
        SetDlgItemTextW(d, IDOK, g.t(T_Ok));
        SetDlgItemTextW(d, IDCANCEL, g.t(T_Cancel));
        SetDlgItemInt(d, IDC_W, g.set_.customW, FALSE);
        SetDlgItemInt(d, IDC_H, g.set_.customH, FALSE);
        SetDlgItemInt(d, IDC_N, g.set_.customN, FALSE);
        for (int id : {IDC_W, IDC_H, IDC_N}) SendDlgItemMessageW(d, id, EM_LIMITTEXT, 4, 0);
        return TRUE;
    }
    if (m != WM_COMMAND) return FALSE;
    if (LOWORD(w) == IDCANCEL) EndDialog(d, 0);
    if (LOWORD(w) == IDOK) {
        Game& g = *reinterpret_cast<Game*>(GetWindowLongPtrW(d, DWLP_USER));
        // Out-of-range input is corrected to the nearest allowed value and shown before starting.
        const int in[3] = {int(GetDlgItemInt(d, IDC_W, nullptr, FALSE)), int(GetDlgItemInt(d, IDC_H, nullptr, FALSE)),
                           int(GetDlgItemInt(d, IDC_N, nullptr, FALSE))};
        const int bw = std::clamp(in[0], Board::MinW, Board::MaxW), bh = std::clamp(in[1], Board::MinH, Board::MaxH);
        const int bn = std::clamp(in[2], Board::MinFlowers, Board::maxFlowers(bw, bh));
        if (bw != in[0] || bh != in[1] || bn != in[2]) {
            SetDlgItemInt(d, IDC_W, bw, FALSE);
            SetDlgItemInt(d, IDC_H, bh, FALSE);
            SetDlgItemInt(d, IDC_N, bn, FALSE);
            MessageBeep(MB_ICONWARNING);
            return TRUE;
        }
        g.set_.customW = bw, g.set_.customH = bh, g.set_.customN = bn;
        EndDialog(d, 1);
    }
    return TRUE;
}

void Game::fillStats(HWND d) {
    const int level = static_cast<int>(SendDlgItemMessageW(d, IDC_LEVEL, CB_GETCURSEL, 0, 0));
    const Stats s = store_.loadStats(level);
    wchar_t streak[64], b[512];
    if (set_.english) swprintf(streak, 64, s.streak ? L"%d %ls in a row" : L"-", std::abs(s.streak), s.streak > 0 ? L"won" : L"lost");
    else swprintf(streak, 64, s.streak ? L"%ls %d 局" : L"-", s.streak > 0 ? L"连胜" : L"连败", std::abs(s.streak));
    swprintf(b, 512, t(T_StatsBody), s.played, s.won, s.played ? (s.won * 100 + s.played / 2) / s.played : 0, streak, s.bestWins, s.worstLosses);
    SetDlgItemTextW(d, IDC_BODY, b);
    std::wstring times = t(T_StatsTimes);
    if (s.best.empty()) times += std::wstring(L"\n") + t(T_None);
    for (size_t i = 0; i < s.best.size(); ++i)
        times += L"\n" + std::to_wstring(i + 1) + L".  " + seconds(s.best[i].ms) + L"   " + s.best[i].date;
    SetDlgItemTextW(d, IDC_TIMES, times.c_str());
    EnableWindow(GetDlgItem(d, IDC_RESET), s.played > 0);
}

INT_PTR CALLBACK Game::statsProc(HWND d, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_INITDIALOG) {
        SetWindowLongPtrW(d, DWLP_USER, l);
        centre(d);
        Game& g = *reinterpret_cast<Game*>(l);
        SetWindowTextW(d, g.set_.english ? L"Statistics" : L"统计");
        SetDlgItemTextW(d, IDC_RESET, g.t(T_Reset));
        SetDlgItemTextW(d, IDOK, g.t(T_Close));
        for (int i = 0; i < 3; ++i)
            SendDlgItemMessageW(d, IDC_LEVEL, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(g.t(static_cast<Str>(T_Level0 + i))));
        SendDlgItemMessageW(d, IDC_LEVEL, CB_SETCURSEL, g.level_ < 3 ? g.level_ : 0, 0);
        g.fillStats(d);
        return TRUE;
    }
    if (m != WM_COMMAND) return FALSE;
    Game& g = *reinterpret_cast<Game*>(GetWindowLongPtrW(d, DWLP_USER));
    if (LOWORD(w) == IDOK || LOWORD(w) == IDCANCEL) EndDialog(d, 0);
    if (LOWORD(w) == IDC_LEVEL && HIWORD(w) == CBN_SELCHANGE) g.fillStats(d);
    if (LOWORD(w) == IDC_RESET && MessageBoxW(d, g.t(T_AskReset), g.t(T_Title), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) {
        g.store_.saveStats(static_cast<int>(SendDlgItemMessageW(d, IDC_LEVEL, CB_GETCURSEL, 0, 0)), Stats{});
        g.fillStats(d);
        SetFocus(GetDlgItem(d, IDOK));
    }
    return TRUE;
}

// ------------------------------------------------------------------- input

void Game::command(int id) {
    auto toggle = [&](bool& v) {
        v = !v;
        store_.saveSettings(set_);
        applyLook();
    };
    switch (id) {
        case IDM_NEW: if (mayAbandon()) start(level_); break;
        case IDM_REPLAY: replay(); break;
        case IDM_STATS: dialog(IDD_STATS, statsProc); break;
        case IDM_EXIT: SendMessageW(hwnd_, WM_CLOSE, 0, 0); break;
        case IDM_LEVEL0: case IDM_LEVEL0 + 1: case IDM_LEVEL0 + 2:
            if (mayAbandon()) start(id - IDM_LEVEL0);
            break;
        case IDM_CUSTOM: if (dialog(IDD_CUSTOM, customProc) && mayAbandon()) start(3); break;
        case IDM_SOUND: toggle(set_.sound); break;
        case IDM_MUSIC: toggle(set_.music); setMusic(set_.music); break;
        case IDM_ANIMATE:
            toggle(set_.animate);
            std::fill(anim_.begin(), anim_.end(), 0);
            break;
        case IDM_QUESTION: toggle(set_.question); break;
        case IDM_CONFIRM: toggle(set_.confirm); break;
        case IDM_NIGHT: toggle(set_.night); break;
        case IDM_CHINESE: case IDM_ENGLISH:
            if (set_.english != (id == IDM_ENGLISH)) toggle(set_.english);
            break;
        case IDM_HELP: message(T_HowToBody, MB_OK); break;
        case IDM_ABOUT: message(T_AboutBody, MB_OK); break;
    }
}

void Game::key(WPARAM k) {
    const int w = board_.width(), h = board_.height();
    int x = focus_ % w, y = focus_ / w;
    if (cardShown() && k != VK_SPACE) {
        wonAt_ = 0;
        redraw();
        return;
    }
    switch (k) {
        case VK_LEFT: x = std::max(0, x - 1); break;
        case VK_RIGHT: x = std::min(w - 1, x + 1); break;
        case VK_UP: y = std::max(0, y - 1); break;
        case VK_DOWN: y = std::min(h - 1, y + 1); break;
        case VK_SPACE:
            if (board_.finished()) start(level_);
            else if (showFocus_) openOrChord(focus_);
            break;
        case 'F': if (showFocus_) mark(focus_); break;
        default: return;
    }
    focus_ = board_.index(x, y);
    showFocus_ = true;
    redraw();
}

LRESULT Game::handle(UINT m, WPARAM w, LPARAM l) {
    const int mx = GET_X_LPARAM(l), my = GET_Y_LPARAM(l);
    switch (m) {
        case WM_MOUSEMOVE: {
            if (!tracking_) {
                TRACKMOUSEEVENT e = {sizeof e, TME_LEAVE, hwnd_, 0};
                tracking_ = TrackMouseEvent(&e);
            }
            const int i = hit(mx, my);
            const bool b = PtInRect(&button_, POINT{mx, my});
            if (i != hot_ || b != hotButton_) hot_ = i, hotButton_ = b, redraw();
            return 0;
        }
        case WM_MOUSELEAVE:
            tracking_ = hotButton_ = false;
            hot_ = -1;
            redraw();
            return 0;
        case WM_LBUTTONDBLCLK:
        case WM_LBUTTONDOWN: {
            const POINT p = {mx, my};
            showFocus_ = false;
            if (cardShown() && !PtInRect(&button_, p)) {
                wonAt_ = 0;
                redraw();
                return 0;
            }
            hot_ = hit(mx, my);
            SetCapture(hwnd_);
            if (PtInRect(&button_, p)) {
                pressButton_ = true;
            } else if (m == WM_LBUTTONDBLCLK && hot_ >= 0 && board_.at(hot_).open) {
                openOrChord(hot_);
            } else {
                leftDown_ = true;
                if (rightDown_) both_ = true;
            }
            redraw();
            return 0;
        }
        case WM_RBUTTONDBLCLK:
        case WM_RBUTTONDOWN:
            showFocus_ = false;
            hot_ = hit(mx, my);
            rightDown_ = true;
            SetCapture(hwnd_);
            if (leftDown_) both_ = true;
            else mark(hot_);
            redraw();
            return 0;
        case WM_MBUTTONDOWN: {
            const int i = hit(mx, my);
            if (i >= 0 && board_.at(i).open) openOrChord(i);
            return 0;
        }
        case WM_LBUTTONUP:
        case WM_RBUTTONUP: {
            const bool isLeft = m == WM_LBUTTONUP, wasLeft = leftDown_, wasBoth = both_, wasButton = pressButton_;
            // Releasing either button ends a two-button press; the other release then does nothing.
            if (isLeft || wasBoth) leftDown_ = false;
            if (!isLeft || wasBoth) rightDown_ = false;
            both_ = false;
            if (isLeft) pressButton_ = false;
            if (!leftDown_ && !rightDown_ && !pressButton_) ReleaseCapture();
            const int i = hit(mx, my);
            redraw();
            if (isLeft && wasButton) {
                if (PtInRect(&button_, POINT{mx, my})) command(IDM_NEW);
            } else if (i >= 0 && wasBoth) {
                if (board_.at(i).open) openOrChord(i);
            } else if (i >= 0 && isLeft && wasLeft && !board_.at(i).open) {
                openOrChord(i);
            }
            return 0;
        }
        case WM_CAPTURECHANGED:
            // Capturing again for the second button also lands here; keep the first button's state.
            if (reinterpret_cast<HWND>(l) == hwnd_) return 0;
            leftDown_ = rightDown_ = both_ = pressButton_ = false;
            redraw();
            return 0;
        case WM_KEYDOWN: key(w); return 0;
        case WM_COMMAND: command(LOWORD(w)); return 0;
        case WM_TIMER:
            if (w == kFrameTimer) {
                if (GetTickCount64() > animEnd_) KillTimer(hwnd_, kFrameTimer);
                redraw();
            } else if (running_) {
                redraw();
            }
            return 0;
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            paint(BeginPaint(hwnd_, &ps));
            EndPaint(hwnd_, &ps);
            return 0;
        }
        case WM_SIZE:
            setMusic(set_.music && w != SIZE_MINIMIZED);
            if (w == SIZE_MINIMIZED) {
                runClock(false);
            } else {
                if (board_.state() == State::Playing) runClock(true);
                layout();
                redraw();
            }
            return 0;
        case WM_GETMINMAXINFO: {
            auto* i = reinterpret_cast<MINMAXINFO*>(l);
            i->ptMinTrackSize = {dip(400), dip(360)};
            return 0;
        }
        case WM_DPICHANGED: {
            dpi_ = HIWORD(w);
            const RECT& r = *reinterpret_cast<RECT*>(l);
            SetWindowPos(hwnd_, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
            applyLook();
            return 0;
        }
        case WM_ENDSESSION:
            if (w) quit();
            return 0;
        case WM_CLOSE:
            quit();
            DestroyWindow(hwnd_);
            return 0;
        case WM_DESTROY:
            closeSound();
            art_.clear();
            DeleteObject(font_);
            DeleteObject(big_);
            Gdiplus::GdiplusShutdown(gdiplus_);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd_, m, w, l);
}

LRESULT CALLBACK Game::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    auto* g = reinterpret_cast<Game*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    return g ? g->handle(m, w, l) : DefWindowProcW(h, m, w, l);
}

bool Game::create(HINSTANCE inst, int show) {
    inst_ = inst;
    Gdiplus::GdiplusStartupInput in;
    if (Gdiplus::GdiplusStartup(&gdiplus_, &in, nullptr) != Gdiplus::Ok) return false;
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof wc;
    wc.style = CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = proc;
    wc.hInstance = inst;
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(IDI_APP));
    wc.hIconSm = static_cast<HICON>(LoadImageW(inst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
                                               GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0));
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"PetalPatchWindow";
    if (!RegisterClassExW(&wc)) return false;

    set_ = store_.loadSettings();
    hwnd_ = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 420, 480,
                            nullptr, nullptr, inst, nullptr);
    if (!hwnd_) return false;
    dpi_ = GetDpiForWindow(hwnd_);

    int level = 0, ms = 0;
    const std::string saved = store_.loadGame(level, ms);
    const Level l = set_.level < 3 ? kLevels[set_.level] : Level{set_.customW, set_.customH, set_.customN};
    level_ = set_.level;
    board_.reset(l.w, l.h, l.n);
    if (!saved.empty() && board_.load(saved)) level_ = level, ms_ = ms;
    anim_.assign(board_.size(), 0);
    animLen_.assign(board_.size(), 0);
    focus_ = board_.index(board_.width() / 2, board_.height() / 2);

    SetWindowLongPtrW(hwnd_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    applyLook();
    const RECT& r = set_.window;
    if (r.right > r.left && r.bottom > r.top && MonitorFromRect(&r, MONITOR_DEFAULTTONULL))
        SetWindowPos(hwnd_, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER);
    else
        fitWindow(dip(38));
    SetTimer(hwnd_, kClockTimer, 200, nullptr);
    ShowWindow(hwnd_, show);
    UpdateWindow(hwnd_);
    return true;
}
}  // namespace

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    // One copy at a time, so two windows never fight over the saved game.
    HANDLE mutex = CreateMutexW(nullptr, FALSE, L"PetalPatchSingleInstance");
    if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND other = FindWindowW(L"PetalPatchWindow", nullptr)) {
            if (IsIconic(other)) ShowWindow(other, SW_RESTORE);
            SetForegroundWindow(other);
        }
        return 0;
    }
    INITCOMMONCONTROLSEX icc = {sizeof icc, ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc);
    Game game;
    if (!game.create(inst, show)) return 1;
    ACCEL keys[] = {{FVIRTKEY, VK_F1, IDM_HELP}, {FVIRTKEY, VK_F2, IDM_NEW}, {FVIRTKEY, VK_F4, IDM_STATS},
                    {FVIRTKEY | FCONTROL, 'R', IDM_REPLAY}};
    HACCEL accel = CreateAcceleratorTableW(keys, 4);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (TranslateAcceleratorW(game.window(), accel, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    DestroyAcceleratorTable(accel);
    return 0;
}
