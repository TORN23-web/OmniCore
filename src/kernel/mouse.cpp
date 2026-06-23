#include "mouse.h"
#include "ports.h"

static Mouse* s_instance = nullptr;

Mouse::Mouse() : m_x(SCREEN_WIDTH / 2), m_y(SCREEN_HEIGHT / 2),
    m_cycle(0), m_leftButton(false), m_rightButton(false), m_middleButton(false) {
    std::memset(m_buffer, 0, sizeof(m_buffer));
}

Mouse& Mouse::Instance() {
    if (!s_instance) s_instance = new Mouse();
    return *s_instance;
}

void Mouse::WriteMouse(uint8_t data) {
    outb(0x64, 0xD4);
    io_wait();
    outb(0x60, data);
    io_wait();
}

uint8_t Mouse::ReadMouse() {
    return inb(0x60);
}

void Mouse::Initialize() {
    outb(0x64, 0xA8);
    io_wait();
    outb(0x64, 0x20);
    io_wait();
    uint8_t status = inb(0x60);
    status |= 2;
    status &= ~0x20;
    WriteMouse(status);
    WriteMouse(0xF6);
    ReadMouse();
    WriteMouse(0xF4);
    ReadMouse();
}

void Mouse::HandleIRQ() {
    uint8_t data = inb(0x60);

    switch (m_cycle) {
        case 0:
            if ((data & 0xC0) == 0) {
                m_buffer[0] = data;
                m_cycle = 1;
            }
            break;
        case 1:
            m_buffer[1] = data;
            m_cycle = 2;
            break;
        case 2:
            m_buffer[2] = data;
            m_leftButton   = m_buffer[0] & 0x01;
            m_rightButton  = m_buffer[0] & 0x02;
            m_middleButton = m_buffer[0] & 0x04;

            int32_t dx = m_buffer[1];
            if (m_buffer[0] & 0x10) dx |= 0xFFFFFF00;
            int32_t dy = m_buffer[2];
            if (m_buffer[0] & 0x20) dy |= 0xFFFFFF00;
            dy = -dy;

            m_x += dx;
            m_y += dy;
            if (m_x < 0) m_x = 0;
            if (m_y < 0) m_y = 0;
            if (m_x >= (int32_t)SCREEN_WIDTH)  m_x = SCREEN_WIDTH - 1;
            if (m_y >= (int32_t)SCREEN_HEIGHT) m_y = SCREEN_HEIGHT - 1;

            m_cycle = 0;
            break;
    }
}

extern "C" void mouse_irq_handler(Registers*) {
    Mouse::Instance().HandleIRQ();
}

void mouse_install() {
    Mouse::Instance().Initialize();
    register_irq_handler(12, mouse_irq_handler);
}
