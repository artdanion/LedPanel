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
