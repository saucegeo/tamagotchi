#include "app/Game.h"

// The pet sleeps while the device lies flat.
// It wakes up when picked up or when a button is pressed.

namespace {
unsigned long lastEnergyGain = 0;
unsigned long enterStamp = 0;
}

void handleSleepingState() {
    if (stateJustEntered(enterStamp)) {
        lastEnergyGain = millis();
    }

    int centerX = canvas.width() / 2 + 30;
    int centerY = canvas.height() / 2 + 10;

    // Night sky
    for (int i = 0; i < 12; i++) {
        int sx = (i * 53) % canvas.width();
        int sy = (i * 17) % 40;
        canvas.drawPixel(sx, sy, ((millis() / 700 + i) % 3) ? TFT_DARKGREY : TFT_WHITE);
    }

    canvas.fillCircle(centerX, centerY, 20, TFT_WHITE);
    canvas.drawCircle(centerX, centerY, 20, TFT_DARKGREY);
    canvas.drawArc(centerX - 6, centerY - 5, 3, 2, 0, 180, TFT_BLACK);
    canvas.drawArc(centerX + 6, centerY - 5, 3, 2, 0, 180, TFT_BLACK);
    canvas.drawLine(centerX - 3, centerY + 6, centerX + 3, centerY + 6, TFT_BLACK);

    int zOffset = (millis() - stateStartTime) / 500 % 3;
    canvas.setTextColor(TFT_CYAN, TFT_BLACK);
    canvas.setCursor(centerX + 25, centerY - 20 + zOffset * 5);
    canvas.print("Z");
    canvas.setCursor(centerX + 32, centerY - 15 + zOffset * 5);
    canvas.print("z");
    canvas.setCursor(centerX + 37, centerY - 10 + zOffset * 5);
    canvas.print("z");

    // Recover 1 energy every 30 seconds of sleep
    if (millis() - lastEnergyGain > 30000) {
        pet.updateEnergy(1);
        lastEnergyGain = millis();
    }

    if (M5.BtnA.wasPressed() || M5.BtnB.wasPressed() || !isFlat) {
        currentState = STATE_IDLE;
        lastAutoStateChange = millis();
        M5.Speaker.tone(1200, 40);
    }
}
