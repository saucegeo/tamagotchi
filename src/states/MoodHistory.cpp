#include "app/Game.h"
#include "journal/Journal.h"
#include "journal/Mood.h"

// Mood diary: the last 35 days as colored squares ("year in pixels" style).
// B moves to the previous day, A plays that day's voice note,
// hold B to leave.

namespace {

const int COLS = 7;
const int ROWS = 5;
const int CELL = 14;
const int GAP = 3;
const int GRID_X = 6;
const int GRID_Y = 22;

unsigned long enterStamp = 0;
int cursor = -1;        // entry index
int firstShown = 0;     // entry index in the top-left cell

void drawLegend(int x, int y) {
    for (int m = 0; m < MOOD_COUNT; m++) {
        canvas.fillRect(x + m * 13, y, 10, 6, moodColor(m));
    }
}

}  // namespace

void handleMoodHistory() {
    int count = journalCount();

    if (stateJustEntered(enterStamp)) {
        cursor = count - 1;
        stopBackgroundMusic();
    }

    canvas.setTextColor(TFT_MAGENTA, TFT_BLACK);
    canvas.setCursor(6, 6);
    canvas.print("MOOD DIARY");

    if (count == 0) {
        canvas.setTextColor(TFT_WHITE, TFT_BLACK);
        canvas.setCursor(6, 40);
        canvas.print("No entries yet!");
        canvas.setCursor(6, 54);
        canvas.print("Choose MY MOOD in the menu");
        canvas.setCursor(6, 66);
        canvas.print("to check in today.");
        drawLegend(6, 90);
        canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
        canvas.setCursor(6, canvas.height() - 10);
        canvas.print("Any button: back");
        if (M5.BtnA.wasPressed() || M5.BtnB.wasPressed()) {
            currentState = STATE_IDLE;
        }
        return;
    }

    // The grid shows the latest 35 entries, oldest top-left
    const int cells = COLS * ROWS;
    firstShown = max(0, count - cells);
    if (cursor < firstShown) cursor = count - 1;

    for (int i = 0; i < cells; i++) {
        int index = firstShown + i;
        int x = GRID_X + (i % COLS) * (CELL + GAP);
        int y = GRID_Y + (i / COLS) * (CELL + GAP);

        MoodEntry e;
        if (journalGet(index, e)) {
            canvas.fillRoundRect(x, y, CELL, CELL, 3, moodColor(e.mood));
            if (e.hasVoice) {
                // little dot = has a voice note
                canvas.fillCircle(x + CELL - 4, y + 3, 2, TFT_WHITE);
            }
            if (index == cursor) {
                canvas.drawRoundRect(x - 2, y - 2, CELL + 4, CELL + 4, 4, TFT_WHITE);
            }
        } else {
            canvas.drawRoundRect(x, y, CELL, CELL, 3, 0x2104);
        }
    }

    // Details of the selected day
    MoodEntry sel;
    if (journalGet(cursor, sel)) {
        int px = 130;
        char day[16];
        journalFormatDay(sel.dayKey, day, sizeof(day));

        canvas.setTextColor(TFT_WHITE, TFT_BLACK);
        canvas.setCursor(px, 24);
        canvas.print(day);

        canvas.fillRoundRect(px, 38, 104, 22, 5, moodColor(sel.mood));
        canvas.setTextColor(TFT_BLACK, moodColor(sel.mood));
        canvas.setTextSize(2);
        canvas.setCursor(px + 6, 42);
        canvas.print(moodName(sel.mood));
        canvas.setTextSize(1);

        canvas.setCursor(px, 68);
        if (sel.hasVoice) {
            bool playing = journalIsPlaying();
            canvas.setTextColor(playing ? TFT_GREEN : TFT_CYAN, TFT_BLACK);
            canvas.printf(playing ? "Playing... %ds" : "Voice note %ds", sel.voiceSeconds);
        } else {
            canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
            canvas.print("No voice note");
        }

        // Mood count over the visible days
        int tally[MOOD_COUNT] = {0};
        for (int i = firstShown; i < count; i++) {
            MoodEntry e;
            if (journalGet(i, e) && e.mood < MOOD_COUNT) tally[e.mood]++;
        }
        int best = 0;
        for (int m = 1; m < MOOD_COUNT; m++) if (tally[m] > tally[best]) best = m;
        canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
        canvas.setCursor(px, 84);
        canvas.print("Most often:");
        canvas.setTextColor(moodColor(best), TFT_BLACK);
        canvas.setCursor(px, 95);
        canvas.print(moodName(best));
    }

    drawLegend(6, GRID_Y + ROWS * (CELL + GAP) + 2);

    canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
    canvas.setCursor(6, canvas.height() - 10);
    canvas.print("A:Play B:Prev hold B:Back");

    if (M5.BtnA.wasPressed()) {
        if (journalIsPlaying()) {
            journalStopPlayback();
        } else if (!journalPlayVoice(cursor)) {
            M5.Speaker.tone(400, 80);
        }
    } else if (M5.BtnB.wasPressed()) {
        journalStopPlayback();
        cursor--;
        if (cursor < firstShown) cursor = count - 1;
    }

    if (M5.BtnB.pressedFor(1000)) {
        journalStopPlayback();
        currentState = STATE_IDLE;
    }
}
