#include "Microphone.h"
#include "Sensors.h"
#include <M5Unified.h>
#include <cstdlib>

const int SAMPLE_RATE = 16000;
const int SAMPLE_COUNT = 256;
int16_t* micSamples = nullptr;
bool micActive = false;

void micStart() {
    if (micActive) return;
    if (micSamples == nullptr) {
        micSamples = (int16_t*)malloc(SAMPLE_COUNT * sizeof(int16_t));
        if (micSamples == nullptr) return;
        memset(micSamples, 0, SAMPLE_COUNT * sizeof(int16_t));
    }
    M5.Speaker.end();
    M5.Mic.begin();
    micLevel = 0;
    micActive = true;
}

void micStop() {
    if (!micActive) return;
    M5.Mic.end();
    M5.Speaker.begin();
    micLevel = 0;
    micActive = false;
}

void micUpdate() {
    if (!micActive || micSamples == nullptr) return;
    // record() fills the buffer in the background; the values we read
    // here come from the previous call, which is fine for a loudness meter.
    if (M5.Mic.record(micSamples, SAMPLE_COUNT, SAMPLE_RATE)) {
        int32_t sum = 0;
        for (int i = 0; i < SAMPLE_COUNT; i++) {
            sum += abs(micSamples[i]);
        }
        micLevel = sum / SAMPLE_COUNT;
    }
}
