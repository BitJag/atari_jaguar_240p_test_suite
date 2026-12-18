#include "patterns.h"
#include "hcfr.h"

void DrawPluge(){
    
    int exit = 0;
    
    settings->fadeToColor = 0x0000;
    
    plugeData = malloc(sizeof(uint8_t) * ((320 * 240) * 2) );
    lz77_unpack(gpu_addr, &pluge, (uint8_t*)plugeData);
    plugeSprite = new_sprite(320, 240, 0, 0 + settings->PALOffset, DEPTH16, plugeData);
    plugeSprite->trans = 0;
    attach_sprite_to_display_at_layer(plugeSprite, settings->d, 13);
    
    hide_or_show_display_layer_range(settings->d, 1, 3, 15);
    
    while(!exit){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        
        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            DrawHelp(HELP_PLUGE);
        }
        
        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            exit = 1;
        }
        
    }
    
    hide_or_show_display_layer_range(settings->d, 0, 3, 15);
    
    plugeSprite->invisible = 1;
    detach_sprite_from_display(plugeSprite);
    free(plugeSprite);
    free(plugeData);
    
};

// Color Bars in 24-bit mode, built at runtime from the 16-bit image: its labels are
// converted once and the bars of each band are redrawn per mode.
// The 16-bit bars stay in the middle, Left goes to Low (codes 1-31) and Right to
// High (225-255), 0.38 IRE per code. A 24-bit copy of the regular bars would show
// the same levels, so there is none.
// Blue ignores its lowest bit, so in Low and High its bars show in pairs.
// C shows the regular bars over the Neo Geo grid, without labels: 32 bars from
// x 32, codes 0-31.
#define BARS_LOW        0
#define BARS_REGULAR    1
#define BARS_HIGH       2
#define BARS_X          53
#define BARS_GRID_X     32

static char * const barsLabels[3] = {"24-bit Low 1-31", "", "24-bit High 225-255"};
static const int barsTop[4] = {40, 80, 120, 160};
static const uint32_t barsMask[4] = {0x0000FF, 0x00FF00, 0xFF0000, 0xFFFFFF};

uint32_t rgb16to24(uint16_t c){

    uint32_t r = (c >> 11) & 0x1F;
    uint32_t b = (c >> 6) & 0x1F;
    uint32_t g = c & 0x3F;

    return PIX24((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2));

};

void convertBarsLabels(uint16_t *src, uint32_t *p){

    int x = 0, y = 0;

    for(y = 32; y != 192; y++){
        for(x = 0; x != (y < 40 ? 320 : 61); x++)
            p[y * 320 + x] = rgb16to24(src[y * 320 + x]);
    }

};

void drawBarsGrid16(uint16_t *p){

    int band = 0, k = 0, x = 0, y = 0;
    uint16_t value = 0;
    uint16_t *line = NULL;

    for(band = 0; band != 4; band++){
        line = p + barsTop[band] * 320;
        for(k = 0; k != 32; k++){
            if(band == 0)
                value = k << 11;
            else if(band == 1)
                value = (k * 63 + 15) / 31;
            else if(band == 2)
                value = k << 6;
            else
                value = (k << 11) | (k << 6) | ((k * 63 + 15) / 31);
            for(x = BARS_GRID_X + k * 8; x != BARS_GRID_X + 8 + k * 8; x++)
                line[x] = value;
        }
        for(y = 1; y != 32; y++)
            blitmove(line + BARS_GRID_X, line + y * 320 + BARS_GRID_X, 256 * 2);
    }

};

void drawColorBars24(uint32_t *p, int mode){

    int band = 0, k = 0, x = 0, y = 0;
    uint32_t value = 0;
    uint32_t *line = NULL;

    for(band = 0; band != 4; band++){
        line = p + barsTop[band] * 320;
        for(k = 1; k != 32; k++){
            value = (mode == BARS_LOW ? k : 224 + k);
            value = PIX24(value, value, value) & barsMask[band];
            for(x = BARS_X + k * 8; x != BARS_X + 8 + k * 8; x++)
                line[x] = value;
        }
        for(y = 1; y != 32; y++)
            blitmove(line + BARS_X + 8, line + y * 320 + BARS_X + 8, 248 * 4);
    }

    blitset(p + 204 * 320, 0, 320 * 10 * 4);
    drawText24(p, (320 - textWidth(barsLabels[mode])) / 2, 205, barsLabels[mode], PIX24(127, 127, 127));

};

void DrawColorBars(){
    
    int mode = BARS_REGULAR;
    int newMode = BARS_REGULAR;
    int grid = 0;
    int exit = 0;
    phrase *barsGridData = NULL;
    sprite *barsGridSprite = NULL;
    screen *barsScreen = NULL;
    sprite *barsSprite = NULL;
    uint32_t *p = NULL;
    
    settings->fadeToColor = 0x0000;
    
    colorData = malloc(sizeof(uint8_t) * ((320 * 240) * 2) );
    lz77_unpack(gpu_addr, &color, (uint8_t*)colorData);
    colorSprite = new_sprite(320, 240, 0, 0 + settings->PALOffset, DEPTH16, colorData);
    colorSprite->trans = 0;
    attach_sprite_to_display_at_layer(colorSprite, settings->d, 13);

    barsGridData = malloc(sizeof(uint8_t) * ((320 * 240) * 2) );
    lz77_unpack(gpu_addr, &colorgrid, (uint8_t*)barsGridData);
    drawBarsGrid16((uint16_t*)barsGridData);
    barsGridSprite = new_sprite(320, 240, 0, 0 + settings->PALOffset, DEPTH16, barsGridData);
    barsGridSprite->trans = 0;
    barsGridSprite->invisible = 1;
    attach_sprite_to_display_at_layer(barsGridSprite, settings->d, 13);

    barsScreen = new_screen();
    alloc_simple_screen(DEPTH32, 320, 240, barsScreen);
    p = (uint32_t*)barsScreen->data;
    blitset(p, 0, 320 * 240 * 4);
    convertBarsLabels((uint16_t*)colorData, p);

    barsSprite = sprite_of_screen(RGB24_X, settings->PALOffset, barsScreen);
    barsSprite->trans = 0;
    barsSprite->invisible = 1;
    attach_sprite_to_display_at_layer(barsSprite, settings->d, 13);
    
    // The menu layers stay hidden so nothing shows between 16 and 24-bit
    TOMREGS->bg = 0x0000;
    hide_or_show_display_layer_range(settings->d, 0, 0, 2);
    hide_or_show_display_layer_range(settings->d, 1, 3, 15);
    
    while(!exit){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        
        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            if(mode != BARS_REGULAR){
                barsSprite->invisible = 1;
                setRGB24(0);
                colorSprite->invisible = grid;
                barsGridSprite->invisible = !grid;
            }
            DrawHelp(HELP_BARS);
            if(mode != BARS_REGULAR){
                colorSprite->invisible = 1;
                barsGridSprite->invisible = 1;
                setRGB24(1);
                barsSprite->invisible = 0;
            }
        }

        if((settings->joy1 & JOYPAD_C) && mode == BARS_REGULAR && settings->controllerLock == 0){
            settings->controllerLock = 1;
            grid = !grid;
            colorSprite->invisible = grid;
            barsGridSprite->invisible = !grid;
        }

        if((settings->joy1 & (JOYPAD_LEFT | JOYPAD_RIGHT)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            if(settings->joy1 & JOYPAD_RIGHT)
                newMode = (mode < BARS_HIGH ? mode + 1 : mode);
            else
                newMode = (mode > BARS_LOW ? mode - 1 : mode);

            if(newMode != mode && newMode != BARS_REGULAR){
                drawColorBars24(p, newMode);
                if(mode == BARS_REGULAR){
                    colorSprite->invisible = 1;
                    barsGridSprite->invisible = 1;
                    setRGB24(1);
                    barsSprite->invisible = 0;
                }
            }
            else if(newMode != mode){
                barsSprite->invisible = 1;
                setRGB24(0);
                colorSprite->invisible = grid;
                barsGridSprite->invisible = !grid;
            }
            mode = newMode;
        }
        
        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            exit = 1;
        }
        
    }

    if(mode != BARS_REGULAR){
        barsSprite->invisible = 1;
        setRGB24(0);
    }
    
    hide_or_show_display_layer_range(settings->d, 0, 3, 15);
    hide_or_show_display_layer_range(settings->d, 1, 0, 2);
    
    colorSprite->invisible = 1;
    detach_sprite_from_display(colorSprite);
    free(colorSprite);
    free(colorData);

    barsGridSprite->invisible = 1;
    detach_sprite_from_display(barsGridSprite);
    free(barsGridSprite);
    free(barsGridData);

    detach_sprite_from_display(barsSprite);
    free(barsSprite);
    free(barsScreen->data);
    free(barsScreen);
    
};

// 100 IRE in 24-bit mode: neutral grey in steps of 10 IRE, as on Neo Geo.
// Codes from the scope captures: 128 gives 48.6 IRE and 255 gives 97.0, 0.38 IRE
// per code, so every step is within 0.2 IRE. 255 is the highest the console outputs.
static const int ireCodes[11] = {0, 26, 53, 79, 105, 132, 158, 184, 211, 237, 255};
static char * const ireLabels[11] = {"IRE 0", "IRE 10", "IRE 20", "IRE 30", "IRE 40", "IRE 50", "IRE 60", "IRE 70", "IRE 80", "IRE 90", "IRE 97"};

// Window of 160 x 112 in the center, one line by the CPU and the blitter for the rest
void drawIREWindow(uint32_t *p, int selection){

    int x = 0;
    uint32_t *line = p + 64 * 320;
    uint32_t c = PIX24(ireCodes[selection], ireCodes[selection], ireCodes[selection]);

    for(x = 80; x != 240; x++)
        line[x] = c;
    for(x = 1; x != 112; x++)
        blitmove(line, line + x * 320, 320 * 4);

    blitset(p + 199 * 320, 0, 320 * 10 * 4);
    drawText24(p, 256, 200, ireLabels[selection], PIX24(255, 255, 255));

};

void Draw100IRE(){

    int selection = 10;
    int displayDelay = 45;
    int redraw = 1;
    int exit = 0;
    uint32_t *p = NULL;

    settings->fadeToColor = 0x0000;

    ireScreen = new_screen();
    alloc_simple_screen(DEPTH32, 320, 240, ireScreen);
    p = (uint32_t*)ireScreen->data;
    blitset(p, 0, 320 * 240 * 4);

    ireSprite = sprite_of_screen(RGB24_X, settings->PALOffset, ireScreen);
    ireSprite->trans = 0;
    ireSprite->invisible = 1;
    attach_sprite_to_display_at_layer(ireSprite, settings->d, 13);

    TOMREGS->bg = 0x0000;
    hide_or_show_display_layer_range(settings->d, 1, 3, 13);
    setRGB24(1);
    ireSprite->invisible = 0;

    while(!exit){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();

        if(redraw){
            drawIREWindow(p, selection);
            displayDelay = 45;
            redraw = 0;
        }

        if(displayDelay > 0){
            displayDelay--;
            if(displayDelay == 0)
                blitset(p + 199 * 320, 0, 320 * 10 * 4);
        }

        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            ireSprite->invisible = 1;
            setRGB24(0);
            DrawHelp(HELP_IRE);
            setRGB24(1);
            ireSprite->invisible = 0;
        }

        if((settings->joy1 & (JOYPAD_A | JOYPAD_RIGHT)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            if(selection < 10){
                selection++;
                redraw = 1;
            }
        }

        if((settings->joy1 & (JOYPAD_B | JOYPAD_LEFT)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            if(selection > 0){
                selection--;
                redraw = 1;
            }
        }

        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            exit = 1;
        }
    }

    ireSprite->invisible = 1;
    setRGB24(0);
    hide_or_show_display_layer_range(settings->d, 0, 3, 15);

    detach_sprite_from_display(ireSprite);
    free(ireSprite);
    ireSprite = NULL;
    free(ireScreen->data);
    ireScreen->data = NULL;
    free(ireScreen);
    ireScreen = NULL;

};

void DrawEBU(){
    
    int selection = 1;
    int displayDelay = 45;
    
    settings->fadeToColor = 0x0000;
    
    EBU75Data = malloc(sizeof(uint8_t) * ((320 * 240) * 2) );
    lz77_unpack(gpu_addr, &EBU75, (uint8_t*)EBU75Data);
    EBU75Sprite = new_sprite(320, 240, 0, 0 + settings->PALOffset, DEPTH16, EBU75Data);
    EBU75Sprite->trans = 0;
    EBU75Sprite->invisible = 1;
    attach_sprite_to_display_at_layer(EBU75Sprite, settings->d, 12);
    
    EBU100Data = malloc(sizeof(uint8_t) * ((320 * 240) * 2) );
    lz77_unpack(gpu_addr, &EBU100, (uint8_t*)EBU100Data);
    EBU100Sprite = new_sprite(320, 240, 0, 0 + settings->PALOffset, DEPTH16, EBU100Data);
    EBU100Sprite->trans = 0;
    EBU100Sprite->invisible = 1;
    attach_sprite_to_display_at_layer(EBU100Sprite, settings->d, 12);
    
    textBox *percent75TextBox = newTextBox("75%", 64, 10, mainFont, 0, settings->d, 280, 16 + settings->PALOffset, 13, 1);
    updateLine(settings, mainFont, percent75TextBox, '\0', 280, 16, WHITE);
    percent75TextBox->tbSprite->invisible = 1;
    textBox *percent100TextBox = newTextBox("100%", 64, 10, mainFont, 0, settings->d, 280, 16 + settings->PALOffset, 13, 1);
    updateLine(settings, mainFont, percent100TextBox, '\0', 280, 16, WHITE);
    percent100TextBox->tbSprite->invisible = 1;
    
    hide_or_show_display_layer_range(settings->d, 1, 3, 15);
    
    while(1){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        
        if(displayDelay > 0){
            displayDelay--;
            if(selection == 0 && percent75TextBox->tbSprite->invisible == 1){
                percent75TextBox->tbSprite->invisible = 0;
                percent100TextBox->tbSprite->invisible = 1;
            }
            if(selection == 1 && percent100TextBox->tbSprite->invisible == 1){
                percent75TextBox->tbSprite->invisible = 1;
                percent100TextBox->tbSprite->invisible = 0;
            }
        }
        else{
            if(selection == 0 && percent75TextBox->tbSprite->invisible == 0){
                percent75TextBox->tbSprite->invisible = 1;
            }
            if(selection == 1 && percent100TextBox->tbSprite->invisible == 0){
                percent100TextBox->tbSprite->invisible = 1;
            }
        }
        
        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            DrawHelp(HELP_BARS);
        }
        
        if((settings->joy1 & JOYPAD_A) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            displayDelay = 45;
            if((selection + 1) < 2){
                selection++;
            }
            else{
                selection = 0;
            }
        }
        
        if((settings->joy1 & JOYPAD_B) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            displayDelay = 45;
            if((selection - 1) > 0){
                selection--;
            }
            else{
                selection = 1;
            }
        }
        
        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            break;
        }
        
        //swap images
        if(selection == 0 && EBU75Sprite->invisible == 1){
            EBU75Sprite->invisible = 0;
        }
        else if(selection != 0 && EBU75Sprite->invisible != 1){
            EBU75Sprite->invisible = 1;
        }
        
        if(selection == 1 && EBU100Sprite->invisible == 1){
            EBU100Sprite->invisible = 0;
        }
        else if(selection != 1 && EBU100Sprite->invisible != 1){
            EBU100Sprite->invisible = 1;
        }
        
        
    }
    
    hide_or_show_display_layer_range(settings->d, 0, 3, 15);
    
    percent75TextBox = freeTextBox(percent75TextBox);
    percent100TextBox = freeTextBox(percent100TextBox);
    
    EBU100Sprite->invisible = 1;
    detach_sprite_from_display(EBU100Sprite);
    free(EBU100Sprite);
    free(EBU100Data);
    
    EBU75Sprite->invisible = 1;
    detach_sprite_from_display(EBU75Sprite);
    free(EBU75Sprite);
    free(EBU75Data);
    
};

void DrawSMPTE(){
    
    int selection = 1;
    int displayDelay = 45;
    
    settings->fadeToColor = 0x0000;
    
    SMPTE75Data = malloc(sizeof(uint8_t) * ((320 * 240) * 2) );
    lz77_unpack(gpu_addr, &SMPTE75, (uint8_t*)SMPTE75Data);
    SMPTE75Sprite = new_sprite(320, 240, 0, 0 + settings->PALOffset, DEPTH16, SMPTE75Data);
    SMPTE75Sprite->trans = 0;
    SMPTE75Sprite->invisible = 1;
    attach_sprite_to_display_at_layer(SMPTE75Sprite, settings->d, 12);
    
    SMPTE100Data = malloc(sizeof(uint8_t) * ((320 * 240) * 2) );
    lz77_unpack(gpu_addr, &SMPTE100, (uint8_t*)SMPTE100Data);
    SMPTE100Sprite = new_sprite(320, 240, 0, 0 + settings->PALOffset, DEPTH16, SMPTE100Data);
    SMPTE100Sprite->trans = 0;
    SMPTE100Sprite->invisible = 1;
    attach_sprite_to_display_at_layer(SMPTE100Sprite, settings->d, 12);
    
    textBox *percent75TextBox = newTextBox("75%", 64, 10, mainFont, 0, settings->d, 280, 16 + settings->PALOffset, 13, 1);
    updateLine(settings, mainFont, percent75TextBox, '\0', 280, 16, WHITE);
    percent75TextBox->tbSprite->invisible = 1;
    textBox *percent100TextBox = newTextBox("100%", 64, 10, mainFont, 0, settings->d, 280, 16 + settings->PALOffset, 13, 1);
    updateLine(settings, mainFont, percent100TextBox, '\0', 280, 16, WHITE);
    percent100TextBox->tbSprite->invisible = 1;
    
    hide_or_show_display_layer_range(settings->d, 1, 3, 15);
    
    while(1){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        
        if(displayDelay > 0){
            displayDelay--;
            if(selection == 0 && percent75TextBox->tbSprite->invisible == 1){
                percent75TextBox->tbSprite->invisible = 0;
                percent100TextBox->tbSprite->invisible = 1;
            }
            if(selection == 1 && percent100TextBox->tbSprite->invisible == 1){
                percent75TextBox->tbSprite->invisible = 1;
                percent100TextBox->tbSprite->invisible = 0;
            }
        }
        else{
            if(selection == 0 && percent75TextBox->tbSprite->invisible == 0){
                percent75TextBox->tbSprite->invisible = 1;
            }
            if(selection == 1 && percent100TextBox->tbSprite->invisible == 0){
                percent100TextBox->tbSprite->invisible = 1;
            }
        }
        
        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            DrawHelp(HELP_SMPTE);
        }
        
        if((settings->joy1 & JOYPAD_A) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            displayDelay = 45;
            if((selection + 1) < 2){
                selection++;
            }
            else{
                selection = 0;
            }
        }
        
        if((settings->joy1 & JOYPAD_B) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            displayDelay = 45;
            if((selection - 1) > 0){
                selection--;
            }
            else{
                selection = 1;
            }
        }
        
        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            break;
        }
        
        //swap images
        if(selection == 0 && SMPTE75Sprite->invisible == 1){
            SMPTE75Sprite->invisible = 0;
        }
        else if(selection != 0 && SMPTE75Sprite->invisible != 1){
            SMPTE75Sprite->invisible = 1;
        }
        
        if(selection == 1 && SMPTE100Sprite->invisible == 1){
            SMPTE100Sprite->invisible = 0;
        }
        else if(selection != 1 && SMPTE100Sprite->invisible != 1){
            SMPTE100Sprite->invisible = 1;
        }
        
        
    }
    
    hide_or_show_display_layer_range(settings->d, 0, 3, 15);
    
    percent75TextBox = freeTextBox(percent75TextBox);
    percent100TextBox = freeTextBox(percent100TextBox);
    
    SMPTE100Sprite->invisible = 1;
    detach_sprite_from_display(SMPTE100Sprite);
    free(SMPTE100Sprite);
    free(SMPTE100Data);
    
    SMPTE75Sprite->invisible = 1;
    detach_sprite_from_display(SMPTE75Sprite);
    free(SMPTE75Sprite);
    free(SMPTE75Data);
    
};

void Draw601ColorBars(){
    
    int exit = 0;
    
    settings->fadeToColor = 0x0000;
    
    greyColorBarsData = malloc(sizeof(uint8_t) * ((320 * 240) * 2) );
    lz77_unpack(gpu_addr, &greyColorBars, (uint8_t*)greyColorBarsData);
    greyColorBarsSprite = new_sprite(320, 240, 0, 0 + settings->PALOffset, DEPTH16, greyColorBarsData);
    greyColorBarsSprite->trans = 0;
    attach_sprite_to_display_at_layer(greyColorBarsSprite, settings->d, 13);
    
    hide_or_show_display_layer_range(settings->d, 1, 3, 15);
    
    while(!exit){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        
        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            DrawHelp(HELP_601CB);
        }
        
        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            exit = 1;
        }
        
    }
    
    hide_or_show_display_layer_range(settings->d, 0, 3, 15);
    
    greyColorBarsSprite->invisible = 1;
    detach_sprite_from_display(greyColorBarsSprite);
    free(greyColorBarsSprite);
    free(greyColorBarsData);
    
};

void DrawCoorBleed(){
    
    int selection = 0;
    
    settings->fadeToColor = 0x0000;
    
    colorBleedData = malloc(sizeof(uint8_t) * ((320 * 240) * 2) );
    lz77_unpack(gpu_addr, &colorBleed, (uint8_t*)colorBleedData);
    colorBleedSprite = new_sprite(320, 240, 0, 0 + settings->PALOffset, DEPTH16, colorBleedData);
    colorBleedSprite->trans = 0;
    colorBleedSprite->invisible = 1;
    attach_sprite_to_display_at_layer(colorBleedSprite, settings->d, 13);
    
    colorBleedChkData = malloc(sizeof(uint8_t) * ((320 * 240) * 2) );
    lz77_unpack(gpu_addr, &colorBleedChk, (uint8_t*)colorBleedChkData);
    colorBleedChkSprite = new_sprite(320, 240, 0, 0 + settings->PALOffset, DEPTH16, colorBleedChkData);
    colorBleedChkSprite->trans = 0;
    colorBleedChkSprite->invisible = 1;
    attach_sprite_to_display_at_layer(colorBleedChkSprite, settings->d, 13);
    
    hide_or_show_display_layer_range(settings->d, 1, 3, 15);
    
    while(1){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        
        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            DrawHelp(HELP_BLEED);
        }
        
        if((settings->joy1 & JOYPAD_A) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            if((selection + 1) < 2){
                selection++;
            }
            else{
                selection = 0;
            }
        }
        
        if((settings->joy1 & JOYPAD_B) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            if((selection - 1) > 0){
                selection--;
            }
            else{
                selection = 1;
            }
        }
        
        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            break;
        }
        
        //swap images
        if(selection == 0 && colorBleedSprite->invisible == 1){
            colorBleedSprite->invisible = 0;
        }
        else if(selection != 0 && colorBleedSprite->invisible != 1){
            colorBleedSprite->invisible = 1;
        }
        
        if(selection == 1 && colorBleedChkSprite->invisible == 1){
            colorBleedChkSprite->invisible = 0;
        }
        else if(selection != 1 && colorBleedChkSprite->invisible != 1){
            colorBleedChkSprite->invisible = 1;
        }
        
        
    }
    
    hide_or_show_display_layer_range(settings->d, 0, 3, 15);
    
    colorBleedChkSprite->invisible = 1;
    detach_sprite_from_display(colorBleedChkSprite);
    free(colorBleedChkSprite);
    free(colorBleedChkData);
    
    colorBleedSprite->invisible = 1;
    detach_sprite_from_display(colorBleedSprite);
    free(colorBleedSprite);
    free(colorBleedData);
    
};

// Measured on the scope (NTSC console, PAL by forcing PAL timing):
// NTSC: pixel 0.15034 us, pixel 0 at 12.32 us after sync, aspect 0.9231,
//       columns 0-319 and rows 0-235 output (236-239 never)
// PAL:  pixel 0.15044 us, pixel 0 at 12.74 us after sync, aspect 1.1095,
//       columns 0-319 and rows 0-280 output (281-287 never)
// Full width window: NTSC columns -19 to 331 (351), PAL -14 to 329 (344)
// Red squares: NTSC 205 x 189 and 97 x 89, PAL 209 x 231 and 99 x 109 (+0.4%, +0.8%)
void DrawMonoScope(){
    
    int exit = 0;
    int fade = 8;
    
    settings->fadeToColor = 0x0000;
    
    //set clut
    TOMREGS->clut1[1] = 0xFFFF;
    TOMREGS->clut1[2] = (0<<11)|(0<<6)|(63);
    TOMREGS->clut1[3] = (31<<11)|(0<<6)|(0);
    
    if(settings->PALNTSC){
        monoscopeData = malloc(sizeof(uint8_t) * ((320 * 240) * 1) );
        lz77_unpack(gpu_addr, &monoscope, (uint8_t*)monoscopeData);
        monoscopeSprite = new_sprite(320, 240, 0, 0, DEPTH8, monoscopeData);
    }
    else{
        monoscopeData = malloc(sizeof(uint8_t) * ((320 * 288) * 1) );
        lz77_unpack(gpu_addr, &monoscopePal, (uint8_t*)monoscopeData);
        monoscopeSprite = new_sprite(320, 288, 0, 0, DEPTH8, monoscopeData);
    }
    
    monoscopeSprite->trans = 0;
    monoscopeSprite->invisible = 0;
    attach_sprite_to_display_at_layer(monoscopeSprite, settings->d, 12);
    
    // Red squares for each pixel aspect: NTSC 0.9231, PAL 1.1093
    if(settings->PALNTSC){
        monoscopeLineData = malloc(sizeof(uint8_t) * ((320 * 240) * 1) );
        lz77_unpack(gpu_addr, &monoscopeLine, (uint8_t*)monoscopeLineData);
        monoscopeLineSprite = new_sprite(320, 240, 0, 0, DEPTH8, monoscopeLineData);
    }
    else{
        monoscopeLineData = malloc(sizeof(uint8_t) * ((320 * 288) * 1) );
        lz77_unpack(gpu_addr, &monoscopeLinePal, (uint8_t*)monoscopeLineData);
        monoscopeLineSprite = new_sprite(320, 288, 0, 0, DEPTH8, monoscopeLineData);
    }
    monoscopeLineSprite->trans = 1;
    monoscopeLineSprite->invisible = 0;
    attach_sprite_to_display_at_layer(monoscopeLineSprite, settings->d, 13);
    
    hide_or_show_display_layer_range(settings->d, 1, 3, 15);
    
    palWarning();
    
    while(!exit){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        
        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            DrawHelp(HELP_MONOSCOPE);
        }
        
        if((settings->joy1 & JOYPAD_A) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            //fade white color
            if(fade > 0){
                fade--;
            }
            else{
                fade = 8;
            }
            int red = (fade > 0 ? (fade*4-1) : 0)<<11;
            int blue = (fade > 0 ? (fade*4-1) : 0)<<6;
            int green = (fade > 0 ? (fade*8-1) : 0);
            TOMREGS->clut1[1] = red|blue|green;
        }
        
        if((settings->joy1 & JOYPAD_B) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            if(TOMREGS->clut1[0] == 0x0000){
                TOMREGS->clut1[0] = (15<<11)|(15<<6)|(31);
            }
            else{
                TOMREGS->clut1[0] = 0x0000;
            }
        }
        
        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            exit = 1;
        }
        
    }
    
    hide_or_show_display_layer_range(settings->d, 0, 3, 15);
    
    monoscopeLineSprite->invisible = 1;
    detach_sprite_from_display(monoscopeLineSprite);
    free(monoscopeLineSprite);
    free(monoscopeLineData);
    
    monoscopeSprite->invisible = 1;
    detach_sprite_from_display(monoscopeSprite);
    free(monoscopeSprite);
    free(monoscopeData);
    
    vsync();
    
    //reset clut
    TOMREGS->clut1[0] = 0x0000;
    TOMREGS->clut1[1] = 0xFFFF;
    
};

// The last rows are never output: NTSC shows rows 0-235, PAL rows 0-280.
// The grids are drawn to those rows and centered, with shorter edge cells:
// NTSC 6 + 14 cells + 6 rows, PAL 4 + 17 cells + 5 rows (blue center row).
// The monoscopes do the same with shorter edge bands, red squares centered.
// Pixel widths and aspect ratios are listed above DrawMonoScope()
void DrawGrid(){
    
    int exit = 0;
    
    //set clut
    TOMREGS->clut1[1] = 0xFFFF;
    TOMREGS->clut1[2] = (0<<11)|(0<<6)|(63);
    TOMREGS->clut1[3] = (31<<11)|(0<<6)|(0);
    TOMREGS->clut1[4] = (0<<11)|(31<<6)|(0);
    
    settings->fadeToColor = 0x0000;
    
    if(settings->PALNTSC){
        gridData = malloc(sizeof(uint8_t) * ((320 * 240) * 1) );
        lz77_unpack(gpu_addr, &grid, (uint8_t*)gridData);
        gridSprite = new_sprite(320, 240, 0, 0, DEPTH8, gridData);
    }
    else{
        gridData = malloc(sizeof(uint8_t) * ((320 * 288) * 1) );
        lz77_unpack(gpu_addr, &gridPal, (uint8_t*)gridData);
        gridSprite = new_sprite(320, 288, 0, 0, DEPTH8, gridData);
    }
    
    gridSprite->trans = 0;
    attach_sprite_to_display_at_layer(gridSprite, settings->d, 13);
    
    hide_or_show_display_layer_range(settings->d, 1, 3, 15);
    
    while(!exit){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        
        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            DrawHelp(HELP_GRID);
        }
        
        if((settings->joy1 & JOYPAD_A) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            if(TOMREGS->clut1[0] == 0x0000){
                TOMREGS->clut1[0] = (15<<11)|(15<<6)|(31);
            }
            else{
                TOMREGS->clut1[0] = 0x0000;
            }
        }
        
        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            exit = 1;
        }
        
    }
    
    hide_or_show_display_layer_range(settings->d, 0, 3, 15);
    
    gridSprite->invisible = 1;
    detach_sprite_from_display(gridSprite);
    free(gridSprite);
    free(gridData);
    
    TOMREGS->clut1[0] = 0x0000;
    TOMREGS->clut1[4] = (4<<11) | (5<<6) | (10);//grey
    
};

void DrawGreyRamp(){
    
    int exit = 0;
    
    settings->fadeToColor = 0x0000;
    
    greyRampData = malloc(sizeof(uint8_t) * ((320 * 240) * 2) );
    lz77_unpack(gpu_addr, &greyRamp, (uint8_t*)greyRampData);
    greyRampSprite = new_sprite(320, 240, 0, 0 + settings->PALOffset, DEPTH16, greyRampData);
    greyRampSprite->trans = 0;
    attach_sprite_to_display_at_layer(greyRampSprite, settings->d, 13);
    
    hide_or_show_display_layer_range(settings->d, 1, 3, 15);
    
    while(!exit){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        
        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            DrawHelp(HELP_GRAY);
        }
        
        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            exit = 1;
        }
        
    }
    
    hide_or_show_display_layer_range(settings->d, 0, 3, 15);
    
    greyRampSprite->invisible = 1;
    detach_sprite_from_display(greyRampSprite);
    free(greyRampSprite);
    free(greyRampData);
    
};

void DrawWhiteScreen(){
    
    int i = 0;
    int custom = 0;
    int redraw = 0;
    int color = 0;
    int sel = 0;
    uint16_t red = 31;
    uint16_t blue = 31;
    uint16_t green = 63;
    int displayDelay = 45;
    phrase value = 0x0505050505050505;

    settings->fadeToColor = 0x0000;

    colorRGBScreen = new_screen();
    alloc_simple_screen(DEPTH8, 320, 288, colorRGBScreen);
    phrase *screenDataPtr = (phrase*)colorRGBScreen->data;
    for(i = 0; i < 11520; i++){
        *screenDataPtr++ = value;
    }
    colorRGBSprite = sprite_of_screen(0, 0, colorRGBScreen);
    colorRGBSprite->invisible = 0;
    colorRGBSprite->trans = 0;
    attach_sprite_to_display_at_layer(colorRGBSprite, settings->d, 12);
    
    TOMREGS->clut1[5] = (red<<11)|(blue<<6)|green;//white
    
    textBox *colorTextBox = newTextBox(" ", 96, 10, mainFont, 0, settings->d, 0, 0, 13, 0);
    updateLine(settings, mainFont, colorTextBox, "R:   B:   G:  ", 220, 26, WHITE);
    colorTextBox->tbSprite->invisible = 1;
    colorTextBox->tbSprite->trans = 0;
    colorTextBox->tbSprite->invisible = 1;
    
    char charBuffer[3] = "00\0";
    
    textBox *customTextBox = newTextBox("Custom Color", 80, 10, mainFont, 0, settings->d, 280, 16, 13, 1);
    updateLine(settings, mainFont, customTextBox, '\0', 999999, 999999, GREEN);
    customTextBox->tbSprite->invisible = 1;
    textBox *whiteTextBox = newTextBox("White", 80, 10, mainFont, 0, settings->d, 280, 16, 13, 1);
    updateLine(settings, mainFont, whiteTextBox, '\0', 999999, 999999, GREEN);
    whiteTextBox->tbSprite->invisible = 1;
    textBox *blackTextBox = newTextBox("Black", 80, 10, mainFont, 0, settings->d, 280, 16, 13, 1);
    updateLine(settings, mainFont, blackTextBox, '\0', 999999, 999999, WHITE);
    blackTextBox->tbSprite->invisible = 1;
    textBox *redTextBox = newTextBox("Red", 80, 10, mainFont, 0, settings->d, 280, 16, 13, 1);
    updateLine(settings, mainFont, redTextBox, '\0', 999999, 999999, WHITE);
    redTextBox->tbSprite->invisible = 1;
    textBox *greenTextBox = newTextBox("Green", 80, 10, mainFont, 0, settings->d, 280, 16, 13, 1);
    updateLine(settings, mainFont, greenTextBox, '\0', 999999, 999999, WHITE);
    greenTextBox->tbSprite->invisible = 1;
    textBox *blueTextBox = newTextBox("Blue", 80, 10, mainFont, 0, settings->d, 280, 16, 13, 1);
    updateLine(settings, mainFont, blueTextBox, '\0', 999999, 999999, WHITE);
    blueTextBox->tbSprite->invisible = 1;
    
    colorCursorScreen = new_screen();
    alloc_simple_screen(DEPTH8, 8, 8, colorCursorScreen);
    clear_screen(colorCursorScreen);
    memset((uint8_t*)colorCursorScreen->data, 0x06, 8);
    memset((uint8_t*)colorCursorScreen->data+3, 0x02, 2);
    colorCursorSprite = sprite_of_screen(colorTextBox->tbSprite->x, colorTextBox->tbSprite->y + 12, colorCursorScreen);
    attach_sprite_to_display_at_layer(colorCursorSprite, settings->d, 13);
    colorCursorSprite->trans = 1;
    colorCursorSprite->invisible = 1;
    TOMREGS->clut1[6] = (15<<11)|(15<<6)|31;
    
    hide_or_show_display_layer_range(settings->d, 1, 3, 15);
    
    while(1){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        
        if(displayDelay > 0){
            displayDelay--;
            if(color == 0){
                if( (custom == 1 || ( ((red<<11)|(blue<<6)|(green)) != 0xFFFF )) && customTextBox->tbSprite->invisible == 1){
                    blueTextBox->tbSprite->invisible = 1;
                    whiteTextBox->tbSprite->invisible = 1;
                    customTextBox->tbSprite->invisible = 0;
                    blackTextBox->tbSprite->invisible = 1;
                }
                else if(custom == 0 && ( ((red<<11)|(blue<<6)|(green)) == 0xFFFF ) && whiteTextBox->tbSprite->invisible == 1){
                    blueTextBox->tbSprite->invisible = 1;
                    whiteTextBox->tbSprite->invisible = 0;
                    customTextBox->tbSprite->invisible = 1;
                    blackTextBox->tbSprite->invisible = 1;
                }
            }
            if(color == 1 && blackTextBox->tbSprite->invisible == 1){
                customTextBox->tbSprite->invisible = 1;
                whiteTextBox->tbSprite->invisible = 1;
                blackTextBox->tbSprite->invisible = 0;
                redTextBox->tbSprite->invisible = 1;
            }
            if(color == 2 && redTextBox->tbSprite->invisible == 1){
                blackTextBox->tbSprite->invisible = 1;
                redTextBox->tbSprite->invisible = 0;
                greenTextBox->tbSprite->invisible = 1;
            }
            if(color == 3 && greenTextBox->tbSprite->invisible == 1){
                redTextBox->tbSprite->invisible = 1;
                greenTextBox->tbSprite->invisible = 0;
                blueTextBox->tbSprite->invisible = 1;
            }
            if(color == 4 && blueTextBox->tbSprite->invisible == 1){
                greenTextBox->tbSprite->invisible = 1;
                blueTextBox->tbSprite->invisible = 0;
                whiteTextBox->tbSprite->invisible = 1;
                customTextBox->tbSprite->invisible = 1;
            }
        }
        else{
            if(customTextBox->tbSprite->invisible == 0){
                customTextBox->tbSprite->invisible = 1;
            }
            else if(whiteTextBox->tbSprite->invisible == 0){
                whiteTextBox->tbSprite->invisible = 1;
            }
            else if(blackTextBox->tbSprite->invisible == 0){
                blackTextBox->tbSprite->invisible = 1;
            }
            else if(redTextBox->tbSprite->invisible == 0){
                redTextBox->tbSprite->invisible = 1;
            }
            else if(greenTextBox->tbSprite->invisible == 0){
                greenTextBox->tbSprite->invisible = 1;
            }
            else if(blueTextBox->tbSprite->invisible == 0){
                blueTextBox->tbSprite->invisible = 1;
            }
        }
        
        if(redraw){
            
            
            switch (color){
                case 0:
                    TOMREGS->clut1[5] = (red<<11)|(blue<<6)|green;
                break;
                case 1:
                    TOMREGS->clut1[5] = (0<<11)|(0<<6)|0;//black
                break;
                case 2:
                    TOMREGS->clut1[5] = (31<<11)|(0<<6)|0;//red
                break;
                case 3:
                    TOMREGS->clut1[5] = (0<<11)|(0<<6)|63;//green
                break;
                case 4:
                    TOMREGS->clut1[5] = (0<<11)|(31<<6)|0;//blue
                break;
                
            }
            
            //update onscreen text
            if(custom && color == 0){
                colorTextBox->tbSprite->invisible = 0;
                colorCursorSprite->invisible = 0;
                colorCursorSprite->x = (sel * (5 * 6)) + colorTextBox->tbSprite->x;
                itostring(charBuffer, (int)red, 16);
                strncpy((char*)colorTextBox->text+2, charBuffer, 2);
                itostring(charBuffer, (int)blue, 16);
                strncpy((char*)colorTextBox->text+7, charBuffer, 2);
                itostring(charBuffer, (int)green, 16);
                strncpy((char*)colorTextBox->text+12, charBuffer, 2);
                updateLine(settings, mainFont, colorTextBox, '\0', 999999, 999999, WHITE);
            } 
            else{
                colorTextBox->tbSprite->invisible = 1;
                colorCursorSprite->invisible = 1;
            }
            
            redraw = 0;
        }
        
        if(custom){
            
            if((settings->joy1 & JOYPAD_LEFT) && settings->controllerLock == 0){
                settings->controllerLock = 1;
                sel--;
                redraw = 1;
            }
            if((settings->joy1 & JOYPAD_RIGHT) && settings->controllerLock == 0){
                settings->controllerLock = 1;
                sel++;
                redraw = 1;
            }

            if((settings->joy1 & JOYPAD_UP) && settings->controllerDelayCounter == 0){
                settings->controllerDelayCounter = 5;

                switch (sel){
                    case 0:
                        red++;
                    break;
                    case 1:
                        blue++;
                    break;
                    case 2:
                        green++;
                    break;
                }
                
                if(red > 31){
                    red = 31;
                }
                if(blue > 31){
                    blue = 31;
                }
                if(green > 63){
                    green = 63;
                }
                
                redraw = 1;
                
            }

            if((settings->joy1 & JOYPAD_DOWN) && settings->controllerDelayCounter == 0){
                settings->controllerDelayCounter = 5;

                switch (sel){
                    case 0:
                        if((red - 1) > 0){
                        red--;
                        }
                        else{
                            red = 0;
                        }
                    break;
                    case 1:
                        if((blue - 1) > 0){
                        blue--;
                        }
                        else{
                            blue = 0;
                        }
                    break;
                    case 2:
                        if((green - 1) > 0){
                        green--;
                        }
                        else{
                            green = 0;
                        }
                    break;
                }
                
                redraw = 1;
            }

            if(sel < 0){
                sel = 2;
            }
            if(sel > 2){
                sel = 0;
            }
            
        }
        
        if(settings->controllerDelayCounter > 0){
            settings->controllerDelayCounter--;
        }
        
        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            uint16_t oldCLUTValue = TOMREGS->clut1[5];
            TOMREGS->clut1[5] = 0x4A52;
            DrawHelp(HELP_WHITE);
            TOMREGS->clut1[5] = oldCLUTValue;
        }
        
        if((settings->joy1 & JOYPAD_A) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            displayDelay = 45;
            color++;
            if(color > 4){
                color = 0;
            }
            redraw = 1;
        }
        
        if((settings->joy1 & JOYPAD_B) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            displayDelay = 45;
            color--;
            if(color < 0){
                color = 4;
            }
            redraw = 1;
        }
        
        if((settings->joy1 & JOYPAD_C) && settings->controllerLock == 0 && color == 0){
            settings->controllerLock = 1;
            displayDelay = 45;
            if(custom != 0){
                custom = 0;
//                 red = 31;
//                 blue = 31;
//                 green = 63;
//                 TOMREGS->clut1[5] = (red<<11)|(blue<<6)|green;//white
            }
            else{
                custom = 1;
            }
            redraw = 1;
        }
        
        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            break;
        }
        
    }
    
    hide_or_show_display_layer_range(settings->d, 0, 3, 15);
    
    customTextBox = freeTextBox(customTextBox);
    whiteTextBox = freeTextBox(whiteTextBox);
    blackTextBox = freeTextBox(blackTextBox);
    redTextBox = freeTextBox(redTextBox);
    greenTextBox = freeTextBox(greenTextBox);
    blueTextBox = freeTextBox(blueTextBox);
    
    colorRGBSprite->invisible = 1;
    detach_sprite_from_display(colorRGBSprite);
    free(colorRGBSprite);
    free(colorRGBScreen->data);
    free(colorRGBScreen);
    
    colorCursorSprite->invisible = 1;
    detach_sprite_from_display(colorCursorSprite);
    free(colorCursorSprite);
    free(colorCursorScreen->data);
    free(colorCursorScreen);
    
    colorTextBox = freeTextBox(colorTextBox);

    //restore clut
    TOMREGS->clut1[5] = 0x4A52;
    
};

void DrawSharpness(){
    
    int exit = 0;
    
    settings->fadeToColor = 0x0000;
    
    sharpnessData = malloc(sizeof(uint8_t) * ((320 * 240) * 2) );
    lz77_unpack(gpu_addr, &sharpness, (uint8_t*)sharpnessData);
    sharpnessSprite = new_sprite(320, 240, 0, 0 + settings->PALOffset, DEPTH16, sharpnessData);
    sharpnessSprite->trans = 0;
    attach_sprite_to_display_at_layer(sharpnessSprite, settings->d, 13);
    
    hide_or_show_display_layer_range(settings->d, 1, 3, 15);
    
    while(!exit){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        
        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            DrawHelp(HELP_SHARPNESS);
        }
        
        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            exit = 1;
        }
        
    }
    
    hide_or_show_display_layer_range(settings->d, 0, 3, 15);
    
    sharpnessSprite->invisible = 1;
    detach_sprite_from_display(sharpnessSprite);
    free(sharpnessSprite);
    free(sharpnessData);
    
};

void DrawOverscan(){
    
    int i = 0;
    int redraw = 0;
    int edgeSelection = 1; //1-top, 2-bottom, 3-left, 4-right 
    int edgeSelectionOld = edgeSelection;
    int vertResolution = (settings->PALNTSC ? 240 : 288);
    // NTSC window (scope measured): columns -19 to 331, rows 0 to 235.
    // Rows 236-239 are never output to video.
    // PAL window (forced PAL timing, scope measured): columns -14 to 329, rows 0 to 280.
    // Rows 281-287 are never output to video.
    
    // Game width measures from the 320 picture, full width from the window edges.
    int fullWidth    = settings->fullWidth;
    int winLeft      = (fullWidth ? (settings->PALNTSC ? -19 : -14) : 0);    // first column measured
    int winRight     = (fullWidth ? (settings->PALNTSC ? 331 : 329) : 319);  // last column measured
    int visibleLines = (settings->PALNTSC ? 236 : 281);  // rows output
    // Valid blitter width; the window crops the excess.
    int bufWidth     = (fullWidth ? 384 : 320);
    // Game width margin masks (NTSC margins are 19 and 12 pixels)
    screen *maskScreen = NULL;
    sprite *maskSprite[2] = {NULL, NULL};

    settings->fadeToColor = 0x0000;

    for(i = 0; i != 2; i++){
        overscanScreen[i] = new_screen();
        alloc_simple_screen(DEPTH8, bufWidth, vertResolution, overscanScreen[i]);
    }

    overscanSprite[0] = sprite_of_screen(winLeft, 0, overscanScreen[0]);
    attach_sprite_to_display_at_layer(overscanSprite[0], settings->d, 11);

    for(i = 1; i != 5; i++){
        overscanSprite[i] = sprite_of_screen(0, 0, overscanScreen[1]);
        attach_sprite_to_display_at_layer(overscanSprite[i], settings->d, 12);
    }

    // Bands start outside their edge
    overscanSprite[1]->y = -vertResolution;
    overscanSprite[2]->y = visibleLines;
    overscanSprite[3]->x = winLeft - bufWidth;
    overscanSprite[4]->x = winRight + 1;

    int overscanOffset[5] = {0,0,0,0,0};

//     TOMREGS->clut1[5] = (15<<11)|(15<<6)|(31);
    phrase *dataPtr1 = (phrase*)overscanScreen[0]->data;
    phrase *dataPtr2 = (phrase*)overscanScreen[1]->data;
    for(i = 0; i < ((bufWidth/8)*vertResolution); i++){
        *dataPtr1++ = 0x0505050505050505;
        *dataPtr2++ = 0x0101010101010101;
    }

    // In game width: we use black masks over the margins
    if(!fullWidth){
        maskScreen = new_screen();
        alloc_simple_screen(DEPTH8, 32, vertResolution, maskScreen);
        phrase *maskPtr = (phrase*)maskScreen->data;
        for(i = 0; i < ((32/8)*vertResolution); i++){
            *maskPtr++ = 0x0000000000000000;
        }
        maskSprite[0] = sprite_of_screen(-32, 0, maskScreen);
        maskSprite[1] = sprite_of_screen(320, 0, maskScreen);
        for(i = 0; i != 2; i++){
            maskSprite[i]->trans = 0;   // index 0 is transparent by default
            attach_sprite_to_display_at_layer(maskSprite[i], settings->d, 13);
        }
    }
    
    //text
    char charBuffer[3] = "00\0";
    
    for(i = 0; i != 5; i++){
        edgeTextBox[i] = newTextBox(" ", 160, 10, mainFont, 0, settings->d, 0, 0, 13, 1);
        edgeTextBox[i]->tbSprite->invisible = 0;
        edgeTextBox[i]->tbSprite->trans = 1;
    }
    
    int textVerticalOffset = settings->PALNTSC ? 0 : 20;
    
    updateLine(settings, mainFont, edgeTextBox[1], "Top Overscan:     00px", 104, 100 + textVerticalOffset, RED);
    updateLine(settings, mainFont, edgeTextBox[2], "Bottom Overscan:  00px", 104, 110 + textVerticalOffset, WHITE);
    updateLine(settings, mainFont, edgeTextBox[3], "Left Overscan:    00px", 104, 120 + textVerticalOffset, WHITE);
    updateLine(settings, mainFont, edgeTextBox[4], "Right Overscan:   00px", 104, 130 + textVerticalOffset, WHITE);
    
    //visual text lines init
    for(i = 1; i != 5; i++){
        itostring(charBuffer, (int)overscanOffset[i], 10);
        strncpy((char*)edgeTextBox[i]->text+18, charBuffer, 2);
        updateLine(settings, mainFont, edgeTextBox[i], '\0', 999999, 999999, i < 2 ? RED : WHITE);
    }
    
    hide_or_show_display_layer_range(settings->d, 1, 3, 15);
    
    palWarning();

    if(!fullWidth && !settings->overscanNote){
        settings->overscanNote = 1;
        DrawMessage("NOTE", settings->PALNTSC ? "You can draw 31 more pixels horizontally by enabling Full width in Options." : "You can draw 24 more pixels horizontally by enabling Full width in Options.");
    }
    
    while(1){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        
        if(redraw){
            
            //move overscan edges
            //check boundries
            for(i = 1; i != 5; i++){
                int max = 0;
                int min = 0;
                
                if(edgeSelection == 1 || edgeSelection == 3){
                    max = 99;
                    min = 0;
                }
                if(edgeSelection == 2 || edgeSelection == 4){
                    max = 0;
                    min = -99;
                }
                if(overscanOffset[edgeSelection] < min){
                    overscanOffset[edgeSelection] = min;
                }
                if(overscanOffset[edgeSelection] > max){
                    overscanOffset[edgeSelection] = max;
                }
            }
            //top
            if(edgeSelection == 1 || edgeSelection == 0){
                overscanSprite[1]->y = -vertResolution + overscanOffset[1];
            }
            //bottom
            if(edgeSelection == 2 || edgeSelection == 0){
                overscanSprite[2]->y = visibleLines + overscanOffset[2];
            }
            //left
            if(edgeSelection == 3 || edgeSelection == 0){
                overscanSprite[3]->x = winLeft - bufWidth + overscanOffset[3];
            }
            //right
            if(edgeSelection == 4 || edgeSelection == 0){
                overscanSprite[4]->x = winRight + 1 + overscanOffset[4];
            }
            
            //redraw text
            if(edgeSelection == 0){
                edgeSelection = 1;
                for(i = 1; i != 5; i++){
                    itostring(charBuffer, abs((int)overscanOffset[i]), 10);
                    strncpy((char*)edgeTextBox[i]->text+18, charBuffer, 2);
                    updateLine(settings, mainFont, edgeTextBox[i], '\0', 999999, 999999, RED);
                }
                //delay to show reset
                for(i = 0; i != 15; i++){
                    vsync();
                }
                updateLine(settings, mainFont, edgeTextBox[1], '\0', 999999, 999999, RED);
                updateLine(settings, mainFont, edgeTextBox[2], '\0', 999999, 999999, WHITE);
                updateLine(settings, mainFont, edgeTextBox[3], '\0', 999999, 999999, WHITE);
                updateLine(settings, mainFont, edgeTextBox[4], '\0', 999999, 999999, WHITE);
            }
            
            else{
                if(edgeSelectionOld != edgeSelection){
                    updateLine(settings, mainFont, edgeTextBox[edgeSelectionOld], '\0', 999999, 999999, WHITE);
                    updateLine(settings, mainFont, edgeTextBox[edgeSelection], '\0', 999999, 999999, RED);
                    edgeSelectionOld = edgeSelection;
                }
                
                itostring(charBuffer, abs((int)overscanOffset[edgeSelection]), 10);
                strncpy((char*)edgeTextBox[edgeSelection]->text+18, charBuffer, 2);
                updateLine(settings, mainFont, edgeTextBox[edgeSelection], '\0', 999999, 999999, RED);
            }
            
            redraw = 0;
        }
        
        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            DrawHelp(HELP_OVERSCAN);
        }
        
        //edge selection
        if((settings->joy1 & JOYPAD_A) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            edgeSelectionOld = edgeSelection;
            if((edgeSelection + 1) != 5){
                edgeSelection++;
            }
            else{
                edgeSelection = 1;
            }
            redraw = 1;
        }
        
        if((settings->joy1 & JOYPAD_B) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            edgeSelectionOld = edgeSelection;
            if((edgeSelection - 1) != 0){
                edgeSelection--;
            }
            else{
                edgeSelection = 4;
            }
            redraw = 1;
        }
        
        if((settings->joy1 & JOYPAD_C) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            edgeSelection = 0;
            for(i = 1; i != 5; i++){
                overscanOffset[i] = 0;
            }
            redraw = 1;
        }
        
        //edge movement
        if(edgeSelection == 1 || edgeSelection == 2){
            if((settings->joy1 & JOYPAD_UP) && settings->controllerLock == 0){
                settings->controllerLock = 1;
                overscanOffset[edgeSelection]--;
                redraw = 1;
            }
            
            if((settings->joy1 & JOYPAD_DOWN) && settings->controllerLock == 0){
                settings->controllerLock = 1;
                overscanOffset[edgeSelection]++;
                redraw = 1;
            }
        }
        
        if(edgeSelection == 3 || edgeSelection == 4){
            if((settings->joy1 & JOYPAD_LEFT) && settings->controllerLock == 0){
                settings->controllerLock = 1;
                overscanOffset[edgeSelection]--;
                redraw = 1;
            }
            
            if((settings->joy1 & JOYPAD_RIGHT) && settings->controllerLock == 0){
                settings->controllerLock = 1;
                overscanOffset[edgeSelection]++;
                redraw = 1;
            }
        }
        
        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            break;
        }
        
    }
    
    hide_or_show_display_layer_range(settings->d, 0, 3, 15);
    
    for(i = 0; i != 5; i++){
        edgeTextBox[i] = freeTextBox(edgeTextBox[i]);
    }
    
    for(i = 0; i != 5; i++){
        overscanSprite[i]->invisible = 1;
        detach_sprite_from_display(overscanSprite[i]);
        free(overscanSprite[i]);
    }
    
    for(i = 0; i != 2; i++){
        free(overscanScreen[i]->data);
        free(overscanScreen[i]);
    }

    if(maskScreen != NULL){
        for(i = 0; i != 2; i++){
            maskSprite[i]->invisible = 1;
            detach_sprite_from_display(maskSprite[i]);
            free(maskSprite[i]);
        }
        free(maskScreen->data);
        free(maskScreen);
    }

};

void DrawConvergence(){
    
    int selection = 0;
    int redraw = 1;
    int exit = 0;
    
    settings->fadeToColor = 0x0000;

    convergenceData = NULL;
    convergenceSprite = NULL;

    //load pallette
    memcpy((void*)TOMREGS->clut1, &sonicPal, 128);
    
    while(!exit){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();

        if(redraw){

            hide_or_show_display_layer_range(settings->d, 0, 3, 15);

            //unload current asset
            if(convergenceData != NULL){
                detach_sprite_from_display(convergenceSprite);
                free(convergenceSprite);
                free(convergenceData);
            }

            if(selection != 5){
                convergenceData = malloc(sizeof(uint8_t) * ((320 * 288) * 1) );
            }

            switch(selection){

                case 0:
                    lz77_unpack(gpu_addr, &convergGrid, (uint8_t*)convergenceData);
                break;

                case 1:
                    lz77_unpack(gpu_addr, &convergColorsBl, (uint8_t*)convergenceData);
                break;

                case 2:
                    lz77_unpack(gpu_addr, &convergColors, (uint8_t*)convergenceData);
                break;

                case 3:
                    lz77_unpack(gpu_addr, &convergCross, (uint8_t*)convergenceData);
                break;

                case 4:
                    lz77_unpack(gpu_addr, &convergDots, (uint8_t*)convergenceData);
                break;

                case 5:
                    exit = 1;
                break;

            }

            if(selection != 5){
                convergenceSprite = new_sprite(320, 288, 0, 0, DEPTH8, convergenceData);
                attach_sprite_to_display_at_layer(convergenceSprite, settings->d, 13);
                hide_or_show_display_layer_range(settings->d, 1, 3, 15);
            }

            redraw = 0;

        }

        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            DrawHelp(HELP_CONVERGENCE);
        }

        if((settings->joy1 & JOYPAD_A) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            if((selection + 1) < 5){
                selection++;
            }
            else{
                selection = 0;
            }
            redraw = 1;
        }

        if((settings->joy1 & JOYPAD_B) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            if((selection - 1) > -1){
                selection--;
            }
            else{
                selection = 4;
            }
            redraw = 1;
        }

        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            selection = 5;
            redraw = 1;
        }
        
    }
    
    hide_or_show_display_layer_range(settings->d, 0, 3, 15);
    
};

// HCFR standard selector. Returns -1 when closed
int selectHCFRStandard(int current){

    int i = 0;
    char *names[HCFR_TYPES];

    for(i = 0; i != HCFR_TYPES; i++)
        names[i] = (char*)hcfr_data[i].name;

    return DrawFloatMenu("Select Standard", names, HCFR_TYPES, current, HELP_HCFR);

};

// Color window and label, a third of the screen as in the other versions
void drawHCFRColor(uint32_t *p, int type, int num){

    int x = 0, y = 0;
    char label[40];
    const HCFR_DATA *c = &hcfr_data[type].data[num];
    uint32_t *line = p + 80 * 320;
    int values[3] = {c->r, c->g, c->b};
    char *t = label;
    const char *n = c->name;

    for(x = 107; x != 213; x++)
        line[x] = PIX24(c->r, c->g, c->b);
    for(y = 1; y != 80; y++)
        blitmove(line, line + y * 320, 320 * 4);

    // "name rrr,ggg,bbb"
    while(*n)
        *t++ = *n++;
    *t++ = ' ';
    for(x = 0; x != 3; x++){
        *t++ = '0' + values[x] / 100;
        *t++ = '0' + values[x] / 10 % 10;
        *t++ = '0' + values[x] % 10;
        *t++ = x != 2 ? ',' : '\0';
    }

    blitset(p + 168 * 320, 0, 320 * 10 * 4);
    drawText24(p, (320 - textWidth(label)) / 2, 169, label, PIX24(127, 127, 127));

};

void DrawHCFR(){

    int type = 0;
    int num = 0;
    int redraw = 1;
    int exit = 0;
    screen *hcfrScreen = NULL;
    sprite *hcfrSprite = NULL;
    uint32_t *p = NULL;

    type = selectHCFRStandard(0);
    if(type < 0)
        return;

    hcfrScreen = new_screen();
    alloc_simple_screen(DEPTH32, 320, 240, hcfrScreen);
    p = (uint32_t*)hcfrScreen->data;
    blitset(p, 0, 320 * 240 * 4);

    hcfrSprite = sprite_of_screen(RGB24_X, settings->PALOffset, hcfrScreen);
    hcfrSprite->trans = 0;
    hcfrSprite->invisible = 1;
    attach_sprite_to_display_at_layer(hcfrSprite, settings->d, 13);

    settings->fadeToColor = 0x0000;
    TOMREGS->bg = 0x0000;
    hide_or_show_display_layer_range(settings->d, 0, 0, 2);
    hide_or_show_display_layer_range(settings->d, 1, 3, 13);
    setRGB24(1);
    hcfrSprite->invisible = 0;

    while(!exit){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();

        if(redraw){
            drawHCFRColor(p, type, num);
            redraw = 0;
        }

        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(((settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            hcfrSprite->invisible = 1;
            setRGB24(0);
            DrawHelp(HELP_HCFR);
            setRGB24(1);
            hcfrSprite->invisible = 0;
        }

        if((settings->joy1 & JOYPAD_LEFT) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            if(num > 0){
                num--;
                redraw = 1;
            }
        }

        if((settings->joy1 & (JOYPAD_RIGHT | JOYPAD_A)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            if(num < HCFR_LEN){
                num++;
                redraw = 1;
            }
        }

        if((settings->joy1 & JOYPAD_B) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            num = 0;
            redraw = 1;
        }

        if((settings->joy1 & JOYPAD_C) && settings->controllerLock == 0){
            int newType = 0;

            settings->controllerLock = 1;
            hcfrSprite->invisible = 1;
            setRGB24(0);
            newType = selectHCFRStandard(type);
            if(newType >= 0 && newType != type){
                type = newType;
                num = 0;
            }
            redraw = 1;
            setRGB24(1);
            hcfrSprite->invisible = 0;
        }

        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            exit = 1;
        }
    }

    hcfrSprite->invisible = 1;
    setRGB24(0);
    hide_or_show_display_layer_range(settings->d, 0, 3, 15);

    detach_sprite_from_display(hcfrSprite);
    free(hcfrSprite);
    free(hcfrScreen->data);
    free(hcfrScreen);

};
