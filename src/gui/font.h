#pragma once
#include "../libc/types.h"

struct FontGlyph {
    uint8_t data[8];
};

extern const uint8_t font8x8_basic[][8];

class Font {
public:
    static Font& Instance();

    void DrawChar(uint32_t* buffer, int32_t x, int32_t y, char c,
                  uint32_t color, uint32_t scale = 1,
                  uint32_t bufWidth = SCREEN_WIDTH, uint32_t bufHeight = SCREEN_HEIGHT);

    void DrawString(uint32_t* buffer, int32_t x, int32_t y, const char* str,
                    uint32_t color, uint32_t scale = 1,
                    uint32_t bufWidth = SCREEN_WIDTH, uint32_t bufHeight = SCREEN_HEIGHT);

    void DrawStringCentered(uint32_t* buffer, int32_t centerX, int32_t y,
                            const char* str, uint32_t color, uint32_t scale = 1);

    int32_t MeasureString(const char* str, uint32_t scale = 1) const;

private:
    Font();
};

void font_init();
