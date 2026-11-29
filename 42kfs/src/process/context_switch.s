; Context switch for process scheduling (NASM syntax)
; Low-level context switch between processes
; @param prev Previous process (stack: [ebp+8])
; @param next Next process (stack: [ebp+12])
;
; This function saves the context of the previous process
; and loads the context of the next process.
; Context includes: EIP, ESP, EBP, EAX, EBX, ECX, EDX, ESI, EDI, EFLAGS
;
; Process struct layout:
; offset 0:  pid (4 bytes)
; offset 4:  state (4 bytes)
; offset 8:  uid (4 bytes)
; offset 12: priority (4 bytes)
; offset 16: context.eip (4 bytes)
; offset 20: context.esp (4 bytes)
; offset 24: context.ebp (4 bytes)
; offset 28: context.eax (4 bytes)
; offset 32: context.ebx (4 bytes)
; offset 36: context.ecx (4 bytes)
; offset 40: context.edx (4 bytes)
; offset 44: context.esi (4 bytes)
; offset 48: context.edi (4 bytes)
; offset 52: context.eflags (4 bytes)
; offset 56: context.cr3 (4 bytes)

section .text
global process_switch_context

process_switch_context:
    push ebp
    mov ebp, esp
    pushfd                    ; Save EFLAGS
    pusha                     ; Save all registers

    ; Get arguments
    mov eax, [ebp+8]          ; prev process
    mov ecx, [ebp+12]         ; next process

    ; Save previous context (if not NULL)
    test eax, eax
    jz .load_next

    ; Save registers to prev->context
    ; Save EIP (return address)
    mov edx, [ebp+4]          ; return address
    mov [eax+16], edx         ; context.eip

    ; Save ESP (before call, excluding our stack frame)
    lea edx, [ebp+8]          ; ESP before our call
    mov [eax+20], edx         ; context.esp

    ; Save EBP
    mov edx, [ebp]            ; saved ebp from caller
    mov [eax+24], edx         ; context.ebp

    ; Save general purpose registers (from pusha)
    mov edx, [ebp-4]          ; saved edi
    mov [eax+48], edx         ; context.edi
    mov edx, [ebp-8]          ; saved esi
    mov [eax+44], edx         ; context.esi
    mov edx, [ebp-12]         ; saved ebp (duplicate, but ok)
    ; skip, already saved
    mov edx, [ebp-16]         ; saved esp (before pusha)
    ; skip, we use our calculated ESP
    mov edx, [ebp-20]         ; saved ebx
    mov [eax+32], edx         ; context.ebx
    mov edx, [ebp-24]         ; saved edx
    mov [eax+40], edx         ; context.edx
    mov edx, [ebp-28]         ; saved ecx
    mov [eax+36], edx         ; context.ecx
    mov edx, [ebp-32]         ; saved eax
    mov [eax+28], edx         ; context.eax

    ; Save EFLAGS
    mov edx, [ebp-36]         ; saved eflags
    mov [eax+52], edx         ; context.eflags

.load_next:
    ; Load next context
    mov ecx, [ebp+12]         ; next process (reload in case it was in a saved register)

    ; Load CR3 if different (page directory)
    mov eax, [ecx+56]         ; context.cr3
    test eax, eax
    jz .skip_cr3
    mov edx, cr3
    cmp edx, eax
    je .skip_cr3
    mov cr3, eax
    ; TLB flush is automatic when changing CR3

.skip_cr3:
    ; Restore all registers from next->context
    mov eax, [ecx+28]         ; context.eax
    mov ebx, [ecx+32]         ; context.ebx
    mov edx, [ecx+40]         ; context.edx
    mov esi, [ecx+44]         ; context.esi
    mov edi, [ecx+48]         ; context.edi

    ; Restore EFLAGS
    mov ebp, [ecx+52]         ; context.eflags
    push ebp
    popfd

    ; Restore stack
    mov esp, [ecx+20]         ; context.esp
    mov ebp, [ecx+24]         ; context.ebp

    ; Push return address (EIP) on stack for ret instruction
    push dword [ecx+16]       ; context.eip

    ; Restore ECX last
    mov ecx, [ecx+36]         ; context.ecx

    ; Jump to new process (jumps to context.eip)
    ret

; First run of a process (doesn't restore context, just jumps to EIP)
; This is used for processes that have never been scheduled before
; @param process Process to start (stack: [esp+4])
global process_first_run

process_first_run:
    mov eax, [esp+4]          ; Get process pointer argument

    ; Load CR3 (page directory)
    mov ecx, [eax+56]         ; context.cr3
    test ecx, ecx
    jz .skip_cr3_first
    mov cr3, ecx

.skip_cr3_first:
    ; Save EIP before we change EAX
    mov ebx, [eax+16]         ; context.eip

    ; Setup stack
    mov esp, [eax+20]         ; context.esp
    mov ebp, [eax+24]         ; context.ebp

    ; Load EFLAGS
    mov ecx, [eax+52]         ; context.eflags
    push ecx
    popfd

    ; Clear all general purpose registers for clean start
    xor eax, eax
    xor ecx, ecx
    xor edx, edx
    xor esi, esi
    xor edi, edi

    ; Jump to process entry point (EBX contains EIP)
    jmp ebx

    ; If process returns, halt (should never happen if process calls exit)
    cli
    hlt
    jmp $-1
