// Settings, statistics and the unfinished game, kept in
// %APPDATA%\PetalPatch\petal-patch.ini
#pragma once
#include <string>
#include <vector>

#include "win.h"

struct Settings {
    int level = 0;  // 0..2 presets, 3 custom
    int customW = 20, customH = 14, customN = 50;
    bool sound = true, music = true, animate = true, question = false, confirm = true, night = false;
    bool english = false;
    RECT window = {};  // empty: let Windows choose
};

struct Record { int ms = 0; std::wstring date; };

struct Stats {
    int played = 0, won = 0;
    int streak = 0;  // positive: wins in a row, negative: losses in a row
    int bestWins = 0, worstLosses = 0;
    std::vector<Record> best;  // fastest first, at most 5

    // Returns true for a new fastest time.
    bool win(int ms, const std::wstring& date);
    void lose();
};

class Store {
public:
    Store();
    Settings loadSettings() const;
    void saveSettings(const Settings& s) const;
    Stats loadStats(int level) const;
    void saveStats(int level, const Stats& s) const;
    std::string loadGame(int& level, int& ms) const;
    void saveGame(const std::string& board, int level, int ms) const;  // empty board: forget it

private:
    std::wstring get(const wchar_t* section, const wchar_t* key) const;
    int num(const wchar_t* section, const wchar_t* key, int fallback) const;
    void put(const wchar_t* section, const wchar_t* key, const std::wstring& value) const;
    void put(const wchar_t* section, const wchar_t* key, int value) const { put(section, key, std::to_wstring(value)); }
    std::wstring path_;
};
