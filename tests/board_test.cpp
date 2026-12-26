#include "../src/board.h"

#include <cstdio>
#include <cstdlib>

#define CHECK(x) \
    do { if (!(x)) { std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #x); std::exit(1); } } while (0)

static int openCount(const Board& b) {
    int n = 0;
    for (int i = 0; i < b.size(); ++i) n += b.at(i).open;
    return n;
}

static void firstClickIsSafe() {
    std::mt19937 rng(1);
    for (int t = 0; t < 3000; ++t) {
        Board b;
        b.reset(8 + t % 20, 8 + t % 9, 10 + t % 30);
        const int x = t % b.width(), y = (t / 7) % b.height();
        auto opened = b.open(x, y, rng);
        CHECK(b.state() != State::Lost);
        CHECK(!opened.empty());
        int flowers = 0;
        for (int i = 0; i < b.size(); ++i) flowers += b.at(i).flower;
        CHECK(flowers == b.flowers());
        CHECK(b.at(x, y).around == 0);
        CHECK(opened.size() >= 4);
    }
}

// Every cell of every allowed board size, at the highest flower count.
static void firstClickAlwaysOpensBlankArea() {
    std::mt19937 rng(9);
    for (int w = Board::MinW; w <= Board::MaxW; w += 4)
        for (int h = Board::MinH; h <= Board::MaxH; h += 4)
            for (int i = 0; i < w * h; ++i) {
                Board b;
                b.reset(w, h, 9999);
                const auto opened = b.open(i % w, i / w, rng);
                CHECK(b.at(i).open && !b.at(i).flower && b.at(i).around == 0);
                CHECK(opened.size() >= 4 && b.state() != State::Lost);
            }
}

static void replayStartsWithTheSameBlankArea() {
    std::mt19937 rng(10);
    for (int t = 0; t < 500; ++t) {
        Board b;
        b.reset(18, 14, 40);
        auto first = b.open(t % 18, t % 14, rng);
        const int start = first[0];
        while (!b.finished()) b.open(rng() % 18, rng() % 14, rng);
        const auto again = b.replay();
        CHECK(again == first && again[0] == start && b.at(start).around == 0);
        CHECK(b.isReplay() && b.state() == State::Playing);
        Board c;  // and still after closing and reopening the game
        CHECK(c.load(b.save()) && c.replay() == first);
    }
}

static void fullestBoardStillSafe() {
    std::mt19937 rng(2);
    for (int t = 0; t < 300; ++t) {
        Board b;
        b.reset(8, 8, 9999);
        CHECK(b.flowers() == 49);
        b.open(t % 8, t / 8 % 8, rng);
        CHECK(b.state() != State::Lost);
    }
}

static const std::vector<std::string> kLayout = {
    "*.......", "........", "........", "........",
    "........", "........", "........", ".......*"};

static void floodAndWin() {
    std::mt19937 rng(3);
    Board b;
    b.setLayout(kLayout);
    auto opened = b.open(4, 4, rng);
    CHECK(opened.size() == 62);
    CHECK(b.state() == State::Won);
    CHECK(b.at(0, 0).mark == Mark::Pin && b.pins() == 2);
    CHECK(!b.cycleMark(0, 0, true));
    CHECK(b.open(0, 0, rng).empty());
}

static void loseAndReplay() {
    std::mt19937 rng(4);
    Board b;
    b.setLayout(kLayout);
    b.open(7, 7, rng);
    CHECK(b.state() == State::Lost && b.steppedAt() == 63);
    b.replay();
    CHECK(b.isReplay() && b.state() == State::Ready && openCount(b) == 0);
    CHECK(b.at(0, 0).flower && b.at(7, 7).flower);
}

static void pinBlocksOpenAndFlood() {
    std::mt19937 rng(5);
    Board b;
    b.setLayout(kLayout);
    CHECK(b.cycleMark(3, 3, true));
    CHECK(b.open(3, 3, rng).empty());
    b.open(5, 5, rng);
    CHECK(!b.at(3, 3).open && b.state() == State::Playing);
    CHECK(b.cycleMark(3, 3, true) && b.at(3, 3).mark == Mark::Question);
    b.open(3, 3, rng);
    CHECK(b.state() == State::Won);
}

static void chording() {
    std::mt19937 rng(6);
    Board b;
    b.setLayout({"*..*....", "........", "........", "........",
                 "........", "........", "........", "........"});
    b.open(1, 0, rng);
    CHECK(b.at(1, 0).around == 1 && openCount(b) == 1);
    CHECK(b.chord(1, 0).empty());  // not enough pins
    b.cycleMark(0, 0, false);
    CHECK(!b.chord(1, 0).empty());
    CHECK(b.state() != State::Lost);

    b.replay();
    b.open(1, 0, rng);
    b.cycleMark(1, 1, false);  // wrong pin
    b.chord(1, 0);
    CHECK(b.state() == State::Lost && b.steppedAt() == 0);
}

static void saveLoad() {
    std::mt19937 rng(7);
    for (int t = 0; t < 500; ++t) {
        Board a, b;
        a.reset(18, 14, 40);
        if (t % 5) a.open(t % 18, t % 14, rng);
        a.cycleMark(0, 0, true);
        if (a.finished()) continue;
        CHECK(b.load(a.save()));
        CHECK(b.save() == a.save() && b.state() == a.state());
        for (int i = 0; i < a.size(); ++i) CHECK(a.at(i).around == b.at(i).around);
    }
    Board c;
    const auto before = c.save();
    std::string good;
    { Board a; a.reset(8, 8, 9); a.open(0, 0, rng); good = a.save(); }
    for (std::string bad : {std::string(), std::string("hello"), good.substr(0, good.size() - 1),
                            good + "a", "2" + good.substr(1), std::string("1 999 999 5 1 0 aaaa")})
        CHECK(!c.load(bad));
    CHECK(c.save() == before);
}

static void randomPlayoutsAlwaysEnd() {
    std::mt19937 rng(8);
    int won = 0, lost = 0;
    for (int t = 0; t < 2000; ++t) {
        Board b;
        b.reset(10, 10, t % 2 ? 12 : 5);
        while (!b.finished()) b.open(rng() % 10, rng() % 10, rng);
        if (b.state() == State::Won) {
            ++won;
            CHECK(openCount(b) == b.size() - b.flowers());
        } else {
            ++lost;
            CHECK(b.at(b.steppedAt()).flower);
        }
    }
    CHECK(won > 0 && lost > 0);
}

int main() {
    firstClickIsSafe();
    firstClickAlwaysOpensBlankArea();
    replayStartsWithTheSameBlankArea();
    fullestBoardStillSafe();
    floodAndWin();
    loseAndReplay();
    pinBlocksOpenAndFlood();
    chording();
    saveLoad();
    randomPlayoutsAlwaysEnd();
    std::puts("all board tests passed");
}
