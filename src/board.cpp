#include "board.h"

#include <algorithm>
#include <sstream>

template <class F> void Board::neighbours(int i, F f) const {
    const int x = i % w_, y = i / w_;
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
            if ((dx || dy) && inside(x + dx, y + dy)) f(index(x + dx, y + dy));
}

void Board::reset(int w, int h, int flowers) {
    w_ = std::clamp(w, MinW, MaxW);
    h_ = std::clamp(h, MinH, MaxH);
    n_ = std::clamp(flowers, MinFlowers, maxFlowers(w_, h_));
    cells_.assign(size(), Cell{});
    placed_ = replay_ = false;
    stepped_ = start_ = -1;
    state_ = State::Ready;
}

std::vector<int> Board::replay() {
    for (Cell& c : cells_) {
        c.open = false;
        c.mark = Mark::None;
    }
    replay_ = placed_;
    stepped_ = -1;
    state_ = State::Ready;
    std::vector<int> opened;
    if (start_ >= 0) {
        flood(start_, opened);
        settle(opened);
    }
    return opened;
}

void Board::place(int safe, std::mt19937& rng) {
    std::vector<char> keep(size(), 0);
    keep[safe] = 1;
    neighbours(safe, [&](int j) { keep[j] = 1; });
    std::vector<int> pool;
    for (int i = 0; i < size(); ++i)
        if (!keep[i]) pool.push_back(i);
    std::shuffle(pool.begin(), pool.end(), rng);
    for (int k = 0; k < n_; ++k) cells_[pool[k]].flower = true;
    count();
    placed_ = true;
}

void Board::count() {
    for (int i = 0; i < size(); ++i) {
        int c = 0;
        neighbours(i, [&](int j) { c += cells_[j].flower; });
        cells_[i].around = static_cast<uint8_t>(c);
    }
}

void Board::flood(int start, std::vector<int>& opened) {
    if (cells_[start].open || cells_[start].mark == Mark::Pin) return;
    size_t head = opened.size();
    auto push = [&](int i) {
        cells_[i].open = true;
        cells_[i].mark = Mark::None;
        opened.push_back(i);
    };
    push(start);
    if (cells_[start].flower) {
        if (stepped_ < 0) stepped_ = start;
        return;
    }
    for (; head < opened.size(); ++head) {
        if (cells_[opened[head]].around || cells_[opened[head]].flower) continue;
        neighbours(opened[head], [&](int j) {
            if (!cells_[j].open && cells_[j].mark != Mark::Pin) push(j);
        });
    }
}

void Board::settle(std::vector<int>& opened) {
    if (opened.empty()) return;
    if (stepped_ >= 0) {
        state_ = State::Lost;
        return;
    }
    const auto open = std::count_if(cells_.begin(), cells_.end(), [](const Cell& c) { return c.open; });
    if (open == size() - n_) {
        state_ = State::Won;
        for (Cell& c : cells_)
            if (c.flower) c.mark = Mark::Pin;
    } else {
        state_ = State::Playing;
    }
}

std::vector<int> Board::open(int x, int y, std::mt19937& rng) {
    std::vector<int> opened;
    if (finished() || !inside(x, y)) return opened;
    const int i = index(x, y);
    if (cells_[i].open || cells_[i].mark == Mark::Pin) return opened;
    if (!placed_) {
        place(i, rng);
        start_ = i;
    }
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
    neighbours(i, [&](int j) { marked += cells_[j].mark == Mark::Pin; });
    if (marked != cells_[i].around) return opened;
    neighbours(i, [&](int j) { flood(j, opened); });
    settle(opened);
    return opened;
}

bool Board::cycleMark(int x, int y, bool allowQuestion) {
    if (finished() || !inside(x, y)) return false;
    Cell& c = cells_[index(x, y)];
    if (c.open) return false;
    if (c.mark == Mark::None) c.mark = Mark::Pin;
    else if (c.mark == Mark::Pin && allowQuestion) c.mark = Mark::Question;
    else c.mark = Mark::None;
    return true;
}

int Board::pins() const {
    return static_cast<int>(
        std::count_if(cells_.begin(), cells_.end(), [](const Cell& c) { return c.mark == Mark::Pin; }));
}

// "1 w h n placed replay start <cells>", one letter per cell: 'a' + flower + 2*open + 4*mark
std::string Board::save() const {
    std::ostringstream o;
    o << "1 " << w_ << ' ' << h_ << ' ' << n_ << ' ' << placed_ << ' ' << replay_ << ' ' << start_ << ' ';
    for (const Cell& c : cells_)
        o << static_cast<char>('a' + c.flower + 2 * c.open + 4 * static_cast<int>(c.mark));
    return o.str();
}

bool Board::load(const std::string& text) {
    std::istringstream in(text);
    int version = 0, w = 0, h = 0, n = 0, start = -1;
    bool placed = false, replay = false;
    std::string body;
    if (!(in >> version >> w >> h >> n >> placed >> replay >> start >> body) || version != 1) return false;
    if (w < MinW || w > MaxW || h < MinH || h > MaxH || n < MinFlowers || n > maxFlowers(w, h)) return false;
    if (static_cast<int>(body.size()) != w * h) return false;
    std::vector<Cell> cells(body.size());
    int flowers = 0, open = 0;
    for (size_t i = 0; i < body.size(); ++i) {
        const int v = body[i] - 'a';
        if (v < 0 || v > 11) return false;
        cells[i].flower = v & 1;
        cells[i].open = v & 2;
        cells[i].mark = static_cast<Mark>(v >> 2);
        if (cells[i].open && (cells[i].flower || cells[i].mark != Mark::None)) return false;
        flowers += cells[i].flower;
        open += cells[i].open;
    }
    if (start < -1 || start >= w * h || (start >= 0 && (!placed || cells[start].flower))) return false;
    // Only unfinished games are ever saved.
    if (flowers != (placed ? n : 0) || (open && !placed) || open >= w * h - n) return false;
    w_ = w, h_ = h, n_ = n;
    placed_ = placed, replay_ = replay;
    stepped_ = -1;
    start_ = start;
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
        if (rows[i / w_][i % w_] == '*') cells_[i].flower = true, ++n_;
    count();
    placed_ = true;
    replay_ = false;
    stepped_ = start_ = -1;
    state_ = State::Ready;
}
