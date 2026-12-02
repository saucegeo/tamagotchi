#include "app/Game.h"
#include "app/GameContext.h"
#include <M5Unified.h>

int minigameSelection = 0;

namespace {

enum MenuItem {
    ITEM_MOOD,
    ITEM_DIARY,
    ITEM_CATCH,
    ITEM_JUMP,
    ITEM_FISH,
    ITEM_FORTUNE,
    ITEM_DANCE,
    ITEM_SHAKE,
    ITEM_CANDLE,
    ITEM_LOVE,
    ITEM_MUSIC,
    ITEM_EXIT,
    ITEM_COUNT
};

const char* itemLabel(int i) {
    switch (i) {
        case ITEM_MOOD:    return "MY MOOD";
        case ITEM_DIARY:   return "MOOD DIARY";
        case ITEM_CATCH:   return "CATCH";
        case ITEM_JUMP:    return "JUMP";
        case ITEM_FISH:    return "FISHING";
        case ITEM_FORTUNE: return "FORTUNE";
        case ITEM_DANCE:   return "DANCE";
        case ITEM_SHAKE:   return "SHAKE";
        case ITEM_CANDLE:  return "CANDLE";
        case ITEM_LOVE:    return "LOVE";
        case ITEM_MUSIC:   return bgMusicEnabled ? "MUSIC: ON" : "MUSIC: OFF";
        default:           return "EXIT";
    }
}

// Games that are not allowed while the pet is sick
bool isGame(int i) {
    return i != ITEM_MUSIC && i != ITEM_EXIT && i != ITEM_FORTUNE &&
           i != ITEM_MOOD && i != ITEM_DIARY;
}

void goIdle() {
    currentState = STATE_IDLE;
    minigameSelection = 0;
    M5.Speaker.tone(800, 50);
}

}  // namespace

void handleMinigameMenu() {
    canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
    canvas.setTextSize(2);
    canvas.setCursor(20, 10);
    canvas.print("PLAY");
    canvas.setTextSize(1);

    bool sick = !pet.canPlay();
    if (sick) {
        canvas.setTextColor(TFT_RED, TFT_BLACK);
        canvas.setCursor(80, 14);
        canvas.print("SICK! Give medicine");
    }

    // Show previous / current / next item
    for (int row = 0; row < 3; row++) {
        int index = minigameSelection - 1 + row;
        if (index < 0 || index >= ITEM_COUNT) continue;

        bool selected = (row == 1);
        bool locked = sick && isGame(index);
        uint16_t color = locked ? TFT_DARKGREY : (selected ? TFT_GREEN : TFT_WHITE);
        canvas.setTextColor(color, TFT_BLACK);
        canvas.setCursor(20, 38 + (row * 16));
        canvas.print(selected ? "> " : "  ");
        canvas.print(itemLabel(index));
    }

    // Position indicator
    canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
    canvas.setCursor(canvas.width() - 40, canvas.height() - 10);
    canvas.printf("%d/%d", minigameSelection + 1, ITEM_COUNT);

    canvas.setCursor(10, canvas.height() - 10);
    canvas.print("A:Select B:Next");

    if (M5.BtnA.wasPressed()) {
        if (sick && isGame(minigameSelection)) {
            M5.Speaker.tone(300, 150);
            return;
        }

        stateStartTime = millis();
        M5.Speaker.tone(1600, 50);

        switch (minigameSelection) {
            case ITEM_MOOD:
                currentState = STATE_MOOD_CHECKIN;
                break;
            case ITEM_DIARY:
                currentState = STATE_MOOD_HISTORY;
                break;
            case ITEM_CATCH:
                currentState = STATE_MINIGAME_CATCH;
                gameScore = 0;
                gameActive = true;
                break;
            case ITEM_JUMP:
                currentState = STATE_MINIGAME_JUMP;
                gameScore = 0;
                gameActive = true;
                break;
            case ITEM_FISH:
                currentState = STATE_MINIGAME_FISHING;
                gameScore = 0;
                gameActive = true;
                break;
            case ITEM_FORTUNE:
                currentState = STATE_FORTUNE_COOKIE;
                randomFortune = random(0, totalFortunes);
                break;
            case ITEM_DANCE:
                currentState = STATE_DANCE_MUSIC;
                break;
            case ITEM_SHAKE:
                currentState = STATE_SHAKE_CLEAN;
                roomMess = 20;
                shakeCount = 0;
                break;
            case ITEM_CANDLE:
                currentState = STATE_BLOW_CANDLE;
                break;
            case ITEM_LOVE:
                currentState = STATE_LOVE_METER;
                heartLevel = 0;
                buttonPressCount = 0;
                loveMeterStartTime = millis();
                break;
            case ITEM_MUSIC:
                setBackgroundMusicEnabled(!bgMusicEnabled);
                break;
            default:
                goIdle();
                break;
        }
    } else if (M5.BtnB.wasPressed()) {
        minigameSelection = (minigameSelection + 1) % ITEM_COUNT;
        M5.Speaker.tone(1100, 30);
    }

    if (M5.BtnB.pressedFor(1000)) {
        goIdle();
    }
}
