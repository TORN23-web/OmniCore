#pragma once
#include "../libc/types.h"
#include "../gui/renderer.h"

class Widget {
public:
    Widget(int32_t x, int32_t y, uint32_t w, uint32_t h);
    virtual ~Widget();

    virtual void Render(uint32_t* buffer);
    virtual bool HandleMouse(int32_t x, int32_t y, bool left, bool right);
    virtual bool HandleKey(char key, uint8_t scancode);

    void SetPosition(int32_t x, int32_t y);
    void SetSize(uint32_t w, uint32_t h);
    void SetVisible(bool vis);
    void SetParent(void* parent) { m_parent = parent; }

    int32_t  GetX() const { return m_x; }
    int32_t  GetY() const { return m_y; }
    uint32_t GetW() const { return m_w; }
    uint32_t GetH() const { return m_h; }
    bool     IsVisible() const { return m_visible; }

    bool Contains(int32_t px, int32_t py) const;

    void SetOnClick(void (*callback)(Widget*)) { m_onClick = callback; }

protected:
    int32_t  m_x, m_y;
    uint32_t m_w, m_h;
    bool     m_visible;
    bool     m_hovered;
    bool     m_pressed;
    void*    m_parent;
    void (*m_onClick)(Widget*);
};

class Button : public Widget {
public:
    Button(int32_t x, int32_t y, uint32_t w, uint32_t h, const char* label);
    ~Button();

    void Render(uint32_t* buffer) override;
    bool HandleMouse(int32_t x, int32_t y, bool left, bool right) override;

    void SetLabel(const char* label);
    const char* GetLabel() const { return m_label; }

private:
    char m_label[64];
};
