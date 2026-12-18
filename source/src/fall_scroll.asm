; Port of USR2 from the original program.bin (C100h).
;
; Reverse-scrolls the name-table region columns 4-27, rows 1-19
; down by one character, then clears row 1 (columns 4-27) to
; spaces.  Bat droppings ('n') and falling rocks ('ij'/'kl') are
; printed as characters and fall via this scroll; called once per
; game-main loop, before the 10-frame wait (BASIC line 480).
;
; Changes from the original: an OR A before each SBC (the
; original relied on the BIOS calls leaving carry clear), and
; DI/EI around the whole scroll so the interrupt handler's VDP
; status read cannot reset the VRAM address latch mid-transfer.

SECTION code_user

PUBLIC _fall_scroll

; void fall_scroll(void)
_fall_scroll:
        di
        ld      hl,$1a7b        ; name table row 19, column 27
        ld      b,$12           ; 18 rows (19 down to 2)
fall_scroll_row_loop:
        push    bc
        ld      b,$18           ; 24 columns (27 down to 4)
fall_scroll_col_loop:
        push    bc
        push    hl
        ld      bc,$0020
        or      a
        sbc     hl,bc           ; cell one row above
        call    $004a           ; RDVRM
        pop     hl
        pop     bc
        call    $004d           ; WRTVRM
        dec     hl
        djnz    fall_scroll_col_loop
        ld      bc,$0008
        or      a
        sbc     hl,bc           ; up one row, back to column 27
        pop     bc
        djnz    fall_scroll_row_loop
        ld      hl,$1824        ; row 1, column 4
        ld      bc,$0018        ; 24 columns
        ld      a,$20           ; space
        call    $0056           ; FILVRM
        ei
        ret
