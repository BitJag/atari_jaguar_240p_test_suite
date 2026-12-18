#include "sysinfo.h"
#include "help.h"

// Identifies the boot ROM and Jerry's waveform ROM by CRC32

#define BOOTROM_ADDR  0xE00000
#define BOOTROM_SIZE  0x20000
#define WAVEROM_ADDR  0xF1D000
#define WAVEROM_SIZE  0x1000

/*
CRC 32 based on work by Christopher Baker <https://christopherbaker.net>
*/

const uint32_t crc32_table[] = {
    0x00000000, 0x1db71064, 0x3b6e20c8, 0x26d930ac,
    0x76dc4190, 0x6b6b51f4, 0x4db26158, 0x5005713c,
    0xedb88320, 0xf00f9344, 0xd6d6a3e8, 0xcb61b38c,
    0x9b64c2b0, 0x86d3d2d4, 0xa00ae278, 0xbdbdf21c
};

uint32_t CRC32_update(uint32_t crc, uint8_t data){

    uint8_t tbl_idx;

    tbl_idx = crc ^ data;
    crc = crc32_table[tbl_idx & 0x0f] ^ (crc >> 4);
    tbl_idx = crc ^ (data >> 4);
    crc = crc32_table[tbl_idx & 0x0f] ^ (crc >> 4);
    return crc;

};

// Read as 16-bit words.
uint32_t CalculateCRC(uint32_t address, uint32_t size){

    volatile uint16_t *data = (volatile uint16_t *)address;
    uint32_t crc = ~0L;
    uint32_t i;

    for(i = 0; i < size / 2; i++){
        uint16_t word = data[i];
        crc = CRC32_update(crc, word >> 8);
        crc = CRC32_update(crc, word & 0xFF);
    }
    return ~crc;

};

typedef struct {
    uint32_t crc;
    char *name;
} ROMID;

// Boot ROM CRCs
//
// The boot ROM is 8 bits wide, but the boot code sets MEMCON1 to the
// cartridge's 32 bits before starting it, so each long read returns one
// ROM byte (byte 4n+2) in the low byte and 0xFF in the rest. 
//
// These CRCs are computed from the dumps and computing 1 byte in 4.
//
// A full CRC means the emulator ignores the ROM width.
// Full CRCs: MAME and No-Intro (K series, Stubulators), RetroBIOS (Model M).
//
// BigPEmu without a boot ROM image reads all zeros.
//
// Stubulator '93 and '94 are Atari's developer boot ROMs. Their hardware
// entries assume they leave MEMCON1 as the retail ROM does. Not tested on
// a dev console, so their full reads are not marked as emulators.
const ROMID bootROMs[] = {
    // Hardware
    { 0xC2452EED, "K series" }, 
    { 0x2CB14A05, "Model M" },  
    { 0xE3B441EC, "Stubulator '93" },
    { 0x367697B2, "Stubulator '94" },
    // Emulators
    { 0xFB731AAA, "K series: full read (emu)" },
    { 0xAE25BDF5, "Model M: full read (emu)" },
    { 0xE60277BB, "Stubulator '93: full read" },
    { 0x8D15DBC6, "Stubulator '94: full read" },
    { 0x7EE8CDCD, "None: all zeros (emu)" },
    { 0x154803CC, "None: all 0xFF" },
    { 0, NULL }
};

// From MAME (jagwave.rom). Jerry's ROM reads in full on hardware.
const ROMID waveROMs[] = {
    { 0x7A25EE5B, "Known good" },
    { 0, NULL }
};

char *findROM(const ROMID *list, uint32_t crc){

    int i = 0;

    while(list[i].name != NULL){
        if(list[i].crc == crc)
            return list[i].name;
        
        i++;
    }
    return NULL;

};

// Writes value as hex with the given number of digits.
void hexString(char *buffer, uint32_t value, int digits){

    int i;

    for(i = digits - 1; i >= 0; i--){
        int digit = value & 0xF;

        if(digit < 10)
            buffer[i] = '0' + digit;
        else
            buffer[i] = 'A' + digit - 10;
        value >>= 4;
    }
    buffer[digits] = '\0';

};

void ROMInfo(){

    int done = 0;
    uint32_t bootCRC, waveCRC;
    char *bootName, *waveName;
    char bootLine[24] = "CRC32: ";
    char waveLine[24] = "CRC32: ";

    settings->lineXOffset = 38;
    settings->lineYOffset = 60 + settings->PALOffset;

    hide_display_layer(settings->d, 2);
    vsync();
    resetAllLines();

    updateLine(settings, mainFont, lineTextBox[1], "System ROMs", settings->lineXOffset, setLineYPos(0), GREEN);
    updateLine(settings, mainFont, lineTextBox[2], "Calculating...", settings->lineXOffset, setLineYPos(2), WHITE);
    show_display_layer(settings->d, 2);
    vsync();

    bootCRC = CalculateCRC(BOOTROM_ADDR, BOOTROM_SIZE);
    waveCRC = CalculateCRC(WAVEROM_ADDR, WAVEROM_SIZE);
    hexString(bootLine + 7, bootCRC, 8);    
    hexString(waveLine + 7, waveCRC, 8);
    bootName = findROM(bootROMs, bootCRC);
    waveName = findROM(waveROMs, waveCRC);

    updateLine(settings, mainFont, lineTextBox[2], "Boot ROM 0xE00000 128KB", settings->lineXOffset, setLineYPos(2), WHITE);
    updateLine(settings, mainFont, lineTextBox[3], bootLine, settings->lineXOffset, setLineYPos(3), WHITE);
    updateLine(settings, mainFont, lineTextBox[4], bootName ? bootName : "Unknown", settings->lineXOffset, setLineYPos(4), bootName ? GREEN : WHITE);
    updateLine(settings, mainFont, lineTextBox[5], "Wave ROM 0xF1D000 4KB", settings->lineXOffset, setLineYPos(6), WHITE);
    updateLine(settings, mainFont, lineTextBox[6], waveLine, settings->lineXOffset, setLineYPos(7), WHITE);
    updateLine(settings, mainFont, lineTextBox[7], waveName ? waveName : "Unknown", settings->lineXOffset, setLineYPos(8), waveName ? GREEN : WHITE);
    updateLine(settings, mainFont, lineTextBox[8], "Option: exit", settings->lineXOffset, setLineYPos(10), GREEN);

    while(!done){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        updateSDBlink(menuSDBlink);
        
        if((settings->joy1 & 0xFFFFFF) == 0)
            settings->controllerLock = 0;

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            DrawHelp(HELP_ROMS);
        }

        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            done = 1;
        }
    }

};

// DSP RAM test checks the Jerry's 8KB filling them with each value and read back
#define DSPRAM_ADDR 0xF1B000
#define DSPRAM_SIZE 0x2000
#define DSP_CTRL    0xF1A114

static const uint32_t dspRAMValues[4] = {0xFFFFFFFF, 0x55555555, 0xAAAAAAAA, 0x00000000};

uint32_t checkDSPRAM(uint32_t value, uint32_t *got){

    int i;
    volatile uint32_t *ram = (volatile uint32_t*)DSPRAM_ADDR;

    for(i = 0; i != DSPRAM_SIZE / 4; i++)
        ram[i] = value;

    for(i = 0; i != DSPRAM_SIZE / 4; i++){
        if(ram[i] != value){
            *got = ram[i];
            return DSPRAM_ADDR + i * 4;
        }
    }

    return 0;

};

// stop and restart sound driver
void runDSPRAMCheck(){

    int k;
    uint32_t fail, got = 0;
    char line[40] = "Writing 0x";
    char detail[40] = "At 0x";

    *(volatile uint32_t*)DSP_CTRL = 0;

    for(k = 0; k != 4; k++){
        hexString(line + 10, dspRAMValues[k], 8);
        fail = checkDSPRAM(dspRAMValues[k], &got);
        if(!fail){
            line[18] = ':'; line[19] = ' '; line[20] = 'O'; line[21] = 'K'; line[22] = '\0';
            updateLine(settings, mainFont, lineTextBox[2 + k * 2], line, settings->lineXOffset, setLineYPos(2 + k * 2), WHITE);
            updateLine(settings, mainFont, lineTextBox[3 + k * 2], " ", settings->lineXOffset, setLineYPos(3 + k * 2), WHITE);
        }
        else{
            updateLine(settings, mainFont, lineTextBox[2 + k * 2], line, settings->lineXOffset, setLineYPos(2 + k * 2), RED);
            hexString(detail + 5, fail, 6);
            detail[11] = ' '; detail[12] = 'g'; detail[13] = 'o'; detail[14] = 't';
            detail[15] = ' '; detail[16] = '0'; detail[17] = 'x';
            hexString(detail + 18, got, 8);
            updateLine(settings, mainFont, lineTextBox[3 + k * 2], detail, settings->lineXOffset, setLineYPos(3 + k * 2), RED);
        }
    }

    freq = init_sound_driver(16000);

};

void DSPRAMCheck(){

    int done = 0;

    settings->lineXOffset = 38;
    settings->lineYOffset = 60 + settings->PALOffset;

    hide_display_layer(settings->d, 2);
    vsync();
    resetAllLines();

    updateLine(settings, mainFont, lineTextBox[1], "DSP RAM 0xF1B000 8KB", settings->lineXOffset, setLineYPos(0), GREEN);
    updateLine(settings, mainFont, lineTextBox[10], "A: test again  Option: exit", settings->lineXOffset, setLineYPos(11), GREEN);
    show_display_layer(settings->d, 2);

    runDSPRAMCheck();

    while(!done){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        updateSDBlink(menuSDBlink);

        if((settings->joy1 & 0xFFFFFF) == 0)
            settings->controllerLock = 0;

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            DrawHelp(HELP_DSPRAM);
        }

        if((settings->joy1 & JOYPAD_A) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            runDSPRAMCheck();
        }

        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            done = 1;
        }
    }

};
