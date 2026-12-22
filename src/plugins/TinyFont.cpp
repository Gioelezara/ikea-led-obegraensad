#include "plugins/TinyFont.h"
#include "screen.h"

namespace
{
struct TinyGlyph
{
  char c;
  uint8_t width;
  uint8_t rows[TINY_FONT_HEIGHT]; // one bit per column, bit (width - 1) is the left one
};

const TinyGlyph glyphs[] PROGMEM = {
    {'0', 3, {0b111, 0b101, 0b101, 0b101, 0b111}}, {'1', 3, {0b010, 0b110, 0b010, 0b010, 0b111}},
    {'2', 3, {0b111, 0b001, 0b111, 0b100, 0b111}}, {'3', 3, {0b111, 0b001, 0b111, 0b001, 0b111}},
    {'4', 3, {0b101, 0b101, 0b111, 0b001, 0b001}}, {'5', 3, {0b111, 0b100, 0b111, 0b001, 0b111}},
    {'6', 3, {0b111, 0b100, 0b111, 0b101, 0b111}}, {'7', 3, {0b111, 0b001, 0b001, 0b001, 0b001}},
    {'8', 3, {0b111, 0b101, 0b111, 0b101, 0b111}}, {'9', 3, {0b111, 0b101, 0b111, 0b001, 0b111}},
    {'A', 3, {0b111, 0b101, 0b111, 0b101, 0b101}}, {'B', 3, {0b110, 0b101, 0b110, 0b101, 0b110}},
    {'C', 3, {0b111, 0b100, 0b100, 0b100, 0b111}}, {'D', 3, {0b110, 0b101, 0b101, 0b101, 0b110}},
    {'E', 3, {0b111, 0b100, 0b110, 0b100, 0b111}}, {'F', 3, {0b111, 0b100, 0b110, 0b100, 0b100}},
    {'G', 3, {0b111, 0b100, 0b101, 0b101, 0b111}}, {'H', 3, {0b101, 0b101, 0b111, 0b101, 0b101}},
    {'I', 3, {0b111, 0b010, 0b010, 0b010, 0b111}}, {'J', 3, {0b001, 0b001, 0b001, 0b101, 0b111}},
    {'K', 3, {0b101, 0b101, 0b110, 0b101, 0b101}}, {'L', 3, {0b100, 0b100, 0b100, 0b100, 0b111}},
    {'M', 5, {0b10001, 0b11011, 0b10101, 0b10001, 0b10001}}, {'N', 4, {0b1001, 0b1101, 0b1011, 0b1001, 0b1001}},
    {'O', 3, {0b111, 0b101, 0b101, 0b101, 0b111}}, {'P', 3, {0b111, 0b101, 0b111, 0b100, 0b100}},
    {'Q', 3, {0b111, 0b101, 0b101, 0b111, 0b001}}, {'R', 3, {0b110, 0b101, 0b110, 0b101, 0b101}},
    {'S', 3, {0b111, 0b100, 0b111, 0b001, 0b111}}, {'T', 3, {0b111, 0b010, 0b010, 0b010, 0b010}},
    {'U', 3, {0b101, 0b101, 0b101, 0b101, 0b111}}, {'V', 3, {0b101, 0b101, 0b101, 0b101, 0b010}},
    {'W', 3, {0b101, 0b101, 0b111, 0b111, 0b101}}, {'X', 3, {0b101, 0b101, 0b010, 0b101, 0b101}},
    {'Y', 3, {0b101, 0b101, 0b010, 0b010, 0b010}}, {'Z', 3, {0b111, 0b001, 0b010, 0b100, 0b111}},
    {'+', 3, {0b000, 0b010, 0b111, 0b010, 0b000}}, {'-', 3, {0b000, 0b000, 0b111, 0b000, 0b000}},
    {'%', 5, {0b11001, 0b11010, 0b00100, 0b01011, 0b10011}}, {'.', 1, {0, 0, 0, 0, 1}},
    {':', 1, {0, 1, 0, 1, 0}},
};

const TinyGlyph *findGlyph(char c)
{
  for (const TinyGlyph &glyph : glyphs)
  {
    if (pgm_read_byte(&glyph.c) == c)
    {
      return &glyph;
    }
  }
  return nullptr;
}

int glyphWidth(char c)
{
  const TinyGlyph *glyph = findGlyph(c);
  return glyph ? pgm_read_byte(&glyph->width) : 3;
}
} // namespace

int tinyTextWidth(const char *text)
{
  int width = 0;
  for (const char *p = text; *p; p++)
  {
    width += glyphWidth(*p) + (p[1] ? 1 : 0);
  }
  return width;
}

void drawTinyText(int x, int y, const char *text, uint8_t brightness)
{
  for (const char *p = text; *p; p++)
  {
    const TinyGlyph *glyph = findGlyph(*p);
    const int width = glyph ? pgm_read_byte(&glyph->width) : 3;
    if (glyph)
    {
      for (int row = 0; row < TINY_FONT_HEIGHT; row++)
      {
        const uint8_t bits = pgm_read_byte(&glyph->rows[row]);
        for (int col = 0; col < width; col++)
        {
          if (bits & (1 << (width - 1 - col)))
          {
            Screen.setPixel(x + col, y + row, 1, brightness);
          }
        }
      }
    }
    x += width + 1;
  }
}
