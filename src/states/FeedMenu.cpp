#include "app/Game.h"

// Care menu: Meal, Snack, Medicine, Clean, Cancel.
// B moves the cursor, A confirms.

namespace {

const int OPT_MEAL = 0;
const int OPT_SNACK = 1;
const int OPT_MEDICINE = 2;
const int OPT_CLEAN = 3;
const int OPT_CANCEL = 4;
const int OPT_COUNT = 5;

int feedSelection = 0;
unsigned long enterStamp = 0;

// Short feedback line shown under the menu ("CURED!", "Too full", ...)
const char* feedbackText = nullptr;
uint16_t feedbackColor = TFT_WHITE;
unsigned long feedbackUntil = 0;

void showFeedback(const char* text, uint16_t color) {
    feedbackText = text;
    feedbackColor = color;
    feedbackUntil = millis() + 1500;
}

void drawOption(int index, int y, const char* label, bool available, const char* suffix) {
    if (available) {
        canvas.setTextColor(feedSelection == index ? TFT_GREEN : TFT_WHITE, TFT_BLACK);
    } else {
        canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
    }
    canvas.setCursor(10, y);
    canvas.print(feedSelection == index ? "> " : "  ");
    canvas.print(label);
    if (suffix) canvas.print(suffix);
}

}  // namespace

void handleFeedMenu() {
    if (stateJustEntered(enterStamp)) {
        feedSelection = 0;
        feedbackText = nullptr;
    }

    int centerX = canvas.width() / 2 + 60;
    int centerY = canvas.height() / 2 + 10;
    drawCharacter(centerX, centerY, false);

    canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
    canvas.setTextSize(2);
    canvas.setCursor(10, 6);
    canvas.print("CARE");
    canvas.setTextSize(1);

    bool sick = pet.isSick || pet.hasToothache;
    bool mealAvailable = pet.hunger < 4 && pet.canEat();
    bool snackAvailable = pet.happiness < 4 && pet.canEat();
    bool cleanAvailable = pet.poopCount > 0;

    char medSuffix[8];
    snprintf(medSuffix, sizeof(medSuffix), " x%d", pet.medicineNeeded);
    char cleanSuffix[8];
    snprintf(cleanSuffix, sizeof(cleanSuffix), " (%d)", pet.poopCount);

    drawOption(OPT_MEAL,     28, "Meal",     mealAvailable,  mealAvailable ? nullptr : (sick ? " sick" : " full"));
    drawOption(OPT_SNACK,    40, "Snack",    snackAvailable, snackAvailable ? nullptr : (sick ? " sick" : " full"));
    drawOption(OPT_MEDICINE, 52, "Medicine", sick,           sick ? medSuffix : nullptr);
    drawOption(OPT_CLEAN,    64, "Clean",    cleanAvailable, cleanAvailable ? cleanSuffix : nullptr);
    drawOption(OPT_CANCEL,   76, "Back",     true,           nullptr);

    if (feedbackText && millis() < feedbackUntil) {
        canvas.setTextColor(feedbackColor, TFT_BLACK);
        canvas.setCursor(10, 94);
        canvas.print(feedbackText);
    }

    canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
    canvas.setCursor(10, canvas.height() - 10);
    canvas.print("A:Select B:Next");

    if (M5.BtnA.wasPressed()) {
        switch (feedSelection) {
            case OPT_MEAL:
                if (!pet.canEat()) {
                    showFeedback("Too sick to eat!", TFT_RED);
                    M5.Speaker.tone(300, 150);
                } else if (pet.hunger >= 4) {
                    showFeedback("Already full!", TFT_ORANGE);
                    M5.Speaker.tone(400, 100);
                } else {
                    pet.updateHunger(1);
                    pet.updateWeight(1);
                    pet.resetSnackStreak();
                    currentState = STATE_EATING;
                    stateStartTime = millis();
                    M5.Speaker.tone(1500, 50);
                }
                break;

            case OPT_SNACK:
                if (!pet.canEat()) {
                    showFeedback("Too sick to eat!", TFT_RED);
                    M5.Speaker.tone(300, 150);
                } else if (pet.happiness >= 4) {
                    showFeedback("Doesn't want it", TFT_ORANGE);
                    M5.Speaker.tone(400, 100);
                } else {
                    if (pet.isSulking) pet.endSulking();
                    pet.updateHappiness(1);
                    pet.updateWeight(2);
                    pet.eatSnack();
                    lastSnackTime = millis();
                    currentState = STATE_EATING;
                    stateStartTime = millis();
                    M5.Speaker.tone(1500, 50);
                }
                break;

            case OPT_MEDICINE:
                if (!sick) {
                    showFeedback("Not sick!", TFT_ORANGE);
                    M5.Speaker.tone(400, 100);
                } else {
                    pet.giveMedicine();
                    lastMedicineTime = millis();
                    M5.Speaker.tone(1800, 80);
                    if (pet.medicineNeeded == 0 && !pet.isSick && !pet.hasToothache) {
                        showFeedback("CURED!", TFT_GREEN);
                    } else {
                        showFeedback("One more dose...", TFT_YELLOW);
                    }
                }
                break;

            case OPT_CLEAN:
                if (!cleanAvailable) {
                    showFeedback("Already clean!", TFT_ORANGE);
                    M5.Speaker.tone(400, 100);
                } else {
                    pet.cleanPoop();
                    showFeedback("Sparkling clean!", TFT_CYAN);
                    M5.Speaker.tone(1600, 60);
                }
                break;

            default:
                currentState = STATE_IDLE;
                M5.Speaker.tone(800, 50);
                break;
        }
    }

    if (M5.BtnB.wasPressed()) {
        feedSelection = (feedSelection + 1) % OPT_COUNT;
        M5.Speaker.tone(1100, 30);
    }
}
