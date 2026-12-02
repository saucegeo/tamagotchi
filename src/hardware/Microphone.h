#ifndef MICROPHONE_H
#define MICROPHONE_H

#include <cstdint>

extern const int SAMPLE_RATE;
extern const int SAMPLE_COUNT;
extern int16_t* micSamples;
extern bool micActive;

// On the M5StickS3 the mic and the speaker share the same audio bus,
// so the speaker is switched off while the mic is listening.
void micStart();
void micStop();

// Reads the latest loudness (average amplitude). Call once per frame
// while the mic is active. Updates the global micLevel.
void micUpdate();

#endif
