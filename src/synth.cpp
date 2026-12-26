#include "synth.h"

#include <cmath>
#include <cstddef>

namespace {
constexpr double kTau = 6.283185307179586;
double hz(int midi) { return 440 * std::pow(2.0, (midi - 69) / 12.0); }

struct Track {
    std::vector<float> v;
    bool wrap = false;  // notes past the end continue at the start

    void put(size_t i, double x) {
        if (wrap) i %= v.size();
        else if (i >= v.size()) v.resize(i + 1);
        v[i] += static_cast<float>(x);
    }
    // A wooden bar struck with a soft mallet: one long partial and two short bright ones.
    void bar(double at, int midi, double gain, double ring = .55) {
        const double f = hz(midi) * kTau / kSampleRate;
        const size_t start = static_cast<size_t>(at * kSampleRate), n = static_cast<size_t>(ring * 4 * kSampleRate);
        for (size_t i = 0; i < n; ++i) {
            const double t = double(i) / kSampleRate, in = std::min(1.0, t / .003), out = std::min(1.0, (n - i) / 400.0);
            put(start + i, gain * in * out *
                (std::sin(f * i) * std::exp(-t / ring) + .28 * std::sin(3.93 * f * i) * std::exp(-t / .06) +
                 .08 * std::sin(9.2 * f * i) * std::exp(-t / .02)));
        }
    }
    // A mellow plucked bass.
    void bass(double at, int midi, double gain) {
        const double f = hz(midi) * kTau / kSampleRate;
        const size_t start = static_cast<size_t>(at * kSampleRate), n = kSampleRate;
        for (size_t i = 0; i < n; ++i) {
            const double t = double(i) / kSampleRate, env = std::min(1.0, t / .008) * std::exp(-t / .28) * (1 - double(i) / n);
            put(start + i, gain * env * (std::sin(f * i) + .3 * std::sin(2 * f * i)));
        }
    }
    // A shaker tick.
    void tick(double at, double gain) {
        const size_t start = static_cast<size_t>(at * kSampleRate), n = kSampleRate / 25;
        unsigned r = static_cast<unsigned>(start) * 2654435761u + 1;
        double last = 0;
        for (size_t i = 0; i < n; ++i) {
            r = r * 1664525u + 1013904223u;
            const double x = (r >> 16) / 32768.0 - 1;
            put(start + i, gain * (x - last) * .5 * std::exp(-6.0 * i / n) * std::min(1.0, i / 60.0));
            last = x;
        }
    }
};
}  // namespace

std::vector<float> renderSound(Sound s, int step) {
    static const int scale[] = {74, 76, 79, 81, 83, 86, 88};  // G major pentatonic, like the music
    Track t;
    switch (s) {
        case Sound::Open: t.bar(0, scale[step % 7], .42, .16); break;
        case Sound::Flood:
            for (int i = 0; i < 5; ++i) t.bar(i * .055, scale[i + 1], .30, .22);
            break;
        case Sound::Mark: t.bar(0, 86, .26, .10), t.bar(.07, 91, .26, .20); break;
        case Sound::Oops: t.bar(0, 71, .4, .2), t.bar(.16, 69, .4, .2), t.bar(.32, 67, .4, .2), t.bar(.50, 62, .5, .5); break;
        default: {
            static const int run[] = {67, 71, 74, 76, 79, 83, 86};
            for (int i = 0; i < 7; ++i) t.bar(i * .09, run[i], .3, .4);
            for (int n : {74, 79, 83, 91}) t.bar(.80, n, .22, .8);
            t.bar(1.0, 95, .15, .8);
        }
    }
    return t.v;
}

std::vector<float> renderMusic() {
    // Sixteen bars of 4/4 in eighth notes, written for this game. 0 is a rest.
    static const int melody[16][8] = {
        {79, 0, 74, 76, 0, 79, 0, 0}, {83, 0, 81, 0, 79, 76, 0, 0},
        {76, 0, 79, 0, 84, 0, 83, 79}, {81, 0, 0, 78, 74, 0, 0, 0},
        {79, 0, 74, 76, 0, 79, 0, 83}, {86, 0, 83, 0, 81, 0, 79, 0},
        {84, 83, 0, 79, 0, 76, 0, 78}, {79, 0, 0, 0, 74, 0, 0, 0},
        {88, 0, 86, 0, 83, 0, 79, 0}, {83, 0, 0, 81, 79, 0, 76, 0},
        {84, 0, 0, 83, 84, 0, 88, 0}, {86, 0, 0, 0, 81, 0, 78, 0},
        {76, 0, 79, 83, 0, 88, 0, 0}, {86, 0, 83, 0, 79, 0, 74, 0},
        {76, 79, 0, 84, 0, 81, 0, 78}, {79, 0, 0, 74, 67, 0, 0, 0}};
    static const int chords[16][4] = {  // bass, then three chord notes
        {43, 59, 62, 67}, {40, 59, 64, 67}, {36, 60, 64, 67}, {38, 57, 62, 66},
        {43, 59, 62, 67}, {47, 59, 62, 66}, {36, 60, 64, 67}, {43, 59, 62, 67},
        {40, 59, 64, 67}, {40, 59, 64, 67}, {36, 60, 64, 67}, {38, 57, 62, 66},
        {40, 59, 64, 67}, {43, 59, 62, 67}, {38, 60, 62, 66}, {43, 59, 62, 67}};
    const double eighth = 60.0 / 108 / 2;
    Track t;
    t.v.assign(static_cast<size_t>(16 * 8 * eighth * kSampleRate), 0);
    t.wrap = true;
    for (int b = 0; b < 16; ++b) {
        const double bar = b * 8 * eighth;
        for (int e = 0; e < 8; ++e) {
            // Off-beats arrive slightly late for a gentle swing.
            const double at = bar + (e + (e % 2 ? .12 : 0)) * eighth;
            if (melody[b][e]) t.bar(at, melody[b][e], e % 4 ? .24 : .28, .38);
            if (e % 2) t.tick(at, .05);
        }
        const int* c = chords[b];
        t.bass(bar, c[0], .30);
        t.bass(bar + 4 * eighth, c[0] + 7, .22);
        for (double e : {2.0, 5.12, 6.0})
            for (int k = 1; k < 4; ++k) t.bar(bar + e * eighth, c[k], .055, .25);
    }
    return t.v;
}
