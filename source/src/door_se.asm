; Door move sound, ported from shones1.bas lines 6200-6230.
;
; Original BASIC:
;   WT=1:FOR Q=2 TO 0 STEP -1:FOR R=100 TO 0 STEP -20
;   SOUND 4,Q*60+R+30:SOUND 5,14:SOUND 10,7+(Q*3)+(R\20)
;   GOSUB 8300 (wait 1 frame):NEXT R,Q:SOUND 10,0
;
; Channel C tone period is 3584+30..250 (about 30Hz), below the
; PSGSoundDriver note range, so this writes PSG registers directly.
; The driver is stopped first: while it runs, its interrupt handler
; rewrites the mixer register every frame and would mute channel C.
; No BGM plays during gameplay, and the next BGM/SFX play call
; restarts the driver, so stopping it here is safe.
; Volume values above 15 are written as-is, exactly like the BASIC
; original (bit 4 set = envelope mode on the PSG).

SECTION code_user

EXTERN SOUNDDRV_STOP

PUBLIC _door_se_play

; void door_se_play(void)
_door_se_play:
        call    SOUNDDRV_STOP
        ; mixer: channel C tone on, everything else off,
        ; joystick port direction bits bit7=1, bit6=0 preserved
        ld      c,0xBB
        ld      a,7
        call    door_se_psg_write
        ld      d,2             ; D = Q
door_se_q_loop:
        ld      e,100           ; E = R
door_se_r_loop:
        ; register 4 = Q*60 + R + 30
        ld      a,d
        add     a,a             ; Q*2
        ld      b,a
        add     a,a             ; Q*4
        add     a,b             ; Q*6
        ld      b,a
        add     a,a
        add     a,a
        add     a,a             ; Q*48
        add     a,b
        add     a,b             ; Q*60
        add     a,e
        add     a,30
        ld      c,a
        ld      a,4
        call    door_se_psg_write
        ; register 5 = 14
        ld      c,14
        ld      a,5
        call    door_se_psg_write
        ; register 10 = 7 + Q*3 + R/20
        ld      a,e
        ld      b,0
door_se_div_loop:
        sub     20
        jr      c,door_se_div_done
        inc     b
        jr      door_se_div_loop
door_se_div_done:
        ld      a,d
        add     a,a
        add     a,d             ; Q*3
        add     a,b
        add     a,7
        ld      c,a
        ld      a,10
        call    door_se_psg_write
        ; wait about 1 frame (busy loop, calibrated in openMSX)
        ld      bc,2200
door_se_wait_loop:
        dec     bc
        ld      a,b
        or      c
        jr      nz,door_se_wait_loop
        ; next R
        ld      a,e
        sub     20
        ld      e,a
        jr      nc,door_se_r_loop
        ; next Q
        dec     d
        ld      a,d
        cp      255
        jr      nz,door_se_q_loop
        ; register 10 = 0
        ld      c,0
        ld      a,10
        call    door_se_psg_write
        ret

; IN: A = PSG register, C = value
door_se_psg_write:
        out     (0xA0),a
        ld      a,c
        out     (0xA1),a
        ret
