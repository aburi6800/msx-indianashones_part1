; Direct stick/trigger reading, replacing BIOS GTSTCK/GTTRIG.
;
; Why not the BIOS: in WebMSX, GTSTCK(1) returns 1 (not 0) when no
; joystick is connected, so BASIC's STICK(0)+STICK(1) sum shifts
; every direction by +1 (left becomes up-left = jump, and so on),
; and after a knife throw the phantom "up" makes the player jump
; forever.  C-BIOS returns 0, which hid this in local testing.
;
; Here the cursor keys are read from the keyboard matrix (PPI
; ports AAh/A9h, row 8) and joystick 1 from PSG register 14
; (selected via register 15 bit 6 = 0), all with interrupts off.
; Cursor keys take priority; otherwise the joystick is used.
; Direction encoding matches BASIC STICK: 0 none, 1 up, 2 up-right,
; 3 right, 4 down-right, 5 down, 6 down-left, 7 left, 8 up-left.
; Ordinary labels with a prefix, per house style.

SECTION code_user

PUBLIC _stick_read
PUBLIC _trig_read

; unsigned char stick_read(void)
_stick_read:
        di
        call    input_read_cursor       ; A = row 8 bits, active low
        ld      b,a
        and     $F0                     ; left/up/down/right bits 4-7
        cp      $F0
        jr      nz,stick_read_cursor
        call    input_read_joy          ; A = PSG R14, active low
        ld      b,a
        and     $0F                     ; up/down/left/right bits 0-3
        cp      $0F
        jr      nz,stick_read_joy
        ei
        ld      hl,0
        ret

stick_read_cursor:
        ; B: bit4 left, bit5 up, bit6 down, bit7 right (0 = pressed)
        ld      a,b
        rra
        rra
        rra
        rra                             ; bits 0-3 = left/up/down/right
        jr      stick_read_decode

stick_read_joy:
        ; B: bit0 up, bit1 down, bit2 left, bit3 right (0 = pressed)
        ; rearrange to left/up/down/right in bits 0-3
        ld      a,b
        ld      c,a
        and     $04
        rra
        rra                             ; left -> bit0
        ld      b,a
        ld      a,c
        and     $01
        rla                             ; up -> bit1
        or      b
        ld      b,a
        ld      a,c
        and     $02
        rla                             ; down -> bit2
        or      b
        ld      b,a
        ld      a,c
        and     $08                     ; right -> bit3
        or      b
        ; fall through with A = left/up/down/right, active low

stick_read_decode:
        and     $0F
        ld      hl,stick_read_table
        ld      d,0
        ld      e,a
        add     hl,de
        ld      l,(hl)
        ld      h,0
        ei
        ret

; Index: left + up*2 + down*4 + right*8, bits active low.
; e.g. only up pressed = 15-2 = 13 -> direction 1.
stick_read_table:
        defb    0,0,0,4,0,2,0,3,0,0,6,5,8,1,7,0

; signed char trig_read(void)  ; -1 pressed, 0 not (like STRIG)
_trig_read:
        di
        call    input_read_cursor
        bit     0,a                     ; space
        jr      z,trig_read_pressed
        call    input_read_joy
        bit     4,a                     ; joystick trigger 1
        jr      z,trig_read_pressed
        ei
        ld      hl,0
        ret
trig_read_pressed:
        ei
        ld      hl,$00FF
        ret

; OUT: A = keyboard matrix row 8, active low
;      bit0 space, bit4 left, bit5 up, bit6 down, bit7 right
input_read_cursor:
        in      a,($AA)
        and     $F0
        or      8                       ; select row 8
        out     ($AA),a
        in      a,($A9)
        ret

; OUT: A = PSG register 14 (joystick 1), active low
;      bit0 up, bit1 down, bit2 left, bit3 right, bit4/5 triggers
input_read_joy:
        ld      a,15
        out     ($A0),a
        in      a,($A2)
        and     $BF                     ; bit6 = 0: select joystick 1
        out     ($A1),a
        ld      a,14
        out     ($A0),a
        in      a,($A2)
        ret
