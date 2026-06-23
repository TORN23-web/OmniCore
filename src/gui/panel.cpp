#include "panel.h"
#include "../kernel/vga.h"
#include "../kernel/timer.h"
#include "../kernel/mouse.h"
#include "../gui/glass.h"
#include "../gui/windowmanager.h"
#include "../libc/string.h"

static Panel* s_instance = nullptr;

Panel::Panel() : m_taskCount(0) {
    for (int i = 0; i < MAX_TASKS; i++) m_tasks[i] = nullptr;
}

Panel& Panel::Instance() {
    if (!s_instance) s_instance = new Panel();
    return *s_instance;
}

void Panel::Initialize() {}

void Panel::AddTask(Window* win) {
    if (m_taskCount < MAX_TASKS) m_tasks[m_taskCount++] = win;
}

void Panel::RemoveTask(Window* win) {
    for (int i = 0; i < m_taskCount; i++) {
        if (m_tasks[i] == win) {
            for (int j = i; j < m_taskCount - 1; j++) m_tasks[j] = m_tasks[j + 1];
            m_taskCount--;
            m_tasks[m_taskCount] = nullptr;
            return;
        }
    }
}

void Panel::Render(uint32_t* buffer) {
    VGA& vga = VGA::Instance();
    uint32_t panelY = SCREEN_HEIGHT - PANEL_HEIGHT;

    GlassEffect::Instance().RenderGlassPanel(0, panelY, SCREEN_WIDTH, PANEL_HEIGHT, 0, buffer);

    uint32_t ticks = PIT::Instance().GetTicks();
    uint32_t seconds = ticks / 100;
    uint32_t minutes = seconds / 60;
    uint32_t hours = (minutes / 60 + 3) % 24;
    seconds %= 60;
    minutes %= 60;

    char timeStr[16];
    int idx = 0;
    if (hours < 10) timeStr[idx++] = '0';
    char buf[4];
    std::itoa(hours, buf, 10);
    int blen = std::strlen(buf);
    for (int i = 0; i < blen; i++) timeStr[idx++] = buf[i];
    timeStr[idx++] = ':';
    if (minutes < 10) timeStr[idx++] = '0';
    std::itoa(minutes, buf, 10);
    blen = std::strlen(buf);
    for (int i = 0; i < blen; i++) timeStr[idx++] = buf[i];
    timeStr[idx++] = ':';
    if (seconds < 10) timeStr[idx++] = '0';
    std::itoa(seconds, buf, 10);
    blen = std::strlen(buf);
    for (int i = 0; i < blen; i++) timeStr[idx++] = buf[i];
    timeStr[idx] = 0;

    vga.DrawString(SCREEN_WIDTH - 80, panelY + 18, timeStr, Color::TextColor);

    int32_t taskX = 8;
    for (int i = 0; i < m_taskCount; i++) {
        if (!m_tasks[i]) continue;
        uint32_t taskW = 100;
        uint32_t taskH = PANEL_HEIGHT - 16;
        int32_t taskY = panelY + 8;

        uint32_t bg = m_tasks[i]->IsActive() ? COLOR(80, 100, 160, 140) : COLOR(40, 45, 70, 100);
        vga.FillRoundRect(taskX, taskY, taskW, taskH, 6, bg);
        vga.DrawRoundRect(taskX, taskY, taskW, taskH, 6, COLOR(120, 140, 200, 60));

        const char* title = m_tasks[i]->GetTitle();
        int32_t textLen = std::strlen(title) * 8;
        if (textLen > (int32_t)(taskW - 16)) textLen = taskW - 16;
        if (textLen > 0) {
            vga.DrawString(taskX + 8, taskY + 12, title, Color::TextColor);
        }
        taskX += taskW + 8;
    }

    // OmniCore logo
    vga.DrawString(8, panelY + 18, "OmniCore", Color::AccentColor);
}

bool Panel::HandleMouse(int32_t x, int32_t y, bool left, bool right) {
    (void)right;
    uint32_t panelY = SCREEN_HEIGHT - PANEL_HEIGHT;
    if (y < panelY) return false;
    if (!left) return true;

    int32_t taskX = 8;
    for (int i = 0; i < m_taskCount; i++) {
        if (!m_tasks[i]) continue;
        uint32_t taskW = 100;
        if (x >= taskX && x < taskX + (int32_t)taskW) {
            if (m_tasks[i]->GetState() == Window::State::Minimized) {
                m_tasks[i]->SetVisible(true);
                WindowManager::Instance().BringToFront(m_tasks[i]);
            } else if (m_tasks[i] == WindowManager::Instance().GetFocused()) {
                m_tasks[i]->SetVisible(false);
            } else {
                WindowManager::Instance().BringToFront(m_tasks[i]);
            }
            return true;
        }
        taskX += taskW + 8;
    }
    return true;
}

void panel_init() {
    Panel::Instance().Initialize();
}
