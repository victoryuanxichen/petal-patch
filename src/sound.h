// Plays sound effects over looping background music.
#pragma once
#include "synth.h"

void playSound(Sound s);  // returns immediately
void setMusic(bool on);
void closeSound();        // call before the program exits
