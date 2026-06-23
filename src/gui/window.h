#pragma once
#include "../libc/types.h"
#include "widget.h"

class Window {
public:
    static constexpr uint32_t TITLE_HEIGHT = 32;
    static constexpr uint32_t CORNER_RADIUS = 12;
    static constexpr uint32_t MIN_WIDTH = 200;
    static constexpr uint32_t MIN_HEIGHT = 150;

    enum class State { Normal, Minimized, Maximized };

    Window(int32_t x, int32_t y, uint32_t w, uint32_t h, const char* title);
    ~Window();

    void Render(uint32_t* buffer);
    bool HandleMouse(int32_t x, int32_t y, bool left, bool right);
    bool HandleKey(char key, uint8_t scancode);

    void SetTitle(const char* title);
    const char* GetTitle() const { return m_title; }

    void SetPosition(int32_t x, int32_t y);
    void SetSize(uint32_t w, uint32_t h);

    int32_t  GetX() const { return m_x; }
    int32_t  GetY() const { return m_y; }
    uint32_t GetW() const { return m_w; }
    uint32_t GetH() const { return m_h; }
    State    GetState() const { return m_state; }
    bool     IsActive() const { return m_active; }
    bool     IsVisible() const { return m_visible; }

    void SetActive(bool a) { m_active = a; }
    void SetVisible(bool v) { m_visible = v; }

    bool Contains(int32_t px, int32_t py) const;
    bool TitleBarContains(int32_t px, int32_t py) const;
    bool CloseButtonContains(int32_t px, int32_t py) const;

    void AddWidget(Widget* widget);
    void SetContentRender(void (*render)(Window*, uint32_t*));

    void SetClosed(void (*cb)(Window*)) { m_onClosed = cb; }

private:
    void RenderTitleBar(uint32_t* buffer);
    void RenderContent(uint32_t* buffer);

    int32_t  m_x, m_y;
    uint32_t m_w, m_h;
    char     m_title[128];
    bool     m_active;
    bool     m_visible;
    State    m_state;

    static constexpr int MAX_WIDGETS = 32;
    Widget* m_widgets[MAX_WIDGETS];
    int32_t m_widgetCount;

    void (*m_contentRender)(Window*, uint32_t*);
    void (*m_onClosed)(Window*);

    friend class WindowManager;
};
