; C wrappers for aburi6800's msx-PSGSoundDriver.
; The driver exports symbols without a leading underscore, while sccz80
; expects _name, so these small shims bridge the two.
; Ordinary labels with a prefix, per house style (no @local labels).

SECTION code_user

EXTERN SOUNDDRV_INIT
EXTERN SOUNDDRV_BGMPLAY
EXTERN SOUNDDRV_SFXPLAY
EXTERN SOUNDDRV_STOP
EXTERN SOUNDDRV_STATE

PUBLIC _sounddrv_init
PUBLIC _sounddrv_bgm_play
PUBLIC _sounddrv_sfx_play
PUBLIC _sounddrv_stop
PUBLIC _sounddrv_state

; void sounddrv_init(void)
_sounddrv_init:
        jp      SOUNDDRV_INIT

; void sounddrv_bgm_play(const void *data) __z88dk_fastcall  ; HL = data
_sounddrv_bgm_play:
        jp      SOUNDDRV_BGMPLAY

; void sounddrv_sfx_play(const void *data) __z88dk_fastcall  ; HL = data
_sounddrv_sfx_play:
        jp      SOUNDDRV_SFXPLAY

; void sounddrv_stop(void)
_sounddrv_stop:
        jp      SOUNDDRV_STOP

; unsigned char sounddrv_state(void)  ; bit0: playing, bit1: paused
_sounddrv_state:
        ld      a,(SOUNDDRV_STATE)
        ld      l,a
        ld      h,0
        ret

PUBLIC _sounddrv_bgm_playing
PUBLIC _sounddrv_sfx_playing

; The driver's SOUNDDRV_STATE play bit is not cleared when a song ends
; (only SOUNDDRV_STOP clears it), so end-of-song is detected from the
; track work areas: a finished track has its head address zeroed.
; Work area layout after SOUNDDRV_STATE (documented order):
;   +0 STATE, +1 mixing tone, +2 mixing noise, +3 BGMWK (3 x 16 bytes),
;   +51 dummy work (16 bytes), +67 SFXWK (3 x 16 bytes).
; Within each track work, +3/+4 is the track head address.

; unsigned char sounddrv_bgm_playing(void)
_sounddrv_bgm_playing:
        ld      hl,SOUNDDRV_STATE+3+3
        call    sounddrv_shim_check_tracks
        ret

; unsigned char sounddrv_sfx_playing(void)
_sounddrv_sfx_playing:
        ld      hl,SOUNDDRV_STATE+67+3
        call    sounddrv_shim_check_tracks
        ret

; IN: HL = first track head-address low byte.  OUT: L = 1 if any track
; still has a head address, else 0.  H = 0.
sounddrv_shim_check_tracks:
        ld      b,3
sounddrv_shim_check_loop:
        ld      a,(hl)
        inc     hl
        or      (hl)
        jr      nz,sounddrv_shim_playing
        ld      de,15
        add     hl,de
        djnz    sounddrv_shim_check_loop
        ld      hl,0
        ret
sounddrv_shim_playing:
        ld      hl,1
        ret
