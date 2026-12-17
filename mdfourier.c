#include "mdfourier.h"
#include "help.h"

// MDFourier
// The playback rate is the system clock / (64 * (SCLK + 1)), SCLK 8.

#define MDF_SCLK 8
// Rates games use, measured from recordings
#define MDF_SCLK_GAMES  19          // 20,774 Hz, most games
#define MDF_SCLK_LLAMA  27          // 14,839 Hz, Tempest 2000 and Defender 2000
#define MDF_SCLK_DOOM   39          // 10,387 Hz, Doom

#define SCLK_REG (*(volatile uint32_t *)0xF1A150)

#define OUT_BOTH    0
#define OUT_LEFT    1
#define OUT_RIGHT   2
#define OUT_SILENCE 3

// DSP player from the mdf_dsp.s file
void mdf_dsp_start(int sclk);
void mdf_dsp_stop();
void mdf_dsp_sine(const short *table);
void mdf_dsp_gain(int left, int right);
void mdf_dsp_tone(unsigned int step);

// Tables from mdf_sine.c, made by tools/mdf_sine_table.py
extern const short mdfSine[1024];
extern const unsigned int mdfSweep[64];
extern const unsigned int mdfSweepGames[32];
extern const unsigned int mdfSweepLlama[32];
extern const unsigned int mdfSweepDoom[32];

// Gain 32768 is full scale
#define MDF_FULL    32768
// Sweeps at -3 dB, as in the DOS version
#define MDF_SWEEP   23198
// Step for rate / 8, the DAC clock tone
#define MDF_CLOCK   0x20000000

// Gain and outputs in use, uninitialized: initialized globals live in cartridge space
int mdfGain;
int mdfOutput;

void mdfSetGain(){

    switch(mdfOutput){
        case OUT_BOTH:
            mdf_dsp_gain(mdfGain, mdfGain);
        break;
        case OUT_LEFT:
            mdf_dsp_gain(mdfGain, 0);
        break;
        case OUT_RIGHT:
            mdf_dsp_gain(0, mdfGain);
        break;
        default:
            mdf_dsp_gain(0, 0);
        break;
    }

};

void mdfSetOutput(int output){

    mdfOutput = output;
    mdfSetGain();

};

void mdfSetLevel(int gain){

    mdfGain = gain;
    mdfSetGain();

};

// Set when a button is pressed during the sequence
int mdfCancel;

void WaitVSyncMDFCheck(){

    vsync();
    read_joypad_state(settings->j_state);
    settings->joy1 = settings->j_state->j1;
    updateSDBlink(menuSDBlink);

    if((settings->joy1 & 0xFFFFFF) == 0)
        settings->controllerLock = 0;
    else
        if(settings->controllerLock == 0){
            settings->controllerLock = 1;
            mdfCancel = 1;
        }

};

// Output changes right after each vsync, so blocks are frame-locked.
// Returns from the current step once the sequence is cancelled.
#define WaitVSyncMDF() if(!mdfCancel) WaitVSyncMDFCheck(); else return;

void ExecutePulseTrain(){

    int frame = 0;

    for(frame = 0; frame < 10; frame++){
        mdfSetOutput(OUT_BOTH);
        WaitVSyncMDF();
        mdfSetOutput(OUT_SILENCE);
        WaitVSyncMDF();
    }

};

void ExecuteSilence(){

    int frame = 0;

    mdfSetOutput(OUT_SILENCE);
    for(frame = 0; frame < 20; frame++)
        WaitVSyncMDF();

};

// DAC clock tone, rate / 8
void ExecuteClock(){

    int frame = 0;

    mdfSetOutput(OUT_BOTH);
    for(frame = 0; frame < 60; frame++)
        WaitVSyncMDF();

    mdfSetOutput(OUT_SILENCE);

};

// 0 to -60 dB in 12 dB steps, at rate / 8
void ExecuteLevel(){

    int step = 0, frame = 0;
    const int level[6] = { MDF_FULL, 8230, 2067, 519, 130, 33 };

    mdfSetOutput(OUT_BOTH);
    for(step = 0; step < 6; step++){
        mdfSetLevel(level[step]);
        for(frame = 0; frame < 20; frame++)
            WaitVSyncMDF();
    }

    mdfSetOutput(OUT_SILENCE);
    mdfSetLevel(MDF_FULL);

};

// Left, right and both, at rate / 8
void ExecuteSeparation(){

    int step = 0, frame = 0;
    const int output[3] = { OUT_LEFT, OUT_RIGHT, OUT_BOTH };

    for(step = 0; step < 3; step++){
        mdfSetOutput(output[step]);
        for(frame = 0; frame < 20; frame++)
            WaitVSyncMDF();
    }

    mdfSetOutput(OUT_SILENCE);

};

// Log spaced tones, 8 frames each and 2 of silence
void ExecuteSweep(const unsigned int *tone, int count){

    int note = 0, frame = 0;

    mdfSetLevel(MDF_SWEEP);
    for(note = 0; note < count; note++){
        mdf_dsp_tone(tone[note]);
        mdfSetOutput(OUT_BOTH);
        for(frame = 0; frame < 8; frame++)
            WaitVSyncMDF();

        mdfSetOutput(OUT_SILENCE);
        for(frame = 0; frame < 2; frame++)
            WaitVSyncMDF();
    }

    mdfSetLevel(MDF_FULL);
    mdf_dsp_tone(MDF_CLOCK);

};

// Sweep at another rate, the DAC keeps running while SCLK changes
void ExecuteRate(int sclk, const unsigned int *tone, int count){

    SCLK_REG = sclk;
    ExecuteSweep(tone, count);
    SCLK_REG = MDF_SCLK;

};

// Matches mdfblocksJaguar.mfn
void MDFSequence(){

    WaitVSyncMDF();

    ExecutePulseTrain();
    ExecuteSilence();

    ExecuteClock();
    ExecuteSweep(mdfSweep, 64);
    ExecuteLevel();
    ExecuteSeparation();

    ExecuteRate(MDF_SCLK_GAMES, mdfSweepGames, 32);
    ExecuteRate(MDF_SCLK_LLAMA, mdfSweepLlama, 32);
    ExecuteRate(MDF_SCLK_DOOM, mdfSweepDoom, 32);

    ExecuteSilence();
    ExecutePulseTrain();

};

void ExecuteMDF(){

    mdfCancel = 0;
    MDFSequence();
    mdfSetOutput(OUT_SILENCE);
    SCLK_REG = MDF_SCLK;
    mdfSetLevel(MDF_FULL);
    mdf_dsp_tone(MDF_CLOCK);

};

void DrawMDFourier(){

    hide_display_layer(settings->d, 2);
    vsync();
    resetAllLines();

    settings->lineXOffset = 38;
    settings->lineYOffset = 60 + settings->PALOffset;

    updateLine(settings, mainFont, lineTextBox[1], "MDFourier", settings->lineXOffset, setLineYPos(0), GREEN);
    updateLine(settings, mainFont, lineTextBox[2], "Auto sequence", settings->lineXOffset, setLineYPos(2), GREEN);
    updateLine(settings, mainFont, lineTextBox[3], "Start recording and press A", settings->lineXOffset, setLineYPos(3), WHITE);
    updateLine(settings, mainFont, lineTextBox[4], "Option: exit", settings->lineXOffset, setLineYPos(10), GREEN);

    show_display_layer(settings->d, 2);

};

void MDFourier(){

    int done = 0;

    DrawMDFourier();
    mdf_dsp_start(MDF_SCLK);
    mdf_dsp_sine(mdfSine);
    mdfGain = MDF_FULL;
    mdfSetOutput(OUT_SILENCE);
    mdf_dsp_tone(MDF_CLOCK);

    while(!done){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        updateSDBlink(menuSDBlink);

        if((settings->joy1 & 0xFFFFFF) == 0)
            settings->controllerLock = 0;

        if((settings->joy1 & JOYPAD_A) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            updateLine(settings, mainFont, lineTextBox[3], "Please wait while recording", settings->lineXOffset, setLineYPos(3), WHITE);

            ExecuteMDF();

            if(!mdfCancel){
                updateLine(settings, mainFont, lineTextBox[3], "You can now stop recording.", settings->lineXOffset, setLineYPos(3), WHITE);
                updateLine(settings, mainFont, lineTextBox[5], "Press any button to continue", settings->lineXOffset, setLineYPos(5), WHITE);

                do{
                    read_joypad_state(settings->j_state);
                    settings->joy1 = settings->j_state->j1;
                    vsync();
                    if((settings->joy1 & 0xFFFFFF) == 0)
                        settings->controllerLock = 0;
                } while(!((settings->joy1 & 0xFFFFFF) && settings->controllerLock == 0));
                settings->controllerLock = 1;
            }

            DrawMDFourier();
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            DrawHelp(HELP_MDFOURIER);
        }

        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            done = 1;
        }
    }

    mdf_dsp_stop();
    freq = init_sound_driver(16000);

};
