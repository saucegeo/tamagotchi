#include "app/Game.h"

// Stardew-style fishing mini-game.
//
// 1. Wait for a bite (the bobber dips and a "!" appears).
// 2. Press A quickly to hook the fish.
// 3. Hold A to raise the green zone and keep the fish inside it.
//    Release A to let the zone sink. Fill the progress bar to catch it.
//
// Three casts per session. The final score feeds the shared result screen.

namespace {

enum FishPhase {
    FP_INTRO,
    FP_WAIT,
    FP_BITE,
    FP_REEL,
    FP_CAST_RESULT
};

struct FishType {
    const char* name;
    float speed;      // max fish speed, pixels per frame
    int points;       // score for catching it
};

const FishType FISH_TYPES[] = {
    {"Sardine", 1.3f, 2},
    {"Carp",    1.9f, 2},
    {"Salmon",  2.5f, 3},
    {"Catfish", 3.1f, 3}
};

const int TOTAL_CASTS = 3;

// Reel bar geometry (screen is 240x135 in landscape)
const int BAR_X = 200;
const int BAR_Y = 8;
const int BAR_W = 18;
const int BAR_H = 119;
const int ZONE_H = 38;
const int FISH_H = 10;

const int PROG_X = 224;
const int PROG_W = 8;

// Session state
FishPhase phase = FP_INTRO;
unsigned long phaseStart = 0;
unsigned long lastInitStamp = 0;

int castsDone = 0;
int fishCaught = 0;

// Current cast
unsigned long biteAt = 0;
const FishType* currentFish = &FISH_TYPES[0];
bool caughtThisCast = false;
bool perfectCast = true;

// Reel state
float zoneY = 0;
float zoneVel = 0;
float fishY = 0;
float fishTarget = 0;
unsigned long nextTargetAt = 0;
float progress = 25;

void startWait() {
    phase = FP_WAIT;
    phaseStart = millis();
    biteAt = phaseStart + random(1800, 4500);
    caughtThisCast = false;
    perfectCast = true;
}

void startReel() {
    int r = random(100);
    if (r < 35) currentFish = &FISH_TYPES[0];
    else if (r < 65) currentFish = &FISH_TYPES[1];
    else if (r < 90) currentFish = &FISH_TYPES[2];
    else currentFish = &FISH_TYPES[3];

    phase = FP_REEL;
    phaseStart = millis();
    zoneY = BAR_H - ZONE_H;
    zoneVel = 0;
    fishY = random(0, BAR_H - FISH_H);
    fishTarget = fishY;
    nextTargetAt = 0;
    progress = 25;
}

void endCast(bool caught) {
    caughtThisCast = caught;
    castsDone++;
    if (caught) {
        fishCaught++;
        gameScore += currentFish->points + (perfectCast ? 1 : 0);
        pet.updateHappiness(1);
        M5.Speaker.tone(1568, 80);
    } else {
        M5.Speaker.tone(300, 150);
    }
    phase = FP_CAST_RESULT;
    phaseStart = millis();
}

void drawScene(int bobberDip, bool alert) {
    int w = 192;
    uint16_t sky = canvas.color565(255, 214, 224);
    uint16_t water = canvas.color565(40, 110, 190);
    uint16_t waterLight = canvas.color565(90, 160, 230);

    canvas.fillRect(0, 0, w, 78, sky);
    canvas.fillRect(0, 78, w, canvas.height() - 78, water);

    // Little waves
    int t = millis() / 250;
    for (int i = 0; i < 6; i++) {
        int wx = (i * 37 + t * 3) % (w - 10);
        canvas.drawFastHLine(wx, 90 + (i % 3) * 14, 8, waterLight);
    }

    // Dock + pet
    canvas.fillRect(0, 70, 58, 6, TFT_BROWN);
    canvas.fillRect(4, 76, 4, 14, TFT_BROWN);
    canvas.fillRect(48, 76, 4, 14, TFT_BROWN);
    drawCharacter(30, 46);

    // Rod and line
    int rodTipX = 80;
    int rodTipY = 22;
    int bobX = 128;
    int bobY = 84 + bobberDip;
    canvas.drawLine(48, 56, rodTipX, rodTipY, TFT_BROWN);
    canvas.drawLine(rodTipX, rodTipY, bobX, bobY, TFT_WHITE);

    // Bobber
    canvas.fillCircle(bobX, bobY, 3, TFT_RED);
    canvas.fillRect(bobX - 3, bobY, 7, 3, TFT_WHITE);

    if (alert) {
        canvas.setTextSize(3);
        canvas.setTextColor(TFT_YELLOW, sky);
        canvas.setCursor(bobX - 6, bobY - 40);
        canvas.print("!");
        canvas.setTextSize(1);
    }
}

void drawHud() {
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_BLACK, canvas.color565(255, 214, 224));
    canvas.setCursor(4, 4);
    canvas.printf("Cast %d/%d  Fish %d", min(castsDone + 1, TOTAL_CASTS), TOTAL_CASTS, fishCaught);
}

void drawReelBar() {
    // Bar background
    canvas.fillRect(BAR_X, BAR_Y, BAR_W, BAR_H, canvas.color565(20, 50, 110));
    canvas.drawRect(BAR_X - 1, BAR_Y - 1, BAR_W + 2, BAR_H + 2, TFT_WHITE);

    // Catch zone
    canvas.fillRect(BAR_X + 1, BAR_Y + (int)zoneY, BAR_W - 2, ZONE_H, canvas.color565(70, 200, 90));

    // Fish
    int fy = BAR_Y + (int)fishY;
    canvas.fillEllipse(BAR_X + BAR_W / 2, fy + FISH_H / 2, 6, 4, TFT_ORANGE);
    canvas.fillTriangle(BAR_X + BAR_W / 2 + 5, fy + FISH_H / 2,
                        BAR_X + BAR_W / 2 + 9, fy + 1,
                        BAR_X + BAR_W / 2 + 9, fy + FISH_H - 1, TFT_ORANGE);
    canvas.fillCircle(BAR_X + BAR_W / 2 - 3, fy + FISH_H / 2 - 1, 1, TFT_BLACK);

    // Progress bar (fills from the bottom)
    canvas.drawRect(PROG_X - 1, BAR_Y - 1, PROG_W + 2, BAR_H + 2, TFT_WHITE);
    int fill = (int)(progress * BAR_H / 100.0f);
    uint16_t c = progress > 66 ? TFT_GREEN : (progress > 33 ? TFT_YELLOW : TFT_RED);
    canvas.fillRect(PROG_X, BAR_Y + BAR_H - fill, PROG_W, fill, c);
}

void updateReel() {
    unsigned long now = millis();

    // Fish picks a new target every so often
    if (now >= nextTargetAt) {
        fishTarget = random(0, BAR_H - FISH_H);
        nextTargetAt = now + random(350, 1000);
    }
    float diff = fishTarget - fishY;
    float step = currentFish->speed;
    if (diff > step) diff = step;
    if (diff < -step) diff = -step;
    fishY += diff;

    // Zone physics: A lifts it, gravity pulls it down
    if (M5.BtnA.isPressed()) {
        zoneVel -= 0.55f;
    } else {
        zoneVel += 0.40f;
    }
    if (zoneVel > 4.5f) zoneVel = 4.5f;
    if (zoneVel < -4.5f) zoneVel = -4.5f;
    zoneY += zoneVel;
    if (zoneY < 0) { zoneY = 0; zoneVel = 0; }
    if (zoneY > BAR_H - ZONE_H) { zoneY = BAR_H - ZONE_H; zoneVel = -zoneVel * 0.35f; }

    // Is the fish inside the zone?
    float fishMid = fishY + FISH_H / 2.0f;
    bool inside = fishMid >= zoneY && fishMid <= zoneY + ZONE_H;
    if (inside) {
        progress += 1.2f;
    } else {
        progress -= 0.8f;
        perfectCast = false;
    }
}

}  // namespace

void handleMinigameFishing() {
    unsigned long now = millis();

    // First frame after the menu started this state
    if (stateStartTime != lastInitStamp) {
        lastInitStamp = stateStartTime;
        phase = FP_INTRO;
        phaseStart = now;
        castsDone = 0;
        fishCaught = 0;
        gameScore = 0;
        gameActive = true;
    }

    // Hold B to bail out
    if (M5.BtnB.pressedFor(1000)) {
        currentState = STATE_IDLE;
        gameActive = false;
        M5.Speaker.tone(800, 50);
        return;
    }

    switch (phase) {
        case FP_INTRO: {
            canvas.fillScreen(canvas.color565(40, 110, 190));
            canvas.setTextColor(TFT_YELLOW, canvas.color565(40, 110, 190));
            canvas.setTextSize(2);
            canvas.setCursor(60, 20);
            canvas.print("FISHING!");
            canvas.setTextSize(1);
            canvas.setTextColor(TFT_WHITE, canvas.color565(40, 110, 190));
            canvas.setCursor(20, 52);
            canvas.print("Press A when you see the !");
            canvas.setCursor(20, 66);
            canvas.print("Hold A to lift the green zone");
            canvas.setCursor(20, 80);
            canvas.print("Keep the fish inside it");
            canvas.setCursor(20, 110);
            canvas.setTextColor(TFT_CYAN, canvas.color565(40, 110, 190));
            canvas.print("Hold B to quit");
            if (now - phaseStart > 3500 || M5.BtnA.wasPressed()) {
                startWait();
            }
            break;
        }

        case FP_WAIT: {
            int dip = ((now / 400) % 2) ? 1 : 0;
            drawScene(dip, false);
            drawHud();
            canvas.setTextColor(TFT_BLACK, canvas.color565(40, 110, 190));
            canvas.setCursor(70, canvas.height() - 12);
            canvas.setTextColor(TFT_WHITE, canvas.color565(40, 110, 190));
            canvas.print("Waiting...");
            if (now >= biteAt) {
                phase = FP_BITE;
                phaseStart = now;
                M5.Speaker.tone(2000, 80);
            }
            break;
        }

        case FP_BITE: {
            drawScene(5, true);
            drawHud();
            if (M5.BtnA.wasPressed()) {
                M5.Speaker.tone(1400, 50);
                startReel();
            } else if (now - phaseStart > 800) {
                currentFish = &FISH_TYPES[0];
                caughtThisCast = false;
                endCast(false);
            }
            break;
        }

        case FP_REEL: {
            drawScene(3 + (now / 120) % 3, false);
            drawHud();
            updateReel();
            drawReelBar();

            if (progress >= 100) {
                endCast(true);
            } else if (progress <= 0) {
                endCast(false);
            }
            break;
        }

        case FP_CAST_RESULT: {
            drawScene(0, false);
            drawHud();
            canvas.fillRect(10, 90, 172, 36, TFT_BLACK);
            canvas.drawRect(10, 90, 172, 36, TFT_WHITE);
            canvas.setTextSize(1);
            canvas.setCursor(18, 96);
            if (caughtThisCast) {
                canvas.setTextColor(TFT_GREEN, TFT_BLACK);
                canvas.printf("Caught a %s!", currentFish->name);
                canvas.setCursor(18, 110);
                canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
                canvas.print(perfectCast ? "PERFECT! +bonus" : "Nice catch!");
            } else {
                canvas.setTextColor(TFT_RED, TFT_BLACK);
                canvas.print("It got away...");
                canvas.setCursor(18, 110);
                canvas.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
                canvas.print("Try again!");
            }

            if (now - phaseStart > 1800) {
                if (castsDone >= TOTAL_CASTS) {
                    currentState = STATE_MINIGAME_RESULT;
                    stateStartTime = now;
                    gameActive = false;
                    M5.Speaker.tone(1800, 100);
                } else {
                    startWait();
                }
            }
            break;
        }
    }
}
