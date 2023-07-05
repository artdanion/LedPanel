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
