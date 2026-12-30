;  SETJMP.ASM
;
;  The module's own setjmp() and longjmp().  setjmp() keeps the stack, the
;  flags, the return address and the registers a C routine may not lose in
;  a jump buffer and returns 0; longjmp() puts them back, so that setjmp()
;  returns once more, with the value given to longjmp() (1 if that is 0).
;
;  int  setjmp(jmp_buf jb);
;  void longjmp(jmp_buf jb,int retval);

        .286p

SETJMP_TEXT     segment byte public 'CODE'
SETJMP_TEXT     ends
SETJMP_DATA     segment word public 'FAR_DATA'
d@      label   byte
SETJMP_DATA     ends

SETJMP_TEXT     segment byte public 'CODE'
        assume  cs:SETJMP_TEXT,ds:SETJMP_DATA
        public  _setjmp
        public  _longjmp

_setjmp proc    far
        push    bp
        mov     bp,sp
        push    si
        push    di
        push    ds
        mov     ax,SETJMP_DATA
        mov     ds,ax
        pushf                           ; the flags, in BX for now
        pop     bx
        mov     dx,es                   ; save the caller's ES and DI
        mov     cx,di
        les     di,dword ptr [bp+6]     ; ES:DI -> the jump buffer
        cld
        lea     ax,word ptr [bp+6]      ; j_sp: SP after the return
        stosw
        mov     ax,ss                   ; j_ss
        stosw
        xchg    ax,bx                   ; j_flag
        stosw
        mov     ax,word ptr [bp+4]      ; j_cs, j_ip: the return address
        stosw
        mov     ax,word ptr [bp+2]
        stosw
        mov     ax,word ptr [bp]        ; j_bp: the caller's BP
        stosw
        xchg    ax,cx                   ; j_di
        stosw
        mov     ax,dx                   ; j_es
        stosw
        xchg    ax,si                   ; j_si
        stosw
        pop     ax                      ; j_ds: the caller's DS, pushed above
        push    ax
        stosw
        mov     es,dx
        xor     ax,ax                   ; the first return gives 0
        pop     ds
        pop     di
        pop     si
        pop     bp
        ret
_setjmp endp

_longjmp proc   far
        push    bp
        mov     bp,sp
        push    si
        push    di
        push    ds
        mov     ax,SETJMP_DATA
        mov     ds,ax
        mov     dx,word ptr [bp+10]     ; the result, 1 instead of 0
        cmp     dx,1
        adc     dx,0
        lds     si,dword ptr [bp+6]     ; DS:SI -> the jump buffer
        cld
        pushf                           ; the flags now, in BX
        pop     bx
        lodsw                           ; j_sp
        cli                             ; no interrupt between SS and SP
        mov     ss,word ptr [si]
        mov     sp,ax
        push    bx
        popf
        lodsw                           ; j_ss, done above
        lodsw                           ; j_flag, j_cs, j_ip: for the IRET
        push    ax
        lodsw
        push    ax
        lodsw
        push    ax
        lodsw                           ; j_bp
        xchg    ax,bp
        lodsw                           ; j_di
        xchg    ax,di
        lodsw                           ; j_es
        mov     es,ax
        lodsw                           ; j_si, in AX until DS is loaded
        mov     ds,word ptr [si]        ; j_ds
        xchg    ax,si
        xchg    ax,dx                   ; the result
        iret                            ; on to where setjmp() was called
        pop     ds
        pop     di
        pop     si
        pop     bp
        ret
_longjmp endp

SETJMP_TEXT     ends
        end
