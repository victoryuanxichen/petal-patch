#include "board.h"

#include <algorithm>
#include <sstream>

template <class F> void Board::neighbours(int i, F f) const {
    const int x = i % w_, y = i / w_;
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
            if ((dx || dy) && inside(x + dx, y + dy)) f(index(x + dx, y + dy));
}

void Board::reset(int w, int h, int urchins) {
    w_ = std::clamp(w, MinW, MaxW);
    h_ = std::clamp(h, MinH, MaxH);
    n_ = std::clamp(urchins, MinUrchins, maxUrchins(w_, h_));
    cells_.assign(size(), Cell{});
    placed_ = replay_ = false;
    stung_ = -1;
    state_ = State::Ready;
}

void Board::replay() {
    for (Cell& c : cells_) {
        c.open = false;
        c.mark = Mark::None;
    }
    replay_ = placed_;
    stung_ = -1;
    state_ = State::Ready;
}

void Board::place(int safe, std::mt19937& rng) {
    std::vector<char> keep(size(), 0);
    keep[safe] = 1;
    neighbours(safe, [&](int j) { keep[j] = 1; });
    // Dense boards cannot spare the whole neighbourhood; then only the cell itself is safe.
    if (size() - std::count(keep.begin(), keep.end(), 1) < n_) {
        std::fill(keep.begin(), keep.end(), 0);
        keep[safe] = 1;
    }
    std::vector<int> pool;
    for (int i = 0; i < size(); ++i)
        if (!keep[i]) pool.push_back(i);
    std::shuffle(pool.begin(), pool.end(), rng);
    for (int k = 0; k < n_; ++k) cells_[pool[k]].urchin = true;
    count();
    placed_ = true;
}

void Board::count() {
    for (int i = 0; i < size(); ++i) {
        int c = 0;
        neighbours(i, [&](int j) { c += cells_[j].urchin; });
        cells_[i].around = static_cast<uint8_t>(c);
    }
}

void Board::flood(int start, std::vector<int>& opened) {
    if (cells_[start].open || cells_[start].mark == Mark::Buoy) return;
    size_t head = opened.size();
    auto push = [&](int i) {
        cells_[i].open = true;
        cells_[i].mark = Mark::None;
        opened.push_back(i);
    };
    push(start);
    if (cells_[start].urchin) {
        if (stung_ < 0) stung_ = start;
        return;
    }
    for (; head < opened.size(); ++head) {
        if (cells_[opened[head]].around || cells_[opened[head]].urchin) continue;
        neighbours(opened[head], [&](int j) {
            if (!cells_[j].open && cells_[j].mark != Mark::Buoy) push(j);
        });
    }
}

void Board::settle(std::vector<int>& opened) {
    if (opened.empty()) return;
    if (stung_ >= 0) {
        state_ = State::Lost;
        return;
    }
    const auto open = std::count_if(cells_.begin(), cells_.end(), [](const Cell& c) { return c.open; });
    if (open == size() - n_) {
        state_ = State::Won;
        for (Cell& c : cells_)
            if (c.urchin) c.mark = Mark::Buoy;
    } else {
        state_ = State::Playing;
    }
}

std::vector<int> Board::open(int x, int y, std::mt19937& rng) {
    std::vector<int> opened;
    if (finished() || !inside(x, y)) return opened;
    const int i = index(x, y);
    if (cells_[i].open || cells_[i].mark == Mark::Buoy) return opened;
    if (!placed_) place(i, rng);
    flood(i, opened);
    settle(opened);
    return opened;
}

std::vector<int> Board::chord(int x, int y) {
    std::vector<int> opened;
    if (finished() || !inside(x, y)) return opened;
    const int i = index(x, y);
    if (!cells_[i].open || !cells_[i].around) return opened;
    int marked = 0;
    neighbours(i, [&](int j) { marked += cells_[j].mark == Mark::Buoy; });
    if (marked != cells_[i].around) return opened;
    neighbours(i, [&](int j) { flood(j, opened); });
    settle(opened);
    return opened;
}

bool Board::cycleMark(int x, int y, bool allowQuestion) {
    if (finished() || !inside(x, y)) return false;
    Cell& c = cells_[index(x, y)];
    if (c.open) return false;
    if (c.mark == Mark::None) c.mark = Mark::Buoy;
    else if (c.mark == Mark::Buoy && allowQuestion) c.mark = Mark::Question;
    else c.mark = Mark::None;
    return true;
}

int Board::buoys() const {
    return static_cast<int>(
        std::count_if(cells_.begin(), cells_.end(), [](const Cell& c) { return c.mark == Mark::Buoy; }));
}

// "1 w h n placed replay <cells>", one letter per cell: 'a' + urchin + 2*open + 4*mark
std::string Board::save() const {
    std::ostringstream o;
    o << "1 " << w_ << ' ' << h_ << ' ' << n_ << ' ' << placed_ << ' ' << replay_ << ' ';
    for (const Cell& c : cells_)
        o << static_cast<char>('a' + c.urchin + 2 * c.open + 4 * static_cast<int>(c.mark));
    return o.str();
}

bool Board::load(const std::string& text) {
    std::istringstream in(text);
    int version = 0, w = 0, h = 0, n = 0;
    bool placed = false, replay = false;
    std::string body;
    if (!(in >> version >> w >> h >> n >> placed >> replay >> body) || version != 1) return false;
    if (w < MinW || w > MaxW || h < MinH || h > MaxH || n < MinUrchins || n > maxUrchins(w, h)) return false;
    if (static_cast<int>(body.size()) != w * h) return false;
    std::vector<Cell> cells(body.size());
    int urchins = 0, open = 0;
    for (size_t i = 0; i < body.size(); ++i) {
        const int v = body[i] - 'a';
        if (v < 0 || v > 11) return false;
        cells[i].urchin = v & 1;
        cells[i].open = v & 2;
        cells[i].mark = static_cast<Mark>(v >> 2);
        if (cells[i].open && (cells[i].urchin || cells[i].mark != Mark::None)) return false;
        urchins += cells[i].urchin;
        open += cells[i].open;
    }
    // Only unfinished games are ever saved.
    if (urchins != (placed ? n : 0) || (open && !placed) || open >= w * h - n) return false;
    w_ = w, h_ = h, n_ = n;
    placed_ = placed, replay_ = replay;
    stung_ = -1;
    cells_ = std::move(cells);
    count();
    state_ = open ? State::Playing : State::Ready;
    return true;
}

void Board::setLayout(const std::vector<std::string>& rows) {
    h_ = static_cast<int>(rows.size());
    w_ = static_cast<int>(rows[0].size());
    cells_.assign(size(), Cell{});
    n_ = 0;
    for (int i = 0; i < size(); ++i)
        if (rows[i / w_][i % w_] == '*') cells_[i].urchin = true, ++n_;
    count();
    placed_ = true;
    replay_ = false;
    stung_ = -1;
    state_ = State::Ready;
}
