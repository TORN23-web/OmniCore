#include "timer.h"

static PIT* s_instance = nullptr;

PIT::PIT() : m_ticks(0), m_frequency(100) {}

PIT& PIT::Instance() {
    if (!s_instance) s_instance = new PIT();
    return *s_instance;
}

void PIT::Initialize(uint32_t freq) {
    m_frequency = freq;
    uint32_t divisor = 1193180 / freq;
    outb(0x43, 0x36);
    outb(0x40, (uint8_t)(divisor & 0xFF));
    outb(0x40, (uint8_t)((divisor >> 8) & 0xFF));
}

void PIT::Tick() {
    m_ticks++;
}

double PIT::GetTime() const {
    return (double)m_ticks / (double)m_frequency;
}

extern "C" void timer_irq_handler(Registers*) {
    PIT::Instance().Tick();
}

void timer_install(uint32_t freq) {
    PIT::Instance().Initialize(freq);
    register_irq_handler(0, timer_irq_handler);
}
