@echo off
echo ==========================================
echo   OmniCore OS Build System
echo ==========================================
echo.

REM Check for required tools
where nasm >nul 2>nul
if %errorlevel% neq 0 (
    echo [ERROR] NASM not found. Install from https://www.nasm.us
    echo         Add to PATH or install via: choco install nasm
    exit /b 1
)

where qemu-system-i386 >nul 2>nul
if %errorlevel% neq 0 (
    echo [WARNING] QEMU not found. Install from https://www.qemu.org
    echo           Build will continue but cannot run.
)

echo [1/5] Assembling bootloader...
nasm -f bin src/boot/boot.asm -o boot.bin
if %errorlevel% neq 0 (
    echo [ERROR] Failed to assemble bootloader
    exit /b 1
)
echo       boot.bin created

echo [2/5] Compiling kernel sources...
set SOURCES=src\kernel\kernel.cpp src\kernel\gdt.cpp src\kernel\idt.cpp src\kernel\ports.cpp src\kernel\keyboard.cpp src\kernel\mouse.cpp src\kernel\timer.cpp src\kernel\vga.cpp src\kernel\memory.cpp src\gui\glass.cpp src\gui\renderer.cpp src\gui\font.cpp src\gui\widget.cpp src\gui\window.cpp src\gui\windowmanager.cpp src\gui\panel.cpp src\gui\desktop.cpp src\libc\string.cpp

set ASM_SOURCES=src\kernel\isr.asm

set CFLAGS=-ffreestanding -O2 -fno-exceptions -fno-rtti -fno-stack-protector -nostdlib -nostdinc -Wall -Isrc -m32
set CC=g++

for %%f in (%SOURCES%) do (
    echo       Compiling %%f
    %CC% %CFLAGS% -c %%f -o %%~nf.o
    if %errorlevel% neq 0 (
        echo [ERROR] Failed to compile %%f
        exit /b 1
    )
)

echo [3/5] Assembling ASM sources...
for %%f in (%ASM_SOURCES%) do (
    echo       Assembling %%f
    nasm -f elf32 %%f -o %%~nf.o
    if %errorlevel% neq 0 (
        echo [ERROR] Failed to assemble %%f
        exit /b 1
    )
)

echo [4/5] Linking kernel...
set OBJECTS=boot.o kernel.o gdt.o idt.o ports.o keyboard.o mouse.o timer.o vga.o memory.o glass.o renderer.o font.o widget.o window.o windowmanager.o panel.o desktop.o string.o isr.o

set LD=gcc
set LDFLAGS=-T link.ld -ffreestanding -O2 -nostdlib -m32

%LD% %LDFLAGS% -o kernel.bin %OBJECTS%
if %errorlevel% neq 0 (
    echo [ERROR] Failed to link kernel
    exit /b 1
)

echo [5/5] Building ISO...
if not exist iso mkdir iso
if not exist iso\boot mkdir iso\boot
if not exist iso\boot\grub mkdir iso\boot\grub

copy kernel.bin iso\boot\kernel.bin >nul

(
echo set timeout=0
echo set default=0
echo.
echo menuentry "OmniCore" {
echo   multiboot /boot/kernel.bin
echo   boot
echo }
) > iso\boot\grub\grub.cfg

where grub-mkrescue >nul 2>nul
if %errorlevel% neq 0 (
    echo [WARNING] grub-mkrescue not found. Creating raw disk image instead.
    echo           Install GRUB for ISO creation.
    
    REM Create raw disk image with bootloader
    copy /b boot.bin + kernel.bin omnicore.img >nul
    echo       omnicore.img created
) else (
    grub-mkrescue -o omnicore.iso iso
    echo       omnicore.iso created
)

echo.
echo ==========================================
echo   Build complete!
echo ==========================================
echo.
echo To run in QEMU:
echo   qemu-system-i386 -cdrom omnicore.iso -m 128M -vga std
echo.
echo To run raw image:
echo   qemu-system-i386 -drive format=raw,file=omnicore.img -m 128M
echo.
pause
