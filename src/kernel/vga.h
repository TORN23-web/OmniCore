#pragma once
#include "../libc/types.h"
#include "ports.h"

struct VBEModeInfo {
    uint16_t attributes;
    uint8_t  windowA, windowB;
    uint16_t granularity;
    uint16_t windowSize;
    uint16_t segmentA, segmentB;
    uint32_t winFuncPtr;
    uint16_t pitch;
    uint16_t width, height;
    uint8_t  charWidth, charHeight, planes;
    uint8_t  bitsPerPixel;
    uint8_t  banks;
    uint8_t  memoryModel;
    uint8_t  bankSize;
    uint8_t  imagePages;
    uint8_t  reserved0;
    uint8_t  redMask, redPosition;
    uint8_t  greenMask, greenPosition;
    uint8_t  blueMask, bluePosition;
    uint8_t  rsvMask, rsvPosition;
    uint8_t  directColorModeAttributes;
    uint32_t physBase;
    uint32_t reserved1;
    uint16_t linearPitch;
    uint8_t  linearNumberOfImages;
    uint8_t  linearRedMask, linearRedPosition;
    uint8_t  linearGreenMask, linearGreenPosition;
    uint8_t  linearBlueMask, linearBluePosition;
    uint8_t  linearRsvMask, linearRsvPosition;
    uint32_t maxPixelClock;
    uint8_t  reserved2[188];
} __attribute__((packed));

class VGA {
public:
    static VGA& Instance();

    bool Initialize();
    void PutPixel(int32_t x, int32_t y, uint32_t color);
    uint32_t GetPixel(int32_t x, int32_t y) const;
    void Clear(uint32_t color);
    void Clear();

    uint32_t* GetFramebuffer() { return m_framebuffer; }
    uint32_t  GetWidth() const { return m_width; }
    uint32_t  GetHeight() const { return m_height; }
    uint32_t  GetPitch() const { return m_pitch; }

    void FillRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t color);
    void DrawHLine(int32_t x, int32_t y, uint32_t w, uint32_t color);
    void DrawVLine(int32_t x, int32_t y, uint32_t h, uint32_t color);
    void DrawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color);
    void DrawCircle(int32_t cx, int32_t cy, int32_t r, uint32_t color);
    void FillCircle(int32_t cx, int32_t cy, int32_t r, uint32_t color);
    void DrawRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t color);
    void DrawRoundRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color);
    void FillRoundRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color);

    void CopyToScreen(const uint32_t* buffer);
    void SetScreenBuffer(uint32_t* buffer) { m_framebuffer = buffer; }

    void BlendPixel(int32_t x, int32_t y, uint32_t color);
    void DrawChar(int32_t x, int32_t y, char c, uint32_t color, uint32_t scale = 1);
    void DrawString(int32_t x, int32_t y, const char* str, uint32_t color, uint32_t scale = 1);

    static uint32_t BlendColors(uint32_t bg, uint32_t fg, uint8_t alpha);

private:
    VGA();
    bool TryVBEMode(uint16_t mode);

    uint32_t* m_framebuffer;
    uint32_t  m_width;
    uint32_t  m_height;
    uint32_t  m_pitch;
    uint32_t  m_bpp;
    bool      m_vbe;
};

void vga_init();
