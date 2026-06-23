#include "kernel.h"
#include "gdt.h"
#include "idt.h"
#include "ports.h"
#include "keyboard.h"
#include "mouse.h"
#include "timer.h"
#include "vga.h"
#include "memory.h"
#include "../gui/glass.h"
#include "../gui/renderer.h"
#include "../gui/font.h"
#include "../gui/windowmanager.h"
#include "../gui/panel.h"
#include "../gui/desktop.h"
#include "../libc/string.h"

extern "C" void kernel_main() {
    // Initialize core kernel systems
    gdt_install();
    idt_install();
    irq_install();

    // Initialize hardware drivers
    timer_install(100);
    keyboard_install();
    mouse_install();

    // Initialize VGA framebuffer
    VGA::Instance().Initialize();
    VGA::Instance().Clear(Color::DesktopBG);

    // Show boot splash
    VGA& vga = VGA::Instance();
    vga.DrawString(SCREEN_WIDTH / 2 - 80, SCREEN_HEIGHT / 2 - 40, "OmniCore", Color::AccentColor, 2);
    vga.DrawString(SCREEN_WIDTH / 2 - 80, SCREEN_HEIGHT / 2, "Loading...", Color::TextColor);
    vga.DrawString(SCREEN_WIDTH / 2 - 100, SCREEN_HEIGHT / 2 + 20, "Initializing system...", Color::TextDim);

    // Initialize memory management
    memory_init();

    // Initialize GUI subsystem
    font_init();
    glass_init();
    renderer_init();

    // Draw loading progress
    for (int i = 0; i < 200; i++) {
        int32_t barX = SCREEN_WIDTH / 2 - 100;
        int32_t barY = SCREEN_HEIGHT / 2 + 50;
        vga.FillRect(barX, barY, 200, 8, COLOR(30, 35, 50));
        vga.FillRect(barX, barY, i, 8, Color::AccentColor);
        vga.DrawRect(barX - 1, barY - 1, 202, 10, COLOR(80, 100, 160));
        for (volatile int j = 0; j < 5000; j++) {}
    }

    // Clear and initialize desktop
    VGA::Instance().Clear(Color::DesktopBG);

    // Start desktop environment
    Desktop::Instance().Initialize();
    Desktop::Instance().Run();

    // Should never reach here
    while (true) {
        asm volatile("hlt");
    }
}
