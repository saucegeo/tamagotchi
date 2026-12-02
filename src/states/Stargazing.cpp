#include "app/Game.h"

// Handle the stargazing state
void handleStargazing() {

    // Create the starfield backgroud
    // 30 stars per frame
    for (int i = 0; i < 30; i++) {
        // Scatters the stars on the screen to look random
        int sx = (i * 37) % canvas.width(); 
        int sy = (i * 23) % canvas.height();

        // For the first half second is bright white
        // For the second half second becomes grey
        // This create the blinking effect
        int brightness = (millis() + i * 100) % 1000 < 500 ? TFT_WHITE : TFT_DARKGREY;
        canvas.fillCircle(sx, sy, 1, brightness);
    }

    // Draw the character
    int centerX = canvas.width() / 2 + 30;
    int centerY = canvas.height() / 2 + 20;
    drawCharacter(centerX, centerY);

    // Shooting star every few seconds
    unsigned long t = millis() % 4000;
    if (t < 600) {
        int sx = 20 + (int)(t / 4);
        int sy = 10 + (int)(t / 12);
        canvas.drawLine(sx, sy, sx - 10, sy - 4, TFT_YELLOW);
    }

    // Text showed at the top left of the screen
    canvas.setTextColor(TFT_CYAN, TFT_BLACK);
    canvas.setCursor(10, 10);
    canvas.print("So beautiful...");

    // Text showed at the bottom
    canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
    canvas.setCursor(10, canvas.height() - 10);
    canvas.print("Tilt back to stop");

    // Go back to the idle state when not tilted
    if (!isTiltedDown) {
        // Only a real moment of stargazing (5s+) cheers the pet up,
        // and at most once every 10 minutes.
        static unsigned long lastReward = 0;
        unsigned long now = millis();
        if (now - stateStartTime > 5000 &&
            (lastReward == 0 || now - lastReward > 600000)) {
            pet.updateHappiness(1);
            lastReward = now;
        }
        currentState = STATE_IDLE;
    }
}