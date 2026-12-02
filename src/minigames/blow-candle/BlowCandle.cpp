#include "app/Game.h"
#include "hardware/Sensors.h"
#include "hardware/Microphone.h"

// Blow into the mic to put out the candle.
// The first 2 seconds measure the room noise so the game works
// in a quiet bedroom and in a noisy living room.

namespace {

const unsigned long INTRO_MS = 2000;
const int BLOW_GOAL = 25;

int blowProgress = 0;
bool candleBlownOut = false;
unsigned long blowOutTime = 0;
long noiseSum = 0;
int noiseSamples = 0;
int blowThreshold = 500;
unsigned long lastDecay = 0;
unsigned long enterStamp = 0;

void leaveCandle(GameState next) {
    micStop();
    currentState = next;
    stateStartTime = millis();
}

void drawCandle(int x, int y, int flameSize, int flicker) {
    canvas.fillRect(x, y, 6, 15, TFT_CYAN);
    canvas.drawFastVLine(x + 3, y - 2, 2, TFT_DARKGREY);
    if (flameSize > 1) {
        canvas.fillCircle(x + 3, y - 3 - flicker, flameSize, TFT_ORANGE);
        canvas.fillCircle(x + 3, y - 5 - flicker, flameSize > 2 ? flameSize - 2 : 1, TFT_YELLOW);
    }
}

}  // namespace

void handleBlowCandle() {
    if (stateJustEntered(enterStamp)) {
        blowProgress = 0;
        candleBlownOut = false;
        blowOutTime = 0;
        noiseSum = 0;
        noiseSamples = 0;
        blowThreshold = 500;
        lastDecay = millis();
        micStart();
    }

    micUpdate();

    int centerX = canvas.width() / 2 + 30;
    int centerY = canvas.height() / 2 + 10;
    unsigned long elapsed = millis() - stateStartTime;

    // Intro: show instructions and learn the background noise level
    if (elapsed < INTRO_MS) {
        if (elapsed > 300) {  // skip the first readings while the mic wakes up
            noiseSum += micLevel;
            noiseSamples++;
        }

        canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
        canvas.setTextSize(2);
        canvas.setCursor(25, 20);
        canvas.print("BLOW!");
        canvas.setTextSize(1);
        canvas.setTextColor(TFT_WHITE, TFT_BLACK);
        canvas.setCursor(15, 45);
        canvas.print("Blow on the mic to");
        canvas.setCursor(15, 57);
        canvas.print("put out the candle!");
        canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
        canvas.setCursor(15, 75);
        canvas.print("(stay quiet...)");

        drawCandle(centerX + 20, centerY + 10, 5, (millis() / 100) % 3);
        return;
    }

    // Set the threshold once, right after the intro
    if (noiseSamples > 0) {
        int baseline = noiseSum / noiseSamples;
        blowThreshold = max(baseline * 3, baseline + 300);
        noiseSamples = 0;
    }

    if (candleBlownOut) {
        unsigned long celebTime = millis() - blowOutTime;

        for (int i = 0; i < 5; i++) {
            int smokeY = centerY - ((celebTime / 50) % 30) - (i * 8);
            canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
            canvas.setCursor(centerX + 20 + (i % 3) * 3, smokeY);
            canvas.print("o");
        }
        drawCandle(centerX + 20, centerY + 10, 0, 0);

        canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
        canvas.setTextSize(2);
        canvas.setCursor(15, 30);
        canvas.print("WISH MADE!");
        canvas.setTextSize(1);

        if (celebTime < 2000) {
            int sparkle = (celebTime / 100) % 4;
            canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
            canvas.setCursor(10 + sparkle * 30, 55 - (sparkle * 5));
            canvas.print("*");
        }

        if (celebTime > 2500) {
            pet.updateHappiness(2);
            currentState = STATE_IDLE;
        }
        return;
    }

    drawCharacter(centerX - 25, centerY + 10);

    int flameSize = 6 - (blowProgress / 5);
    if (flameSize < 1) flameSize = 1;
    int flameFlicker = (millis() / (100 + blowProgress * 5)) % 3;
    bool blowing = micLevel > blowThreshold;

    drawCandle(centerX + 20, centerY + 5, flameSize, blowing ? flameFlicker + 2 : flameFlicker);

    if (blowing) {
        for (int i = 0; i < 3; i++) {
            canvas.drawLine(centerX - 5, centerY + i * 3, centerX + 15, centerY + i * 3 - 2, TFT_CYAN);
        }
    }

    canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
    canvas.setCursor(10, 5);
    canvas.print("BLOW CANDLE");

    // Mic meter, scaled so the threshold sits at 60% of the bar
    int barWidth = (micLevel * 60) / max(blowThreshold, 1);
    if (barWidth > 100) barWidth = 100;
    canvas.fillRect(10, 20, barWidth, 5, blowing ? TFT_GREEN : TFT_ORANGE);
    canvas.drawRect(10, 20, 100, 5, TFT_WHITE);
    canvas.drawFastVLine(70, 18, 9, TFT_WHITE);

    canvas.setTextColor(TFT_WHITE, TFT_BLACK);
    canvas.setCursor(10, 30);
    canvas.printf("Progress: %d%%", (blowProgress * 100) / BLOW_GOAL);

    if (blowing) {
        blowProgress++;
        if (blowProgress >= BLOW_GOAL) {
            candleBlownOut = true;
            blowOutTime = millis();
            micStop();  // gives the speaker back for the celebration
            M5.Speaker.tone(2000, 200);
        }
    } else if (blowProgress > 0 && millis() - lastDecay > 150) {
        // Flame slowly comes back if you stop blowing
        blowProgress--;
        lastDecay = millis();
    }

    canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
    canvas.setCursor(10, canvas.height() - 10);
    canvas.print("B:Back");

    if (M5.BtnB.wasPressed()) {
        leaveCandle(STATE_IDLE);
    }
}
