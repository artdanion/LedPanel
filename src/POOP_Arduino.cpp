#include <POOP_Arduino.h>

/***************
 * POOP16D_GFX *
 ***************/

POOP16D_GFX::POOP16D_GFX(POOP16D_Canvas &canvas)
: Adafruit_GFX(canvas.width(), canvas.height()), canvas_(&canvas)
{}

void POOP16D_GFX::drawPixel(int16_t x, int16_t y, uint16_t color)
{
    int16_t t;
    switch (rotation) {
      case 1:
        t = x;
        x = WIDTH - 1 - y;
        y = t;
        break;
      case 2:
        x = WIDTH - 1 - x;
        y = HEIGHT - 1 - y;
        break;
      case 3:
        t = x;
        x = y;
        y = HEIGHT - 1 - t;
        break;
    }
    canvas_->set(x, y, color);
}

void POOP16D_GFX::swapBuffers()
{
    canvas_->swapBuffers();
}

POOP16D_BitBangDriver::POOP16D_BitBangDriver(
    POOP16D_Chain &chain,
    uint8_t GDX, // GDR, GDG and GDB on one single pin
    uint8_t BLANK,
    uint8_t HP,
    uint8_t ADR0,
    uint8_t ADR1,
    uint8_t SCK_PANEL,
    std::vector<int8_t> RDAT,
    std::vector<int8_t> GDAT,
    std::vector<int8_t> BDAT) :
    chain_(&chain),
    GDX_(GDX),
    BLANK_(BLANK),
    HP_(HP),
    ADR0_(ADR0),
    ADR1_(ADR1),
    SCK_(SCK_PANEL)
{
    DAT.resize(16,-1);
    RDAT.resize(5,-1);
    GDAT.resize(6,-1);
    BDAT.resize(5,-1);
    for (int i=0; i<5; i++)
    {
        DAT[15-i]=RDAT[i];
        DAT[10-i]=GDAT[i];
        DAT[4-i]=BDAT[i];
    }
    DAT[5] = GDAT[5];
}

void POOP16D_BitBangDriver::init()
{
    pinMode(GDX_, OUTPUT);
    pinMode(BLANK_, OUTPUT);
    pinMode(HP_   , OUTPUT);
    pinMode(ADR0_ , OUTPUT);
    pinMode(ADR1_ , OUTPUT);
    pinMode(SCK_  , OUTPUT);
    
    for (int i=0; i<15; i++)
    {
        pinMode(DAT[i], OUTPUT);
    }
    
    digitalWrite(BLANK_, HIGH);
    digitalWrite(HP_, LOW);
    digitalWrite(SCK_, HIGH);
}

void POOP16D_BitBangDriver::showOnce()
{
    // once per ADR
    for (uint8_t adr = 0; adr < 4; adr++)
    {
        uint16_t *buf = chain_->rawFrontBuffer(adr);
        uint16_t len = chain_->length()*64;
        // send pixel data
        for (uint8_t pixel = 0; pixel < len; pixel++)
        {
            uint16_t color = buf[pixel];
            digitalWrite(SCK_, LOW);
            for (uint8_t bit = 0; bit < 16; bit++)
            {
                digitalWrite(DAT[bit], color & 1);
                color = color >> 1;
            }
            digitalWrite(SCK_, HIGH);
        }
        
        // set address
        digitalWrite(ADR0_, adr & (1<<0));
        digitalWrite(ADR1_, adr & (1<<1));

        // latch in pixel data
        digitalWrite(HP_, HIGH);
        digitalWrite(HP_, LOW);
        
        // HACK: show it
        digitalWrite(BLANK_, LOW);
        for (int i = 0; i < 255; i++)
        {
            digitalWrite(GDX_, HIGH);
            digitalWrite(GDX_, LOW);
        }
        digitalWrite(BLANK_, HIGH);
    }
}
