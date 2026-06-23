#include "idt.h"

static IRQHandler irq_handlers[16] = {nullptr};

IDT::IDT() : pointer{0, 0} {
    std::memset(entries, 0, sizeof(entries));
}

void IDT::SetHandler(uint8_t num, void (*handler)()) {
    entries[num].base_low  = (uint32_t)handler & 0xFFFF;
    entries[num].base_high = ((uint32_t)handler >> 16) & 0xFFFF;
    entries[num].selector  = 0x08;
    entries[num].zero      = 0;
    entries[num].flags     = 0x8E;
}

void IDT::Initialize() {
    pointer.limit = sizeof(IDTEntry) * 256 - 1;
    pointer.base = (uint32_t)&entries;

    SetHandler(0, isr0);   SetHandler(1, isr1);
    SetHandler(2, isr2);   SetHandler(3, isr3);
    SetHandler(4, isr4);   SetHandler(5, isr5);
    SetHandler(6, isr6);   SetHandler(7, isr7);
    SetHandler(8, isr8);   SetHandler(9, isr9);
    SetHandler(10, isr10); SetHandler(11, isr11);
    SetHandler(12, isr12); SetHandler(13, isr13);
    SetHandler(14, isr14); SetHandler(15, isr15);
    SetHandler(16, isr16); SetHandler(17, isr17);
    SetHandler(18, isr18); SetHandler(19, isr19);
    SetHandler(20, isr20); SetHandler(21, isr21);
    SetHandler(22, isr22); SetHandler(23, isr23);
    SetHandler(24, isr24); SetHandler(25, isr25);
    SetHandler(26, isr26); SetHandler(27, isr27);
    SetHandler(28, isr28); SetHandler(29, isr29);
    SetHandler(30, isr30); SetHandler(31, isr31);

    SetHandler(32, irq0);  SetHandler(33, irq1);
    SetHandler(34, irq2);  SetHandler(35, irq3);
    SetHandler(36, irq4);  SetHandler(37, irq5);
    SetHandler(38, irq6);  SetHandler(39, irq7);
    SetHandler(40, irq8);  SetHandler(41, irq9);
    SetHandler(42, irq10); SetHandler(43, irq11);
    SetHandler(44, irq12); SetHandler(45, irq13);
    SetHandler(46, irq14); SetHandler(47, irq15);

    idt_flush((uint32_t)&pointer);
}

void IDT::SetIRQHandler(uint8_t irq, IRQHandler handler) {
    irq_handlers[irq] = handler;
}

extern "C" void isr_handler(Registers* regs) {
    (void)regs;
}

extern "C" void irq_handler(Registers* regs) {
    if (irq_handlers[regs->int_no - 32]) {
        irq_handlers[regs->int_no - 32](regs);
    }

    if (regs->int_no >= 40) {
        outb(0xA0, 0x20);
    }
    outb(0x20, 0x20);
}

static IDT idt;

void idt_install() {
    idt.Initialize();
}

void irq_install() {
    outb(0x20, 0x11);
    outb(0xA0, 0x11);
    io_wait();
    outb(0x21, 0x20);
    outb(0xA1, 0x28);
    io_wait();
    outb(0x21, 0x04);
    outb(0xA1, 0x02);
    io_wait();
    outb(0x21, 0x01);
    outb(0xA1, 0x01);
    io_wait();
    outb(0x21, 0x0);
    outb(0xA1, 0x0);
}

void register_irq_handler(uint8_t irq, IRQHandler handler) {
    idt.SetIRQHandler(irq, handler);
}
