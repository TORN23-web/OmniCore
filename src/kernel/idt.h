#pragma once
#include "../libc/types.h"
#include "ports.h"

struct IDTEntry {
    uint16_t base_low;
    uint16_t selector;
    uint8_t  zero;
    uint8_t  flags;
    uint16_t base_high;
} __attribute__((packed));

struct IDTPointer {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

struct Registers {
    uint32_t ds;
    uint32_t edi, esi, ebp, esp;
    uint32_t ebx, edx, ecx, eax;
    uint32_t int_no, err_code;
    uint32_t eip, cs, eflags, useresp, ss;
};

typedef void (*IRQHandler)(Registers*);

class IDT {
public:
    IDT();
    void Initialize();
    void SetHandler(uint8_t num, void (*handler)());
    void SetIRQHandler(uint8_t irq, IRQHandler handler);

private:
    IDTEntry entries[256];
    IDTPointer pointer;
};

extern "C" {
    void idt_flush(uint32_t);
    void isr0();   void isr1();   void isr2();   void isr3();
    void isr4();   void isr5();   void isr6();   void isr7();
    void isr8();   void isr9();   void isr10();  void isr11();
    void isr12();  void isr13();  void isr14();  void isr15();
    void isr16();  void isr17();  void isr18();  void isr19();
    void isr20();  void isr21();  void isr22();  void isr23();
    void isr24();  void isr25();  void isr26();  void isr27();
    void isr28();  void isr29();  void isr30();  void isr31();

    void irq0();   void irq1();   void irq2();   void irq3();
    void irq4();   void irq5();   void irq6();   void irq7();
    void irq8();   void irq9();   void irq10();  void irq11();
    void irq12();  void irq13();  void irq14();  void irq15();

    void isr_handler(Registers* regs);
    void irq_handler(Registers* regs);
}

void idt_install();
void irq_install();
void register_irq_handler(uint8_t irq, IRQHandler handler);
