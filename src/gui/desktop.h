#pragma once
#include "../libc/types.h"
#include "window.h"

class Desktop {
public:
    static Desktop& Instance();

    void Initialize();
    void Run();

private:
    Desktop();
    void CreateDefaultWindows();
    void MainLoop();

    bool m_running;
    uint32_t m_frameCount;
    uint32_t m_lastFpsUpdate;
    uint32_t m_fps;
};

void desktop_init();
