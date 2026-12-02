#ifndef JOURNAL_H
#define JOURNAL_H

#include <cstdint>
#include <cstddef>

// One entry per day: a mood and optionally a voice note.
struct MoodEntry {
    uint32_t dayKey;        // 20261225 for a real date, or 0x80000000 | n for "Day n"
    uint8_t mood;
    uint8_t hasVoice;
    uint16_t voiceSeconds;
};

const int VOICE_SAMPLE_RATE = 8000;
const int VOICE_MAX_SECONDS = 30;

bool journalBegin();            // mounts storage and loads entries
bool journalReady();

int journalCount();
bool journalGet(int index, MoodEntry& out);
int journalTodayMood();         // -1 if she hasn't checked in today

// Check-in scheduling
uint32_t journalTodayKey();
bool journalCheckInDue(unsigned long now);
void journalPostpone(unsigned long now, unsigned long ms);

// Saves today's mood (replaces it if she already checked in). Returns entry index.
int journalSaveMood(int mood);

// Saves a voice note for an entry. samples are 16-bit at VOICE_SAMPLE_RATE.
// Deletes the oldest voice notes if storage is full. Returns false on error.
bool journalSaveVoice(int index, int16_t* samples, size_t count);

// Playback (non-blocking)
bool journalPlayVoice(int index);
void journalStopPlayback();
bool journalIsPlaying();
void journalUpdate();           // call every loop

// "Dec 25" or "Day 12"
void journalFormatDay(uint32_t dayKey, char* buf, size_t size);

// Free space in seconds of voice
int journalFreeVoiceSeconds();

#endif
