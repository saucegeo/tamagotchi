#include "Widgets.h"
#include "app/GameContext.h"


void drawProgressBar(int x, int y, int width, int height, int value, int maxValue, uint16_t color) {
    canvas.drawRect(x, y, width, height, TFT_WHITE);
    int fillWidth = (value * (width - 2)) / maxValue;
    if (fillWidth > 0) {
        canvas.fillRect(x + 1, y + 1, fillWidth, height - 2, color);
    }
}

// Small pixel heart. (x, y) is the top-left corner, size is the width in px.
void drawHeartIcon(int x, int y, int size, uint16_t color) {
    int r = size / 4;
    if (r < 1) r = 1;
    canvas.fillCircle(x + r, y + r, r, color);
    canvas.fillCircle(x + size - r - 1, y + r, r, color);
    canvas.fillTriangle(x, y + r, x + size - 1, y + r, x + size / 2, y + size - 1, color);
}
