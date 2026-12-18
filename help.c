#include "./help.h"

void DrawHelp(int option){
    
    int i = 0;
    int exit = 0;
    int redraw = 1;
    int page = 0;
    int totalPages = 1;
    
    hide_or_show_display_layer_range(settings->d, 0, 14, 15);
    
    //add background for help screen
    helpData = malloc(sizeof(uint8_t) * 280 * 198 * 2);
    lz77_unpack(gpu_addr, &help, (uint8_t*)helpData);
    helpSprite = new_sprite(280, 198, 20, 22 + settings->PALOffset, DEPTH16, helpData);
    attach_sprite_to_display_at_layer(helpSprite, settings->d, 14);
    
    //init textBoxes
    //about 41~42 characters per line
    for(i = 0 ; i != HELPTOTALLINES; i++){
        helpLineTextBox[i] = newTextBox("       ", 320, 9, mainFont, 0, settings->d, helpSprite->x + 10, helpSprite->y + 25 + (i * 9), 15, 1);
    }
    //set line positions for consitent text
    updateLine(settings, mainFont, helpLineTextBox[0], "        ", helpSprite->x + 40, helpSprite->y + 23, GREEN);
    updateLine(settings, mainFont, helpLineTextBox[1], "        ", helpSprite->x + 196, helpSprite->y + 170, WHITE);
    updateLine(settings, mainFont, helpLineTextBox[2], "Press Option to Exit Help", helpSprite->x + 64, helpSprite->y + 182, WHITE);
    
    //Used for the actual informational text
    helpTextBox = newTextBox("       ", 256, 320, mainFont, 0, settings->d, helpSprite->x + 10, helpSprite->y + 25 + (2 * 9), 15, 1);
    
    //set total pages depending on help screen
    switch(option){
        
        case HELP_GRID:
        case HELP_BLEED:
        case HELP_IRE:
        case HELP_601CB:
        case HELP_SHARPNESS:
        case HELP_OVERSCAN:
        case HELP_CHECK:
        case HELP_WHITE:
        case HELP_GRAY:
        case HELP_SMPTE:
        case HELP_VSCROLL:
        case HELP_LED:
        case HELP_SHADOW:
        case HELP_CONVERGENCE:
        case HELP_STRIPED:
        case HELP_SOUND:
        case HELP_MDFOURIER:
        case HELP_PHASE:
        case HELP_DISAPPEAR:	
        case HELP_ALTERNATE:
        case HELP_AUDIOSYNC:
        case HELP_MEMVIEW:
        case HELP_CONTROLLER:
        case HELP_ROMS:
        case HELP_DSPRAM:
            totalPages = 1;
        break;

        case HELP_BARS:
        case HELP_GENERAL:
        case HELP_STRIPES:
        case HELP_MANUALLAG:
        case HELP_HSCROLL:
        case HELP_LAG:
            totalPages = 2;
        break;
        
        case HELP_PLUGE:
        case HELP_MONOSCOPE:
            totalPages = 3;
        break;

        case HELP_HCFR:
            totalPages = 4;
        break;
        
    };
    
    while(!exit){

        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        
        if(redraw){
            
            hide_or_show_display_layer_range(settings->d, 0, 15, 15);
            resetHelpLines();
            
            switch(option){


                case HELP_GENERAL:

                    switch(page){

                        case 0:
                            helpTitle("HELP GENERAL (1/2)");
                            
                            updateLine(settings, mainFont, helpTextBox, "The 240p Test Suite was designed with two goals in mind:^^1) Evalute 240p signals on TV sets and video procesors; and...^^2) provide calibration patterns from a game console to help in properly calibrating the display black, white and color levels.^^Help is available everywhere by pressing DOWN + OPTION.", 999999, 999999, WHITE);
                            textRangeColorChange(helpTextBox, 291, 13, WHITE, GREEN);

                            updateLine(settings, mainFont, helpLineTextBox[1], "Continued...", 999999, 999999, WHITE);

                            break;

                        case 1:
                            helpTitle("HELP GENERAL (2/2)");
                            
                            updateLine(settings, mainFont, helpTextBox, "The Jaguar port of the 240p Test Suite is a work in progress. Some functionality is still missing. For more information about the current state of this software, visit:^  https://jagcorner.com/240p-test-suite^^More general information about the 240p Test Suite:^  https://junkerhq.net/240p  ", 999999, 999999, WHITE);
                            textRangeColorChange(helpTextBox, 171, 37, WHITE, GREEN);
                            textRangeColorChange(helpTextBox, 264, 25, WHITE, GREEN);

                        break;
                    }

                break;
           
                
                case HELP_PLUGE:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("PLUGE (1/3)");
                            
                            updateLine(settings, mainFont, helpTextBox, "NTSC levels require black to beat 7.5 IRE for video. This HW lowest is 6 IRE (6%), so using this value for general 240p use is not recommended.^^Of course using it as reference will work perfectly for games in this platform.^^In PAL - and console gaming in general - it is advized to use a value of 2 IRE as black.", 999999, 999999, WHITE);
                            
                            updateLine(settings, mainFont, helpLineTextBox[1], "Continued...", 999999, 999999, WHITE);
                        break;
                        
                        case 1:
                            helpTitle("PLUGE (2/3)");
                            
                            updateLine(settings, mainFont, helpTextBox, "The PLUGE pattern is used to help adjust the black level to a correct value.^^The inner bars on the sides are black at 6%, the outer at 12%. If these bars are not visible, adjust the \"brightness\" control until they are.^^You should lower it until they are not visible, and raise it until they show.", 999999, 999999, WHITE);
                            
                            updateLine(settings, mainFont, helpLineTextBox[1], "Continued...", 999999, 999999, WHITE);
                        break;
                        
                        case 2:
                            helpTitle("PLUGE (3/3)");
                            
                            updateLine(settings, mainFont, helpTextBox, "You can change to a contrast test with C.^^Within it A button changes palettes between the original highest and lowest values the hardware can display.", 999999, 999999, WHITE);
                        break;
                    }
                    
                break;
                
                case HELP_BARS:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("COLOR BARS (1/2)");
                            
                            updateLine(settings, mainFont, helpTextBox, "This pattern allows you to calibrate each color: Red, Green and BLUE; as well as White.^^Adjust the white level first, using the \"Contrast\" control on your TV set. Raise it until you cannot distinguish between the blocks under \"C\" and \"E\", and lower it slowly until you can clearly tell them apart.^^Do the same for each color.", 999999, 999999, WHITE);
                            
                            updateLine(settings, mainFont, helpLineTextBox[1], "Continued...", 999999, 999999, WHITE);
                        break;
                        
                        case 1:
                            helpTitle("COLOR BARS (2/2)");
                            
                            updateLine(settings, mainFont, helpTextBox, "Left and Right move from the regular bars to two 24-bit sets: Left shows Low, codes 1 to 31 near black, and Right shows High, codes 225 to 255 near white, one code per bar.^^C shows the regular bars over a grid.^^Blue ignores its lowest bit, so in Low and High its bars show in pairs.", 999999, 999999, WHITE);
                        break;
                    }
                    
                break;
                
                case HELP_GRID:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("GRID");
                    
                            if(settings->PALNTSC == 0){//PAL
                            
                                updateLine(settings, mainFont, helpTextBox, "This grid uses the full 320x240 PAL resolution.^^You can use it to verify that all the visible area is being displayed, and that there is no distortion present.^^The full active video signal can be filled with gray by pressing the 'A' button.", 999999, 999999, WHITE);
                            }
                            else{//NTSC
                            
                                updateLine(settings, mainFont, helpTextBox, "This grid uses the full 320x224 resolution.^^You can use it to verify that all the visible area is being displayed, and that there is no distortion present.^^The full active video signal can be filled with gray by pressing the 'A' button.", 999999, 999999, WHITE);
                            }
                        break;
                    }
                    
                break;
                
                case HELP_MONOSCOPE:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("MONOSCOPE (1/3)");
                            
                            updateLine(settings, mainFont, helpTextBox, "This pattern contains elements to calibrate multiple aspects of a CRT.^^Read your monitor's service manual to learn how, and use 'A' button to change IRE.^^Brightness Adjustment: Adjust convergence at low brightness (13/25 IRE). An overly bright pattern can mask convergence issues.", 999999, 999999, WHITE);
                            
                            updateLine(settings, mainFont, helpLineTextBox[1], "Continued...", 999999, 999999, WHITE);
                        break;
                        
                        case 1:
                            helpTitle("MONOSCOPE (2/3)");
                            
                            updateLine(settings, mainFont, helpTextBox, "Convergence: Use the center crosshair to check static (center of screen) convergence. Use the patterns at the sides to check dynamic (edge) convergence.^^Corners: After setting center and edge convergence, use magnets to adjust corner purity and geomentry.", 999999, 999999, WHITE);
                            
                            updateLine(settings, mainFont, helpLineTextBox[1], "Continued...", 999999, 999999, WHITE);
                        break;
                        
                        case 2:
                        
                            helpTitle("MONOSCOPE (3/3)");
                            
                            updateLine(settings, mainFont, helpTextBox, "Size and aspect ratio: If vertical and horizontal sizes are correct, the red squares in the pattern will be perfect squares. After setting H size, use the tape measure to adjust V size to match it.^^Linearity: the squares in each corner should get you started. Confirm your adjustment using the scroll tests.^^Designed by Keith Raney", 999999, 999999, WHITE);
                        break;
                    }
                    
                break;
                
                case HELP_BLEED:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("COLOR BLEED");
                            
                            updateLine(settings, mainFont, helpTextBox, "This pattern helps diagnose color bleed caused by unneeded color upsampling.^^You can toggle between certical bars and checkerboard with 'A'.", 999999, 999999, WHITE);
                        break;
                    }
                    
                break;
                
                case HELP_IRE:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("100 IRE");
                            
                            updateLine(settings, mainFont, helpTextBox, "This pattern shows a gray window from 0 to 90 IRE in steps of 10, and 97 IRE, the highest level this console outputs.^^Use A and B or Left and Right to change it.^^It uses 24-bit mode, with levels measured on hardware.", 999999, 999999, WHITE);        
                        break;
                    }
                    
                break;
                
                case HELP_601CB:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("601 COLORBARS");
                            
                            updateLine(settings, mainFont, helpTextBox, "You can use color filters or the blue only option in your display to confirm color balance.", 999999, 999999, WHITE);   
                        break;
                    }
                    
                break;
                
                case HELP_SHARPNESS:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("SHARPNESS");
                            
                            updateLine(settings, mainFont, helpTextBox, "You should set the sharpness of your CRT to a value that shows clean black and grey transitions with no white ghosting between.", 999999, 999999, WHITE);           
                        break;
                    }
                    
                break;
                
                case HELP_OVERSCAN:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("OVERSCAN");
                            
                            updateLine(settings, mainFont, helpTextBox, "With this pattern you can interactively find out the overscan in pixels of each edge in a display.^^Use the d-pad to move the overscan box for the selected edge until you see white, then go back one pixel. The resulting number is the amount of overscan in pixels in each direction.^^Use 'A' and 'B' to change selected edge.", 999999, 999999, WHITE);  
                        break;
                    }
                    
                break;
                
                case HELP_SMPTE:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("SMPTE COLOR BARS");
                            
                            updateLine(settings, mainFont, helpTextBox, "This pattern can be used to approximate for NTSC levels regarding contrast, brightness and colors.^^You can toggle between 75% and 100% SMPTE color bars with A. Of Course the percentages are relative to the console output.^^You can use color filters or the blue only option in your display to confirm color balance.^^This HW lowest black is ??????.", 999999, 999999, WHITE);    
                        break;
                    }
                    
                break;
                
                case HELP_GRAY:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("GRAY RAMP");
                            
                            updateLine(settings, mainFont, helpTextBox, "This gray ramp pattern can be used to check color balance.^^You should make sure the bars are gray, with no color bias.", 999999, 999999, WHITE); 
                        break;
                    }
                    
                break;
                
                case HELP_WHITE:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("WHITE SCREEN");
                            
                            updateLine(settings, mainFont, helpTextBox, "This pattern can be changed between white, black, red, green and blue screens with the 'A' and 'B' buttons.^^A custom color mode is available by pressing 'C' when on the white screen. Use left and right to select a color channel, and up and down to addjust the color channel.", 999999, 999999, WHITE);  
                        break;
                    }
                    
                break;
                
                case HELP_CHECK:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("CHECKERBOARD");
                            
                            updateLine(settings, mainFont, helpTextBox, "This pattern shows all the visible pixels in an alternating white and black grid array.^^You can toggle the pattern with button 'Up', or turn on auto-toggle each auto-toggle each frame with the 'A' button. A frame counter is also available with 'B'.", 999999, 999999, WHITE);  
                        break;
                    }
                    
                break;
                
                case HELP_SHADOW:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("DROP SHADOW TEST");
                            
                            updateLine(settings, mainFont, helpTextBox, "This is a crucial test for 240p. It displays a simple sprite shadow against a background, but the shadow is shown only on each other frame achieving a transparency effect.^^The user can toggle the frame used to draw the shadow with button 'A'. Backgrounds can be switched with the 'B' button and button 'C' toggles sprites.", 999999, 999999, WHITE);  
                        break;
                    }
                    
                break;
                
                case HELP_STRIPED:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("STRIPED SPRITE TEST");
                            
                            updateLine(settings, mainFont, helpTextBox, "There are deinterlacers out there that can display the drop shadows correctly and still interpret 240p as 480i. With a striped sprite it should be easy to tell if a processor tries to deinterlace (plus interpolate).^^You can change backgrounds with 'A'.", 999999, 999999, WHITE);  
                        break;
                    }
                    
                break;
                
                case HELP_STRIPES:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("HOR/VER STRIPES (1/2)");
                            
                            updateLine(settings, mainFont, helpTextBox, "You should see a pattern of lines, each one pixel in height starting with a white one.^^You can toggle the pattern with 'Up', or turn on auto-toggle each frame with the 'A' button. A frame counter is also available with 'B'.^^When auto-toggle is set, you should see the lines alternating rapidly.", 999999, 999999, WHITE);  
                            
                            updateLine(settings, mainFont, helpLineTextBox[1], "Continued...", 999999, 999999, WHITE);
                        break;
                        
                        case 1:
                            helpTitle("HOR/VER STRIPES (2/2)");
                            
                            updateLine(settings, mainFont, helpTextBox, "You can also display vertical bars by pressing 'LEFT'. That pattern will help you evaluate if the signal is not distorted horizontaly, since all lines should be one pixel wide.", 999999, 999999, WHITE);   
                        break;
                    }
                    
                break;
                
                case HELP_MANUALLAG:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("TIMING & REFLEX (1/2)");
                            
                            updateLine(settings, mainFont, helpTextBox, "The main intention is to show a changing pattern on the screen, which can be complemented with audio. This should show to some degree any lag when processing the signal.^^As an added feature, the user can click the 'A' button when the sprite is aligned with the one on the background, and the offset in frames from the actual intersection will be shown on scree, A 1khz tone will be played for 1 frame when pressed.", 999999, 999999, WHITE);   
                            
                            updateLine(settings, mainFont, helpLineTextBox[1], "Continued...", 999999, 999999, WHITE);
                        break;
                        
                        case 1:
                            helpTitle("TIMING & REFLEX (2/2)");
                            
                            updateLine(settings, mainFont, helpTextBox, "Button 'B' can be used to change the direction of the sprite.^^Evaluation is dependent on reflexes and/or rhythm more than anything. The visual and audio cues are the more revealing aspects which the user should consider, but the interactive factor can give an experienced player the hang of the system when testing via different connections.", 999999, 999999, WHITE);   
                        break;
                    }
                    
                break;
                
                case HELP_HSCROLL:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("SCROLL TEST (1/2)");
                            
                            updateLine(settings, mainFont, helpTextBox, "This test shows either a horizontal 320x224 background from sonic or a vertical 256x224 background from Kiki Kaikai.^^Speed can be caried with Up & Down and scrool direction with Left. The 'A' button stops the scroll and 'B' toggles between vertical and horizontal.", 999999, 999999, WHITE);                               
                            
                            updateLine(settings, mainFont, helpLineTextBox[1], "Continued...", 999999, 999999, WHITE);
                        break;
                        
                        case 1:
                            helpTitle("SCROLL TEST (2/2)");
                            
                            updateLine(settings, mainFont, helpTextBox, "This can be used to notice any drops in framerate, or pixel width inconsistencies.^^Sonic is a trademark of Sega Enterprises Ltd. Kiki Kaikai is a trademark of Taito.", 999999, 999999, WHITE); 
                        break;
                    }
                    
                break;
                
                case HELP_VSCROLL:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("GRID SCROLL TEST");
                            
                            updateLine(settings, mainFont, helpTextBox, "A grid is scrolled vertically or horizontally, which can be used to test linearity of the signal and how well the display or video processor copes with scrolling and framerate.^^'B' button can be used to toggle between horizontal and certical. while Up/Down regulates speed.^^'A' button stops the scroll and 'Left' changes direction.", 999999, 999999, WHITE); 
                        break;
                    }
                    
                break;
                
                case HELP_LED:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("BACKLIT TEST");
                            
                            updateLine(settings, mainFont, helpTextBox, "This test allows you to check how the display's backlit works when only a small array of pixels is shown.^^The user can move around the white pixel arrays with the d-pad, and change the size of the pixel array with 'A'. The 'B' button allows the user to hide the pixel array in order to alternate a fully black screen.", 999999, 999999, WHITE);  
                        break;
                    }
                    
                break;
                
                case HELP_LAG:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("LAG TEST (1/2)");
                            
                            updateLine(settings, mainFont, helpTextBox, "This test is designed to be used with two displays connected at the same time. One being a CRT, or a display with a known lag as reference, the other display to test.^^Using a camera, a picture should be taken of both screens at the same time. The picture will show the frame discrepancy between them.^^The circles in the bottom help determine the frame even when the numbers are blurry.", 999999, 999999, WHITE);                              
                            
                            updateLine(settings, mainFont, helpLineTextBox[1], "Continued...", 999999, 999999, WHITE);
                        break;
                        
                        case 1:
                            helpTitle("LAG TEST (2/2)");
                            
                            updateLine(settings, mainFont, helpTextBox, "You can splite the video signal and feed both displays.^^The vertical bars on the sides change color each frame to help when using LCD photos.^^Press A to start/stop, B to reset and C for Black & White test.", 999999, 999999, WHITE);        
                        break;
                    }
                    
                break;
                
                case HELP_CONVERGENCE:
                    
                    switch(page){
                        
                        case 0:
                            helpTitle("CONVERGENCE TESTS");
                            
                            updateLine(settings, mainFont, helpTextBox, "These are used to adjust color convergence in CRT displays.^^A and B buttons change the cross hatch pattern between lines, dots and crosses. Then to a color pattern for transition boundary check with and without a black border.", 999999, 999999, WHITE);   
                        break;
                    }
                    
                break;

                case HELP_AUDIOSYNC:

                    switch(page){

                        case 0:
                            helpTitle("AUDIO SYNC");

                            updateLine(settings, mainFont, helpTextBox, "This test flashes the whole screen white for 2 frames, along with a test tone.^^You can verify the sync between audio and video with recording equipment or specialized hardware.^^Press A to start or stop the test.", 999999, 999999, WHITE);
                        break;
                    }

                break;

                case HELP_MEMVIEW:

                    switch(page){

                        case 0:
                            helpTitle("MEMORY VIEWER");

                            updateLine(settings, mainFont, helpTextBox, "These screens show GPU RAM, DSP RAM or DRAM in hex, with the current address range on screen.^^Up and Down change the page. In DRAM, Up and Down move by 64KB and Left and Right by 512 bytes.", 999999, 999999, WHITE);
                        break;
                    }

                break;

                case HELP_CONTROLLER:

                    switch(page){

                        case 0:
                            helpTitle("CONTROLLER TEST");

                            updateLine(settings, mainFont, helpTextBox, "This test shows the buttons pressed on each connected controller, including a Team Tap.^^Press Left + Option to exit.", 999999, 999999, WHITE);
                        break;
                    }

                break;

                case HELP_ROMS:

                    switch(page){

                        case 0:
                            helpTitle("SYSTEM ROMS");

                            updateLine(settings, mainFont, helpTextBox, "This screen shows a CRC32 of the boot ROM and of Jerry's waveform ROM. Known values show their name in green.^^The console can only read one byte in four of the boot ROM, so its CRC differs from a full dump. Emulators can read it whole.", 999999, 999999, WHITE);
                        break;
                    }

                break;

                case HELP_DSPRAM:

                    switch(page){

                        case 0:
                            helpTitle("DSP RAM TEST");

                            updateLine(settings, mainFont, helpTextBox, "This test writes 0xFFFFFFFF, 0x55555555, 0xAAAAAAAA and 0x00000000 over the 8KB of Jerry's DSP RAM and reads each one back.^^The sound driver runs on the DSP, so it is stopped during the test and started again after.^^Press A to run the test again.", 999999, 999999, WHITE);
                        break;
                    }

                break;

                case HELP_ALTERNATE:

                    switch(page){

                        case 0:
                            helpTitle("ALTERNATE 240p/480i");

                            updateLine(settings, mainFont, helpTextBox, "Some devices have a delay when the source changes between resolutions, which happens in some games. This test allows to time that delay manually.^^Press A to switch the resolution; press it again when you are able to see the screen back in your display.", 999999, 999999, WHITE);
                        break;
                    }

                break;

                case HELP_DISAPPEAR:

                    switch(page){

                        case 0:
                            helpTitle("DISAPPEARING LOGO");

                            updateLine(settings, mainFont, helpTextBox, "This test allows you to use a slow motion camera to measure how long it takes from pressing A to when the logo disappears.^^You can also use a photodiode and press C, which turns the whole back to white for 2 frames.", 999999, 999999, WHITE);
                        break;
                    }

                break;

                case HELP_PHASE:

                    switch(page){

                        case 0:
                            helpTitle("PHASE CHECK");

                            updateLine(settings, mainFont, helpTextBox, "This test allows you to check phase alignment in upscalers.^^Press left or right to move, A to reset and B for a checkerboard background.^^Designed by FirebrandX.", 999999, 999999, WHITE);
                            textRangeColorChange(helpTextBox, 151, 10, WHITE, GREEN);
                        break;
                    }

                break;

                case HELP_MDFOURIER:

                    switch(page){

                        case 0:
                            helpTitle("MDFOURIER");

                            updateLine(settings, mainFont, helpTextBox, "Press A to play the test tones, any button stops them. The sequence lasts about 34 seconds.^^Record it with your audio card and use the software at:^  https://junkerhq.net/MDFourier^^It generates plots with the audio signature of this system, that can be compared to others.", 999999, 999999, WHITE);
                            textRangeColorChange(helpTextBox, 151, 30, WHITE, GREEN);
                        break;
                    }

                break;

                case HELP_HCFR:

                    switch(page){

                        case 0:
                            helpTitle("HCFR PATTERNS (1/4)");

                            updateLine(settings, mainFont, helpTextBox, "The HCFR Colormeter software profiles and calibrates displays with a pattern generator and a colorimeter.^^It shows Delta E values, chromaticity diagrams and gamma curves to help you adjust your display:^  https://sourceforge.net/p/hcfr/wiki/Home/", 999999, 999999, WHITE);
                            textRangeColorChange(helpTextBox, 206, 41, WHITE, GREEN);

                            updateLine(settings, mainFont, helpLineTextBox[1], "Continued...", 999999, 999999, WHITE);
                        break;

                        case 1:
                            helpTitle("HCFR PATTERNS (2/4)");

                            updateLine(settings, mainFont, helpTextBox, "In HCFR click File -> New, select DVD Manual as the generator and your colorimeter, and click OK.^^In Advanced -> Preferences, General tab, set \"Colors to add when measuring primaries and secondaries\" to White.", 999999, 999999, WHITE);

                            updateLine(settings, mainFont, helpLineTextBox[1], "Continued...", 999999, 999999, WHITE);
                        break;

                        case 2:
                            helpTitle("HCFR PATTERNS (3/4)");

                            updateLine(settings, mainFont, helpTextBox, "In the References tab choose REC601 for NTSC CRTs, PAL/SECAM for PAL CRTs, REC709 for flat panels and sRGB for PC monitors, and select the same standard here.^^White point is normally D65; Japanese SDTVs often used D93. Gamma usually defaults to BT.1886, power law 2.4.", 999999, 999999, WHITE);

                            updateLine(settings, mainFont, helpLineTextBox[1], "Continued...", 999999, 999999, WHITE);
                        break;

                        case 3:
                            helpTitle("HCFR PATTERNS (4/4)");

                            updateLine(settings, mainFont, helpTextBox, "Pick the same color in HCFR's Measure menu. Left and Right change the color, B goes back to the first one and C changes the standard.^^Colors are shown in 24-bit mode; blue has 7 bits on this console.^^Pattern data and testing by Dan Mons and Keith Raney.", 999999, 999999, WHITE);
                        break;
                    }

                break;

                case HELP_SOUND:

                    switch(page){

                        case 0:
                            helpTitle("SOUND TEST");
                            
                            updateLine(settings, mainFont, helpTextBox, "You can test the waveforms that are stored in Jerry from here. Use left/right to select the waveform and octave to playback, or to adjust panning. Press A to start/stop playback.^^An additional raw audio sample has been included as an optional test.", 999999, 999999, WHITE); 
                        break;
                    }

                break;
                
                
                
            }
            
            hide_or_show_display_layer_range(settings->d, 1, 14, 15);
            redraw = 0;
            
        }
        
        //controller
        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if((settings->joy1 & JOYPAD_RIGHT) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            if((page + 1) < totalPages){
                page++;
                redraw = 1;
            }
        }

        if((settings->joy1 & JOYPAD_LEFT) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            if(page != 0){
                page--;
                redraw = 1;
            }
        }

        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            exit = 1;
        }
        
    }
    
    hide_or_show_display_layer_range(settings->d, 0, 14, 15);
    
    for(i = 0 ; i != HELPTOTALLINES; i++){
        helpLineTextBox[i] = freeTextBox(helpLineTextBox[i]);
    }
    
    freeTextBox(helpTextBox);
    
    helpSprite->invisible = 1;
    detach_sprite_from_display(helpSprite);
    free(helpSprite);
    free(helpData);
    
};

void resetHelpLines(){
    int i = 0;
    for(i = 0 ; i != HELPTOTALLINES-1; i++){
        updateLine(settings, mainFont, helpLineTextBox[i], "        ", 999999, 999999, WHITE);
    }
}

void helpTitle(char *title){

    int i = 0;
    int width = 0;

    for(i = 0; title[i] != '\0'; i++)
        width += mainFont->char_widths[title[i] - 32] + mainFont->kerning;

    updateLine(settings, mainFont, helpLineTextBox[0], title, 160 - width / 2, 999999, GREEN);

};

// Message box with a title that uses the help window
void DrawMessage(char *title, char *text){

    int i = 0;
    int exit = 0;

    hide_or_show_display_layer_range(settings->d, 0, 14, 15);

    helpData = malloc(sizeof(uint8_t) * 280 * 198 * 2);
    lz77_unpack(gpu_addr, &help, (uint8_t*)helpData);
    helpSprite = new_sprite(280, 198, 20, 22 + settings->PALOffset, DEPTH16, helpData);
    attach_sprite_to_display_at_layer(helpSprite, settings->d, 14);

    for(i = 0 ; i != HELPTOTALLINES; i++){
        helpLineTextBox[i] = newTextBox("       ", 320, 9, mainFont, 0, settings->d, helpSprite->x + 10, helpSprite->y + 25 + (i * 9), 15, 1);
    }
    updateLine(settings, mainFont, helpLineTextBox[0], "        ", helpSprite->x + 40, helpSprite->y + 23, GREEN);
    updateLine(settings, mainFont, helpLineTextBox[2], "Press Option to Close", helpSprite->x + 76, helpSprite->y + 182, WHITE);
    helpTitle(title);

    helpTextBox = newTextBox("       ", 256, 320, mainFont, 0, settings->d, helpSprite->x + 10, helpSprite->y + 25 + (2 * 9), 15, 1);
    updateLine(settings, mainFont, helpTextBox, text, 999999, 999999, WHITE);

    hide_or_show_display_layer_range(settings->d, 1, 14, 15);

    while(!exit){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();

        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if((settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            exit = 1;
        }
    }

    hide_or_show_display_layer_range(settings->d, 0, 14, 15);

    for(i = 0 ; i != HELPTOTALLINES; i++){
        helpLineTextBox[i] = freeTextBox(helpLineTextBox[i]);
    }

    freeTextBox(helpTextBox);

    helpSprite->invisible = 1;
    detach_sprite_from_display(helpSprite);
    free(helpSprite);
    free(helpData);

};

// Floating menu window as in the other versions. Returns the option, or -1 when closed
int DrawFloatMenu(char *title, char **options, int count, int selected, int helpPage){

    int i = 0;
    int done = 0;
    int sel = selected;
    int oldSel = selected;
    int lines = count + 3;
    int x = 100;
    int y = 58 + settings->PALOffset;
    phrase *menuData = NULL;
    sprite *menuSprite = NULL;
    textBox *line[16];

    menuData = malloc(sizeof(uint8_t) * 120 * 123 * 2);
    lz77_unpack(gpu_addr, &floatMenu, (uint8_t*)menuData);
    menuSprite = new_sprite(120, 123, x, y, DEPTH16, menuData);
    attach_sprite_to_display_at_layer(menuSprite, settings->d, 14);

    // title, options, "Close Menu" and the help line
    for(i = 0; i != lines; i++){
        char *text = i == 0 ? title : i <= count ? options[i - 1] : i == count + 1 ? "Close Menu" : "Down + Option for help";
        int ty = i == 0 ? y + 10 : i <= count ? y + 10 + (count < 4 ? 4 : 2) * 9 + (i - 1) * 9 : i == count + 1 ? y + 10 + 11 * 9 : y + 10 + 13 * 9;

        line[i] = newTextBox("       ", 160, 9, mainFont, 0, settings->d, 0, 0, 15, 1);
        updateLine(settings, mainFont, line[i], text, 160 - textWidth(text) / 2, ty, i == 0 ? GREEN : i - 1 == sel ? RED : WHITE);
        if(i == lines - 1 && !helpPage)
            line[i]->tbSprite->invisible = 1;
    }

    hide_or_show_display_layer_range(settings->d, 1, 14, 15);

    while(!done){
        read_joypad_state(settings->j_state);
        settings->joy1 = settings->j_state->j1;
        vsync();
        updateSDBlink(menuSDBlink);

        if((settings->joy1 & 0xFFFFFF) == 0){
            settings->controllerLock = 0;
        }

        if(helpPage && (settings->joy1 & JOYPAD_DOWN) && (settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            DrawHelp(helpPage);
            hide_or_show_display_layer_range(settings->d, 1, 14, 15);
        }

        if((settings->joy1 & (JOYPAD_UP | JOYPAD_DOWN)) && !(settings->joy1 & JOYPAD_OPTION) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            oldSel = sel;
            if(settings->joy1 & JOYPAD_DOWN)
                sel = sel < count ? sel + 1 : 0;
            else
                sel = sel > 0 ? sel - 1 : count;
            updateLine(settings, mainFont, line[oldSel + 1], '\0', 999999, 999999, WHITE);
            updateLine(settings, mainFont, line[sel + 1], '\0', 999999, 999999, RED);
        }

        if((settings->joy1 & JOYPAD_A) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            done = 1;
        }

        if((settings->joy1 & (JOYPAD_B | JOYPAD_OPTION)) && settings->controllerLock == 0){
            settings->controllerLock = 1;
            sel = count;
            done = 1;
        }
    }

    hide_or_show_display_layer_range(settings->d, 0, 14, 15);

    for(i = 0; i != lines; i++)
        line[i] = freeTextBox(line[i]);

    menuSprite->invisible = 1;
    detach_sprite_from_display(menuSprite);
    free(menuSprite);
    free(menuData);

    return sel == count ? -1 : sel;

};
