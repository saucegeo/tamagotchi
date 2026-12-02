#include "AudioPlayer.h"
#include <M5Unified.h>
#include <EEPROM.h>
#include "audio/RTTTL.h"
#include "content/Songs.h"

RTTTL bgMusicPlayer;
bool bgMusicEnabled = false;
bool bgMusicPlaying = false;
int currentBGTrack = 0;
unsigned long lastNoteTime = 0;
Note currentBGNote = {0, 0};

int christmasTrackIndex() {
    return 5;  // "Jingle" in Songs.h
}

void startBackgroundMusic(int trackIndex) {
    if (!bgMusicEnabled) return;

    currentBGTrack = trackIndex % BACKGROUND_MUSIC_COUNT;
    bgMusicPlayer.begin(BACKGROUND_MUSIC[currentBGTrack]);
    currentBGNote = {0, 0};
    bgMusicPlaying = true;
    lastNoteTime = millis();
}

void updateBackgroundMusic() {
    if (!bgMusicEnabled || !bgMusicPlaying) return;

    unsigned long now = millis();
    if (now - lastNoteTime < (unsigned long)currentBGNote.duration) return;

    if (bgMusicPlayer.getNextNote(currentBGNote)) {
        if (currentBGNote.frequency > 0) {
            M5.Speaker.tone(currentBGNote.frequency, currentBGNote.duration);
        }
        lastNoteTime = now;
    } else {
        // Song finished: short pause, then the next track
        currentBGNote = {0, 1500};
        lastNoteTime = now;
        currentBGTrack = (currentBGTrack + 1) % BACKGROUND_MUSIC_COUNT;
        bgMusicPlayer.begin(BACKGROUND_MUSIC[currentBGTrack]);
    }
}

void stopBackgroundMusic() {
    bgMusicPlaying = false;
    M5.Speaker.stop();
}

void setBackgroundMusicEnabled(bool enabled) {
    bgMusicEnabled = enabled;
    EEPROM.write(EEPROM_ADDR_MUSIC, enabled ? 1 : 0);
    EEPROM.commit();
    if (enabled) {
        startBackgroundMusic(currentBGTrack);
    } else {
        stopBackgroundMusic();
    }
}
