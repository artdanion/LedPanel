#pragma once

/*
 * POOP Arduino library
 * 
 * for all microcontroller only stuff
 */

#include <Arduino.h>

#include <Adafruit_GFX.h>
#include <POOP.h>

class POOP16D_GFX : public Adafruit_GFX
{
private:
    POOP16D_Canvas *canvas_;
public:
    POOP16D_GFX(POOP16D_Canvas &canvas);
    virtual void drawPixel(int16_t x, int16_t y, uint16_t color);
    void swapBuffers();
};

class POOP16D_BitBangDriver
{
private:
    POOP16D_Chain *chain_;
    uint8_t GDX_, BLANK_, HP_, ADR0_, ADR1_, SCK_;
    std::vector<uint8_t> DAT;
public:
    POOP16D_BitBangDriver(
        POOP16D_Chain &chain,
        uint8_t GDX, // GDR, GDG and GDB on one single pin
        uint8_t BLANK,
        uint8_t HP,
        uint8_t ADR0,
        uint8_t ADR1,
        uint8_t SCK_PANEL,
        std::vector<int8_t> RDAT,
        std::vector<int8_t> GDAT,
        std::vector<int8_t> BDAT);
    void init();
    void showOnce();
};
