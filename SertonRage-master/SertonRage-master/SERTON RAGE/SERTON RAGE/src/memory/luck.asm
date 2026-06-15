.code

Luck_ReadVirtualMemory PROC
    mov r10, rcx          
    mov eax, 63           ; NtReadVirtualMemory syscall for Win11
    syscall
    ret
Luck_ReadVirtualMemory ENDP

Luck_WriteVirtualMemory PROC
    mov r10, rcx
    mov eax, 58           ; NtWriteVirtualMemory syscall for Win11
    syscall
    ret
Luck_WriteVirtualMemory ENDP

END
