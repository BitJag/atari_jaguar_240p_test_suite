#include "mdfourier.h"

// MDFourier
// The playback rate is the system clock / (64 * (SCLK + 1)), SCLK 8.

#define MDF_SCLK 8

#define OUT_BOTH    0
#define OUT_LEFT    1
#define OUT_RIGHT   2
#define OUT_SILENCE 3

// DSP player from the mdf_dsp.s file
void mdf_dsp_start(int sclk);
void mdf_dsp_stop();
void mdf_dsp_masks(int left, int right);
void mdf_dsp_table(short *samples);

// 8-sample sine starting at 45 degrees, so each cycle ends on zero.
void mdfLoadTone(int amplitude){

    short samples[8];
    int s = (amplitude * 46341 + 32768) >> 16;   // amplitude * sin(45)

    samples[0] = s;
    samples[1] = amplitude;
    samples[2] = s;
    samples[3] = 0;
    samples[4] = -s;
    samples[5] = -amplitude;
    samples[6] = -s;
    samples[7] = 0;

    mdf_dsp_table(samples);

};

void mdfSetOutput(int output){

    switch(output){
        case OUT_BOTH:
            mdf_dsp_masks(-1, -1);
        break;
        case OUT_LEFT:
            mdf_dsp_masks(-1,  0);
        break;
        case OUT_RIGHT:
            mdf_dsp_masks( 0, -1);
        break;
        default: 
            mdf_dsp_masks( 0,  0);
        break;
    }

};

// Set when a button is pressed during the sequence
int mdfCancel;

void WaitVSyncMDFCheck(){

    vsync();
    read_joypad_state(settings->j_state);
    settings->joy1 = settings->j_state->j1;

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

// Matches mdfblocksJAG.mfn
void MDFSequence(){

    WaitVSyncMDF();

    ExecutePulseTrain();
    ExecuteSilence();

    ExecuteClock();

    ExecuteSilence();
    ExecutePulseTrain();

};

void ExecuteMDF(){

    mdfCancel = 0;
    MDFSequence();
    mdfSetOutput(OUT_SILENCE);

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
    mdfLoadTone(32767);
    mdfSetOutput(OUT_SILENCE);

    while(!done){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();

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

        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            done = 1;
        }
    }

    mdf_dsp_stop();
    freq = init_sound_driver(16000);

};
