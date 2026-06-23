#pragma once
#include "../libc/types.h"
#include "window.h"

class Panel {
public:
    static Panel& Instance();

    void Initialize();
    void Render(uint32_t* buffer);

    void AddTask(Window* win);
    void RemoveTask(Window* win);

    bool HandleMouse(int32_t x, int32_t y, bool left, bool right);

    static constexpr uint32_t PANEL_HEIGHT = 48;

private:
    Panel();

    static constexpr int MAX_TASKS = 16;
    Window* m_tasks[MAX_TASKS];
    int32_t m_taskCount;
};

void panel_init();
