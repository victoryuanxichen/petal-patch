#pragma once
enum class Sound { Open, Flood, Mark, Sting, Win, Count };
void playSound(Sound s);  // returns immediately
void stopSound();
