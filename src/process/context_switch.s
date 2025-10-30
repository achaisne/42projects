; Context switch for process scheduling (NASM syntax)
; Low-level context switch between processes
; @param prev Previous process (stack: [ebp+8])
; @param next Next process (stack: [ebp+12])
;
; This function saves the context of the previous process
; and loads the context of the next process.
; Context includes: EIP, ESP, EBP, EAX, EBX, ECX, EDX, ESI, EDI, EFLAGS

section .text
global process_switch_context

process_switch_context:
    push ebp
    mov ebp, esp

    ; Get arguments
    mov eax, [ebp+8]      ; prev process
    mov ecx, [ebp+12]     ; next process

    ; Save previous context (if not NULL)
    test eax, eax
    jz .load_next

    ; Save registers to prev->context
    ; Offset of context in Process struct: 24 bytes
    ; (pid=4, state=4, uid=4, priority=4, context=8 = 24)
    mov [eax+44], ebx     ; context.ebx
    mov [eax+48], ecx     ; context.ecx (save before we use it)
    mov edx, [ebp+12]     ; restore next to edx
    mov [eax+52], edx     ; context.edx
    mov [eax+56], esi     ; context.esi
    mov [eax+60], edi     ; context.edi

    ; Save EBP and ESP
    mov edx, [ebp]        ; saved ebp
    mov [eax+36], edx     ; context.ebp
    lea edx, [ebp+8]      ; saved esp (before call)
    mov [eax+32], edx     ; context.esp

    ; Save EIP (return address)
    mov edx, [ebp+4]      ; return address
    mov [eax+28], edx     ; context.eip

    ; Save EFLAGS
    pushfd
    pop edx
    mov [eax+64], edx     ; context.eflags

    ; Save EAX last
    mov edx, [eax+40]     ; load old eax value
    push eax
    mov [eax+40], edx     ; context.eax
    pop eax

.load_next:
    ; Load next context
    mov ecx, [ebp+12]     ; next process

    ; Load CR3 if different (page directory)
    mov eax, [ecx+68]     ; context.cr3
    test eax, eax
    jz .skip_cr3
    mov edx, cr3
    cmp edx, eax
    je .skip_cr3
    mov cr3, eax

.skip_cr3:
    ; Load EFLAGS
    mov eax, [ecx+64]     ; context.eflags
    push eax
    popfd

    ; Load general purpose registers
    mov eax, [ecx+40]     ; context.eax
    mov ebx, [ecx+44]     ; context.ebx
    mov edx, [ecx+52]     ; context.edx
    mov esi, [ecx+56]     ; context.esi
    mov edi, [ecx+60]     ; context.edi

    ; Load EBP and ESP
    mov ebp, [ecx+36]     ; context.ebp
    mov esp, [ecx+32]     ; context.esp

    ; Load ECX last and jump to EIP
    mov ecx, [ecx+48]     ; context.ecx
    
    ; The return address is already on the stack from context.esp
    ; So we just ret to jump to context.eip
    ret
