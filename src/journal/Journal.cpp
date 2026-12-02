#include "Journal.h"
#include "Mood.h"
#include "net/TimeSync.h"
#include <M5Unified.h>
#include <LittleFS.h>
#include <time.h>
#include <vector>

// Storage layout (LittleFS):
//   /moods.bin          array of MoodEntry (8 bytes each)
//   /v/<dayKey>.wav     8-bit mono WAV, 8 kHz (opens on any computer)

namespace {

const char* ENTRIES_PATH = "/moods.bin";
const uint32_t VIRTUAL_FLAG = 0x80000000;
const unsigned long VIRTUAL_DAY_MS = 20UL * 60UL * 60UL * 1000UL;  // 20 h
const unsigned long FIRST_ASK_DELAY_MS = 45000;                     // after boot

bool mounted = false;
std::vector<MoodEntry> entries;

uint32_t sessionVirtualKey = 0;
unsigned long sessionVirtualStart = 0;
unsigned long askNotBefore = FIRST_ASK_DELAY_MS;

int16_t* playBuffer = nullptr;

void voicePath(uint32_t dayKey, char* buf, size_t size) {
    snprintf(buf, size, "/v/%lu.wav", (unsigned long)dayKey);
}

bool saveEntries() {
    File f = LittleFS.open(ENTRIES_PATH, "w");
    if (!f) return false;
    if (!entries.empty()) {
        f.write((const uint8_t*)entries.data(), entries.size() * sizeof(MoodEntry));
    }
    f.close();
    return true;
}

int findEntry(uint32_t key) {
    for (int i = (int)entries.size() - 1; i >= 0; i--) {
        if (entries[i].dayKey == key) return i;
    }
    return -1;
}

size_t freeBytes() {
    if (!mounted) return 0;
    size_t total = LittleFS.totalBytes();
    size_t used = LittleFS.usedBytes();
    return total > used ? total - used : 0;
}

// Deletes the oldest voice note. Returns false if there is none.
bool deleteOldestVoice() {
    for (size_t i = 0; i < entries.size(); i++) {
        if (entries[i].hasVoice) {
            char path[24];
            voicePath(entries[i].dayKey, path, sizeof(path));
            LittleFS.remove(path);
            entries[i].hasVoice = 0;
            entries[i].voiceSeconds = 0;
            saveEntries();
            return true;
        }
    }
    return false;
}

void writeLE32(uint8_t* p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }
void writeLE16(uint8_t* p, uint16_t v) { p[0] = v; p[1] = v >> 8; }

void makeWavHeader(uint8_t* h, uint32_t dataBytes) {
    memcpy(h, "RIFF", 4);
    writeLE32(h + 4, 36 + dataBytes);
    memcpy(h + 8, "WAVEfmt ", 8);
    writeLE32(h + 16, 16);                // fmt chunk size
    writeLE16(h + 20, 1);                 // PCM
    writeLE16(h + 22, 1);                 // mono
    writeLE32(h + 24, VOICE_SAMPLE_RATE);
    writeLE32(h + 28, VOICE_SAMPLE_RATE); // byte rate (8-bit mono)
    writeLE16(h + 32, 1);                 // block align
    writeLE16(h + 34, 8);                 // bits per sample
    memcpy(h + 36, "data", 4);
    writeLE32(h + 40, dataBytes);
}

}  // namespace

bool journalBegin() {
    mounted = LittleFS.begin(true);  // formats the partition the first time
    if (!mounted) return false;

    if (!LittleFS.exists("/v")) LittleFS.mkdir("/v");

    entries.clear();
    File f = LittleFS.open(ENTRIES_PATH, "r");
    if (f) {
        size_t n = f.size() / sizeof(MoodEntry);
        entries.resize(n);
        if (n > 0) f.read((uint8_t*)entries.data(), n * sizeof(MoodEntry));
        f.close();
    }
    return true;
}

bool journalReady() {
    return mounted;
}

int journalCount() {
    return (int)entries.size();
}

bool journalGet(int index, MoodEntry& out) {
    if (index < 0 || index >= (int)entries.size()) return false;
    out = entries[index];
    return true;
}

uint32_t journalTodayKey() {
    if (clockIsSet()) {
        time_t now = time(nullptr);
        struct tm lt;
        localtime_r(&now, &lt);
        return (uint32_t)((lt.tm_year + 1900) * 10000 + (lt.tm_mon + 1) * 100 + lt.tm_mday);
    }

    // No clock: a "day" lasts 20 hours of the device being on,
    // and every power-on after the last check-in starts a new day.
    unsigned long now = millis();
    if (sessionVirtualKey == 0 || now - sessionVirtualStart > VIRTUAL_DAY_MS) {
        uint32_t highest = 0;
        for (const MoodEntry& e : entries) {
            if (e.dayKey & VIRTUAL_FLAG) {
                uint32_t n = e.dayKey & ~VIRTUAL_FLAG;
                if (n > highest) highest = n;
            }
        }
        // Reuse the current key if nothing was saved under it yet
        uint32_t next = VIRTUAL_FLAG | (highest + 1);
        if (sessionVirtualKey != next) {
            sessionVirtualKey = next;
            sessionVirtualStart = now;
        } else {
            sessionVirtualStart = now;
        }
    }
    return sessionVirtualKey;
}

int journalTodayMood() {
    int i = findEntry(journalTodayKey());
    return i >= 0 ? entries[i].mood : -1;
}

bool journalCheckInDue(unsigned long now) {
    if (!mounted || now < askNotBefore) return false;
    return findEntry(journalTodayKey()) < 0;
}

void journalPostpone(unsigned long now, unsigned long ms) {
    askNotBefore = now + ms;
}

int journalSaveMood(int mood) {
    if (!mounted) return -1;
    uint32_t key = journalTodayKey();
    int i = findEntry(key);
    if (i < 0) {
        MoodEntry e = {key, (uint8_t)mood, 0, 0};
        entries.push_back(e);
        i = (int)entries.size() - 1;
    } else {
        entries[i].mood = (uint8_t)mood;
    }
    saveEntries();
    return i;
}

bool journalSaveVoice(int index, int16_t* samples, size_t count) {
    if (!mounted || index < 0 || index >= (int)entries.size() || count == 0) return false;

    // Normalize so quiet recordings are still audible
    int peak = 1;
    for (size_t i = 0; i < count; i++) {
        int v = abs((int)samples[i]);
        if (v > peak) peak = v;
    }
    float gain = 28000.0f / peak;
    if (gain > 8.0f) gain = 8.0f;
    if (gain < 1.0f) gain = 1.0f;

    // Make room: replace this day's old note, then drop the oldest notes
    char path[24];
    voicePath(entries[index].dayKey, path, sizeof(path));
    if (LittleFS.exists(path)) LittleFS.remove(path);
    entries[index].hasVoice = 0;

    size_t needed = count + 44 + 16384;
    while (freeBytes() < needed) {
        if (!deleteOldestVoice()) return false;
    }

    File f = LittleFS.open(path, "w");
    if (!f) return false;

    uint8_t header[44];
    makeWavHeader(header, count);
    f.write(header, sizeof(header));

    // Convert to 8-bit unsigned in small blocks
    uint8_t block[512];
    size_t pos = 0;
    while (pos < count) {
        size_t n = min((size_t)sizeof(block), count - pos);
        for (size_t i = 0; i < n; i++) {
            int v = (int)(samples[pos + i] * gain);
            if (v > 32767) v = 32767;
            if (v < -32768) v = -32768;
            block[i] = (uint8_t)((v >> 8) + 128);
        }
        f.write(block, n);
        pos += n;
    }
    f.close();

    entries[index].hasVoice = 1;
    entries[index].voiceSeconds = (uint16_t)((count + VOICE_SAMPLE_RATE - 1) / VOICE_SAMPLE_RATE);
    saveEntries();
    return true;
}

bool journalPlayVoice(int index) {
    if (!mounted || index < 0 || index >= (int)entries.size() || !entries[index].hasVoice) return false;
    journalStopPlayback();

    char path[24];
    voicePath(entries[index].dayKey, path, sizeof(path));
    File f = LittleFS.open(path, "r");
    if (!f || f.size() <= 44) return false;

    size_t count = f.size() - 44;
    playBuffer = (int16_t*)ps_malloc(count * sizeof(int16_t));
    if (!playBuffer) { f.close(); return false; }

    f.seek(44);
    uint8_t block[512];
    size_t pos = 0;
    while (pos < count) {
        size_t n = f.read(block, min((size_t)sizeof(block), count - pos));
        if (n == 0) break;
        for (size_t i = 0; i < n; i++) {
            playBuffer[pos + i] = (int16_t)(((int)block[i] - 128) << 8);
        }
        pos += n;
    }
    f.close();

    M5.Speaker.stop();
    return M5.Speaker.playRaw(playBuffer, pos, VOICE_SAMPLE_RATE, false, 1, 0);
}

bool journalIsPlaying() {
    return playBuffer != nullptr && M5.Speaker.isPlaying();
}

void journalStopPlayback() {
    if (playBuffer) {
        M5.Speaker.stop();
        // wait for the audio task to let go of the buffer
        unsigned long start = millis();
        while (M5.Speaker.isPlaying() && millis() - start < 200) delay(1);
        free(playBuffer);
        playBuffer = nullptr;
    }
}

void journalUpdate() {
    if (playBuffer && !M5.Speaker.isPlaying()) {
        free(playBuffer);
        playBuffer = nullptr;
    }
}

void journalFormatDay(uint32_t dayKey, char* buf, size_t size) {
    if (dayKey & VIRTUAL_FLAG) {
        snprintf(buf, size, "Day %lu", (unsigned long)(dayKey & ~VIRTUAL_FLAG));
        return;
    }
    static const char* MONTHS[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                   "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    int month = (dayKey / 100) % 100;
    int day = dayKey % 100;
    if (month < 1 || month > 12) month = 1;
    snprintf(buf, size, "%s %d", MONTHS[month - 1], day);
}

int journalFreeVoiceSeconds() {
    size_t f = freeBytes();
    return f > 16384 ? (int)((f - 16384) / VOICE_SAMPLE_RATE) : 0;
}
