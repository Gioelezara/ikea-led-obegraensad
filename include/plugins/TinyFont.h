#pragma once

#include <Arduino.h>

// 5 px high font for the dashboard plugins: digits, the upper case letters,
// '+', '-', '.', ':', '%' and ' '. Most glyphs are 3 px wide, M and % 5 px,
// N 4 px, '.' and ':' 1 px; glyphs are separated by 1 px. Unknown characters
// are drawn as 3 px blanks.
constexpr int TINY_FONT_HEIGHT = 5;

int tinyTextWidth(const char *text);
void drawTinyText(int x, int y, const char *text, uint8_t brightness = 255);
