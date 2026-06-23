#pragma once
#include "../libc/types.h"

class Mouse {
public:
    static Mouse& Instance();

    void Initialize();
    void HandleIRQ();

    int32_t GetX() const { return m_x; }
    int32_t GetY() const { return m_y; }
    bool LeftButton() const { return m_leftButton; }
    bool RightButton() const { return m_rightButton; }
    bool MiddleButton() const { return m_middleButton; }

private:
    Mouse();
    void WriteMouse(uint8_t data);
    uint8_t ReadMouse();

    int32_t m_x;
    int32_t m_y;
    uint8_t m_cycle;
    uint8_t m_buffer[3];
    bool m_leftButton;
    bool m_rightButton;
    bool m_middleButton;
};

void mouse_install();
