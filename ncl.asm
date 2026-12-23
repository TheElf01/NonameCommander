        .8086
_TEXT   segment word public 'CODE'
        assume  cs:_TEXT, ds:_TEXT, es:_TEXT, ss:_TEXT
        org     100h

d_run    equ     4
d_err    equ     5
d_prog   equ     8
d_tail   equ     88
d_ncpath equ     472
d_nctail equ     552
d_nctseg equ     557
d_pblock equ     567
DBSIZE   equ     582
HDRLEN   equ     10
HALLOC   equ     HDRLEN + DBSIZE

start:  jmp     init

        even
xms     dd      0
dseg    dw      0
dbase   dw      0
hma     db      0
        db      0
savesp  dw      0
savess  dw      0
msgnonc db      'NC: cannot find NC.EXE', 13, 10, '$'

a20on:
        cmp     word ptr cs:xms+2, 0
        je      a20x
        push    ax
        push    bx
        mov     ah, 7
        call    dword ptr cs:xms
        or      ax, ax
        jnz     a20y
        mov     ah, 5
        call    dword ptr cs:xms
a20y:
        pop     bx
        pop     ax
a20x:
        ret

blk:
        mov     ds, cs:dseg
        mov     bx, cs:dbase
        ret

again:
        call    a20on
        call    blk
        lea     dx, [bx+d_ncpath]
        lea     ax, [bx+d_nctail]
        mov     word ptr [bx+d_pblock+2], ax
        call    doexec
        jc      nonc
        call    a20on
        call    blk
        cmp     byte ptr [bx+d_run], 1
        jne     fin
        mov     byte ptr [bx+d_run], 0
        push    cs
        pop     es
        lea     si, [bx+d_tail+1]
        mov     di, 5Ch
        mov     ax, 2901h
        int     21h
        mov     di, 6Ch
        mov     ax, 2901h
        int     21h
        lea     dx, [bx+d_prog]
        lea     ax, [bx+d_tail]
        mov     word ptr [bx+d_pblock+2], ax
        call    doexec
        push    ax
        pushf
        call    a20on
        call    blk
        popf
        pop     ax
        mov     byte ptr [bx+d_err], 0
        jnc     again
        mov     byte ptr [bx+d_err], al
        jmp     again
nonc:
        push    cs
        pop     ds
        mov     dx, offset msgnonc
        mov     ah, 9
        int     21h
fin:
        cmp     cs:hma, 0
        je      fin2
        call    a20on
        call    blk
        mov     byte ptr [bx-HDRLEN+8], 0
fin2:
        mov     ax, 4C00h
        int     21h

doexec:
        push    ds
        push    es
        push    bp
        push    bx
        mov     cs:savesp, sp
        mov     cs:savess, ss
        mov     es, cs:dseg
        mov     bx, cs:dbase
        add     bx, d_pblock
        mov     ax, 4B00h
        int     21h
        cli
        mov     ss, cs:savess
        mov     sp, cs:savesp
        sti
        pop     bx
        pop     bp
        pop     es
        pop     ds
        ret

doshrink:
        add     bx, 15
        mov     cl, 4
        shr     bx, cl
        push    cs
        pop     es
        mov     ah, 4Ah
        int     21h
        jmp     again

        even
stk     db      256 dup (0)
stktop  label   word

dblk:
        db      'NCL1', 0, 0, 0, 0
        db      80 dup (0)
        db      128 dup (0)
        db      256 dup (0)
        db      80 dup (0)
        db      13, ' /L:'
        db      'SSSS:OOOO', 13
        dw      0, 0, 0, 5Ch, 0, 6Ch, 0
        db      0
dend    label   byte

init:
        cld
        mov     sp, offset stktop
        mov     es, ds:[2Ch]
        xor     di, di
        xor     al, al
        mov     cx, 0FFFFh
skipenv:
        repne   scasb
        cmp     es:[di], al
        jne     skipenv
        lea     si, [di+3]
        mov     di, offset dblk + d_ncpath
        mov     bx, di
cpath:
        mov     al, es:[si]
        inc     si
        mov     [di], al
        inc     di
        cmp     al, '\'
        jne     cpath1
        mov     bx, di
cpath1:
        or      al, al
        jnz     cpath

        pushf
        pop     ax
        and     ax, 0FFFh
        push    ax
        popf
        pushf
        pop     ax
        and     ax, 0F000h
        mov     si, offset n286
        cmp     ax, 0F000h
        jne     cpuok
        mov     si, offset n86
cpuok:
        push    ds
        pop     es
        mov     di, bx
cname:
        lodsb
        stosb
        or      al, al
        jnz     cname

        mov     dseg, cs
        mov     dbase, offset dblk
        mov     bx, offset dend
        cmp     si, offset n86 + 7
        jbe     place
        call    to_hma
        jc      place
        mov     bx, offset dblk

place:
        push    bx
        call    blk
        push    ds
        pop     es
        lea     di, [bx+d_nctseg]
        mov     ax, ds
        call    hex4
        inc     di
        mov     ax, bx
        call    hex4
        mov     word ptr [bx+d_pblock+4], ds
        mov     word ptr [bx+d_pblock+8], cs
        mov     word ptr [bx+d_pblock+12], cs
        push    cs
        pop     ds
        pop     bx
        jmp     doshrink

to_hma:
        mov     ax, 4300h
        int     2Fh
        cmp     al, 80h
        jne     th_no
        mov     ax, 4310h
        int     2Fh
        mov     word ptr xms, bx
        mov     word ptr xms+2, es
        mov     ax, 4A01h
        int     2Fh
        cmp     di, 0FFFFh
        je      th_off
        call    a20on
        call    hscan
        jnc     th_got
        mov     ax, 4A01h
        int     2Fh
        cmp     di, 0FFFFh
        je      th_off
        cmp     bx, HALLOC
        jb      th_off
        mov     bx, HALLOC
        mov     ax, 4A02h
        int     2Fh
        cmp     di, 0FFFFh
        je      th_off
th_got:
        mov     ax, 0FFFFh
        mov     es, ax
        mov     si, offset hsig
        mov     cx, 8
        rep     movsb
        mov     al, 1
        stosb
        xor     al, al
        stosb
        mov     dbase, di
        mov     dseg, es
        mov     si, offset dblk
        mov     cx, DBSIZE
        rep     movsb
        push    cs
        pop     es
        mov     hma, 1
        clc
        ret
th_off:
        mov     word ptr xms, 0
        mov     word ptr xms+2, 0
th_no:
        push    cs
        pop     es
        stc
        ret

hscan:
        push    ds
        push    cs
        pop     ds
        mov     ax, 0FFFFh
        mov     es, ax
        mov     di, 10h
        mov     dx, 0FFF0h - HALLOC
hs1:
        cmp     di, dx
        ja      hs_no
        cmp     byte ptr es:[di], 'N'
        jne     hs2
        push    di
        mov     si, offset hsig
        mov     cx, 8
        repe    cmpsb
        pop     di
        jne     hs2
        cmp     byte ptr es:[di+8], 0
        jne     hs2
        pop     ds
        clc
        ret
hs2:
        inc     di
        jmp     hs1
hs_no:
        pop     ds
        stc
        ret

hex4:
        mov     cx, 4
hex4a:
        push    cx
        mov     cl, 4
        rol     ax, cl
        push    bx
        mov     bx, ax
        and     bx, 0Fh
        mov     dl, cs:hexdig[bx]
        pop     bx
        mov     es:[di], dl
        inc     di
        pop     cx
        loop    hex4a
        ret

hsig    db      'NCLDATA1'
hexdig  db      '0123456789ABCDEF'
n86     db      'NC.EXE', 0
n286    db      'NC.EXE', 0

_TEXT   ends
        end     start
