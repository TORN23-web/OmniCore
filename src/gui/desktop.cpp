#include "desktop.h"
#include "windowmanager.h"
#include "panel.h"
#include "glass.h"
#include "renderer.h"
#include "../kernel/timer.h"
#include "../kernel/mouse.h"
#include "../kernel/keyboard.h"
#include "../kernel/vga.h"
#include "../libc/string.h"

static Desktop* s_instance = nullptr;

Desktop::Desktop() : m_running(false), m_frameCount(0), m_lastFpsUpdate(0), m_fps(0) {}

Desktop& Desktop::Instance() {
    if (!s_instance) s_instance = new Desktop();
    return *s_instance;
}

static void AboutWindowRender(Window* win, uint32_t* buffer) {
    VGA& vga = VGA::Instance();
    int32_t cx = win->GetX() + 16;
    int32_t cy = win->GetY() + 42;

    vga.DrawString(cx, cy, "OmniCore Operating System", Color::AccentColor, 2);
    vga.DrawString(cx, cy + 24, "Version 1.0.0 \"Liquid Glass\"", Color::TextColor);
    vga.DrawString(cx, cy + 44, "Built with passion in C++", Color::TextDim);
    vga.DrawString(cx, cy + 64, "Features:", Color::TextColor);
    vga.DrawString(cx + 8, cy + 80, "- Gaussian blur glass effect", Color::TextDim);
    vga.DrawString(cx + 8, cy + 92, "- Real-time alpha blending", Color::TextDim);
    vga.DrawString(cx + 8, cy + 104, "- Smooth rounded corners", Color::TextDim);
    vga.DrawString(cx + 8, cy + 116, "- Animated desktop background", Color::TextDim);
    vga.DrawString(cx + 8, cy + 128, "- PS/2 mouse and keyboard", Color::TextDim);
    vga.DrawString(cx + 8, cy + 140, "- VBE framebuffer 1024x768", Color::TextDim);

    vga.DrawString(cx, cy + 170, "Made by OmniCore Team", Color::TextDim);
}

static void SystemInfoRender(Window* win, uint32_t* buffer) {
    VGA& vga = VGA::Instance();
    int32_t cx = win->GetX() + 16;
    int32_t cy = win->GetY() + 42;

    vga.DrawString(cx, cy, "System Information", Color::AccentColor);
    vga.DrawString(cx, cy + 20, "Resolution: 1024x768 @ 32bpp", Color::TextDim);
    vga.DrawString(cx, cy + 36, "Memory: 128 MB", Color::TextDim);
    vga.DrawString(cx, cy + 52, "CPU: x86 (i386+)", Color::TextDim);
    vga.DrawString(cx, cy + 68, "Graphics: VBE Framebuffer", Color::TextDim);
    vga.DrawString(cx, cy + 84, "Input: PS/2 Keyboard + Mouse", Color::TextDim);
    vga.DrawString(cx, cy + 100, "GUI: Liquid Glass Compositor", Color::TextDim);
}

static void TerminalRender(Window* win, uint32_t* buffer) {
    VGA& vga = VGA::Instance();
    int32_t cx = win->GetX() + 8;
    int32_t cy = win->GetY() + 42;

    vga.DrawString(cx, cy, "OmniCore Terminal v1.0", Color::Green);
    vga.DrawString(cx, cy + 16, "Type 'help' for commands", Color::TextDim);
    vga.DrawString(cx, cy + 36, "omnicore> ", Color::Green);
    vga.DrawString(cx + 80, cy + 36, "help", Color::TextColor);
    vga.DrawString(cx, cy + 52, "Available commands:", Color::TextDim);
    vga.DrawString(cx + 8, cy + 68, "help     - Show this help", Color::TextDim);
    vga.DrawString(cx + 8, cy + 84, "about    - About OmniCore", Color::TextDim);
    vga.DrawString(cx + 8, cy + 100, "sysinfo  - System information", Color::TextDim);
    vga.DrawString(cx + 8, cy + 116, "clear    - Clear terminal", Color::TextDim);
    vga.DrawString(cx + 8, cy + 132, "time     - Show current time", Color::TextDim);
    vga.DrawString(cx, cy + 152, "omnicore> ", Color::Green);
}

static void TextEditorRender(Window* win, uint32_t* buffer) {
    VGA& vga = VGA::Instance();
    int32_t cx = win->GetX() + 8;
    int32_t cy = win->GetY() + 42;

    vga.DrawString(cx, cy, "OmniCore Text Editor", Color::AccentColor);
    vga.DrawString(cx, cy + 20, "File: untitled.txt", Color::TextDim);

    int32_t lineY = cy + 40;
    for (int i = 0; i < 12; i++) {
        char lineNum[8];
        std::itoa(i + 1, lineNum, 10);
        vga.DrawString(cx, lineY + i * 16, lineNum, COLOR(60, 70, 100));

        for (int j = 0; j < 50; j++) {
            vga.PutPixel(cx + 32 + j, lineY + i * 16 + 7, COLOR(40, 50, 80));
        }
    }

    vga.DrawString(cx, lineY + 13 * 16, "Ctrl+S: Save | Ctrl+N: New", Color::TextDim);
}

void Desktop::CreateDefaultWindows() {
    auto& wm = WindowManager::Instance();
    auto& panel = Panel::Instance();

    // Welcome / About window
    Window* aboutWin = new Window(200, 100, 450, 300, "About OmniCore");
    aboutWin->SetContentRender(AboutWindowRender);
    wm.AddWindow(aboutWin);
    panel.AddTask(aboutWin);

    // System Info
    Window* sysInfoWin = new Window(550, 80, 380, 280, "System Information");
    sysInfoWin->SetContentRender(SystemInfoRender);
    wm.AddWindow(sysInfoWin);
    panel.AddTask(sysInfoWin);

    // Terminal
    Window* termWin = new Window(120, 250, 420, 320, "Terminal");
    termWin->SetContentRender(TerminalRender);
    wm.AddWindow(termWin);
    panel.AddTask(termWin);

    // Text Editor
    Window* editorWin = new Window(400, 200, 400, 320, "Text Editor");
    editorWin->SetContentRender(TextEditorRender);
    wm.AddWindow(editorWin);
    panel.AddTask(editorWin);
}

void Desktop::Initialize() {
    GlassEffect::Instance().Initialize();
    Renderer::Instance().Initialize();
    WindowManager::Instance().Initialize();
    Panel::Instance().Initialize();

    CreateDefaultWindows();
}

void Desktop::MainLoop() {
    auto& wm = WindowManager::Instance();
    auto& panel = Panel::Instance();

    while (m_running) {
        uint32_t currentTick = PIT::Instance().GetTicks();

        wm.Update();

        wm.Render();
        panel.Render(Renderer::Instance().GetBackBuffer());

        int32_t mx = Mouse::Instance().GetX();
        int32_t my = Mouse::Instance().GetY();
        GlassEffect::Instance().RenderCursor(mx, my, Renderer::Instance().GetBackBuffer());

        Renderer::Instance().EndFrame();

        m_frameCount++;
        if (currentTick - m_lastFpsUpdate >= 100) {
            m_fps = m_frameCount * 10;
            m_frameCount = 0;
            m_lastFpsUpdate = currentTick;
        }

        // Simple delay
        for (volatile int i = 0; i < 10000; i++) {}
    }
}

void Desktop::Run() {
    m_running = true;
    m_lastFpsUpdate = PIT::Instance().GetTicks();
    MainLoop();
}

void desktop_init() {
    Desktop::Instance().Initialize();
}
