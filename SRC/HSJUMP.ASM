;  HSJUMP.ASM
;
;  The stack switch of HYPER.CPP.  build.py puts this routine into the
;  assembler source BCC makes of HYPER.CPP, in front of FindActdet(), so
;  that both are assembled as one module and the call to it is a near one.
;
;  void hsjump(char *newsp,void (*rouptr)(void));
;
;  Goes on at rouptr with SS:SP = newsp.  It never comes back: a session
;  leaves its stack with longjmp().

        assume  cs:HYPER_TEXT
_hsjump proc    far
        push    bp
        mov     bp,sp
        push    ds
        mov     ax,HYPER_DATA
        mov     ds,ax
        mov     ax,ss                   ; ES = the old stack: the arguments
        mov     es,ax
        cli                             ; no interrupt between SS and SP
        mov     ss,word ptr es:[bp+8]
        mov     sp,word ptr es:[bp+6]
        sti
        jmp     dword ptr es:[bp+10]
        pop     ds
        pop     bp
        ret
_hsjump endp
