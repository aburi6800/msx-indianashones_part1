; Thin wrappers over MSX BIOS entries, plus the frame counter hook.
; Ordinary labels with a prefix, per house style (no @local labels).
;
; Every BIOS call is wrapped in DI/EI: the interrupt handler reads
; the VDP status port (resetting the VRAM address latch) and scans
; the keyboard matrix, so an interrupt in the middle of a BIOS
; VRAM transfer or GTSTCK/GTTRIG can corrupt the address or the
; key row being read.  (Seen on real hardware/emulators other
; than C-BIOS: garbled door animation, phantom jump input.)
;
; BIOS entries used:
;   WRTVDP 0047h  B=value, C=register
;   RDVRM  004Ah  HL=VRAM address -> A=value
;   WRTVRM 004Dh  HL=VRAM address, A=value
;   FILVRM 0056h  HL=VRAM address, BC=length, A=value
;   LDIRVM 005Ch  HL=RAM source, DE=VRAM dest, BC=length
;   CHGMOD 005Fh  A=screen mode
;   CHGCLR 0062h  colours from FORCLR/BAKCLR/BDRCLR system variables
;   GTSTCK 00D5h  A=id (0=cursor keys, 1=joystick 1) -> A=direction 0-8
;   GTTRIG 00D8h  A=id (0=space, 1=joystick 1 button) -> A=0 or FFh

SECTION code_user

PUBLIC _bios_ldirvm
PUBLIC _bios_filvrm
PUBLIC _bios_wrtvrm
PUBLIC _bios_rdvrm
PUBLIC _bios_chgmod
PUBLIC _bios_chgclr
PUBLIC _bios_wrtvdp
PUBLIC _bios_gtstck
PUBLIC _bios_gttrig
PUBLIC _frame_hook_install
PUBLIC _frame_counter

; void bios_ldirvm(const struct LdirvmArgs *args) __z88dk_fastcall
; args: +0 src (word), +2 vram (word), +4 len (word)
_bios_ldirvm:
        ld      e,(hl)
        inc     hl
        ld      d,(hl)          ; DE = src (temporarily)
        inc     hl
        ld      c,(hl)
        inc     hl
        ld      b,(hl)          ; BC = vram (temporarily)
        inc     hl
        ld      a,(hl)
        inc     hl
        ld      h,(hl)
        ld      l,a             ; HL = len (temporarily)
        ; rotate: HL=src, DE=vram, BC=len
        push    de              ; src
        push    bc              ; vram
        ld      b,h
        ld      c,l             ; BC = len
        pop     de              ; DE = vram
        pop     hl              ; HL = src
        di
        call    $005c           ; LDIRVM
        ei
        ret

; void bios_filvrm(const struct FilvrmArgs *args) __z88dk_fastcall
; args: +0 vram (word), +2 len (word), +4 value (byte)
_bios_filvrm:
        ld      e,(hl)
        inc     hl
        ld      d,(hl)          ; DE = vram (temporarily)
        inc     hl
        ld      c,(hl)
        inc     hl
        ld      b,(hl)          ; BC = len
        inc     hl
        ld      a,(hl)          ; A = value
        ex      de,hl           ; HL = vram
        di
        call    $0056           ; FILVRM
        ei
        ret

; void bios_wrtvrm(const struct WrtvrmArgs *args) __z88dk_fastcall
; args: +0 vram (word), +2 value (byte)
_bios_wrtvrm:
        ld      e,(hl)
        inc     hl
        ld      d,(hl)
        inc     hl
        ld      a,(hl)
        ex      de,hl           ; HL = vram, A = value
        di
        call    $004d           ; WRTVRM
        ei
        ret

; unsigned char bios_rdvrm(unsigned int vram) __z88dk_fastcall
_bios_rdvrm:
        di
        call    $004a           ; RDVRM: HL=address -> A=value
        ei
        ld      l,a
        ld      h,0
        ret

; void bios_chgmod(unsigned char mode) __z88dk_fastcall
_bios_chgmod:
        ld      a,l
        jp      $005f           ; CHGMOD

; void bios_chgclr(void)
_bios_chgclr:
        jp      $0062           ; CHGCLR

; void bios_wrtvdp(unsigned int reg_value) __z88dk_fastcall
; HL = register<<8 | value
_bios_wrtvdp:
        ld      c,h             ; C = register
        ld      b,l             ; B = value
        di
        call    $0047           ; WRTVDP
        ei
        ret

; unsigned char bios_gtstck(unsigned char id) __z88dk_fastcall
_bios_gtstck:
        ld      a,l
        di
        call    $00d5           ; GTSTCK
        ei
        ld      l,a
        ld      h,0
        ret

; signed char bios_gttrig(unsigned char id) __z88dk_fastcall
_bios_gttrig:
        ld      a,l
        di
        call    $00d8           ; GTTRIG: A = 0 or FFh
        ei
        ld      l,a
        ld      h,0
        ret

; --- frame counter -------------------------------------------------
; Installed into H.TIMI (FD9Fh) before sounddrv_init(), so the sound
; driver backs up and chains to this hook.  Replaces BASIC TIME.
; (Reading JIFFY at FC9Eh did not behave as expected under C-BIOS
; in the music demo, so count frames ourselves.)

SECTION bss_user
_frame_counter:
        defs    1
frame_hook_backup:
        defs    5

SECTION code_user

; void frame_hook_install(void)
_frame_hook_install:
        di
        ld      hl,$fd9f        ; H.TIMI
        ld      de,frame_hook_backup
        ld      bc,5
        ldir                    ; save previous hook
        ld      a,$c3           ; JP
        ld      ($fd9f),a
        ld      hl,frame_hook
        ld      ($fd9f+1),hl
        xor     a
        ld      (_frame_counter),a
        ei
        ret

frame_hook:
        push    af
        ld      a,(_frame_counter)
        inc     a
        ld      (_frame_counter),a
        pop     af
        jp      frame_hook_backup
