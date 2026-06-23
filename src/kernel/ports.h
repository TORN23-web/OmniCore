#pragma once
#include "../libc/types.h"
#include "../libc/string.h"

class Port {
public:
    Port(uint16_t port);
    ~Port();
    void Write(uint8_t data);
    void Write16(uint16_t data);
    void Write32(uint32_t data);
    uint8_t Read8();
    uint16_t Read16();
    uint32_t Read32();

private:
    uint16_t m_port;
};

class Port8Bit : public Port {
public:
    Port8Bit(uint16_t port) : Port(port) {}
    using Port::Write;
    using Port::Read8;
};

class Port8Slow : public Port {
public:
    Port8Slow(uint16_t port) : Port(port) {}
    void Write(uint8_t data);
};

class Port16Bit : public Port {
public:
    Port16Bit(uint16_t port) : Port(port) {}
    using Port::Write;
    using Port::Read16;
};

class Port32Bit : public Port {
public:
    Port32Bit(uint16_t port) : Port(port) {}
    using Port::Write;
    using Port::Read32;
};

void outb(uint16_t port, uint8_t data);
uint8_t inb(uint16_t port);
void io_wait();
