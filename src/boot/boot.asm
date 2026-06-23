[BITS 16]
[ORG 0x7C00]

KERNEL_OFFSET equ 0x10000
SECTORS_TO_LOAD equ 60

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti

    mov [BOOT_DRIVE], dl

    mov si, msg_loading
    call print_string_rm

    call load_kernel

    call enable_a20

    cli
    lgdt [gdt_descriptor]

    mov eax, cr0
    or eax, 1
    mov cr0, eax

    jmp 0x08:protected_mode_entry

print_string_rm:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    mov bh, 0
    int 0x10
    jmp print_string_rm
.done:
    ret

load_kernel:
    mov si, msg_disk
    call print_string_rm

    mov bx, 0
    mov es, bx
    mov bx, KERNEL_OFFSET

    mov ah, 0x02
    mov al, SECTORS_TO_LOAD
    mov ch, 0
    mov cl, 2
    mov dh, 0
    mov dl, [BOOT_DRIVE]
    int 0x13
    jc disk_error
    ret

disk_error:
    mov si, msg_disk_err
    call print_string_rm
    jmp $

enable_a20:
    in al, 0x92
    or al, 2
    out 0x92, al
    ret

msg_loading:  db 'OmniCore BIOS: Initializing...', 13, 10, 0
msg_disk:     db 'Loading kernel from disk...', 13, 10, 0
msg_disk_err: db 'DISK ERROR!', 13, 10, 0
BOOT_DRIVE:   db 0

times 510 - ($ - $$) db 0
dw 0xAA55

gdt_start:
    dd 0x0
    dd 0x0

gdt_code:
    dw 0xFFFF
    dw 0x0
    db 0x0
    db 10011010b
    db 11001111b
    db 0x0

gdt_data:
    dw 0xFFFF
    dw 0x0
    db 0x0
    db 10010010b
    db 11001111b
    db 0x0

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

[BITS 32]
protected_mode_entry:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000

    jmp KERNEL_OFFSET

times 512*61 - ($ - $$) db 0
