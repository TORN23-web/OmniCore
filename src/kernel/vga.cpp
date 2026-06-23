#include "vga.h"
#include "../libc/string.h"

static VGA* s_instance = nullptr;

VGA::VGA() : m_framebuffer(nullptr), m_width(320), m_height(200),
    m_pitch(320 * 4), m_bpp(32), m_vbe(false) {}

VGA& VGA::Instance() {
    if (!s_instance) s_instance = new VGA();
    return *s_instance;
}

bool VGA::TryVBEMode(uint16_t mode) {
    struct VBEInfo {
        uint16_t signature;
        uint16_t version;
        uint32_t oem_ptr;
        uint32_t capabilities;
        uint32_t videoModes_ptr;
        uint16_t totalMemory;
        uint16_t oemSoftwareRev;
        uint32_t oemVendorName_ptr;
        uint32_t oemProductName_ptr;
        uint32_t oemProductRev_ptr;
        uint8_t  reserved[222];
        uint8_t  oemData[256];
    } __attribute__((packed));

    VBEInfo* info = (VBEInfo*)0x8000;
    std::memset(info, 0, sizeof(VBEInfo));

    asm volatile(
        "int $0x10"
        : : "a"(0x4F00), "D"(info)
    );

    if (info->signature != 0x4556) return false;

    uint16_t* modes = (uint16_t*)info->videoModes_ptr;
    VBEModeInfo* minfo = (VBEModeInfo*)0x9000;

    for (int i = 0; modes[i] != 0xFFFF; i++) {
        uint16_t mode = modes[i] & 0x1FF;

        asm volatile(
            "int $0x10"
            : : "a"(0x4F01), "c"(mode), "D"(minfo)
        );

        if (!(minfo->attributes & 0x80)) continue;
        if (minfo->bitsPerPixel != 32) continue;
        if (minfo->width != SCREEN_WIDTH || minfo->height != SCREEN_HEIGHT) continue;

        uint16_t setMode = mode | 0x4000;
        asm volatile(
            "int $0x10"
            : : "a"(0x4F02), "bx"(setMode)
        );

        m_framebuffer = (uint32_t*)minfo->physBase;
        m_width = minfo->width;
        m_height = minfo->height;
        m_pitch = minfo->pitch;
        m_bpp = minfo->bitsPerPixel;
        m_vbe = true;
        return true;
    }
    return false;
}

bool VGA::Initialize() {
    if (TryVBEMode(0x117)) return true;
    if (TryVBEMode(0x115)) return true;

    asm volatile(
        "int $0x10"
        : : "a"(0x4F02), "bx"(0x4105)
    );

    m_framebuffer = (uint32_t*)0xFC000000;
    m_width = 1024;
    m_height = 768;
    m_pitch = 1024 * 4;
    m_bpp = 32;
    m_vbe = true;
    return true;
}

void VGA::PutPixel(int32_t x, int32_t y, uint32_t color) {
    if (x < 0 || y < 0 || x >= (int32_t)m_width || y >= (int32_t)m_height) return;
    m_framebuffer[y * (m_pitch / 4) + x] = color;
}

uint32_t VGA::GetPixel(int32_t x, int32_t y) const {
    if (x < 0 || y < 0 || x >= (int32_t)m_width || y >= (int32_t)m_height) return 0;
    return m_framebuffer[y * (m_pitch / 4) + x];
}

void VGA::Clear(uint32_t color) {
    uint32_t pixels = m_width * m_height;
    for (uint32_t i = 0; i < pixels; i++) {
        m_framebuffer[i] = color;
    }
}

void VGA::Clear() {
    std::memset(m_framebuffer, 0, m_height * m_pitch);
}

void VGA::FillRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t color) {
    for (uint32_t j = 0; j < h; j++) {
        int32_t py = y + j;
        if (py < 0 || py >= (int32_t)m_height) continue;
        uint32_t* row = &m_framebuffer[py * (m_pitch / 4)];
        for (uint32_t i = 0; i < w; i++) {
            int32_t px = x + i;
            if (px >= 0 && px < (int32_t)m_width) {
                row[px] = color;
            }
        }
    }
}

void VGA::DrawHLine(int32_t x, int32_t y, uint32_t w, uint32_t color) {
    FillRect(x, y, w, 1, color);
}

void VGA::DrawVLine(int32_t x, int32_t y, uint32_t h, uint32_t color) {
    FillRect(x, y, 1, h, color);
}

void VGA::DrawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color) {
    int32_t dx = x1 - x0;
    int32_t dy = y1 - y0;
    int32_t sx = (dx > 0) ? 1 : -1;
    int32_t sy = (dy > 0) ? 1 : -1;
    dx = (dx < 0) ? -dx : dx;
    dy = (dy < 0) ? -dy : dy;
    int32_t err = dx - dy;

    while (true) {
        PutPixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int32_t e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx)  { err += dx; y0 += sy; }
    }
}

void VGA::DrawCircle(int32_t cx, int32_t cy, int32_t r, uint32_t color) {
    int32_t x = r, y = 0;
    int32_t d = 1 - r;
    while (x >= y) {
        PutPixel(cx + x, cy + y, color);
        PutPixel(cx - x, cy + y, color);
        PutPixel(cx + x, cy - y, color);
        PutPixel(cx - x, cy - y, color);
        PutPixel(cx + y, cy + x, color);
        PutPixel(cx - y, cy + x, color);
        PutPixel(cx + y, cy - x, color);
        PutPixel(cx - y, cy - x, color);
        y++;
        if (d <= 0) { d += 2 * y + 1; }
        else { x--; d += 2 * (y - x) + 1; }
    }
}

void VGA::FillCircle(int32_t cx, int32_t cy, int32_t r, uint32_t color) {
    for (int32_t y = -r; y <= r; y++) {
        for (int32_t x = -r; x <= r; x++) {
            if (x * x + y * y <= r * r) {
                PutPixel(cx + x, cy + y, color);
            }
        }
    }
}

void VGA::DrawRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t color) {
    DrawHLine(x, y, w, color);
    DrawHLine(x, y + h - 1, w, color);
    DrawVLine(x, y, h, color);
    DrawVLine(x + w - 1, y, h, color);
}

void VGA::DrawRoundRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color) {
    DrawHLine(x + r, y, w - 2 * r, color);
    DrawHLine(x + r, y + h - 1, w - 2 * r, color);
    DrawVLine(x, y + r, h - 2 * r, color);
    DrawVLine(x + w - 1, y + r, h - 2 * r, color);

    int32_t cx1 = x + r, cy1 = y + r;
    int32_t cx2 = x + w - r - 1, cy2 = y + h - r - 1;

    DrawCircle(cx1, cy1, r, color);
    DrawCircle(cx2, cy1, r, color);
    DrawCircle(cx1, cy2, r, color);
    DrawCircle(cx2, cy2, r, color);
}

void VGA::FillRoundRect(int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t color) {
    FillRect(x + r, y, w - 2 * r, h, color);
    FillRect(x, y + r, r, h - 2 * r, color);
    FillRect(x + w - r, y + r, r, h - 2 * r, color);

    int32_t cx1 = x + r, cy1 = y + r;
    int32_t cx2 = x + w - r - 1, cy2 = y + h - r - 1;

    for (int32_t dy = -r; dy <= r; dy++) {
        for (int32_t dx = -r; dx <= r; dx++) {
            if (dx * dx + dy * dy <= r * r) {
                PutPixel(cx1 + dx, cy1 + dy, color);
                PutPixel(cx2 + dx, cy1 + dy, color);
                PutPixel(cx1 + dx, cy2 + dy, color);
                PutPixel(cx2 + dx, cy2 + dy, color);
            }
        }
    }
}

uint32_t VGA::BlendColors(uint32_t bg, uint32_t fg, uint8_t alpha) {
    if (alpha == 0) return bg;
    if (alpha == 255) return fg;

    uint8_t bgR = bg & 0xFF;
    uint8_t bgG = (bg >> 8) & 0xFF;
    uint8_t bgB = (bg >> 16) & 0xFF;
    uint8_t bgA = (bg >> 24) & 0xFF;

    uint8_t fgR = fg & 0xFF;
    uint8_t fgG = (fg >> 8) & 0xFF;
    uint8_t fgB = (fg >> 16) & 0xFF;
    uint8_t fgA = (fg >> 24) & 0xFF;

    uint16_t a16 = alpha;
    uint16_t inv = 256 - a16;

    uint8_t r = (uint8_t)((fgR * a16 + bgR * inv) >> 8);
    uint8_t g = (uint8_t)((fgG * a16 + bgG * inv) >> 8);
    uint8_t b = (uint8_t)((fgB * a16 + bgB * inv) >> 8);
    uint8_t a = (uint8_t)((fgA * a16 + bgA * inv) >> 8);

    return (uint32_t(a) << 24) | (uint32_t(b) << 16) | (uint32_t(g) << 8) | uint32_t(r);
}

void VGA::BlendPixel(int32_t x, int32_t y, uint32_t color) {
    uint8_t alpha = (color >> 24) & 0xFF;
    if (alpha == 0) return;
    uint32_t bg = GetPixel(x, y);
    PutPixel(x, y, BlendColors(bg, color, alpha));
}

void VGA::DrawChar(int32_t x, int32_t y, char c, uint32_t color, uint32_t scale) {
    extern const uint8_t font8x8_basic[][8];
    if (c < 0 || c > 127) return;

    const uint8_t* glyph = font8x8_basic[(int)c];
    for (uint32_t row = 0; row < 8; row++) {
        uint8_t bits = glyph[row];
        for (uint32_t col = 0; col < 8; col++) {
            if (bits & (1 << col)) {
                for (uint32_t sy = 0; sy < scale; sy++) {
                    for (uint32_t sx = 0; sx < scale; sx++) {
                        BlendPixel(x + col * scale + sx, y + row * scale + sy, color);
                    }
                }
            }
        }
    }
}

void VGA::DrawString(int32_t x, int32_t y, const char* str, uint32_t color, uint32_t scale) {
    int32_t cursorX = x;
    while (*str) {
        if (*str == '\n') {
            cursorX = x;
            y += 8 * scale;
        } else {
            DrawChar(cursorX, y, *str, color, scale);
            cursorX += 8 * scale;
        }
        str++;
    }
}

void VGA::CopyToScreen(const uint32_t* buffer) {
    std::memcpy(m_framebuffer, buffer, m_height * m_pitch);
}

void vga_init() {
    VGA::Instance().Initialize();
    VGA::Instance().Clear(Color::DesktopBG);
}
