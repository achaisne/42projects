; boot.s - Assembly entry for i386 multiboot kernel
section .multiboot ; A spec that standardizes how a bootloader (like GRUB) loads and starts an OS kernel
    align 4
    dd 0x1BADB002 ; magic
    dd 0x0 ; flags
    dd -(0x1BADB002+0x0) ; checksum
section .text ; Code section
    global _start
    extern kernel_main
    ; Set GDT
    %define GDT_BASE  0x00000800 ; subject ask
    %define GDT_SIZE  (8*7) ; (kernel * 3 + user * 3 + null) * 8bit
    %define GDT_LIMIT (GDT_SIZE-1) ; size - 1
    ; bit mask between limit and right give us constant (see gdt doc to understand, even if there is nothing to understand here)
    %define DESC_LOW        0x000009FF ; fixes the base=0 and limit=10 MiB for everyone.
    %define KCODE_HIGH      0x00C09A00 ; Code, exec/read, ring 0 (kernel)
    %define KDATA_HIGH      0x00C09200 ; Data, read/write, ring 0 (kernel)
    %define UCODE_HIGH      0x00C0FA00 ; Code, exec/read, ring 3 (user)
    %define UDATA_HIGH      0x00C0F200 ; Data, read/write, ring 3 (user)
    _start:
        cli
        ; --- GDT @ 0x00000800 ------------------------------------------------
        mov     dword [GDT_BASE + 0], 0             ; [0] null (required by the CPU)
        mov     dword [GDT_BASE + 4], 0
        mov     dword [GDT_BASE + 8],  DESC_LOW     ; [1] kernel code
        mov     dword [GDT_BASE +12],  KCODE_HIGH
        mov     dword [GDT_BASE +16],  DESC_LOW     ; [2] kernel data
        mov     dword [GDT_BASE +20],  KDATA_HIGH
        mov     dword [GDT_BASE +24],  DESC_LOW     ; [3] kernel stack
        mov     dword [GDT_BASE +28],  KDATA_HIGH
        mov     dword [GDT_BASE +32],  DESC_LOW     ; [4] user code
        mov     dword [GDT_BASE +36],  UCODE_HIGH
        mov     dword [GDT_BASE +40],  DESC_LOW     ; [5] user data
        mov     dword [GDT_BASE +44],  UDATA_HIGH
        mov     dword [GDT_BASE +48],  DESC_LOW     ; [6] user stack
        mov     dword [GDT_BASE +52],  UDATA_HIGH
        ; --- load GDTR --------------------------------------------------------
        mov     word [gdtr], GDT_LIMIT       ; set gdtr limit
        mov     dword [gdtr+2], GDT_BASE     ; set gdtr base
        lgdt    [gdtr]                       ; load gdtr
        ; --- reload CS and segments ------------------------------------------
        jmp     0x08:.flush_cs            ; far jump reloads code segment (only way)
    .flush_cs:
        mov     ax, 0x10      ; 0x10 >> 3 = 2. It mean gdt segment 2, [2] kernel data
        mov     ds, ax        ; reload kernel data segment (DataSegment default for most memory access)
        mov     es, ax        ; reload kernel data segment (ExtradataSegment used by string instructions as destination)
        mov     fs, ax        ; reload kernel data segment (extra register, later can be used for thread-local data)
        mov     gs, ax        ; reload kernel data segment (extra register, often used for per-CPU data)
        mov     ax, 0x18      ; 0x18 >> 3 = 3. It mean gdt segment 3, [3] kernel stack
        mov     ss, ax        ; reload stack segment
        mov     esp, 0x9FC00  ; temporary stack below 1MiB and below VGA GRUB and others memory reserved usage.
        ; --- jump to C --------------------------------------------------------
        call    kernel_main
    .halt:
        hlt
        jmp     .halt
section .rodata
section .data
    align 4
    gdtr:                       ; gdtr struct
        dw 0                    ; limit (size)
        dd 0                    ; base (adress)
section .bss

