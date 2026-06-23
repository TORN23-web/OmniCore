#include "renderer.h"
#include "../kernel/memory.h"
#include "../libc/string.h"

static Renderer* s_instance = nullptr;

Renderer::Renderer() : m_backBuffer(nullptr) {}

Renderer& Renderer::Instance() {
    if (!s_instance) s_instance = new Renderer();
    return *s_instance;
}

void Renderer::Initialize() {
    m_backBuffer = (uint32_t*)KernelHeap::Instance().Allocate(SCREEN_WIDTH * SCREEN_HEIGHT * 4);
    std::memset(m_backBuffer, 0, SCREEN_WIDTH * SCREEN_HEIGHT * 4);
}

void Renderer::BeginFrame() {}

void Renderer::EndFrame() {
    VGA::Instance().CopyToScreen(m_backBuffer);
}

void Renderer::Clear(uint32_t color) {
    uint32_t pixels = SCREEN_WIDTH * SCREEN_HEIGHT;
    for (uint32_t i = 0; i < pixels; i++) {
        m_backBuffer[i] = color;
    }
}

void Renderer::FillRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t color) {
    for (uint32_t j = 0; j < h; j++) {
        int32_t py = y + j;
        if (py < 0 || py >= (int32_t)SCREEN_HEIGHT) continue;
        for (uint32_t i = 0; i < w; i++) {
            int32_t px = x + i;
            if (px >= 0 && px < (int32_t)SCREEN_WIDTH) {
                uint8_t alpha = (color >> 24) & 0xFF;
                if (alpha == 0) continue;
                if (alpha == 255) {
                    m_backBuffer[py * SCREEN_WIDTH + px] = color;
                } else {
                    uint32_t bg = m_backBuffer[py * SCREEN_WIDTH + px];
                    m_backBuffer[py * SCREEN_WIDTH + px] = VGA::BlendColors(bg, color, alpha);
                }
            }
        }
    }
}

void Renderer::DrawRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t color) {
    FillRect(x, y, w, 1, color);
    FillRect(x, y + h - 1, w, 1, color);
    FillRect(x, y, 1, h, color);
    FillRect(x + w - 1, y, 1, h, color);
}

void Renderer::DrawRoundRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color) {
    if (w < 2 * r) r = w / 2;
    if (h < 2 * r) r = h / 2;
    VGA::Instance().DrawRoundRect(x, y, w, h, r, color);
}

void Renderer::FillRoundRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color) {
    if (w < 2 * r) r = w / 2;
    if (h < 2 * r) r = h / 2;

    FillRect(x + r, y, w - 2 * r, h, color);
    FillRect(x, y + r, r, h - 2 * r, color);
    FillRect(x + w - r, y + r, r, h - 2 * r, color);

    int32_t cx1 = x + r, cy1 = y + r;
    int32_t cx2 = x + w - r - 1, cy2 = y + h - r - 1;

    for (int32_t dy = -(int32_t)r; dy <= (int32_t)r; dy++) {
        for (int32_t dx = -(int32_t)r; dx <= (int32_t)r; dx++) {
            if (dx * dx + dy * dy <= (int32_t)(r * r)) {
                int32_t p1x = cx1 + dx, p1y = cy1 + dy;
                int32_t p2x = cx2 + dx, p2y = cy1 + dy;
                int32_t p3x = cx1 + dx, p3y = cy2 + dy;
                int32_t p4x = cx2 + dx, p4y = cy2 + dy;
                if (p1x >= 0 && p1x < (int32_t)SCREEN_WIDTH && p1y >= 0 && p1y < (int32_t)SCREEN_HEIGHT)
                    m_backBuffer[p1y * SCREEN_WIDTH + p1x] = color;
                if (p2x >= 0 && p2x < (int32_t)SCREEN_WIDTH && p2y >= 0 && p2y < (int32_t)SCREEN_HEIGHT)
                    m_backBuffer[p2y * SCREEN_WIDTH + p2x] = color;
                if (p3x >= 0 && p3x < (int32_t)SCREEN_WIDTH && p3y >= 0 && p3y < (int32_t)SCREEN_HEIGHT)
                    m_backBuffer[p3y * SCREEN_WIDTH + p3x] = color;
                if (p4x >= 0 && p4x < (int32_t)SCREEN_WIDTH && p4y >= 0 && p4y < (int32_t)SCREEN_HEIGHT)
                    m_backBuffer[p4y * SCREEN_WIDTH + p4x] = color;
            }
        }
    }
}

void Renderer::DrawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color) {
    int32_t dx = x1 - x0;
    int32_t dy = y1 - y0;
    int32_t sx = (dx > 0) ? 1 : -1;
    int32_t sy = (dy > 0) ? 1 : -1;
    dx = (dx < 0) ? -dx : dx;
    dy = (dy < 0) ? -dy : dy;
    int32_t err = dx - dy;

    while (true) {
        FillRect(x0, y0, 1, 1, color);
        if (x0 == x1 && y0 == y1) break;
        int32_t e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx)  { err += dx; y0 += sy; }
    }
}

void Renderer::DrawCircle(int32_t cx, int32_t cy, int32_t r, uint32_t color) {
    VGA::Instance().DrawCircle(cx, cy, r, color);
}

void Renderer::FillCircle(int32_t cx, int32_t cy, int32_t r, uint32_t color) {
    VGA::Instance().FillCircle(cx, cy, r, color);
}

void Renderer::DrawText(int32_t x, int32_t y, const char* text, uint32_t color, uint32_t scale) {
    VGA::Instance().DrawString(x, y, text, color, scale);
}

void Renderer::DrawTextCentered(int32_t x, int32_t y, uint32_t w, const char* text, uint32_t color, uint32_t scale) {
    uint32_t len = std::strlen(text);
    int32_t textW = len * 8 * scale;
    int32_t tx = x + ((int32_t)w - textW) / 2;
    VGA::Instance().DrawString(tx, y, text, color, scale);
}

void Renderer::DrawIcon(int32_t x, int32_t y, uint32_t iconType, uint32_t size) {
    (void)iconType;
    FillRoundRect(x, y, size, size, size / 4, COLOR(100, 150, 255, 200));
}

void renderer_init() {
    Renderer::Instance().Initialize();
}
