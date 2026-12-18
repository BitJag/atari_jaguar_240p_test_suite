#ifndef COMMONASSETS
#define COMMONASSETS

#include <jagdefs.h>
#include <jagtypes.h>
#include <stdlib.h>
#include <interrupt.h>
#include <display.h>
#include <sprite.h>
#include <collision.h>
#include <joypad.h>
#include <screen.h>
#include <blit.h>
#include <console.h>
#include <fb2d.h>
#include <lz77.h>
#include <sound.h>

#include "./text_engine.h"

int freq;
void *gpu_addr;

FILE *console1;
FILE *console2;
FILE *console3;
FILE *console4;
FILE *console5;
FILE *console6;
FILE *console7;
FILE *console8;
FILE *console9;
FILE *debugConsole;

//color palettes
extern uint8_t sonicPal[128];

//font
#define WHITE 1
#define GREEN 2
#define RED 3
#define BLUE 2
#define GREY 4
extern uint8_t fontMap;
phrase *fontMapWhiteData;
phrase *fontMapGreenData;
phrase *fontMapRedData;
phrase *fontMapGreyData;

font *mainFont;


#define LINESOFTEXT 20
textBox *lineTextBox[LINESOFTEXT];

typedef struct {
    
    display *d;
    int PALNTSC;
    int PALOffset;
    int fullWidth;
    int interlaced;
    int overscanNote;
    int palWarned;

    joypad_state *j_state;
    long joy1;
    int controllerDelayCounter;
    int controllerLock;
    int scrollLock;
    
    int menuState; 
    int menuStateOld;
    int screenSaversMenuState;// 0 screen saver selectio menu
    
    //bg color fade
    uint16_t fadeToColor;
    uint16_t currentFadeColor;
    int fadeDelayCounter;
    int fadeColorSlotID;
    int fadeColorSlotCounter;
    uint16_t bgColorClut[20];
    
    int teamTap1;
    int teamTap2;
    
    //line options
    int linePos;
    int lineXOffset;
    int lineYOffset;
    int lineHeight;

    
}globalSettings;

globalSettings *settings;
globalSettings *initGlobalSettings();

void fadeBGColor(globalSettings *s, int speed);

void rollingFade(globalSettings *s, int maxColorsToFade);

void resetAllLines();

void updateLine(globalSettings *s, font *fontStruct, textBox *tb, char *text, int xPos, int yPos, int color);

int setLineYPos(int lineNumber);

void hide_or_show_display_layer_range(display *d, int hideShow, int first, int last);

void reset_position_of_display_layer_range(display *d, int first, int last);

void setInterlaced(int interlaced);

char *regionLabel();

// In 24-bit mode the picture starts 1.53 us (10.2 pixels) earlier than in 16-bit,
// and sprite x counts half pixels there, so 24-bit sprites sit at x 20 to line up
// with the 16-bit pictures
#define RGB24_X 20
// 24-bit RGB: top byte unused, then blue, green, red. Blue has 7 bits.
#define PIX24(r, g, b) (((uint32_t)(b) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(r))

void setRGB24(int on);

int textWidth(char *text);

void drawText24(uint32_t *buf, int x, int y, char *text, uint32_t color);

#ifdef FORCE_PAL
// NTSC console with PAL timing for scope captures (make pal). Composite keeps NTSC colour
void forcePAL();
#endif

void palWarning();

// SD blink
extern uint8_t SDBlink1;
extern uint8_t SDBlink2;
phrase *SDBlinkData[2];

typedef struct {
    sprite *sd;
    sprite *eyes;
    int counter;
    int blinking;
}SDBlink;

SDBlink *menuSDBlink;

void loadSDBlinkData();

SDBlink *newSDBlink(sprite *sd, int layer);

void updateSDBlink(SDBlink *b);

SDBlink *freeSDBlink(SDBlink *b);

#endif  
