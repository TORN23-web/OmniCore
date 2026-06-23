#pragma once
#include "../libc/types.h"
#include "ports.h"

class Keyboard {
public:
    static Keyboard& Instance();

    void Initialize();
    void HandleIRQ();

    bool KeyPressed(uint8_t scancode) const;
    char GetLastChar() const;
    uint8_t GetLastScancode() const;
    void ClearBuffer();

    static char ScancodeToASCII(uint8_t scancode);

private:
    Keyboard();
    static constexpr int BUFFER_SIZE = 256;
    uint8_t m_buffer[BUFFER_SIZE];
    int m_bufferHead;
    int m_bufferTail;
    bool m_shift;
    bool m_ctrl;
    bool m_alt;
};

void keyboard_install();
