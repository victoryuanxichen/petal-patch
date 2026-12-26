// Pure game rules. No platform code, so it can be unit-tested anywhere.
#pragma once
#include <cstdint>
#include <random>
#include <string>
#include <vector>

enum class Mark : uint8_t { None, Pin, Question };
enum class State : uint8_t { Ready, Playing, Won, Lost };

struct Cell {
    bool flower = false;
    bool open = false;
    Mark mark = Mark::None;
    uint8_t around = 0;  // flowers in the 8 neighbouring cells
};

class Board {
public:
    static constexpr int MinW = 8, MaxW = 40, MinH = 8, MaxH = 24, MinFlowers = 5;
    // Always leaves room for the first cell and its eight neighbours to stay empty.
    static int maxFlowers(int w, int h) { return (w - 1) * (h - 1); }

    Board() { reset(10, 10, 12); }

    // Starts an empty board. Flowers are placed on the first open().
    void reset(int w, int h, int flowers);
    // Same flower layout, everything covered again except the blank area the game first
    // opened with, so a replay never starts with a guess. Returns the cells it opened.
    std::vector<int> replay();

    // Each action returns the indices of the cells it opened.
    std::vector<int> open(int x, int y, std::mt19937& rng);
    std::vector<int> chord(int x, int y);
    // Cycles none -> pin -> (question) -> none. Returns false if nothing changed.
    bool cycleMark(int x, int y, bool allowQuestion);

    int width() const { return w_; }
    int height() const { return h_; }
    int flowers() const { return n_; }
    int pins() const;
    int size() const { return w_ * h_; }
    State state() const { return state_; }
    bool finished() const { return state_ == State::Won || state_ == State::Lost; }
    bool isReplay() const { return replay_; }
    bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < w_ && y < h_; }
    int index(int x, int y) const { return y * w_ + x; }
    const Cell& at(int x, int y) const { return cells_[index(x, y)]; }
    const Cell& at(int i) const { return cells_[i]; }
    int steppedAt() const { return stepped_; }  // cell that ended the game, or -1

    std::string save() const;
    // Leaves the board untouched and returns false when the text is not valid.
    bool load(const std::string& text);

    // Fixed layout, for tests. '*' is a flower.
    void setLayout(const std::vector<std::string>& rows);

private:
    template <class F> void neighbours(int i, F f) const;
    void place(int safe, std::mt19937& rng);
    void count();
    void flood(int start, std::vector<int>& opened);
    void settle(std::vector<int>& opened);

    int w_ = 0, h_ = 0, n_ = 0, stepped_ = -1;
    int start_ = -1;  // first cell opened, or -1
    bool placed_ = false, replay_ = false;
    State state_ = State::Ready;
    std::vector<Cell> cells_;
};
