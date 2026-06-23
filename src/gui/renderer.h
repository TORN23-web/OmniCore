#pragma once
#include "../libc/types.h"
#include "../kernel/vga.h"

struct Rect {
    int32_t x, y;
    uint32_t w, h;
    Rect() : x(0), y(0), w(0), h(0) {}
    Rect(int32_t x, int32_t y, uint32_t w, uint32_t h) : x(x), y(y), w(w), h(h) {}
    bool Contains(int32_t px, int32_t py) const {
        return px >= x && px < (int32_t)(x + w) && py >= y && py < (int32_t)(y + h);
    }
    bool Intersects(const Rect& other) const {
        return !(x + (int32_t)w <= other.x || other.x + (int32_t)other.w <= x ||
                 y + (int32_t)h <= other.y || other.y + (int32_t)other.h <= y);
    }
};

class Renderer {
public:
    static Renderer& Instance();

    void Initialize();
    void BeginFrame();
    void EndFrame();

    void Clear(uint32_t color);
    void FillRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t color);
    void DrawRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t color);
    void DrawRoundRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color);
    void FillRoundRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color);
    void DrawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color);
    void DrawCircle(int32_t cx, int32_t cy, int32_t r, uint32_t color);
    void FillCircle(int32_t cx, int32_t cy, int32_t r, uint32_t color);

    void DrawText(int32_t x, int32_t y, const char* text, uint32_t color, uint32_t scale = 1);
    void DrawTextCentered(int32_t x, int32_t y, uint32_t w, const char* text, uint32_t color, uint32_t scale = 1);

    void DrawIcon(int32_t x, int32_t y, uint32_t iconType, uint32_t size = 16);

    uint32_t GetWidth() const { return SCREEN_WIDTH; }
    uint32_t GetHeight() const { return SCREEN_HEIGHT; }

    uint32_t* GetBackBuffer() { return m_backBuffer; }

private:
    Renderer();
    uint32_t* m_backBuffer;
};

void renderer_init();
