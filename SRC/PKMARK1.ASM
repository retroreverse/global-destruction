;  PKMARK1.ASM
;
;  A routine of PROKEY.CPP that nothing calls.  Its instructions do no
;  useful work; they look like a mark to find the place by in the code.
;  build.py puts it into the assembler source BCC makes of PROKEY.CPP, in
;  front of DigitSum().

        assume  cs:PROKEY_TEXT
_pkmark1 proc   far
        push    ds
        mov     ax,PROKEY_DATA
        mov     ds,ax
        in      al,dx
        in      al,dx
        in      al,dx
        into
        into
        into
        in      al,dx
        in      al,dx
        in      al,dx
        pop     ds
        ret
_pkmark1 endp
