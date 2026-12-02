#ifndef AUDIO_PLAYER_H
#define AUDIO_PLAYER_H

extern bool bgMusicEnabled;
extern bool bgMusicPlaying;
extern int currentBGTrack;

// EEPROM byte that remembers whether background music is on
#define EEPROM_ADDR_MUSIC 20

void startBackgroundMusic(int trackIndex);
void updateBackgroundMusic();
void stopBackgroundMusic();

// Turns music on/off from the menu and saves the choice
void setBackgroundMusicEnabled(bool enabled);

// Index of the first Christmas carol in BACKGROUND_MUSIC
int christmasTrackIndex();

#endif
