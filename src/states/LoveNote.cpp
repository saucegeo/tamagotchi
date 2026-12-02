#include "app/Game.h"

const char* loveNoteText = nullptr;

namespace {
unsigned long enterStamp = 0;
const char* shownText = "";

// Simple word wrap for the speech bubble
void drawWrapped(const char* text, int x, int y, int maxChars) {
    int col = 0;
    const char* p = text;
    while (*p) {
        if (*p == ' ') { p++; if (col > 0) col++; continue; }
        int len = 0;
        while (p[len] && p[len] != ' ') len++;
        if (col > 0 && col + len > maxChars) { y += 11; col = 0; }
        canvas.setCursor(x + col * 6, y);
        for (int i = 0; i < len; i++) canvas.print(p[i]);
        col += len;
        p += len;
    }
}
}  // namespace

void handleLoveNoteState() {
    if (stateJustEntered(enterStamp)) {
        shownText = loveNoteText ? loveNoteText : LOVE_NOTES[random(0, LOVE_NOTE_COUNT)];
        loveNoteText = nullptr;
        M5.Speaker.tone(1319, 80);
    }

    unsigned long elapsed = millis() - stateStartTime;
    int centerX = canvas.width() - 45;
    int centerY = canvas.height() / 2 + 20;
    drawCharacter(centerX, centerY, true);

    // Speech bubble
    canvas.fillRoundRect(4, 6, 150, 62, 6, TFT_WHITE);
    canvas.fillTriangle(140, 50, 165, 62, 150, 40, TFT_WHITE);
    canvas.setTextColor(TFT_MAGENTA, TFT_WHITE);
    canvas.setTextSize(1);
    drawWrapped(shownText, 10, 12, 23);

    // Floating hearts
    int heartY = centerY - 10 - (int)((elapsed / 50) % 40);
    drawHeartIcon(centerX - 32, heartY, 9, TFT_MAGENTA);
    drawHeartIcon(centerX + 22, heartY - 6, 9, TFT_RED);

    canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
    canvas.setCursor(10, canvas.height() - 10);
    canvas.print("Press any button");

    if ((elapsed > 800 && (M5.BtnA.wasPressed() || M5.BtnB.wasPressed())) || elapsed > 8000) {
        pet.updateHappiness(1);
        currentState = STATE_IDLE;
    }
}
