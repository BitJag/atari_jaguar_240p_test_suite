#include "./common_assets.h"

void DrawMessage(char *title, char *text);

globalSettings *initGlobalSettings(){
    
    int i = 0;
    
    globalSettings *s = malloc(sizeof(globalSettings));
    
    s->d = NULL;
#ifdef FORCE_PAL
    s->PALNTSC = 0;
#else
    s->PALNTSC = (JERRYREGS->joy2 & 0x10)>>4; //PAL/NTSC check - PAL = 0, NTSC = 1
#endif
    s->PALOffset = (s->PALNTSC ? 0 : 24);
    s->fullWidth = 0;
    s->interlaced = 0;
    s->overscanNote = 0;
    s->palWarned = 0;

    
    s->j_state = malloc(sizeof(joypad_state));
    s->joy1 = 0;
    s->controllerDelayCounter = 7;
    s->controllerLock = 0;
    s->scrollLock = 20;
    
    //menus' last position
    s->menuState = 1;
    s->menuStateOld = s->menuState;
    s->screenSaversMenuState = 0;
    
    //bg color fade
    s->fadeToColor = 0xF800;
    s->currentFadeColor = 0x0000;
    s->fadeDelayCounter = 12;
    s->fadeColorSlotID = 0;
    s->fadeColorSlotCounter = 90;
    
    s->teamTap1 = 0; //0 - no team tap, 1 - yes team tap
    s->teamTap2 = 0; //0 - no team tap, 1 - yes team tap
    
    for(i = 0; i != 20; i++){
        uint16_t red = (rand()%19+6) << 11;
        uint16_t blue = (rand()%12) << 6;
        uint16_t green = rand()%16;
        s->bgColorClut[i] = red | blue | green;
    }
        //init text lines
    s->linePos = 0;
    s->lineXOffset = 38;
    s->lineYOffset = 54 + s->PALOffset;
    s->lineHeight = 9;
    
    return s;
    
};

void fadeBGColor(globalSettings *s, int speed){
    
    int fadeDelayCounter = s->fadeDelayCounter;
    uint16_t currentColor = s->currentFadeColor;
    
    uint16_t sourceRed, sourceBlue, sourceGreen = 0x0000;
    uint16_t destRed, destBlue, destGreen = 0x0000;
    int redVec = 0;
    int blueVec = 0;
    int greenVec = 0;
    
    if(fadeDelayCounter == 0){
    
        //separate color values mask the bits
        //current color
        //red
        sourceRed = currentColor & 0xF800;
        sourceRed >>= 11;
        //blue
        sourceBlue = currentColor & 0x7C0;
        sourceBlue >>= 6;
        //green
        sourceGreen = currentColor & 0x003F;
        
        //color we wish to go to
        //red
        destRed = s->fadeToColor & 0xF800;
        destRed >>= 11;
        //blue
        destBlue = s->fadeToColor & 0x7C0;
        destBlue >>= 6;
        //green
        destGreen = s->fadeToColor & 0x003F;
        
        //set fade vector for each chaneel (up or down)
        if(sourceRed < destRed){
            redVec = 1;
        }
        else if(sourceRed > destRed){
            redVec = -1;
        }
        else{
            //leave at zero
        }
        
        if(sourceBlue < destBlue){
            blueVec = 1;
        }
        else if(sourceBlue > destBlue){
            blueVec = -1;
        }
        else{
            //leave at zero
        }
        
        if(sourceGreen < destGreen){
            greenVec = 1;
        }
        else if(sourceGreen > destGreen){
            greenVec = -1;
        }
        else{
            //leave at zero
        }
        
        //adjust red value
        if(redVec != 0){
            int overflowCheck = 0;
            overflowCheck = (int)sourceRed + (speed * redVec);
            if((redVec > 0 && overflowCheck > (int)destRed) || (redVec < 0 && overflowCheck < (int)destRed)){
                sourceRed = destRed;
            }
            else{
                if(redVec > 0){
                    sourceRed += (uint16_t)(speed);
                }
                else if(redVec < 0){
                    sourceRed -= (uint16_t)(speed);
                }
            }
        }
        
        //adjust blue value
        if(blueVec != 0){
            int overflowCheck = 0;
            overflowCheck = (int)sourceBlue + (speed * blueVec);
            if((blueVec > 0 && overflowCheck > (int)destBlue) || (blueVec < 0 && overflowCheck < (int)destBlue)){
                sourceBlue = destBlue;
            }
            else{
                if(blueVec > 0){
                    sourceBlue += (uint16_t)(speed);
                }
                else if(blueVec < 0){
                    sourceBlue -= (uint16_t)(speed);
                }
            }
        }
        
        //adjust green value
        if(greenVec != 0){
            int overflowCheck = 0;
            overflowCheck = (int)sourceGreen + (speed * greenVec);
            if((greenVec > 0 && overflowCheck > (int)destGreen) || (greenVec < 0 && overflowCheck < (int)destGreen)){
                sourceGreen = destGreen;
            }
            else{
                if(greenVec > 0){
                    sourceGreen += (uint16_t)(speed);
                }
                else if(greenVec < 0){
                    sourceGreen -= (uint16_t)(speed);
                }
            }
        }
        
        sourceRed <<= 11;
        sourceBlue <<= 6;
        s->currentFadeColor = sourceRed | sourceBlue | sourceGreen;
        TOMREGS->bg = s->currentFadeColor;
        
        fadeDelayCounter = 3;
     
    }
    
    else{
        fadeDelayCounter--;
    }
    
     s->fadeDelayCounter = fadeDelayCounter;
    
};

void rollingFade(globalSettings *s, int maxColorsToFade){
    
    int delayCounter = s->fadeColorSlotCounter;
    int currentSlotID = s->fadeColorSlotID;
    
    if(delayCounter > 0){
        delayCounter--;
    }
    
    else{
        
        if((currentSlotID + 1) == maxColorsToFade){
            currentSlotID = 0;
        }
        else{
            currentSlotID++;
        }
        
        delayCounter = 120;
        s->fadeToColor = s->bgColorClut[currentSlotID];
    }
    
    s->fadeColorSlotCounter = delayCounter;
    s->fadeColorSlotID = currentSlotID;
    
};

void resetAllLines(){
    int i = 0;
    
    for(i = 0; i != LINESOFTEXT; i++){
        updateLine(settings, mainFont, lineTextBox[i], " ", settings->lineXOffset, setLineYPos(i), WHITE);
    }
};

void updateLine(globalSettings *s, font *fontStruct, textBox *tb, char *text, int xPos, int yPos, int color){
    
    //update text
    if(text != '\0'){
        free(tb->text);
        tb->char_count = (int)strlen(text);
        tb->text = malloc(sizeof(char) * (tb->char_count + 1));
        strncpy(tb->text, text, tb->char_count);  
        tb->text[tb->char_count] = '\0';
    }
    
    //update sprite position
    if(xPos < 8192){
        tb->tbSprite->x = xPos;
    }
    if(yPos < 8192){
        tb->tbSprite->y = yPos;
    }
    
    //update color
    if(color == 1){
        fontStruct->graphic->data = fontMapWhiteData;
    }
    if(color == 2){
        fontStruct->graphic->data = fontMapGreenData;
    }
    if(color == 3){
        fontStruct->graphic->data = fontMapRedData;
    }
    if(color == 4){
        fontStruct->graphic->data = fontMapGreyData;
    }
    
    updateTextBox(tb);
    
};

int setLineYPos(int lineNumber){
    return (lineNumber * settings->lineHeight) + settings->lineYOffset;
};

void hide_or_show_display_layer_range(display *d, int hideShow, int first, int last){
    
    int i = 0;
    int firstLayer = first;
    int lastLayer = last;
    
    if(firstLayer < 0){
        firstLayer = 0;
    }
    if(lastLayer > 15){
        firstLayer = 15;
    }
    
    for(i = firstLayer; i != (lastLayer + 1); i++){
        if(hideShow == 0){
            hide_display_layer(d, i);
        }
        if(hideShow == 1){
            show_display_layer(d, i);
        }
    }
    
    vsync();
    
};


void reset_position_of_display_layer_range(display *d, int first, int last){

    int i = 0;

    if(first > last){
        first = last - 1;
    }
    if(first < 0){
        first = 0;
    }
    if(last > 15){
        last = 15;
    }

    for(i = first; i < (last + 1); i++){
        move_display_layer(d, i, 0, 0);
    }

};

void loadSDBlinkData(){

    SDBlinkData[0] = malloc(sizeof(uint8_t) * (32 * 8 * 2));
    SDBlinkData[1] = malloc(sizeof(uint8_t) * (32 * 8 * 2));
    lz77_unpack(gpu_addr, &SDBlink1, (uint8_t*)SDBlinkData[0]);
    lz77_unpack(gpu_addr, &SDBlink2, (uint8_t*)SDBlinkData[1]);

};

SDBlink *newSDBlink(sprite *sd, int layer){

    SDBlink *b = malloc(sizeof(SDBlink));

    b->sd = sd;
    b->counter = 0;
    b->blinking = 0;
    b->eyes = new_sprite(32, 8, sd->x + 16, sd->y + 32, DEPTH16, SDBlinkData[0]);
    b->eyes->invisible = 1;
    attach_sprite_to_display_at_layer(b->eyes, settings->d, layer);

    return b;

};

void updateSDBlink(SDBlink *b){

    b->eyes->x = b->sd->x + 16;
    b->eyes->y = b->sd->y + 32;

    b->counter++;
    if(b->counter > 230){
        if(!b->blinking){
            if(rand() % 100 < 2){
                b->blinking = 1;
                b->counter = 230;
                b->eyes->data = SDBlinkData[0];
            }
        }
        else{
            if(b->counter == 232)
                b->eyes->data = SDBlinkData[1];

            if(b->counter == 234)
                b->eyes->data = SDBlinkData[0];

            if(b->counter >= 238){
                b->counter = 0;
                b->blinking = 0;
            }
        }
    }

    b->eyes->invisible = !b->blinking || b->sd->invisible;

};

SDBlink *freeSDBlink(SDBlink *b){

    b->eyes->invisible = 1;
    detach_sprite_from_display(b->eyes);
    free(b->eyes);
    free(b);

    return NULL;

};

// Waits until VC wraps to the top of the next field
void waitFieldTop(){

    while((TOMREGS->vc & 0x7FF) < 500);
    while((TOMREGS->vc & 0x7FF) >= 500);

};

// For 480i VP + 1 is the half lines per field, odd for interlaced.
// A 480i field ends mid-line so 240p can come back with its lines on odd half lines.
// The redraw uses VC below VDB + 2
void setInterlaced(int interlaced){

    op_branch_object ob3 = settings->d->h.ob3;
    unsigned short int count = 0;
    int vp = settings->PALNTSC ? 523 : 623;

    settings->interlaced = interlaced;

    ob3.cc = O_BRGT;
    ob3.ypos = a_vdb + 2;

    settings->d->h.ob3 = ob3;
    TOMREGS->vp = interlaced ? vp + 1 : vp;
    
    if(!interlaced) {
        count = vblCounter;
        waitFieldTop();
        waitFieldTop();
        if(vblCounter == count){    
            TOMREGS->vp = vp + 1;
            waitFieldTop();
            TOMREGS->vp = vp;
        }
    }
    
};

char *regionLabel(){

    if(settings->PALNTSC)
        return settings->interlaced ? "NTSC 320x480i" : "NTSC 320x240p";

    return settings->interlaced ? "PAL 320x576i" : "PAL 320x288p";

};

// Only 32-bit objects display in 24-bit mode, and only those in 16-bit:
// hide them before calling, the second vsync lets the hidden list show first
void setRGB24(int on){

    vsync();
    vsync();
    TOMREGS->vmode = (on ? RGB24 : RGB16)|CSYNC|BGEN|PWIDTH4|VIDEN;

};

int textWidth(char *text){

    int width = 0;

    while(*text)
        width += mainFont->char_widths[*text++ - 32] + mainFont->kerning;

    return width;

};

// Draws text into a 320 pixel wide 32-bit buffer, with the glyphs of the main font
void drawText24(uint32_t *buf, int x, int y, char *text, uint32_t color){

    int i = 0, j = 0;
    uint8_t *glyphs = (uint8_t*)fontMapWhiteData;

    while(*text){
        int c = *text++ - 32;
        uint8_t *src = glyphs + mainFont->char_offsets[c];

        for(j = 0; j < 8; j++)
            for(i = 0; i < mainFont->char_widths[c]; i++)
                if(src[j * 512 + i] && x + i >= 0 && x + i < 320)
                    buf[(y + j) * 320 + x + i] = color;

        x += mainFont->char_widths[c] + mainFont->kerning;
    }

};

// PAL was measured on an NTSC console with forced PAL timing (make pal), using the
// boot ROM's PAL timing and crt0's PAL window, as a PAL console does. Shown once
// per session so PAL owners can report what they see
void palWarning(){

    if(settings->PALNTSC || settings->palWarned)
        return;

    settings->palWarned = 1;
    DrawMessage("WARNING", "PAL was measured on an NTSC Jaguar running PAL timing, not on a PAL Jaguar. Please report how it looks on yours at:^  https://jagcorner.com/240p-test-suite");

};

#ifdef FORCE_PAL
// Timing from the boot ROM's PAL table, the display window as crt0 sets it for PAL
void forcePAL(){

    uint16_t width = 1381, mid = 843, height = 287, vmid = 322;
    uint16_t hdb = mid - width / 2 + 4;
    uint16_t hde = (width / 2 - 1) | 0x400;

    TOMREGS->hp = 850;
    TOMREGS->hbb = 1711;
    TOMREGS->hbe = 158;
    TOMREGS->hs = 1749;
    TOMREGS->hvs = 601;
    TOMREGS->heq = 787;
    TOMREGS->vp = 623;
    TOMREGS->vee = 6;
    TOMREGS->vbe = 34;
    TOMREGS->vbb = 600;
    TOMREGS->veb = 613;
    TOMREGS->vs = 618;

    // crt0's values live in RAM, its header only declares them const
    *(uint16_t*)&a_hdb = hdb;
    *(uint16_t*)&a_hde = hde;
    *(uint16_t*)&a_vdb = vmid - height;
    *(uint16_t*)&a_vde = vmid + height;
    *(uint16_t*)&video_width = width;
    *(uint16_t*)&video_height = height;
    *(uint16_t*)&vblPerSec = 50;

    TOMREGS->hdb1 = hdb;
    TOMREGS->hdb2 = hdb;
    TOMREGS->hde = hde;
    TOMREGS->vdb = a_vdb;
    TOMREGS->vde = a_vde;

};
#endif
