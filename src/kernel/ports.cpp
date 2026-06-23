#include "ports.h"

Port::Port(uint16_t port) : m_port(port) {}
Port::~Port() {}

void Port::Write(uint8_t data) {
    asm volatile("outb %1, %0" : : "dN"(m_port), "a"(data));
}

void Port::Write16(uint16_t data) {
    asm volatile("outw %1, %0" : : "dN"(m_port), "a"(data));
}

void Port::Write32(uint32_t data) {
    asm volatile("outl %1, %0" : : "dN"(m_port), "a"(data));
}

uint8_t Port::Read8() {
    uint8_t result;
    asm volatile("inb %1, %0" : "=a"(result) : "dN"(m_port));
    return result;
}

uint16_t Port::Read16() {
    uint16_t result;
    asm volatile("inw %1, %0" : "=a"(result) : "dN"(m_port));
    return result;
}

uint32_t Port::Read32() {
    uint32_t result;
    asm volatile("inl %1, %0" : "=a"(result) : "dN"(m_port));
    return result;
}

void Port8Slow::Write(uint8_t data) {
    Port::Write(data);
    Port::Write(data);
    Port::Write(data);
}

void outb(uint16_t port, uint8_t data) {
    asm volatile("outb %1, %0" : : "dN"(port), "a"(data));
}

uint8_t inb(uint16_t port) {
    uint8_t result;
    asm volatile("inb %1, %0" : "=a"(result) : "dN"(port));
    return result;
}

void io_wait() {
    outb(0x80, 0);
}
