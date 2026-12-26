// Original sound effects and background music, rendered to samples. No platform code.
#pragma once
#include <vector>

enum class Sound { Open, Flood, Mark, Oops, Win, Count };
constexpr int kSampleRate = 32000;

// Values are roughly within -1..1. `step` moves Sound::Open along the scale.
std::vector<float> renderSound(Sound s, int step = 0);
std::vector<float> renderMusic();  // loops without a seam
