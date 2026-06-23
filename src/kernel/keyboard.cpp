#include "keyboard.h"

static Keyboard* s_instance = nullptr;

Keyboard::Keyboard() : m_bufferHead(0), m_bufferTail(0), m_shift(false), m_ctrl(false), m_alt(false) {
    std::memset(m_buffer, 0, sizeof(m_buffer));
}

Keyboard& Keyboard::Instance() {
    if (!s_instance) s_instance = new Keyboard();
    return *s_instance;
}

void Keyboard::Initialize() {
    while (inb(0x64) & 1) inb(0x60);
}

void Keyboard::HandleIRQ() {
    uint8_t scancode = inb(0x60);

    if (scancode & 0x80) {
        uint8_t released = scancode & 0x7F;
        if (released == 0x2A || released == 0x36) m_shift = false;
        else if (released == 0x1D) m_ctrl = false;
        else if (released == 0x38) m_alt = false;
    } else {
        if (scancode == 0x2A || scancode == 0x36) { m_shift = true; return; }
        if (scancode == 0x1D) { m_ctrl = true; return; }
        if (scancode == 0x38) { m_alt = true; return; }

        m_buffer[m_bufferHead] = scancode;
        m_bufferHead = (m_bufferHead + 1) % BUFFER_SIZE;
    }
}

bool Keyboard::KeyPressed(uint8_t scancode) const {
    for (int i = m_bufferTail; i != m_bufferHead; i = (i + 1) % BUFFER_SIZE) {
        if (m_buffer[i] == scancode) return true;
    }
    return false;
}

char Keyboard::GetLastChar() const {
    if (m_bufferHead == m_bufferTail) return 0;
    int idx = (m_bufferHead - 1 + BUFFER_SIZE) % BUFFER_SIZE;
    return ScancodeToASCII(m_buffer[idx]);
}

uint8_t Keyboard::GetLastScancode() const {
    if (m_bufferHead == m_bufferTail) return 0;
    return m_buffer[(m_bufferHead - 1 + BUFFER_SIZE) % BUFFER_SIZE];
}

void Keyboard::ClearBuffer() {
    m_bufferHead = m_bufferTail = 0;
}

char Keyboard::ScancodeToASCII(uint8_t scancode) {
    static const char normal[] = {
        0, 0, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
        '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
        0,'a','s','d','f','g','h','j','k','l',';','\'','`',
        0,'\\','z','x','c','v','b','n','m',',','.','/',0,
        '*',0,' '
    };
    static const char shifted[] = {
        0, 0, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
        '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
        0,'A','S','D','F','G','H','J','K','L',':','"','~',
        0,'|','Z','X','C','V','B','N','M','<','>','?',0,
        '*',0,' '
    };

    if (scancode < sizeof(normal)) {
        return Keyboard::Instance().m_shift ? shifted[scancode] : normal[scancode];
    }
    return 0;
}

extern "C" void keyboard_irq_handler(Registers*) {
    Keyboard::Instance().HandleIRQ();
}

void keyboard_install() {
    Keyboard::Instance().Initialize();
    register_irq_handler(1, keyboard_irq_handler);
}
