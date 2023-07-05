#include <Arduino.h>

#include <POOP_Arduino.h>

// common control pins
const uint8_t GDX       = 21; // GDR, GDG and GDB combined
const uint8_t BLANK     = 20;
const uint8_t HP        = 19;
const uint8_t ADR0      = 18;
const uint8_t ADR1      = 17;
const uint8_t SCK_PANEL = 16;

/* color pins are like this on purpose, because this way
 * pins 0-15 map exactly to bits 0-15 of 16bit RGB colors
 * this will be necessary for PIO later
 */

// red pins
const uint8_t RDAT3 = 11;
const uint8_t RDAT4 = 12;
const uint8_t RDAT5 = 13;
const uint8_t RDAT6 = 14;
const uint8_t RDAT7 = 15;
const uint8_t RDAT[] = {RDAT7,RDAT6,RDAT5,RDAT4,RDAT3};

// green pins
const uint8_t GDAT2 =  5;
const uint8_t GDAT3 =  6;
const uint8_t GDAT4 =  7;
const uint8_t GDAT5 =  8;
const uint8_t GDAT6 =  9;
const uint8_t GDAT7 = 10;
const uint8_t GDAT[] = {GDAT7,GDAT6,GDAT5,GDAT4,GDAT3,GDAT2};

// blue pins
const uint8_t BDAT3 =  0;
const uint8_t BDAT4 =  1;
const uint8_t BDAT5 =  2;
const uint8_t BDAT6 =  3;
const uint8_t BDAT7 =  4;
const uint8_t BDAT[] = {BDAT7,BDAT6,BDAT5,BDAT4,BDAT3};

POOP16D_Chain chain(1);

POOP16D_Canvas canvas({
    {0,0,0,0,0},
},{&chain});

POOP16D_GFX gfx(canvas);

POOP16D_BitBangDriver driver(
    chain,
    GDX,
    BLANK,
    HP,
    ADR0,
    ADR1,
    SCK_PANEL,
    {RDAT7,RDAT6,RDAT5,RDAT4,RDAT3},
    {GDAT7,GDAT6,GDAT5,GDAT4,GDAT3,GDAT2},
    {BDAT7,BDAT6,BDAT5,BDAT4,BDAT3});


void setup()
{
    SerialUSB.begin(115200);
    SerialUSB.println("setup");
    pinMode(LED_BUILTIN, OUTPUT);

    driver.init();
}

void loop()
{
    uint16_t angle = millis()/100%360;
    uint8_t red, green, blue;
    if (angle<60)  {red = 255; green = round(angle*4.25-0.01); blue = 0;} else
    if (angle<120) {red = round((120-angle)*4.25-0.01); green = 255; blue = 0;} else 
    if (angle<180) {red = 0, green = 255; blue = round((angle-120)*4.25-0.01);} else 
    if (angle<240) {red = 0, green = round((240-angle)*4.25-0.01); blue = 255;} else 
    if (angle<300) {red = round((angle-240)*4.25-0.01), green = 0; blue = 255;} else 
                   {red = 255, green = 0; blue = round((360-angle)*4.25-0.01);}
    uint16_t color = ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3);
    gfx.drawRect(0, 0, 16, 16, color);
    gfx.setTextColor(color);
    gfx.setCursor(2, 4);
    gfx.print("42");
    gfx.swapBuffers();
    
    driver.showOnce();
}
