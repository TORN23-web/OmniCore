#include "widget.h"
#include "../libc/string.h"
#include "../kernel/vga.h"

// Widget base
Widget::Widget(int32_t x, int32_t y, uint32_t w, uint32_t h)
    : m_x(x), m_y(y), m_w(w), m_h(h), m_visible(true),
      m_hovered(false), m_pressed(false), m_parent(nullptr), m_onClick(nullptr) {}

Widget::~Widget() {}

bool Widget::Contains(int32_t px, int32_t py) const {
    return px >= m_x && px < m_x + (int32_t)m_w && py >= m_y && py < m_y + (int32_t)m_h;
}

void Widget::SetPosition(int32_t x, int32_t y) { m_x = x; m_y = y; }
void Widget::SetSize(uint32_t w, uint32_t h) { m_w = w; m_h = h; }
void Widget::SetVisible(bool vis) { m_visible = vis; }

void Widget::Render(uint32_t* buffer) {
    if (!m_visible) return;
    (void)buffer;
}

bool Widget::HandleMouse(int32_t x, int32_t y, bool left, bool right) {
    (void)right;
    if (!m_visible) return false;
    bool wasInside = m_hovered;
    m_hovered = Contains(x, y);
    if (m_hovered && left && !m_pressed) {
        m_pressed = true;
        if (m_onClick) m_onClick(this);
        return true;
    }
    if (!left) m_pressed = false;
    return wasInside != m_hovered;
}

bool Widget::HandleKey(char key, uint8_t scancode) {
    (void)key; (void)scancode;
    return false;
}

// Button
Button::Button(int32_t x, int32_t y, uint32_t w, uint32_t h, const char* label)
    : Widget(x, y, w, h) {
    std::strncpy(m_label, label, 63);
    m_label[63] = 0;
}

Button::~Button() {}

void Button::SetLabel(const char* label) {
    std::strncpy(m_label, label, 63);
    m_label[63] = 0;
}

void Button::Render(uint32_t* buffer) {
    if (!m_visible) return;

    uint32_t bgColor;
    if (m_pressed) {
        bgColor = COLOR(80, 120, 200, 180);
    } else if (m_hovered) {
        bgColor = COLOR(70, 100, 180, 140);
    } else {
        bgColor = COLOR(50, 60, 90, 120);
    }

    uint32_t r = m_h / 3;
    if (r > 12) r = 12;

    VGA& vga = VGA::Instance();

    // Button glass body
    for (uint32_t j = 0; j < m_h; j++) {
        for (uint32_t i = 0; i < m_w; i++) {
            int32_t px = m_x + i;
            int32_t py = m_y + j;
            if (px < 0 || py < 0 || px >= (int32_t)SCREEN_WIDTH || py >= (int32_t)SCREEN_HEIGHT) continue;

            // Rounded corner check
            bool inCorner = false;
            if (i < r && j < r) inCorner = ((i - (int32_t)r + 1) * (i - (int32_t)r + 1) + (j - (int32_t)r + 1) * (j - (int32_t)r + 1)) > (int32_t)(r * r);
            if (i >= m_w - r && j < r) inCorner = ((i - (int32_t)(m_w - r)) * (i - (int32_t)(m_w - r)) + (j - (int32_t)r + 1) * (j - (int32_t)r + 1)) > (int32_t)(r * r);
            if (i < r && j >= m_h - r) inCorner = ((i - (int32_t)r + 1) * (i - (int32_t)r + 1) + (j - (int32_t)(m_h - r)) * (j - (int32_t)(m_h - r))) > (int32_t)(r * r);
            if (i >= m_w - r && j >= m_h - r) inCorner = ((i - (int32_t)(m_w - r)) * (i - (int32_t)(m_w - r)) + (j - (int32_t)(m_h - r)) * (j - (int32_t)(m_h - r))) > (int32_t)(r * r);

            if (inCorner) continue;

            // Inner shine gradient
            float yf = (float)j / (float)m_h;
            uint8_t shine = (uint8_t)(15.0f * (1.0f - yf));

            uint32_t bg = vga.GetPixel(px, py);
            uint8_t bR = bg & 0xFF;
            uint8_t bG = (bg >> 8) & 0xFF;
            uint8_t bB = (bg >> 16) & 0xFF;

            uint8_t tR = bgColor & 0xFF;
            uint8_t tG = (bgColor >> 8) & 0xFF;
            uint8_t tB = (bgColor >> 16) & 0xFF;
            uint8_t tA = (bgColor >> 24) & 0xFF;

            uint16_t a16 = tA;
            uint16_t inv = 256 - a16;

            uint8_t fR = (uint8_t)((tR * a16 + bR * inv) >> 8) + shine;
            uint8_t fG = (uint8_t)((tG * a16 + bG * inv) >> 8) + shine;
            uint8_t fB = (uint8_t)((tB * a16 + bB * inv) >> 8) + shine;

            vga.PutPixel(px, py, COLOR(fR, fG, fB));
        }
    }

    // Border
    vga.DrawRoundRect(m_x, m_y, m_w, m_h, r, COLOR(255, 255, 255, 40));

    // Label
    uint32_t textColor = m_pressed ? COLOR(255, 255, 255) : COLOR(200, 210, 230);
    int32_t textLen = std::strlen(m_label) * 8;
    int32_t tx = m_x + ((int32_t)m_w - textLen) / 2;
    int32_t ty = m_y + ((int32_t)m_h - 8) / 2;
    vga.DrawString(tx, ty, m_label, textColor);
}
