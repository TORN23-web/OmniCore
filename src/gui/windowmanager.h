#pragma once
#include "../libc/types.h"
#include "../kernel/ports.h"
#include "../kernel/timer.h"
#include "../kernel/keyboard.h"
#include "../kernel/mouse.h"

class Window;
class Widget;

class WindowManager {
public:
    static WindowManager& Instance();

    void Initialize();

    void AddWindow(Window* win);
    void RemoveWindow(Window* win);
    void BringToFront(Window* win);

    void HandleMouse(int32_t x, int32_t y, bool left, bool right);
    void HandleKeyboard(char key, uint8_t scancode);

    void Render();
    void Update();

    Window* GetFocused() const { return m_focused; }
    Window* GetWindowAt(int32_t x, int32_t y) const;

private:
    WindowManager();

    static constexpr int MAX_WINDOWS = 64;
    Window* m_windows[MAX_WINDOWS];
    int32_t m_windowCount;

    Window* m_focused;
    Window* m_dragging;
    Window* m_resizing;

    int32_t m_dragOffsetX;
    int32_t m_dragOffsetY;

    bool m_prevLeft;
    bool m_prevRight;
    bool m_prevKeyState[256];
};
