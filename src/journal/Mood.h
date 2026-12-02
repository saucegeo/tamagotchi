#ifndef MOOD_H
#define MOOD_H

#include <cstdint>

// The mood color system. Order matters: the index is what gets saved,
// so add new moods at the end only.
enum Mood {
    MOOD_HAPPY,
    MOOD_LOVED,
    MOOD_CALM,
    MOOD_EXCITED,
    MOOD_TIRED,
    MOOD_SAD,
    MOOD_ANXIOUS,
    MOOD_ANGRY,
    MOOD_COUNT
};

const char* moodName(int mood);
uint16_t moodColor(int mood);   // RGB565
const char* moodReply(int mood); // what the pet says back

#endif
