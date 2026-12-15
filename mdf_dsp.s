; =======================================================================================
;  MDFourier DSP player for the 240p Test Suite
;  Artemio Urbina
;
;  Step 1: one steady tone at rate / 8, from an 8 sample table.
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
DSPRAMEnd       equ $F1D000

; D_FLAGS bits
I2SEna          equ $00000020
RegPage         equ $00004000

; rmvlib writes its left channel to R_I2S ("Zerosquare fix")
; Step 1 checks this on hardware
LeftOut         equ R_I2Sreg
RightOut        equ L_I2Sreg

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
;  Writes the next table sample to the DAC, masked per channel
; =======================================================================================
DSP_I2S:
        movei   #D_FLAGSreg, r30
        movei   #DSP_Params, r14
        load    (r30), r29              ; Flags, restored on return
        load    (r14), r15              ; Table index, 0 to 7
        moveq   #7, r20
        move    r15, r16
        addq    #1, r15
        shlq    #2, r16                 ; Byte offset in table
        and     r20, r15                ; Next index
        movei   #DSP_Table, r17
        store   r15, (r14)
        add     r16, r17
        load    (r17), r18              ; Sample
        load    (r14+1), r21            ; Left mask
        load    (r14+2), r22            ; Right mask
        and     r18, r21
        and     r18, r22
        movei   #LeftOut, r23
        movei   #RightOut, r24
        store   r21, (r23)
        store   r22, (r24)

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
        movei   #DSPRAMEnd, r31
        moveta  r31, r31                ; Interrupt stack, bank 0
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

; =======================================================================================
;  DSP data, written by the 68000
; =======================================================================================
        .long
DSP_Params:
DSP_Index:      dc.l    0               ; Table index
DSP_LMask:      dc.l    0               ; Left mask, 0 mutes, -1 plays
DSP_RMask:      dc.l    0               ; Right mask
DSP_SCLK:       dc.l    8               ; Sample rate divider
DSP_Table:
        .rept   8                       ; Tone samples
        dc.l    0
        .endr
        .long
DSP_End:

DSP_Size        equ DSP_End-DSP_Begin

        .68000

; =======================================================================================
;  void mdf_dsp_start(int sclk)
;  Stops the DSP, copies the player to DSP RAM and starts it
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
;  void mdf_dsp_masks(int left, int right)
;  0 mutes a channel, -1 plays it
; =======================================================================================
        .globl  _mdf_dsp_masks
_mdf_dsp_masks:
        move.l  4(sp), DSP_LMask
        move.l  8(sp), DSP_RMask
        rts

; =======================================================================================
;  void mdf_dsp_table(short *samples)
;  Loads the 8 samples of the tone, sign extended to longs
; =======================================================================================
        .globl  _mdf_dsp_table
_mdf_dsp_table:
        move.l  4(sp), a0
        lea     DSP_Table, a1
        moveq   #7, d1
.load:
        move.w  (a0)+, d0
        ext.l   d0
        move.l  d0, (a1)+
        dbra    d1, .load
        rts
