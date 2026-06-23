#include "windowmanager.h"
#include "window.h"
#include "../kernel/vga.h"
#include "../gui/glass.h"
#include "../libc/string.h"

static WindowManager* s_instance = nullptr;

WindowManager::WindowManager()
    : m_windowCount(0), m_focused(nullptr), m_dragging(nullptr),
      m_resizing(nullptr), m_dragOffsetX(0), m_dragOffsetY(0), m_prevLeft(false), m_prevRight(false) {
    for (int i = 0; i < MAX_WINDOWS; i++) m_windows[i] = nullptr;
    for (int i = 0; i < 256; i++) m_prevKeyState[i] = false;
}

WindowManager& WindowManager::Instance() {
    if (!s_instance) s_instance = new WindowManager();
    return *s_instance;
}

void WindowManager::Initialize() {
}

void WindowManager::AddWindow(Window* win) {
    if (m_windowCount < MAX_WINDOWS) {
        m_windows[m_windowCount++] = win;
        BringToFront(win);
    }
}

void WindowManager::RemoveWindow(Window* win) {
    for (int i = 0; i < m_windowCount; i++) {
        if (m_windows[i] == win) {
            if (m_focused == win) m_focused = nullptr;
            if (m_dragging == win) m_dragging = nullptr;
            for (int j = i; j < m_windowCount - 1; j++) {
                m_windows[j] = m_windows[j + 1];
            }
            m_windowCount--;
            m_windows[m_windowCount] = nullptr;
            break;
        }
    }
}

void WindowManager::BringToFront(Window* win) {
    for (int i = 0; i < m_windowCount; i++) {
        if (m_windows[i] == win) {
            for (int j = i; j < m_windowCount - 1; j++) {
                m_windows[j] = m_windows[j + 1];
            }
            m_windows[m_windowCount - 1] = win;
            break;
        }
    }
    if (m_focused && m_focused != win) m_focused->SetActive(false);
    m_focused = win;
    if (win) win->SetActive(true);
}

Window* WindowManager::GetWindowAt(int32_t x, int32_t y) const {
    for (int i = m_windowCount - 1; i >= 0; i--) {
        if (m_windows[i] && m_windows[i]->IsVisible() && m_windows[i]->Contains(x, y)) {
            return m_windows[i];
        }
    }
    return nullptr;
}

void WindowManager::HandleMouse(int32_t x, int32_t y, bool left, bool right) {
    if (left && !m_prevLeft) {
        // Find clicked window
        Window* clicked = GetWindowAt(x, y);
        if (clicked) {
            BringToFront(clicked);

            if (clicked->CloseButtonContains(x, y)) {
                if (clicked->m_onClosed) clicked->m_onClosed(clicked);
                clicked->SetVisible(false);
                return;
            }

            if (clicked->TitleBarContains(x, y)) {
                m_dragging = clicked;
                m_dragOffsetX = x - clicked->GetX();
                m_dragOffsetY = y - clicked->GetY();
            }

            clicked->HandleMouse(x, y, left, right);
        }
    }

    if (left && m_dragging) {
        m_dragging->SetPosition(x - m_dragOffsetX, y - m_dragOffsetY);
    }

    if (!left && m_prevLeft) {
        m_dragging = nullptr;
        m_resizing = nullptr;
    }

    // Hover for widgets
    for (int i = m_windowCount - 1; i >= 0; i--) {
        if (m_windows[i] && m_windows[i]->IsVisible()) {
            m_windows[i]->HandleMouse(x, y, left, right);
        }
    }

    m_prevLeft = left;
    m_prevRight = right;
}

void WindowManager::HandleKeyboard(char key, uint8_t scancode) {
    if (m_focused && m_focused->IsVisible()) {
        m_focused->HandleKey(key, scancode);
    }
}

void WindowManager::Render() {
    Renderer& renderer = Renderer::Instance();
    uint32_t* buffer = renderer.GetBackBuffer();

    GlassEffect::Instance().RenderDesktopBackground(buffer, PIT::Instance().GetTicks());

    for (int i = 0; i < m_windowCount; i++) {
        if (m_windows[i] && m_windows[i]->IsVisible()) {
            m_windows[i]->Render(buffer);
        }
    }

    // Cursor
    int32_t mx = Mouse::Instance().GetX();
    int32_t my = Mouse::Instance().GetY();
    GlassEffect::Instance().RenderCursor(mx, my, buffer);

    renderer.EndFrame();
}

void WindowManager::Update() {
    int32_t mx = Mouse::Instance().GetX();
    int32_t my = Mouse::Instance().GetY();
    bool left = Mouse::Instance().LeftButton();
    bool right = Mouse::Instance().RightButton();

    HandleMouse(mx, my, left, right);

    char key = Keyboard::Instance().GetLastChar();
    if (key) {
        HandleKeyboard(key, Keyboard::Instance().GetLastScancode());
        Keyboard::Instance().ClearBuffer();
    }
}
