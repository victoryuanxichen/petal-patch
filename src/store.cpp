#include "store.h"

#include <shlobj.h>

bool Stats::win(int ms, const std::wstring& date) {
    ++played, ++won;
    streak = std::max(streak, 0) + 1;
    bestWins = std::max(bestWins, streak);
    auto it = std::upper_bound(best.begin(), best.end(), ms, [](int t, const Record& r) { return t < r.ms; });
    const bool first = it == best.begin();
    best.insert(it, Record{ms, date});
    if (best.size() > 5) best.resize(5);
    return first;
}

void Stats::lose() {
    ++played;
    streak = std::min(streak, 0) - 1;
    worstLosses = std::max(worstLosses, -streak);
}

Store::Store() {
    wchar_t dir[MAX_PATH] = L".";
    SHGetFolderPathW(nullptr, CSIDL_APPDATA | CSIDL_FLAG_CREATE, nullptr, 0, dir);
    path_ = std::wstring(dir) + L"\\PetalPatch";
    CreateDirectoryW(path_.c_str(), nullptr);
    path_ += L"\\petal-patch.ini";
}

std::wstring Store::get(const wchar_t* section, const wchar_t* key) const {
    wchar_t buf[4096];
    const DWORD n = GetPrivateProfileStringW(section, key, L"", buf, 4096, path_.c_str());
    return std::wstring(buf, n);
}

int Store::num(const wchar_t* section, const wchar_t* key, int fallback) const {
    return static_cast<int>(GetPrivateProfileIntW(section, key, fallback, path_.c_str()));
}

void Store::put(const wchar_t* section, const wchar_t* key, const std::wstring& value) const {
    WritePrivateProfileStringW(section, key, value.c_str(), path_.c_str());
}

Settings Store::loadSettings() const {
    Settings s;
    const wchar_t* k = L"settings";
    s.level = std::clamp(num(k, L"level", 0), 0, 3);
    s.customW = num(k, L"customW", s.customW);
    s.customH = num(k, L"customH", s.customH);
    s.customN = num(k, L"customN", s.customN);
    s.sound = num(k, L"sound", s.sound);
    s.music = num(k, L"music", s.music);
    s.animate = num(k, L"animate", s.animate);
    s.question = num(k, L"question", s.question);
    s.confirm = num(k, L"confirm", s.confirm);
    s.night = num(k, L"night", s.night);
    s.english = num(k, L"english", PRIMARYLANGID(GetUserDefaultUILanguage()) != LANG_CHINESE);
    s.window = {num(k, L"left", 0), num(k, L"top", 0), num(k, L"right", 0), num(k, L"bottom", 0)};
    return s;
}

void Store::saveSettings(const Settings& s) const {
    const wchar_t* k = L"settings";
    put(k, L"level", s.level);
    put(k, L"customW", s.customW);
    put(k, L"customH", s.customH);
    put(k, L"customN", s.customN);
    put(k, L"sound", s.sound);
    put(k, L"music", s.music);
    put(k, L"animate", s.animate);
    put(k, L"question", s.question);
    put(k, L"confirm", s.confirm);
    put(k, L"night", s.night);
    put(k, L"english", s.english);
    put(k, L"left", s.window.left);
    put(k, L"top", s.window.top);
    put(k, L"right", s.window.right);
    put(k, L"bottom", s.window.bottom);
}

// Version 1.0 used other board sizes and kept its results under "stats"; those times are not comparable.
static std::wstring section(int level) { return L"standard" + std::to_wstring(level); }

Stats Store::loadStats(int level) const {
    const std::wstring sec = section(level);
    const wchar_t* k = sec.c_str();
    Stats s;
    s.played = std::max(0, num(k, L"played", 0));
    s.won = std::clamp(num(k, L"won", 0), 0, s.played);
    s.streak = num(k, L"streak", 0);
    s.bestWins = num(k, L"bestWins", 0);
    s.worstLosses = num(k, L"worstLosses", 0);
    for (int i = 0; i < 5; ++i) {
        const int ms = num(k, (L"time" + std::to_wstring(i)).c_str(), 0);
        if (ms <= 0) break;
        s.best.push_back({ms, get(k, (L"date" + std::to_wstring(i)).c_str())});
    }
    return s;
}

void Store::saveStats(int level, const Stats& s) const {
    const std::wstring sec = section(level);
    const wchar_t* k = sec.c_str();
    WritePrivateProfileStringW(k, nullptr, nullptr, path_.c_str());
    put(k, L"played", s.played);
    put(k, L"won", s.won);
    put(k, L"streak", s.streak);
    put(k, L"bestWins", s.bestWins);
    put(k, L"worstLosses", s.worstLosses);
    for (size_t i = 0; i < s.best.size(); ++i) {
        put(k, (L"time" + std::to_wstring(i)).c_str(), s.best[i].ms);
        put(k, (L"date" + std::to_wstring(i)).c_str(), s.best[i].date);
    }
}

std::string Store::loadGame(int& level, int& ms) const {
    const std::wstring w = get(L"game", L"board");
    level = std::clamp(num(L"game", L"level", 3), 0, 3);
    ms = std::max(0, num(L"game", L"ms", 0));
    std::string out;
    for (wchar_t c : w) out += c < 128 ? static_cast<char>(c) : '?';
    return out;
}

void Store::saveGame(const std::string& board, int level, int ms) const {
    WritePrivateProfileStringW(L"game", nullptr, nullptr, path_.c_str());
    if (board.empty()) return;
    put(L"game", L"board", std::wstring(board.begin(), board.end()));
    put(L"game", L"level", level);
    put(L"game", L"ms", ms);
}
