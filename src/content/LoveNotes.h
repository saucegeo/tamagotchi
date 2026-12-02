#ifndef LOVE_NOTES_H
#define LOVE_NOTES_H

// Messages that pop up at random when the pet is happy.
// Edit these! Keep each one under ~90 characters so it fits the screen.
inline const char* LOVE_NOTES[] = {
    "I <3 U!",
    "You're my favorite human.",
    "Thanks for taking care of me!",
    "Did you drink water today?",
    "You look cute today :)",
    "Can we go fishing later?",
    "Merry Christmas! <3"
};
inline const int LOVE_NOTE_COUNT = sizeof(LOVE_NOTES) / sizeof(LOVE_NOTES[0]);

// Set before entering STATE_LOVE_NOTE. nullptr = pick a random note.
extern const char* loveNoteText;

#endif
