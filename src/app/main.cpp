#include <M5Unified.h>
#include <EEPROM.h>
#include "app/Game.h"
#include "hardware/Battery.h"
#include "net/TimeSync.h"
#include <time.h>

// ---- Settings you can tweak ----
// Pet gets 1 year older for every AGE_INTERVAL_MIN minutes the device is on.
const unsigned int AGE_INTERVAL_MIN = 24 * 60;
// How often a surprise love note can pop up when the pet is happy.
const unsigned long LOVE_NOTE_MIN_MS = 20UL * 60UL * 1000UL;
const unsigned long LOVE_NOTE_MAX_MS = 45UL * 60UL * 1000UL;

// EEPROM layout (bytes 0-17 are the pet, see Pet::saveToEEPROM)
const int EEPROM_ADDR_AGE_LO = 18;
const int EEPROM_ADDR_AGE_HI = 19;
// EEPROM_ADDR_MUSIC = 20 (AudioPlayer.h)
const int EEPROM_ADDR_MAGIC = 100;
const uint8_t EEPROM_MAGIC = 0x42;

unsigned int ageMinutes = 0;          // minutes towards the next birthday
unsigned long lastMinuteTick = 0;
unsigned long nextLoveNote = 0;
int lastSpecialDayShown = -1;

// Reads the RTC (if the board has one) and sets currentSpecialDay.
// Returns the current month, or 0 if the date is unknown.
int refreshSpecialDay() {
    // The StickS3 has no clock chip; the date comes from Wi-Fi at boot
    if (!clockIsSet()) {
        currentSpecialDay = -1;
        return 0;
    }
    time_t now = time(nullptr);
    struct tm lt;
    localtime_r(&now, &lt);
    currentSpecialDay = checkSpecialDay(lt.tm_mon + 1, lt.tm_mday);
    return lt.tm_mon + 1;
}

// Boot screen while connecting to Wi-Fi
void bootStatus(const char* msg) {
    canvas.fillScreen(TFT_BLACK);
    canvas.setTextColor(TFT_MAGENTA, TFT_BLACK);
    canvas.setTextSize(2);
    canvas.setCursor(20, 40);
    canvas.print("Waking up...");
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
    canvas.setCursor(20, 75);
    canvas.print(msg);
    canvas.pushSprite(0, 0);
}

void saveAll() {
    pet.saveToEEPROM();
    EEPROM.write(EEPROM_ADDR_AGE_LO, ageMinutes & 0xFF);
    EEPROM.write(EEPROM_ADDR_AGE_HI, (ageMinutes >> 8) & 0xFF);
    EEPROM.commit();
}

void setup() {

    // The internal mic is only switched on during the candle game
    // (it shares the audio bus with the speaker).
    auto cfg = M5.config();
    cfg.internal_mic = true;
    M5.begin(cfg);

    Serial.begin(115200);
    Serial.println("\n=== Tamagotchi Starting ===");


    // M5.begin(cfg) configures and manages internal hardware pins
    // pinMode(4, OUTPUT);
    // digitalWrite(4, HIGH);

    M5.Display.setRotation(1);
    M5.Display.setBrightness(100);

    canvas.setColorDepth(8);
    if (!canvas.createSprite(M5.Display.width(), M5.Display.height())) {

        canvas.setColorDepth(4);
        canvas.createSprite(M5.Display.width(), M5.Display.height());
    }


    // Mood diary storage, then the date over Wi-Fi
    bootStatus("Opening the diary...");
    if (!journalBegin()) {
        Serial.println("LittleFS mount failed");
    }
    syncClockOverWifi(bootStatus);

    EEPROM.begin(512);

    uint8_t magicByte = EEPROM.read(EEPROM_ADDR_MAGIC);
    if (magicByte != EEPROM_MAGIC) {

        EEPROM.write(EEPROM_ADDR_MAGIC, EEPROM_MAGIC);
        EEPROM.write(0, 0);
        EEPROM.write(1, 8);
        EEPROM.write(2, 4);
        EEPROM.write(3, 4);
        EEPROM.write(4, 12);
        EEPROM.write(5, 0);
        EEPROM.write(6, 0);
        EEPROM.write(7, 10);
        EEPROM.write(8, 0);
        EEPROM.write(9, 0);
        EEPROM.write(10, 0);
        EEPROM.write(11, 0);
        EEPROM.write(12, 1);
        EEPROM.write(13, 1);
        EEPROM.write(14, 0);
        EEPROM.write(15, 0);
        EEPROM.write(16, 0);
        EEPROM.write(17, 0);
        EEPROM.write(EEPROM_ADDR_AGE_LO, 0);
        EEPROM.write(EEPROM_ADDR_AGE_HI, 0);
        EEPROM.write(EEPROM_ADDR_MUSIC, 0);
        EEPROM.commit();
    }


    pet.loadFromEEPROM();
    ageMinutes = EEPROM.read(EEPROM_ADDR_AGE_LO) | (EEPROM.read(EEPROM_ADDR_AGE_HI) << 8);
    if (ageMinutes >= AGE_INTERVAL_MIN) ageMinutes = 0;
    bgMusicEnabled = EEPROM.read(EEPROM_ADDR_MUSIC) == 1;

    clockSetTime = millis();
    hatchTime = millis();

    M5.Imu.begin();


    Serial.println("=== Setup Complete ===");


    M5.Speaker.tone(1047, 100);
    delay(120);
    M5.Speaker.tone(1319, 100);
    delay(120);
    M5.Speaker.tone(1568, 100);
    delay(120);
    M5.Speaker.tone(2093, 150);
    delay(200);


    // December? Start with the Christmas carols.
    int month = refreshSpecialDay();
    startBackgroundMusic(month == 12 ? christmasTrackIndex() : 0);

    lastMinuteTick = millis();
    nextLoveNote = millis() + random(LOVE_NOTE_MIN_MS, LOVE_NOTE_MAX_MS);


    delay(100);
}


void loop() {
    unsigned long now = millis();

    yield();

    M5.update();

    static unsigned long lastDebugPrint = 0;
    if (now - lastDebugPrint > 2000) {
        Serial.printf("State:%d Flat:%d TiltUp:%d AccZ:%.2f AccY:%.2f BtnA:%d BtnB:%d\n",
                      currentState, isFlat, isTiltedDown, isTiltedUp, accelZ, accelY,
                      M5.BtnA.isPressed(), M5.BtnB.isPressed());
        lastDebugPrint = now;
    }


    M5.Imu.getAccel(&accelX, &accelY, &accelZ);
    M5.Imu.getGyro(&gyroX, &gyroY, &gyroZ);


    // Safety net: the mic must never stay on outside the candle game
    if (micActive && currentState != STATE_BLOW_CANDLE &&
        currentState != STATE_MOOD_CHECKIN) {
        micStop();
    }

    updateBattery();
    bool lowBattery = batteryLevel >= 0 && batteryLevel < 20;

    isFlat = (abs(accelZ - 1.0) < 0.2 && abs(accelX) < 0.2 && abs(accelY) < 0.2);






    static unsigned long lastButtonTime = 0;
    if (M5.BtnA.isPressed() || M5.BtnB.isPressed()) {
        lastButtonTime = now;
    }

    // Falls asleep after lying flat for a minute without being touched
    if (isFlat && currentState == STATE_IDLE &&
        (now - lastAutoStateChange > AUTO_STATE_COOLDOWN) &&
        (now - lastButtonTime > 60000)) {
        currentState = STATE_SLEEPING;
        stateStartTime = now;
        lastAutoStateChange = now;
    }


    if (!isFlat && currentState == STATE_SLEEPING) {
        currentState = STATE_IDLE;
        lastAutoStateChange = now;
    }


    isTiltedDown = (accelY > 0.7);
    isTiltedUp = (accelY < -0.7);   

    if (isTiltedDown && currentState == STATE_IDLE &&
        (now - lastAutoStateChange > AUTO_STATE_COOLDOWN)) {
        currentState = STATE_STARGAZING;
        stateStartTime = now;
        lastAutoStateChange = now;
    }


    float totalAccel = sqrt(accelX*accelX + accelY*accelY + accelZ*accelZ);
    if (totalAccel > 2.0) {
        if (now - lastShakeTime > 300) {
            shakeCount++;
            lastShakeTime = now;
            if (currentState == STATE_SHAKE_CLEAN) {
                M5.Speaker.tone(1500, 30);
            }
        }
    }



    static float lastAccelZ = 0;
    if (accelZ > 1.2 && lastAccelZ < 1.0) {
        if (now - lastStepTime > 400 && now - lastStepTime < 1200) {
            stepCount++;
            if (stepCount % 10 == 0) {
                pet.updateEnergy(1);
            }
        }
        lastStepTime = now;
    }
    lastAccelZ = accelZ;







    int animSpeed = lowBattery ? 400 : 200;



    // Like a real Tamagotchi, the pet doesn't get hungry or sad while asleep
    if (currentState == STATE_SLEEPING) {
        lastHungerUpdate = now;
        lastHappinessUpdate = now;
        lastEnergyUpdate = now;
    }

    if (now - lastHungerUpdate > HUNGER_INTERVAL) {
        pet.hunger--;
        if (pet.hunger < 0) pet.hunger = 0;
        lastHungerUpdate = now;
    }

    if (now - lastHappinessUpdate > HAPPINESS_INTERVAL) {
        pet.happiness--;
        if (pet.happiness < 0) pet.happiness = 0;
        lastHappinessUpdate = now;
    }

    if (now - lastEnergyUpdate > ENERGY_INTERVAL) {
        pet.energy--;
        if (pet.energy < 0) pet.energy = 0;
        lastEnergyUpdate = now;
    }


    if (now - lastMinuteTick >= 60000) {
        lastMinuteTick = now;

        if (currentState != STATE_DEAD && pet.stage != STAGE_EGG) {
            ageMinutes++;
            if (ageMinutes >= AGE_INTERVAL_MIN) {
                ageMinutes = 0;
                pet.updateAge();
                M5.Speaker.tone(1568, 120);
            }
        }

        refreshSpecialDay();
    }

    // Special day (birthday, Valentine's, Christmas...): show the message once
    if (currentSpecialDay >= 0 && currentSpecialDay != lastSpecialDayShown &&
        currentState == STATE_IDLE) {
        lastSpecialDayShown = currentSpecialDay;
        loveNoteText = specialDays[currentSpecialDay].message;
        currentState = STATE_LOVE_NOTE;
        stateStartTime = now;
    }

    // Daily mood check-in
    if (currentState == STATE_IDLE && journalCheckInDue(now)) {
        currentState = STATE_MOOD_CHECKIN;
        stateStartTime = now;
    }

    // Surprise love note when the pet is happy
    if (currentState == STATE_IDLE && now >= nextLoveNote) {
        nextLoveNote = now + random(LOVE_NOTE_MIN_MS, LOVE_NOTE_MAX_MS);
        if (pet.happiness >= 3 && !pet.isSick) {
            loveNoteText = nullptr;  // pick a random one
            currentState = STATE_LOVE_NOTE;
            stateStartTime = now;
        }
    }

    if (currentState != STATE_DEAD) {
        schedulePoop();
    }


    if (pet.stage != STAGE_ADULT && currentState != STATE_DEAD) {
        checkEvolution();
    }



    if (currentState == STATE_IDLE && pet.stage >= STAGE_CHILD) {
        if (nextDisciplineCall == 0) {
            nextDisciplineCall = now + random(1800000, 3600000);
        }
        if (now >= nextDisciplineCall) {

            currentState = STATE_DISCIPLINE_CALL;
            stateStartTime = now;
            nextDisciplineCall = 0;
        }
    }



    updateSicknessSystem();



    if (currentState != STATE_DEAD && !isDead) {
        if (checkDeathConditions()) {
            isDead = true;
            currentState = STATE_DEAD;
            stateStartTime = now;

            M5.Speaker.tone(800, 200);
            delay(200);
            M5.Speaker.tone(600, 200);
            delay(200);
            M5.Speaker.tone(400, 400);
        }
    }


    if (now - lastAnimUpdate > animSpeed) {
        animationFrame++;
        lastAnimUpdate = now;
    }



    static GameState lastMusicState = STATE_IDLE;
    if (currentState != lastMusicState) {

        if (currentState == STATE_IDLE || currentState == STATE_FEED_MENU ||
            currentState == STATE_MINIGAME_MENU || currentState == STATE_SLEEPING) {
            if (!bgMusicPlaying) {
                startBackgroundMusic(currentBGTrack);
            }
        } else if (currentState == STATE_MINIGAME_CATCH || currentState == STATE_MINIGAME_JUMP ||
                   currentState == STATE_MINIGAME_FISHING || currentState == STATE_DANCE_MUSIC) {

            stopBackgroundMusic();
        }
        lastMusicState = currentState;
    }


    if (currentState == STATE_IDLE || currentState == STATE_FEED_MENU ||
        currentState == STATE_MINIGAME_MENU || currentState == STATE_SLEEPING) {
        updateBackgroundMusic();
    }


    canvas. fillScreen(TFT_BLACK);


    switch (currentState) {
        case STATE_IDLE:
            handleIdleState();
            break;
        case STATE_EATING:
            handleEatingState();
            break;
        case STATE_PLAYING:
            handlePlayingState();
            break;
        case STATE_SLEEPING:
            handleSleepingState();
            break;
        case STATE_ATTENTION_NEEDED:
            handleAttentionNeededState();
            break;
        case STATE_LOVE_NOTE:
            handleLoveNoteState();
            break;
        case STATE_MINIGAME_MENU:
            handleMinigameMenu();
            break;
        case STATE_MINIGAME_CATCH:
            handleMinigameCatch();
            break;
        case STATE_MINIGAME_JUMP:
            handleMinigameJump();
            break;
        case STATE_MINIGAME_FISHING:
            handleMinigameFishing();
            break;
        case STATE_MINIGAME_RESULT:
            handleMinigameResult();
            break;
        case STATE_DANCE_MUSIC:
            handleDanceMusic();
            break;
        case STATE_STARGAZING:
            handleStargazing();
            break;

        case STATE_BLOW_CANDLE:
            handleBlowCandle();
            break;

        case STATE_FORTUNE_COOKIE:
            handleFortuneCookie();
            break;

        case STATE_SHAKE_CLEAN:
            handleShakeClean();
            break;
        case STATE_LOVE_METER:
            handleLoveMeter();
            break;
        case STATE_DEAD:
            handleDeathState();
            break;
        case STATE_DISCIPLINE_CALL:
            handleDisciplineCall();
            break;
        case STATE_FEED_MENU:
            handleFeedMenu();
            break;
        case STATE_MOOD_CHECKIN:
            handleMoodCheckin();
            break;
        case STATE_MOOD_HISTORY:
            handleMoodHistory();
            break;
        case STATE_SICK:
            drawCharacter(canvas.width() / 2 + 30, canvas.height() / 2 + 10);
            break;
    }


    if (currentState != STATE_MINIGAME_MENU &&
        currentState != STATE_MINIGAME_CATCH &&
        currentState != STATE_MINIGAME_JUMP &&
        currentState != STATE_MINIGAME_FISHING &&
        currentState != STATE_MINIGAME_RESULT &&
        currentState != STATE_FORTUNE_COOKIE &&
        currentState != STATE_DANCE_MUSIC &&
        currentState != STATE_STARGAZING &&
        currentState != STATE_SHAKE_CLEAN &&
        currentState != STATE_BLOW_CANDLE &&
        currentState != STATE_LOVE_METER &&
        currentState != STATE_DEAD &&
        currentState != STATE_DISCIPLINE_CALL &&
        currentState != STATE_FEED_MENU &&
        currentState != STATE_MOOD_CHECKIN &&
        currentState != STATE_MOOD_HISTORY) {
        drawStatsBar();


        if (lowBattery) {
            canvas.setTextColor(TFT_RED, TFT_BLACK);
            canvas.setCursor(5, 72);
            canvas.print("LOW BATTERY!");
        }
    }


    canvas.pushSprite(0, 0);

    journalUpdate();


    static unsigned long lastSave = 0;
    if (now - lastSave > 60000) {
        saveAll();
        lastSave = now;
    }


    delay(50);
}
