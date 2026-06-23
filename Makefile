OBJS = src/kernel/kernel.o src/kernel/gdt.o src/kernel/idt.o src/kernel/ports.o \
       src/kernel/keyboard.o src/kernel/mouse.o src/kernel/timer.o \
       src/kernel/vga.o src/kernel/memory.o \
       src/gui/glass.o src/gui/renderer.o src/gui/font.o \
       src/gui/widget.o src/gui/window.o src/gui/windowmanager.o \
       src/gui/panel.o src/gui/desktop.o \
       src/libc/string.o

CC = i686-elf-g++
AS = nasm
LD = i686-elf-gcc
CFLAGS = -ffreestanding -O2 -fno-exceptions -fno-rtti -fno-stack-protector -nostdlib -nostdinc -Wall -Wextra -Isrc
LDFLAGS = -T link.ld -ffreestanding -O2 -nostdlib

KERNEL = omnicore.bin
ISO = omnicore.iso

all: $(KERNEL) $(ISO)

boot.bin:
	$(AS) -f bin src/boot/boot.asm -o boot.bin

kernel.o:
	$(AS) -f elf32 src/boot/boot.asm -o boot.o

%.o: %.cpp
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.asm
	$(AS) -f elf32 $< -o $@

$(KERNEL): boot.o $(OBJS)
	$(LD) -T link.ld -o kernel.bin boot.o $(OBJS) $(LDFLAGS)

$(ISO): $(KERNEL)
	mkdir -p iso/boot/grub
	cp kernel.bin iso/boot/kernel.bin
	echo 'set timeout=0' > iso/boot/grub/grub.cfg
	echo 'set default=0' >> iso/boot/grub/grub.cfg
	echo '' >> iso/boot/grub/grub.cfg
	echo 'menuentry "OmniCore" {' >> iso/boot/grub/grub.cfg
	echo '  multiboot /boot/kernel.bin' >> iso/boot/grub/grub.cfg
	echo '  boot' >> iso/boot/grub/grub.cfg
	echo '}' >> iso/boot/grub/grub.cfg
	grub-mkrescue -o $(ISO) iso

clean:
	rm -f *.bin *.o $(OBJS) kernel.bin $(ISO)
	rm -rf iso

run: $(ISO)
	qemu-system-i386 -cdrom $(ISO) -m 128M -vga std

debug: $(ISO)
	qemu-system-i386 -cdrom $(ISO) -m 128M -vga std -s -S

.PHONY: all clean run debug
