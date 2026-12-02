#include "Mood.h"

namespace {

struct MoodInfo {
    const char* name;
    uint8_t r, g, b;
    const char* reply;
};

// Edit names, colors and replies here
const MoodInfo MOODS[MOOD_COUNT] = {
    {"Happy",   255, 214,   0, "Yay! Your smile makes me happy too!"},
    {"Loved",   255, 105, 180, "Aww, you deserve all the love <3"},
    {"Calm",     80, 200, 120, "Peaceful days are the best days."},
    {"Excited", 255, 140,   0, "Ooh! Tell me everything!"},
    {"Tired",   150, 110, 220, "Rest a bit, I'll keep you company."},
    {"Sad",      70, 130, 230, "I'm here for you. Big hug!"},
    {"Anxious",   0, 190, 190, "Breathe in... breathe out. You got this."},
    {"Angry",   230,  40,  40, "Grr! Want to talk about it?"},
};

uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

}  // namespace

const char* moodName(int mood) {
    if (mood < 0 || mood >= MOOD_COUNT) return "?";
    return MOODS[mood].name;
}

uint16_t moodColor(int mood) {
    if (mood < 0 || mood >= MOOD_COUNT) return 0x7BEF;  // grey
    return rgb565(MOODS[mood].r, MOODS[mood].g, MOODS[mood].b);
}

const char* moodReply(int mood) {
    if (mood < 0 || mood >= MOOD_COUNT) return "";
    return MOODS[mood].reply;
}
