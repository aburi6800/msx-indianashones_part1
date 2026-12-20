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
EXTERN SOUNDDRV_ACTIVE_MASK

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

; Per-track playback state comes from SOUNDDRV_ACTIVE_MASK (driver v2.0.0+):
; bit0-2 = BGM tracks 0-2 playing, bit3-5 = SFX tracks 0-2 playing.
; (The old shim peeked at the track work areas; the v2 work layout changed.)

; unsigned char sounddrv_bgm_playing(void)
_sounddrv_bgm_playing:
        ld      a,(SOUNDDRV_ACTIVE_MASK)
        and     %00000111
        jr      sounddrv_shim_to_bool

; unsigned char sounddrv_sfx_playing(void)
_sounddrv_sfx_playing:
        ld      a,(SOUNDDRV_ACTIVE_MASK)
        and     %00111000
sounddrv_shim_to_bool:
        ld      hl,0
        ret     z
        inc     l
        ret
