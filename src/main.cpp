#include <Arduino.h>

#include <POOP_Arduino.h>

// common control pins
const uint8_t BLANK     = 22;
const uint8_t HP        = 21;
const uint8_t RGSEL     = 20;
const uint8_t CENA      = 19;
const uint8_t ADR0      = 18;
const uint8_t ADR1      = 17;
const uint8_t SCK_PANEL = 16;

// red pins
const uint8_t GDR   = 26;
const uint8_t RDAT3 =  0;
const uint8_t RDAT4 =  1;
const uint8_t RDAT5 =  2;
const uint8_t RDAT6 =  3;
const uint8_t RDAT7 =  4;
const uint8_t RDAT[] = {RDAT7,RDAT6,RDAT5,RDAT4,RDAT3};

// green pins
const uint8_t GDG   = 27;
const uint8_t GDAT2 =  5;
const uint8_t GDAT3 =  6;
const uint8_t GDAT4 =  7;
const uint8_t GDAT5 =  8;
const uint8_t GDAT6 =  9;
const uint8_t GDAT7 = 10;
const uint8_t GDAT[] = {GDAT7,GDAT6,GDAT5,GDAT4,GDAT3,GDAT2};

// blue pins
const uint8_t GDB   = 28;
const uint8_t BDAT3 = 11;
const uint8_t BDAT4 = 12;
const uint8_t BDAT5 = 13;
const uint8_t BDAT6 = 14;
const uint8_t BDAT7 = 15;
const uint8_t BDAT[] = {BDAT7,BDAT6,BDAT5,BDAT4,BDAT3};

POOP16D_Chain chain(1);
POOP16D_Canvas canvas({
    {0,0,0,0,0},
});
POOP16D_GFX gfx(canvas);

void setup()
{
    SerialUSB.begin(115200);
    SerialUSB.println("setup");
    pinMode(LED_BUILTIN, OUTPUT);

    pinMode(BLANK, OUTPUT);
    pinMode(HP   , OUTPUT);
    pinMode(RGSEL, OUTPUT);
    pinMode(CENA , OUTPUT);
    pinMode(ADR0 , OUTPUT);
    pinMode(ADR1 , OUTPUT);
    pinMode(SCK  , OUTPUT);
    
    pinMode(GDR, OUTPUT);
    pinMode(GDG, OUTPUT);
    pinMode(GDB, OUTPUT);
    for (int i=0; i<5; i++)
    {
        pinMode(RDAT[i], OUTPUT);
        pinMode(GDAT[i], OUTPUT);
        pinMode(BDAT[i], OUTPUT);
    }
    pinMode(GDAT2, OUTPUT);

    digitalWrite(BLANK, HIGH);
    digitalWrite(HP, LOW);
    digitalWrite(RGSEL, LOW);
    digitalWrite(CENA, LOW);
    digitalWrite(SCK, HIGH);
    
    canvas.setChain(0,chain);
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
    
    // once per ADR
    for (uint8_t adr = 0; adr < 4; adr++)
    {
        uint16_t *buf = chain.rawFrontBuffer(adr);
        uint16_t len = chain.length()*64;
        // send pixel data
        for (uint8_t pixel = 0; pixel < len; pixel++)
        {
            uint16_t color = buf[pixel];
            digitalWrite(SCK_PANEL, LOW);
            for (uint8_t bit = 0; bit < 5; bit++)
            {
                digitalWrite(RDAT[bit], (color & (1<<15))>>15);
                color = color << 1;
            }
            for (uint8_t bit = 0; bit < 6; bit++)
            {
                digitalWrite(GDAT[bit], (color & (1<<15))>>15);
                color = color << 1;
            }
            for (uint8_t bit = 0; bit < 5; bit++)
            {
                digitalWrite(BDAT[bit], (color & (1<<15))>>15);
                color = color << 1;
            }
            digitalWrite(SCK_PANEL, HIGH);
        }
        
        // set address
        digitalWrite(ADR0, adr & (1<<0));
        digitalWrite(ADR1, adr & (1<<1));

        // latch in pixel data
        digitalWrite(HP, HIGH);
        digitalWrite(HP, LOW);
        
        // HACK: show it
        digitalWrite(BLANK, LOW);
        for (int i = 0; i < 255; i++)
        {
            digitalWrite(GDB, HIGH);
            digitalWrite(GDG, HIGH);
            digitalWrite(GDR, HIGH);

            digitalWrite(GDB, LOW);
            digitalWrite(GDG, LOW);
            digitalWrite(GDR, LOW);
        }
        digitalWrite(BLANK, HIGH);
    }
}
