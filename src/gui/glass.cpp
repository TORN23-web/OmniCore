#include "glass.h"
#include "../libc/string.h"
#include "../kernel/memory.h"

static GlassEffect* s_instance = nullptr;

GlassEffect::GlassEffect()
    : m_blurBuffer(nullptr), m_tempBuffer(nullptr),
      m_lastCursorX(-1), m_lastCursorY(-1) {}

GlassEffect& GlassEffect::Instance() {
    if (!s_instance) s_instance = new GlassEffect();
    return *s_instance;
}

void GlassEffect::Initialize() {
    size_t bufSize = SCREEN_WIDTH * SCREEN_HEIGHT * 4;
    m_blurBuffer = (uint32_t*)KernelHeap::Instance().Allocate(bufSize);
    m_tempBuffer = (uint32_t*)KernelHeap::Instance().Allocate(bufSize);
}

void GlassEffect::GaussianBlur(uint32_t* src, uint32_t* dst, int32_t w, int32_t h, int32_t radius) {
    if (radius < 1) radius = 1;
    if (radius > 10) radius = 10;

    int32_t kernelSize = 2 * radius + 1;
    int32_t kernel[21];
    int32_t sum = 0;

    for (int32_t i = 0; i < kernelSize; i++) {
        int32_t x = i - radius;
        kernel[i] = radius * radius - x * x + 1;
        sum += kernel[i];
    }

    // Horizontal pass
    for (int32_t y = 0; y < h; y++) {
        for (int32_t x = 0; x < w; x++) {
            uint32_t r = 0, g = 0, b = 0, a = 0;
            int32_t wsum = 0;

            for (int32_t k = -radius; k <= radius; k++) {
                int32_t sx = x + k;
                if (sx < 0) sx = 0;
                if (sx >= w) sx = w - 1;

                uint32_t pixel = src[y * w + sx];
                int32_t kw = kernel[k + radius];
                r += (pixel & 0xFF) * kw;
                g += ((pixel >> 8) & 0xFF) * kw;
                b += ((pixel >> 16) & 0xFF) * kw;
                a += ((pixel >> 24) & 0xFF) * kw;
                wsum += kw;
            }

            m_tempBuffer[y * w + x] =
                ((a / wsum) << 24) | ((b / wsum) << 16) |
                ((g / wsum) << 8) | (r / wsum);
        }
    }

    // Vertical pass
    for (int32_t y = 0; y < h; y++) {
        for (int32_t x = 0; x < w; x++) {
            uint32_t r = 0, g = 0, b = 0, a = 0;
            int32_t wsum = 0;

            for (int32_t k = -radius; k <= radius; k++) {
                int32_t sy = y + k;
                if (sy < 0) sy = 0;
                if (sy >= h) sy = h - 1;

                uint32_t pixel = m_tempBuffer[sy * w + x];
                int32_t kw = kernel[k + radius];
                r += (pixel & 0xFF) * kw;
                g += ((pixel >> 8) & 0xFF) * kw;
                b += ((pixel >> 16) & 0xFF) * kw;
                a += ((pixel >> 24) & 0xFF) * kw;
                wsum += kw;
            }

            dst[y * w + x] =
                ((a / wsum) << 24) | ((b / wsum) << 16) |
                ((g / wsum) << 8) | (r / wsum);
        }
    }
}

void GlassEffect::RenderGlassBlur(int32_t x, int32_t y, uint32_t w, uint32_t h,
                                    uint32_t blurRadius, uint32_t* framebuffer) {
    if (!framebuffer || w == 0 || h == 0) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + (int32_t)w > (int32_t)SCREEN_WIDTH)  w = SCREEN_WIDTH - x;
    if (y + (int32_t)h > (int32_t)SCREEN_HEIGHT) h = SCREEN_HEIGHT - y;

    uint32_t pitch = SCREEN_WIDTH;

    // Sample background and blur it
    for (uint32_t j = 0; j < h; j++) {
        for (uint32_t i = 0; i < w; i++) {
            uint32_t r = 0, g = 0, b = 0, count = 0;
            int32_t rad = (int32_t)blurRadius;

            for (int32_t dy = -rad; dy <= rad; dy += 2) {
                for (int32_t dx = -rad; dx <= rad; dx += 2) {
                    int32_t sx = x + i + dx;
                    int32_t sy = y + j + dy;
                    if (sx >= 0 && sx < (int32_t)SCREEN_WIDTH &&
                        sy >= 0 && sy < (int32_t)SCREEN_HEIGHT) {
                        uint32_t pixel = framebuffer[sy * pitch + sx];
                        r += pixel & 0xFF;
                        g += (pixel >> 8) & 0xFF;
                        b += (pixel >> 16) & 0xFF;
                        count++;
                    }
                }
            }

            if (count > 0) {
                r /= count;
                g /= count;
                b /= count;
            }

            framebuffer[(y + j) * pitch + (x + i)] =
                (0xFF << 24) | (b << 16) | (g << 8) | r;
        }
    }
}

void GlassEffect::RenderGlassTint(int32_t x, int32_t y, uint32_t w, uint32_t h,
                                    uint32_t tintColor, uint8_t opacity, uint32_t* framebuffer) {
    uint32_t pitch = SCREEN_WIDTH;
    uint8_t tR = tintColor & 0xFF;
    uint8_t tG = (tintColor >> 8) & 0xFF;
    uint8_t tB = (tintColor >> 16) & 0xFF;

    for (uint32_t j = 0; j < h; j++) {
        for (uint32_t i = 0; i < w; i++) {
            int32_t px = x + i;
            int32_t py = y + j;
            if (px < 0 || py < 0 || px >= (int32_t)SCREEN_WIDTH || py >= (int32_t)SCREEN_HEIGHT) continue;

            uint32_t bg = framebuffer[py * pitch + px];
            uint8_t bR = bg & 0xFF;
            uint8_t bG = (bg >> 8) & 0xFF;
            uint8_t bB = (bg >> 16) & 0xFF;

            uint8_t inv = 255 - opacity;
            uint8_t r = (uint8_t)((tR * opacity + bR * inv) >> 8);
            uint8_t g = (uint8_t)((tG * opacity + bG * inv) >> 8);
            uint8_t b = (uint8_t)((tB * opacity + bB * inv) >> 8);

            framebuffer[py * pitch + px] = 0xFF000000 | (b << 16) | (g << 8) | r;
        }
    }
}

void GlassEffect::RenderGlassBorder(int32_t x, int32_t y, uint32_t w, uint32_t h,
                                      uint32_t cornerRadius, uint32_t* framebuffer) {
    uint32_t borderColor = COLOR(255, 255, 255, 50);
    uint32_t innerBorder = COLOR(255, 255, 255, 25);

    VGA::Instance().DrawRoundRect(x, y, w, h, cornerRadius, borderColor);
    VGA::Instance().DrawRoundRect(x + 1, y + 1, w - 2, h - 2, cornerRadius > 0 ? cornerRadius - 1 : 0, innerBorder);
}

void GlassEffect::RenderGlassShine(int32_t x, int32_t y, uint32_t w, uint32_t h,
                                     uint32_t cornerRadius, uint32_t* framebuffer) {
    uint32_t pitch = SCREEN_WIDTH;
    int32_t shineHeight = h / 3;

    for (int32_t j = 0; j < shineHeight; j++) {
        float factor = 1.0f - ((float)j / (float)shineHeight);
        uint8_t alpha = (uint8_t)(35.0f * factor * factor);

        for (int32_t i = 0; i < (int32_t)w; i++) {
            int32_t px = x + i;
            int32_t py = y + j;
            if (px >= 0 && px < (int32_t)SCREEN_WIDTH && py >= 0 && py < (int32_t)SCREEN_HEIGHT) {
                uint32_t bg = framebuffer[py * pitch + px];
                uint8_t bR = bg & 0xFF;
                uint8_t bG = (bg >> 8) & 0xFF;
                uint8_t bB = (bg >> 16) & 0xFF;

                uint8_t r = (uint8_t)((255 * alpha + bR * (255 - alpha)) >> 8);
                uint8_t g = (uint8_t)((255 * alpha + bG * (255 - alpha)) >> 8);
                uint8_t b = (uint8_t)((255 * alpha + bB * (255 - alpha)) >> 8);

                framebuffer[py * pitch + px] = 0xFF000000 | (b << 16) | (g << 8) | r;
            }
        }
    }
}

void GlassEffect::RenderGlassShadow(int32_t x, int32_t y, uint32_t w, uint32_t h,
                                       uint32_t cornerRadius, uint32_t* framebuffer) {
    int32_t shadowSize = 8;
    int32_t shadowOffset = 4;

    for (int32_t sy = -shadowSize; sy < (int32_t)(h + shadowSize); sy++) {
        for (int32_t sx = -shadowSize; sx < (int32_t)(w + shadowSize); sx++) {
            if (sx >= 0 && sx < (int32_t)w && sy >= 0 && sy < (int32_t)h) continue;

            int32_t px = x + sx + shadowOffset;
            int32_t py = y + sy + shadowOffset;

            int32_t dx = sx < 0 ? -sx : ((sx >= (int32_t)w) ? sx - w + 1 : 0);
            int32_t dy = sy < 0 ? -sy : ((sy >= (int32_t)h) ? sy - h + 1 : 0);
            int32_t dist = dx * dx + dy * dy;

            if (dist > shadowSize * shadowSize) continue;

            float factor = 1.0f - ((float)dist / (float)(shadowSize * shadowSize));
            factor *= 0.6f;
            uint8_t shadow = (uint8_t)(80.0f * factor);

            if (px >= 0 && px < (int32_t)SCREEN_WIDTH && py >= 0 && py < (int32_t)SCREEN_HEIGHT) {
                uint32_t bg = framebuffer[py * SCREEN_WIDTH + px];
                uint8_t bR = (bg & 0xFF);
                uint8_t bG = ((bg >> 8) & 0xFF);
                uint8_t bB = ((bg >> 16) & 0xFF);

                uint8_t r = (uint8_t)((bR * (255 - shadow)) >> 8);
                uint8_t g = (uint8_t)((bG * (255 - shadow)) >> 8);
                uint8_t b = (uint8_t)((bB * (255 - shadow)) >> 8);

                framebuffer[py * SCREEN_WIDTH + px] = 0xFF000000 | (b << 16) | (g << 8) | r;
            }
        }
    }
}

void GlassEffect::RenderWindow(int32_t x, int32_t y, uint32_t w, uint32_t h,
                                  uint32_t cornerRadius, bool active, uint32_t* framebuffer) {
    RenderGlassShadow(x, y, w, h, cornerRadius, framebuffer);

    RenderGlassBlur(x, y, w, h, 6, framebuffer);

    uint32_t tint = active ? COLOR(25, 30, 55, 120) : COLOR(30, 30, 40, 100);
    RenderGlassTint(x, y, w, h, tint, 120, framebuffer);

    RenderGlassBorder(x, y, w, h, cornerRadius, framebuffer);

    RenderGlassShine(x, y, w, h / 3, cornerRadius, framebuffer);

    // Top shine gradient line
    uint32_t pitch = SCREEN_WIDTH;
    for (uint32_t i = cornerRadius; i < w - cornerRadius; i++) {
        int32_t px = x + i;
        if (px >= 0 && px < (int32_t)SCREEN_WIDTH) {
            uint32_t bg = framebuffer[(y + 1) * pitch + px];
            uint8_t bR = bg & 0xFF;
            uint8_t bG = (bg >> 8) & 0xFF;
            uint8_t bB = (bg >> 16) & 0xFF;
            uint8_t r = (uint8_t)((180 + bR) / 2);
            uint8_t g = (uint8_t)((200 + bG) / 2);
            uint8_t b = (uint8_t)((230 + bB) / 2);
            framebuffer[(y + 1) * pitch + px] = 0xFF000000 | (b << 16) | (g << 8) | r;
        }
    }
}

void GlassEffect::RenderCursor(int32_t x, int32_t y, uint32_t* framebuffer) {
    static const int8_t cursorShape[12][12] = {
        {1,0,0,0,0,0,0,0,0,0,0,0},
        {1,1,0,0,0,0,0,0,0,0,0,0},
        {1,2,1,0,0,0,0,0,0,0,0,0},
        {1,2,2,1,0,0,0,0,0,0,0,0},
        {1,2,2,2,1,0,0,0,0,0,0,0},
        {1,2,2,2,2,1,0,0,0,0,0,0},
        {1,2,2,2,2,2,1,0,0,0,0,0},
        {1,2,2,2,2,2,2,1,0,0,0,0},
        {1,2,2,2,2,2,2,2,1,0,0,0},
        {1,2,2,2,2,2,2,2,2,1,0,0},
        {1,2,2,1,1,2,2,2,2,2,1,0},
        {1,2,1,0,0,1,2,2,2,2,2,1}
    };

    uint32_t pitch = SCREEN_WIDTH;

    for (int32_t cy = 0; cy < 12; cy++) {
        for (int32_t cx = 0; cx < 12; cx++) {
            int32_t px = x + cx;
            int32_t py = y + cy;
            if (px < 0 || py < 0 || px >= (int32_t)SCREEN_WIDTH || py >= (int32_t)SCREEN_HEIGHT) continue;

            int8_t val = cursorShape[cy][cx];
            if (val == 0) continue;

            uint32_t bg = framebuffer[py * pitch + px];

            if (val == 1) {
                uint8_t bR = (bg & 0xFF) * 3 / 4;
                uint8_t bG = ((bg >> 8) & 0xFF) * 3 / 4;
                uint8_t bB = ((bg >> 16) & 0xFF) * 3 / 4;
                framebuffer[py * pitch + px] = 0xFF000000 | (bB << 16) | (bG << 8) | bR;
            } else {
                uint8_t tR = 200, tG = 210, tB = 230;
                uint8_t bR = bg & 0xFF;
                uint8_t bG = (bg >> 8) & 0xFF;
                uint8_t bB = (bg >> 16) & 0xFF;
                uint8_t r = (tR + bR) / 2;
                uint8_t g = (tG + bG) / 2;
                uint8_t b = (tB + bB) / 2;
                framebuffer[py * pitch + px] = 0xFF000000 | (b << 16) | (g << 8) | r;
            }
        }
    }
}

void GlassEffect::RenderGlassPanel(int32_t x, int32_t y, uint32_t w, uint32_t h,
                                      uint32_t cornerRadius, uint32_t* framebuffer) {
    RenderGlassShadow(x, y, w, h, cornerRadius, framebuffer);
    RenderGlassBlur(x, y, w, h, 4, framebuffer);
    uint32_t panelTint = COLOR(15, 15, 30, 160);
    RenderGlassTint(x, y, w, h, panelTint, 160, framebuffer);
    RenderGlassBorder(x, y, w, h, cornerRadius, framebuffer);
    RenderGlassShine(x, y, w, h / 4, cornerRadius, framebuffer);
}

void GlassEffect::RenderDesktopBackground(uint32_t* framebuffer, uint32_t tick) {
    uint32_t pitch = SCREEN_WIDTH;

    // Animated gradient background
    for (uint32_t y = 0; y < SCREEN_HEIGHT; y++) {
        float yf = (float)y / (float)SCREEN_HEIGHT;
        float timeOffset = (float)(tick % 600) / 600.0f;

        for (uint32_t x = 0; x < SCREEN_WIDTH; x++) {
            float xf = (float)x / (float)SCREEN_WIDTH;

            float wave1 = 0.3f + 0.1f * (float)__builtin_sinf((xf + timeOffset) * 6.28f * 2.0f);
            float wave2 = 0.2f + 0.08f * (float)__builtin_sinf((yf + timeOffset * 0.7f) * 6.28f * 1.5f);

            uint8_t r = (uint8_t)(8.0f + wave1 * 15.0f);
            uint8_t g = (uint8_t)(10.0f + wave2 * 12.0f);
            uint8_t b = (uint8_t)(20.0f + wave1 * 25.0f + wave2 * 15.0f);

            framebuffer[y * pitch + x] = 0xFF000000 | (b << 16) | (g << 8) | r;
        }
    }

    // Decorative orbs
    int32_t orb1X = SCREEN_WIDTH / 3 + (int32_t)(__builtin_sinf(timeOffset * 0.5f) * 100.0f);
    int32_t orb1Y = SCREEN_HEIGHT / 3 + (int32_t)(__builtin_cosf(timeOffset * 0.3f) * 60.0f);

    int32_t orb2X = SCREEN_WIDTH * 2 / 3 + (int32_t)(__builtin_sinf(timeOffset * 0.4f + 2.0f) * 80.0f);
    int32_t orb2Y = SCREEN_HEIGHT * 2 / 3 + (int32_t)(__builtin_cosf(timeOffset * 0.6f + 1.0f) * 70.0f);

    for (int32_t dy = -150; dy < 150; dy++) {
        for (int32_t dx = -150; dx < 150; dx++) {
            int32_t dist = dx * dx + dy * dy;
            if (dist < 150 * 150) {
                float factor = 1.0f - ((float)dist / (float)(150 * 150));
                factor *= factor * 0.15f;

                int32_t px = orb1X + dx;
                int32_t py = orb1Y + dy;
                if (px >= 0 && px < (int32_t)SCREEN_WIDTH && py >= 0 && py < (int32_t)SCREEN_HEIGHT) {
                    uint32_t bg = framebuffer[py * pitch + px];
                    uint8_t bR = bg & 0xFF;
                    uint8_t bG = (bg >> 8) & 0xFF;
                    uint8_t bB = (bg >> 16) & 0xFF;

                    uint8_t r = (uint8_t)(bR + (uint8_t)(50.0f * factor));
                    uint8_t g = (uint8_t)(bG + (uint8_t)(80.0f * factor));
                    uint8_t b = (uint8_t)(bB + (uint8_t)(180.0f * factor));

                    framebuffer[py * pitch + px] = 0xFF000000 | (b << 16) | (g << 8) | r;
                }

                px = orb2X + dx;
                py = orb2Y + dy;
                if (px >= 0 && px < (int32_t)SCREEN_WIDTH && py >= 0 && py < (int32_t)SCREEN_HEIGHT) {
                    uint32_t bg = framebuffer[py * pitch + px];
                    uint8_t bR = bg & 0xFF;
                    uint8_t bG = (bg >> 8) & 0xFF;
                    uint8_t bB = (bg >> 16) & 0xFF;

                    uint8_t r = (uint8_t)(bR + (uint8_t)(100.0f * factor));
                    uint8_t g = (uint8_t)(bG + (uint8_t)(40.0f * factor));
                    uint8_t b = (uint8_t)(bB + (uint8_t)(120.0f * factor));

                    framebuffer[py * pitch + px] = 0xFF000000 | (b << 16) | (g << 8) | r;
                }
            }
        }
    }
}

void glass_init() {
    GlassEffect::Instance().Initialize();
}
