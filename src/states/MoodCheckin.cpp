#include "app/Game.h"
#include "journal/Journal.h"
#include "journal/Mood.h"

// Daily check-in:
//   ASK -> PICK a mood (color list) -> pet REACTs -> VOICE_ASK
//   -> RECORD a voice note (optional) -> SAVING -> DONE

namespace {

enum Phase { ASK, PICK, REACT, VOICE_ASK, RECORD, SAVING, DONE };

const int CHUNK = 800;  // 100 ms of audio per record() call

Phase phase = ASK;
unsigned long phaseStart = 0;
unsigned long enterStamp = 0;
int selected = 0;
int entryIndex = -1;
bool savedOk = true;

int16_t* recBuffer = nullptr;
size_t recCapacity = 0;
size_t recPos = 0;
int recLevel = 0;

void setPhase(Phase p) {
    phase = p;
    phaseStart = millis();
}

void freeRecording() {
    if (recBuffer) {
        free(recBuffer);
        recBuffer = nullptr;
    }
    recCapacity = 0;
    recPos = 0;
}

void finish() {
    micStop();
    freeRecording();
    currentState = STATE_IDLE;
    stateStartTime = millis();
}

// Word-wrapped text
void drawText(const char* text, int x, int y, int maxChars) {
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

void drawBubble(const char* text, uint16_t textColor) {
    canvas.fillRoundRect(4, 6, 150, 58, 6, TFT_WHITE);
    canvas.fillTriangle(140, 46, 168, 60, 150, 36, TFT_WHITE);
    canvas.setTextColor(textColor, TFT_WHITE);
    drawText(text, 10, 12, 23);
}

void drawHint(const char* hint) {
    canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
    canvas.setCursor(6, canvas.height() - 10);
    canvas.print(hint);
}

bool startRecording() {
    recCapacity = (size_t)VOICE_SAMPLE_RATE * VOICE_MAX_SECONDS;
    recBuffer = (int16_t*)ps_malloc(recCapacity * sizeof(int16_t));
    if (!recBuffer) {
        recCapacity = 0;
        return false;
    }
    recPos = 0;
    recLevel = 0;
    micStart();
    return micActive;
}

void drawPick() {
    canvas.setTextColor(TFT_WHITE, TFT_BLACK);
    canvas.setCursor(6, 4);
    canvas.print("How do you feel today?");

    // 5 visible rows centered on the selection
    int first = selected - 2;
    if (first < 0) first = 0;
    if (first > MOOD_COUNT - 5) first = MOOD_COUNT - 5;

    for (int row = 0; row < 5; row++) {
        int m = first + row;
        int y = 18 + row * 19;
        bool isSel = (m == selected);
        uint16_t c = moodColor(m);

        if (isSel) canvas.drawRoundRect(4, y - 2, 128, 18, 4, c);
        canvas.fillRoundRect(10, y + 1, 12, 12, 3, c);
        canvas.setTextColor(isSel ? TFT_WHITE : TFT_LIGHTGREY, TFT_BLACK);
        canvas.setTextSize(isSel ? 2 : 1);
        canvas.setCursor(28, isSel ? y : y + 4);
        canvas.print(moodName(m));
        canvas.setTextSize(1);
    }

    // Big color preview with the pet
    uint16_t c = moodColor(selected);
    canvas.fillCircle(190, 62, 38, c);
    drawCharacter(190, 62, selected == MOOD_LOVED);

    drawHint("B:Next  A:Choose");
}

void drawRecord() {
    unsigned long elapsedMs = (unsigned long)recPos * 1000UL / VOICE_SAMPLE_RATE;
    int secs = elapsedMs / 1000;

    canvas.setTextColor(TFT_WHITE, TFT_BLACK);
    canvas.setCursor(6, 6);
    canvas.print("Talk to me like a diary...");

    // Blinking red dot
    if ((millis() / 500) % 2 == 0) canvas.fillCircle(16, 34, 6, TFT_RED);
    canvas.setTextColor(TFT_RED, TFT_BLACK);
    canvas.setTextSize(2);
    canvas.setCursor(28, 27);
    canvas.printf("%d:%02d", secs / 60, secs % 60);
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
    canvas.printf(" / 0:%02d", VOICE_MAX_SECONDS);

    // Time bar
    int w = (int)((recPos * 130) / max(recCapacity, (size_t)1));
    canvas.drawRect(6, 52, 132, 6, TFT_WHITE);
    canvas.fillRect(7, 53, w, 4, moodColor(selected));

    // Voice level bars
    int bars = min(recLevel / 120, 12);
    for (int i = 0; i < 12; i++) {
        int h = 4 + i * 2;
        canvas.fillRect(6 + i * 11, 100 - h, 8, h, i < bars ? TFT_GREEN : 0x2104);
    }

    // Pet listening
    drawCharacter(195, 65, false);

    drawHint("A:Done  B:Cancel");
}

void updateRecording() {
    if (!recBuffer || !micActive) return;

    // Loudness of the most recent finished chunk
    if (recPos >= (size_t)CHUNK * 2) {
        const int16_t* s = recBuffer + recPos - CHUNK * 2;
        int32_t sum = 0;
        for (int i = 0; i < CHUNK; i += 4) sum += abs(s[i]);
        recLevel = sum / (CHUNK / 4);
    }

    // Queue the next chunk (blocks briefly if the queue is full,
    // which keeps the recording gap-free)
    if (recPos + CHUNK <= recCapacity) {
        if (M5.Mic.record(recBuffer + recPos, CHUNK, VOICE_SAMPLE_RATE)) {
            recPos += CHUNK;
        }
    }
}

void stopRecording() {
    unsigned long start = millis();
    while (M5.Mic.isRecording() && millis() - start < 500) delay(1);
    micStop();
}

}  // namespace

void handleMoodCheckin() {
    if (stateJustEntered(enterStamp)) {
        setPhase(ASK);
        selected = 0;
        entryIndex = -1;
        savedOk = true;
        freeRecording();
        stopBackgroundMusic();
        M5.Speaker.tone(1568, 60);
    }

    unsigned long elapsed = millis() - phaseStart;

    switch (phase) {
        case ASK: {
            drawCharacter(195, 75, false);
            drawBubble("Hi! How are you feeling today?", TFT_MAGENTA);
            drawHint("A:Tell you  B:Later");

            if (M5.BtnA.wasPressed()) {
                M5.Speaker.tone(1400, 40);
                setPhase(PICK);
            } else if (M5.BtnB.wasPressed()) {
                journalPostpone(millis(), 60UL * 60UL * 1000UL);  // ask again in 1 h
                finish();
            }
            break;
        }

        case PICK: {
            drawPick();
            if (M5.BtnB.wasPressed()) {
                selected = (selected + 1) % MOOD_COUNT;
                M5.Speaker.tone(1100, 25);
            } else if (M5.BtnA.wasPressed()) {
                entryIndex = journalSaveMood(selected);
                M5.Speaker.tone(1600, 60);
                pet.updateHappiness(1);  // the pet loves hearing from her
                setPhase(REACT);
            }
            break;
        }

        case REACT: {
            canvas.fillRect(0, canvas.height() - 6, canvas.width(), 6, moodColor(selected));
            drawCharacter(195, 75, selected == MOOD_LOVED || selected == MOOD_HAPPY);
            drawBubble(moodReply(selected), TFT_BLACK);
            if (elapsed > 3000 || (elapsed > 600 && (M5.BtnA.wasPressed() || M5.BtnB.wasPressed()))) {
                setPhase(VOICE_ASK);
            }
            break;
        }

        case VOICE_ASK: {
            drawCharacter(195, 75, false);
            drawBubble("Want to tell me about your day? I'll keep it safe.", TFT_MAGENTA);
            drawHint("A:Record  B:Skip");

            if (M5.BtnA.wasPressed()) {
                if (startRecording()) {
                    setPhase(RECORD);
                } else {
                    finish();
                }
            } else if (M5.BtnB.wasPressed()) {
                setPhase(DONE);
            }
            break;
        }

        case RECORD: {
            updateRecording();
            drawRecord();

            bool full = recPos + CHUNK > recCapacity;
            if (full || (elapsed > 800 && M5.BtnA.wasPressed())) {
                stopRecording();
                setPhase(SAVING);
            } else if (M5.BtnB.wasPressed()) {
                stopRecording();
                freeRecording();
                setPhase(DONE);
            }
            break;
        }

        case SAVING: {
            canvas.setTextColor(TFT_WHITE, TFT_BLACK);
            canvas.setCursor(60, 60);
            canvas.print("Saving your note...");
            // Draw this frame first, save on the next one
            if (elapsed > 100) {
                savedOk = recPos > (size_t)VOICE_SAMPLE_RATE / 2 &&
                          journalSaveVoice(entryIndex, recBuffer, recPos);
                freeRecording();
                setPhase(DONE);
            }
            break;
        }

        case DONE: {
            drawCharacter(195, 75, true);
            drawHeartIcon(170, 30, 10, moodColor(selected));
            drawHeartIcon(215, 22, 8, TFT_MAGENTA);
            drawBubble(savedOk ? "Thank you for telling me. See you tomorrow! <3"
                               : "Oops, I couldn't save the voice note, but I saved your mood!",
                       TFT_MAGENTA);
            if (elapsed > 3500 || (elapsed > 800 && (M5.BtnA.wasPressed() || M5.BtnB.wasPressed()))) {
                finish();
            }
            break;
        }
    }
}
