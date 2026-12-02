#include "FortuneCookie.h"
#include "FortuneMessages.h"
#include "app/GameContext.h"
#include "app/Game.h"

// Calculate array size dynamically
// Number of messages can grow 
int totalFortunes = sizeof(fortuneMessages)/sizeof(fortuneMessages[0]);

int randomFortune;

// Function handling fortune cookie minigame behavior
void handleFortuneCookie() {
    static bool cookieCracked = false;

    // keep track of when is the cookie cracked
    static unsigned long crackTime = 0;

    int centerX = canvas.width() / 2;
    int centerY = canvas.height() / 2;
    // Time elapsed for the minigame fortune cookie
    unsigned long elapsed = millis() - stateStartTime;

    canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
    canvas.setTextSize(2);
    canvas.setCursor(10, 10);
    canvas.print("FORTUNE");
    canvas.setTextSize(1);

    // Run only if the cookie is not cracked
    if (!cookieCracked) {

        // Subtext under the minigame title
        canvas.setTextColor(TFT_WHITE, TFT_BLACK);
        canvas.setCursor(15, 30);
        canvas.print("Press to crack!");

        // The fortune cookie shake on the idle screen of the minigame
        // Draw the fortune cookie
        int wobble = (millis() / 200) % 2;
        canvas.fillCircle(centerX, centerY + wobble, 12, TFT_ORANGE);
        canvas.fillCircle(centerX, centerY + wobble, 10, 0xFDA0);
        canvas.drawArc(centerX, centerY + wobble, 12, 10, 90, 270, TFT_BROWN);
        canvas.fillCircle(centerX - 4, centerY - 3 + wobble, 2, TFT_YELLOW);

        // Text at the bottom left of the screen
        // Inform the player both A or B can be used to crack the fortune cookie
        canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
        canvas.setCursor(10, canvas.height() - 10);
        canvas.print("Press any button");

        // The minigame starts
        if (M5.BtnA.wasPressed() || M5.BtnB.wasPressed()) {
            cookieCracked = true;
            crackTime = millis();
            M5.Speaker.tone(1100, 120);
        }
    
    } else { // The cookie is being cracked open

        // Time after the cookie has been cracked (total - crack)
        unsigned long crackElapsed = millis() - crackTime;

        if (crackElapsed < 1000) {
            int separation = crackElapsed / 20;

            canvas.fillCircle(centerX - separation, centerY, 10, TFT_ORANGE);
            canvas.fillCircle(centerX + separation, centerY, 10, TFT_ORANGE);


            canvas.drawLine(centerX - separation + 8, centerY - 5, centerX - separation + 10, centerY + 5, TFT_BROWN);
            canvas.drawLine(centerX + separation - 8, centerY - 5, centerX + separation - 10, centerY + 5, TFT_BROWN);


            for (int i = 0; i < 5; i++) {
                int crumbY = centerY + (crackElapsed / 30) + (i * 3);
                canvas.fillCircle(centerX - 5 + i * 2, crumbY, 1, TFT_BROWN);
            }

        } else {

            canvas.setTextColor(TFT_CYAN, TFT_BLACK);
            canvas.setCursor(10, 30);


            // Word wrap that fits the 240px screen (6px per character).
            // A "\n" in a message forces a new line.
            const char* fortune = fortuneMessages[randomFortune];
            const int MAX_CHARS = 36;
            int lineY = 32;
            int col = 0;
            const char* p = fortune;
            while (*p && lineY < canvas.height() - 20) {
                if (*p == '\n') { lineY += 11; col = 0; p++; continue; }
                if (*p == ' ') {
                    if (col > 0) { canvas.print(' '); col++; }
                    p++;
                    continue;
                }
                // Measure the next word
                int len = 0;
                while (p[len] && p[len] != ' ' && p[len] != '\n') len++;
                if (col > 0 && col + len > MAX_CHARS) { lineY += 11; col = 0; }
                canvas.setCursor(10 + col * 6, lineY);
                for (int i = 0; i < len; i++) canvas.print(p[i]);
                col += len;
                p += len;
            }

            if ((crackElapsed / 300) % 2 == 0) {
                canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
                canvas.setCursor(5, 25);
                canvas.print("*");
                canvas.setCursor(canvas.width() - 10, 28);
                canvas.print("*");
                canvas.setCursor(12, 65);
                canvas.print("*");
            }

            canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
            canvas.setCursor(10, canvas.height() - 10);
            canvas.print("Press any button");

            if (M5.BtnA.wasPressed() || M5.BtnB.wasPressed()) {
                pet.updateHappiness(1);
                currentState = STATE_IDLE;
                cookieCracked = false;
                M5.Speaker.tone(1500, 50);
            }
        }
    }
}