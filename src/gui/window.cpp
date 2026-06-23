#include "window.h"
#include "../kernel/vga.h"
#include "../gui/glass.h"
#include "../libc/string.h"

Window::Window(int32_t x, int32_t y, uint32_t w, uint32_t h, const char* title)
    : m_x(x), m_y(y), m_w(w), m_h(h), m_active(false), m_visible(true),
      m_state(State::Normal), m_widgetCount(0), m_contentRender(nullptr), m_onClosed(nullptr) {
    std::strncpy(m_title, title, 127);
    m_title[127] = 0;
    for (int i = 0; i < MAX_WIDGETS; i++) m_widgets[i] = nullptr;
}

Window::~Window() {
    for (int i = 0; i < m_widgetCount; i++) {
        delete m_widgets[i];
    }
}

void Window::SetTitle(const char* title) {
    std::strncpy(m_title, title, 127);
    m_title[127] = 0;
}

void Window::SetPosition(int32_t x, int32_t y) { m_x = x; m_y = y; }
void Window::SetSize(uint32_t w, uint32_t h) {
    if (w < MIN_WIDTH) w = MIN_WIDTH;
    if (h < MIN_HEIGHT) h = MIN_HEIGHT;
    m_w = w; m_h = h;
}

bool Window::Contains(int32_t px, int32_t py) const {
    return px >= m_x && px < m_x + (int32_t)m_w && py >= m_y && py < m_y + (int32_t)m_h;
}

bool Window::TitleBarContains(int32_t px, int32_t py) const {
    return px >= m_x && px < m_x + (int32_t)m_w && py >= m_y && py < m_y + (int32_t)TITLE_HEIGHT;
}

bool Window::CloseButtonContains(int32_t px, int32_t py) const {
    int32_t cbx = m_x + m_w - 28;
    int32_t cby = m_y + 6;
    return px >= cbx && px < cbx + 20 && py >= cby && py < cby + 20;
}

void Window::AddWidget(Widget* widget) {
    if (m_widgetCount < MAX_WIDGETS) {
        widget->SetParent(this);
        m_widgets[m_widgetCount++] = widget;
    }
}

void Window::SetContentRender(void (*render)(Window*, uint32_t*)) {
    m_contentRender = render;
}

void Window::Render(uint32_t* buffer) {
    if (!m_visible) return;

    if (m_state == State::Minimized) {
        // Render a small taskbar preview
        GlassEffect::Instance().RenderGlassPanel(m_x, m_y, m_w, 24, 6, buffer);
        VGA::Instance().DrawString(m_x + 8, m_y + 6, m_title, Color::TextColor);
        return;
    }

    GlassEffect::Instance().RenderWindow(m_x, m_y, m_w, m_h, CORNER_RADIUS, m_active, buffer);

    RenderTitleBar(buffer);
    RenderContent(buffer);

    for (int i = 0; i < m_widgetCount; i++) {
        if (m_widgets[i] && m_widgets[i]->IsVisible()) {
            m_widgets[i]->Render(buffer);
        }
    }
}

void Window::RenderTitleBar(uint32_t* buffer) {
    VGA& vga = VGA::Instance();

    // Title bar background
    for (uint32_t i = 0; i < m_w; i++) {
        for (uint32_t j = 0; j < TITLE_HEIGHT; j++) {
            int32_t px = m_x + i;
            int32_t py = m_y + j;
            if (px < 0 || py < 0 || px >= (int32_t)SCREEN_WIDTH || py >= (int32_t)SCREEN_HEIGHT) continue;

            float yf = (float)j / (float)TITLE_HEIGHT;
            uint8_t barAlpha = (uint8_t)(m_active ? 180 : 130);
            uint8_t fadeAlpha = (uint8_t)(barAlpha * (1.0f - yf * 0.3f));

            uint32_t bg = vga.GetPixel(px, py);
            uint8_t bR = bg & 0xFF;
            uint8_t bG = (bg >> 8) & 0xFF;
            uint8_t bB = (bg >> 16) & 0xFF;

            uint16_t a = fadeAlpha;
            uint16_t inv = 256 - a;
            uint8_t r = (uint8_t)((15 * a + bR * inv) >> 8);
            uint8_t g = (uint8_t)((18 * a + bG * inv) >> 8);
            uint8_t b = (uint8_t)((35 * a + bB * inv) >> 8);

            vga.PutPixel(px, py, COLOR(r, g, b));
        }
    }

    // Bottom border line
    for (uint32_t i = CORNER_RADIUS; i < m_w - CORNER_RADIUS; i++) {
        int32_t px = m_x + i;
        int32_t py = m_y + TITLE_HEIGHT;
        if (px >= 0 && px < (int32_t)SCREEN_WIDTH && py >= 0 && py < (int32_t)SCREEN_HEIGHT) {
            uint32_t bg = vga.GetPixel(px, py);
            uint8_t bR = bg & 0xFF;
            uint8_t bG = (bg >> 8) & 0xFF;
            uint8_t bB = (bg >> 16) & 0xFF;
            uint8_t r = (uint8_t)((60 + bR) / 2);
            uint8_t g = (uint8_t)((70 + bG) / 2);
            uint8_t b = (uint8_t)((100 + bB) / 2);
            vga.PutPixel(px, py, COLOR(r, g, b));
        }
    }

    // Title text
    uint32_t titleColor = m_active ? Color::TextColor : Color::TextDim;
    vga.DrawString(m_x + 12, m_y + 10, m_title, titleColor);

    // Close button
    int32_t cbx = m_x + m_w - 28;
    int32_t cby = m_y + 6;
    vga.FillRoundRect(cbx, cby, 20, 20, 4, COLOR(200, 60, 60, 150));
    vga.DrawString(cbx + 7, cby + 4, "x", COLOR(255, 255, 255));
}

void Window::RenderContent(uint32_t* buffer) {
    if (m_contentRender) {
        m_contentRender(this, buffer);
        return;
    }

    VGA& vga = VGA::Instance();
    int32_t contentY = m_y + TITLE_HEIGHT + 1;
    uint32_t contentH = m_h - TITLE_HEIGHT - 1;
    int32_t contentX = m_x + 1;
    uint32_t contentW = m_w - 2;

    // Dark content background
    vga.FillRect(contentX, contentY, contentW, contentH, COLOR(12, 12, 22, 200));

    // Default content
    vga.DrawString(contentX + 16, contentY + 16, "OmniCore v1.0", Color::AccentColor);
    vga.DrawString(contentX + 16, contentY + 32, "Liquid Glass Interface", Color::TextDim);
}

bool Window::HandleMouse(int32_t x, int32_t y, bool left, bool right) {
    if (!m_visible) return false;

    for (int i = m_widgetCount - 1; i >= 0; i--) {
        if (m_widgets[i] && m_widgets[i]->HandleMouse(x, y, left, right)) {
            return true;
        }
    }
    return false;
}

bool Window::HandleKey(char key, uint8_t scancode) {
    (void)key; (void)scancode;
    return false;
}
