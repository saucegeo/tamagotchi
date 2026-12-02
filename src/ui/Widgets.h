#ifndef WIDGETS_H
#define WIDGETS_H

#include <M5Unified.h>

void drawHeartIcon(int x, int y, int size, uint16_t color);
void drawProgressBar(int x, int y, int width, int height, int value, int maxValue, uint16_t color);

#endif