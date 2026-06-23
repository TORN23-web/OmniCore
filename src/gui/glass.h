#pragma once
#include "../libc/types.h"
#include "../kernel/vga.h"

struct Colorf {
    float r, g, b, a;
    Colorf() : r(0), g(0), b(0), a(1) {}
    Colorf(float r, float g, float b, float a = 1.0f) : r(r), g(g), b(b), a(a) {}

    static Colorf FromHex(uint32_t hex) {
        return Colorf(
            (hex & 0xFF) / 255.0f,
            ((hex >> 8) & 0xFF) / 255.0f,
            ((hex >> 16) & 0xFF) / 255.0f,
            ((hex >> 24) & 0xFF) / 255.0f
        );
    }

    uint32_t ToHex() const {
        uint8_t ar = (uint8_t)(r * 255.0f);
        uint8_t ag = (uint8_t)(g * 255.0f);
        uint8_t ab = (uint8_t)(b * 255.0f);
        uint8_t aa = (uint8_t)(a * 255.0f);
        return (uint32_t(aa) << 24) | (uint32_t(ab) << 16) | (uint32_t(ag) << 8) | uint32_t(ar);
    }

    Colorf operator+(const Colorf& o) const { return Colorf(r+o.r, g+o.g, b+o.b, a+o.a); }
    Colorf operator*(float s) const { return Colorf(r*s, g*s, b*s, a*s); }
};

class GlassEffect {
public:
    static GlassEffect& Instance();

    void Initialize();

    void RenderGlassPanel(int32_t x, int32_t y, uint32_t w, uint32_t h,
                          uint32_t cornerRadius, uint32_t* framebuffer);

    void RenderGlassBlur(int32_t x, int32_t y, uint32_t w, uint32_t h,
                         uint32_t blurRadius, uint32_t* framebuffer);

    void RenderGlassTint(int32_t x, int32_t y, uint32_t w, uint32_t h,
                         uint32_t tintColor, uint8_t opacity, uint32_t* framebuffer);

    void RenderGlassBorder(int32_t x, int32_t y, uint32_t w, uint32_t h,
                           uint32_t cornerRadius, uint32_t* framebuffer);

    void RenderGlassShine(int32_t x, int32_t y, uint32_t w, uint32_t h,
                          uint32_t cornerRadius, uint32_t* framebuffer);

    void RenderGlassShadow(int32_t x, int32_t y, uint32_t w, uint32_t h,
                           uint32_t cornerRadius, uint32_t* framebuffer);

    void RenderWindow(int32_t x, int32_t y, uint32_t w, uint32_t h,
                      uint32_t cornerRadius, bool active, uint32_t* framebuffer);

    void RenderCursor(int32_t x, int32_t y, uint32_t* framebuffer);

    void RenderDesktopBackground(uint32_t* framebuffer, uint32_t tick);

private:
    GlassEffect();
    void GaussianBlur(uint32_t* src, uint32_t* dst, int32_t w, int32_t h, int32_t radius);

    uint32_t* m_blurBuffer;
    uint32_t* m_tempBuffer;
    int32_t m_lastCursorX;
    int32_t m_lastCursorY;
};

void glass_init();
