// Sound effects are synthesised at first use; there are no audio files.
#include "sound.h"

#include "win.h"
#include <mmsystem.h>

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace {
constexpr int kRate = 22050;
constexpr double kTau = 6.283185307179586;

struct Track {
    std::vector<double> v;
    // Sine gliding from f0 to f1 with a soft attack and an exponential tail.
    void tone(double at, double len, double f0, double f1, double gain) {
        const size_t start = static_cast<size_t>(at * kRate), n = static_cast<size_t>(len * kRate);
        if (v.size() < start + n) v.resize(start + n);
        double phase = 0;
        for (size_t i = 0; i < n; ++i) {
            const double p = double(i) / n;
            phase += kTau * (f0 + (f1 - f0) * p) / kRate;
            const double env = std::min(1.0, i / (0.004 * kRate)) * std::exp(-4 * p) * (1 - p);
            v[start + i] += gain * env * (std::sin(phase) + 0.2 * std::sin(2 * phase));
        }
    }
    void noise(double at, double len, double gain) {
        const size_t start = static_cast<size_t>(at * kRate), n = static_cast<size_t>(len * kRate);
        if (v.size() < start + n) v.resize(start + n);
        uint32_t r = 12345;
        double low = 0;
        for (size_t i = 0; i < n; ++i) {
            r = r * 1664525u + 1013904223u;
            low += 0.12 * ((r >> 16) / 32768.0 - 1 - low);
            v[start + i] += gain * low * std::exp(-5.0 * i / n);
        }
    }
    std::vector<uint8_t> wav() const {
        const uint32_t bytes = static_cast<uint32_t>(v.size() * 2);
        std::vector<uint8_t> out(44 + bytes);
        auto u32 = [&](int o, uint32_t x) { std::memcpy(&out[o], &x, 4); };
        auto u16 = [&](int o, uint16_t x) { std::memcpy(&out[o], &x, 2); };
        std::memcpy(&out[0], "RIFF", 4);
        u32(4, 36 + bytes);
        std::memcpy(&out[8], "WAVEfmt ", 8);
        u32(16, 16), u16(20, 1), u16(22, 1), u32(24, kRate), u32(28, kRate * 2), u16(32, 2), u16(34, 16);
        std::memcpy(&out[36], "data", 4);
        u32(40, bytes);
        for (size_t i = 0; i < v.size(); ++i)
            u16(static_cast<int>(44 + 2 * i), static_cast<uint16_t>(static_cast<int16_t>(std::clamp(v[i], -1.0, 1.0) * 32000)));
        return out;
    }
};

std::vector<uint8_t> make(Sound s) {
    Track t;
    switch (s) {
        case Sound::Open: t.tone(0, .09, 420, 760, .35); break;
        case Sound::Flood:
            for (int i = 0; i < 5; ++i) t.tone(i * .045, .11, 330 + i * 70, 620 + i * 110, .28);
            break;
        case Sound::Mark: t.tone(0, .06, 900, 700, .3), t.tone(.05, .10, 1180, 1120, .25); break;
        case Sound::Sting: t.noise(0, .55, 1.2), t.tone(0, .6, 210, 55, .6); break;
        default: {
            const double notes[] = {349.2, 523.3, 466.2, 698.5, 587.3, 880.0};
            const double at[] = {0, .13, .22, .38, .47, .64};
            for (int i = 0; i < 6; ++i) t.tone(at[i], i == 5 ? .9 : .4, notes[i], notes[i], .3);
        }
    }
    return t.wav();
}
}  // namespace

void playSound(Sound s) {
    // Buffers live for the whole process: SND_ASYNC keeps reading them after we return.
    static std::vector<uint8_t> cache[static_cast<int>(Sound::Count)];
    auto& w = cache[static_cast<int>(s)];
    if (w.empty()) w = make(s);
    PlaySoundW(reinterpret_cast<LPCWSTR>(w.data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

void stopSound() { PlaySoundW(nullptr, nullptr, 0); }
