; =======================================================================================
;  MDFourier DSP player for the 240p Test Suite
;  Artemio Urbina
;
;  Sine synthesizer: a 32-bit phase counter steps through a 1024-entry sine table,
;  with rounded linear interpolation between entries, and a gain for each channel.
;  The frequency is step * rate / 2^32. A step of 2^29 is rate / 8, which only
;  uses table entries, so it gives the same samples as the 8-sample table did.
;
;  Replaces rmvlib's sound driver while it runs, call init_sound_driver()
;  again to get it back.
;
;  The DSP code is Jaguar RISC, it is copied to DSP RAM and runs there.
;  The functions called from C are 68000.
; =======================================================================================

; Jerry registers
D_FLAGSreg      equ $F1A100
D_PCreg         equ $F1A110
D_CTRLreg       equ $F1A114
L_I2Sreg        equ $F1A148
R_I2Sreg        equ $F1A14C
SCLKreg         equ $F1A150
SMODEreg        equ $F1A154
DSPRAM          equ $F1B000

; D_FLAGS bits
I2SEna          equ $00000020
RegPage         equ $00004000

; rmvlib writes its left channel to R_I2S ("Zerosquare fix"), checked on hardware
LeftOut         equ R_I2Sreg
RightOut        equ L_I2Sreg

; Sine table, 1024 longs, in the upper half of DSP RAM. Loaded by mdf_dsp_sine.
; The interrupt stack grows down from its start.
DSP_Sine        equ DSPRAM+$1000
SineMask        equ (1024*4)-1              ; Byte offset wrap

        .text

; =======================================================================================
;  DSP code
;  Assembled for DSP RAM, copied there by mdf_dsp_start
; =======================================================================================
        .phrase
DSP_Code:
        .dsp
        .org    DSPRAM

DSP_Begin:
        .rept   8                       ; CPU interrupt, unused (16 bytes)
        nop
        .endr

        movei   #DSP_I2S, r28           ; I2S interrupt, once per sample (16 bytes)
        jump    (r28)
        nop
        nop
        nop
        nop

; =======================================================================================
;  DSP_I2S
;  Next sample: phase += step, table lookup with interpolation, gain per channel
; =======================================================================================
DSP_I2S:
        movei   #D_FLAGSreg, r30
        movei   #DSP_Params, r14
        load    (r30), r29              ; Flags, restored on return
        load    (r14), r15              ; Phase
        load    (r14+1), r16            ; Step
        movei   #DSP_Sine, r17
        movei   #SineMask, r22
        add     r16, r15                ; Phase += step
        move    r15, r18
        store   r15, (r14)
        move    r15, r19
        shrq    #22, r18                ; Table index, 10 bits
        shrq    #7, r19                 ; Fraction, next 15 bits
        shlq    #2, r18                 ; Byte offset of this entry
        shlq    #17, r19
        move    r18, r23
        shrq    #17, r19                ; Fraction, 0 to 32767
        addq    #4, r23                 ; Byte offset of the next entry
        and     r22, r23                ; Wraps at the end of the table
        add     r17, r18
        add     r17, r23
        movei   #16384, r20             ; Rounds the 15-bit shifts
        load    (r18), r21              ; This entry
        load    (r23), r24              ; Next entry
        sub     r21, r24                ; Difference, small: at most 202
        imult   r19, r24                ; Difference * fraction
        add     r20, r24
        sharq   #15, r24
        add     r24, r21                ; Interpolated sample

        ; Gain as sample + sample * (gain - 32768) / 32768, so 32768 is exact unity
        load    (r14+2), r25            ; Left gain - 32768, -32768 to 0
        load    (r14+3), r26            ; Right gain - 32768
        move    r21, r10
        move    r21, r11
        imult   r25, r10
        imult   r26, r11
        add     r20, r10
        add     r20, r11
        sharq   #15, r10
        sharq   #15, r11
        add     r21, r10                ; Left sample
        add     r21, r11                ; Right sample
        movei   #LeftOut, r23
        movei   #RightOut, r24
        store   r10, (r23)
        store   r11, (r24)

        load    (r31), r28              ; Return from interrupt, as in rmvlib
        bset    #10, r29                ; Clear I2S latch
        bclr    #3, r29                 ; Clear IMASK
        addq    #4, r31                 ; Pop return address
        addqt   #2, r28                 ; Next instruction
        jump    t, (r28)
        store   r29, (r30)              ; Restore flags

; =======================================================================================
;  DSP_Init
;  Sets the sample rate and enables the I2S interrupt. Runs in register bank 1
; =======================================================================================
DSP_Init:
        movei   #DSP_Sine, r31
        moveta  r31, r31                ; Interrupt stack, bank 0, below the table
        movei   #SCLKreg, r10
        movei   #SMODEreg, r11
        movei   #DSP_SCLK, r12
        movei   #%001101, r13           ; SMODE, as in rmvlib
        load    (r12), r12
        store   r12, (r10)              ; Set sample rate
        store   r13, (r11)
        movei   #D_FLAGSreg, r28
        movei   #I2SEna|RegPage, r29
        store   r29, (r28)              ; Enable I2S interrupt
        nop
        nop
DSP_Idle:
        jr      DSP_Idle
        nop
        .rept   8                       ; Keeps the data below out of the prefetch
        nop
        .endr
        jr      DSP_Idle                ; In case the loop is ever left
        nop
        .rept   8
        nop
        .endr

; =======================================================================================
;  DSP data, written by the 68000
; =======================================================================================
        .long
DSP_Params:
DSP_Phase:      dc.l    0               ; Phase, 32 bits for a full cycle
DSP_Step:       dc.l    0               ; Added to the phase each sample
DSP_LGain:      dc.l    -32768          ; Left gain - 32768: -32768 mutes, 0 is full scale
DSP_RGain:      dc.l    -32768          ; Right gain - 32768
DSP_SCLK:       dc.l    8               ; Sample rate divider
        .long
DSP_End:

DSP_Size        equ DSP_End-DSP_Begin

        .68000

; =======================================================================================
;  void mdf_dsp_start(int sclk)
;  Stops the DSP, copies the player to DSP RAM and starts it, muted
; =======================================================================================
        .globl  _mdf_dsp_start
_mdf_dsp_start:
        move.l  #0, D_CTRLreg           ; Stop the DSP
        lea     DSP_Code, a0
        lea     DSPRAM, a1
        move.w  #(DSP_Size/4)-1, d1
.copy:
        move.l  (a0)+, (a1)+            ; DSP RAM takes long writes
        dbra    d1, .copy
        move.l  4(sp), DSP_SCLK         ; Sample rate divider
        move.l  #RegPage, D_FLAGSreg
        move.l  #DSP_Init, D_PCreg
        move.l  #1, D_CTRLreg           ; Start the DSP
        rts

; =======================================================================================
;  void mdf_dsp_stop()
;  Stops the DSP, init_sound_driver() restarts rmvlib's driver
; =======================================================================================
        .globl  _mdf_dsp_stop
_mdf_dsp_stop:
        move.l  #0, D_CTRLreg
        rts

; =======================================================================================
;  void mdf_dsp_sine(const short *table)
;  Loads the 1024 sine entries, sign extended to longs
; =======================================================================================
        .globl  _mdf_dsp_sine
_mdf_dsp_sine:
        move.l  4(sp), a0
        lea     DSP_Sine, a1
        move.w  #1023, d1
.load:
        move.w  (a0)+, d0
        ext.l   d0
        move.l  d0, (a1)+
        dbra    d1, .load
        rts

; =======================================================================================
;  void mdf_dsp_gain(int left, int right)
;  0 mutes a channel, 32768 is full scale. Stored as gain - 32768 for the DSP
; =======================================================================================
        .globl  _mdf_dsp_gain
_mdf_dsp_gain:
        move.l  4(sp), d0
        sub.l   #32768, d0
        move.l  d0, DSP_LGain
        move.l  8(sp), d0
        sub.l   #32768, d0
        move.l  d0, DSP_RGain
        rts

; =======================================================================================
;  void mdf_dsp_tone(unsigned int step)
;  Sets the frequency and restarts the phase, so each tone starts the same way.
;  The step goes first, so the next sample is already the new tone
; =======================================================================================
        .globl  _mdf_dsp_tone
_mdf_dsp_tone:
        move.l  4(sp), DSP_Step
        move.l  #0, DSP_Phase
        rts
