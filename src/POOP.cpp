#include <POOP.h>

/*****************
 * POOP16D_Chain *
 *****************/

POOP16D_Chain::POOP16D_Chain(uint8_t l)
{
    frontbuf = std::make_unique<std::array<std::vector<uint16_t>,4>>();
    backbuf = std::make_unique<std::array<std::vector<uint16_t>,4>>();
    resize(l);
}

void POOP16D_Chain::resize(uint8_t l)
{
    length_ = l;
    for (uint8_t adr = 0; adr < 4; adr++)
    {
        (*frontbuf)[adr].resize(64*l,0);
        (*backbuf)[adr].resize(64*l,0);
    }
}

void POOP16D_Chain::swapBuffers()
{
    frontbuf.swap(backbuf);
}

void POOP16D_Chain::set(uint8_t panel, uint8_t x, uint8_t y, uint16_t color)
{
    if (!(panel < length_ && x < 16 && y < 16))
        return;
    uint8_t adr = x % 4;
    uint16_t pos = panel*64 + (x/4)*16 + y;
    (*backbuf)[adr][pos] = color;
}

void POOP16D_Chain::set(uint8_t panel, uint8_t x, uint8_t y, uint8_t r, uint8_t g, uint8_t b)
{
    uint16_t color = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
    set(panel, x, y, color);
}

uint8_t POOP16D_Chain::length()
{
    return length_;
}

uint16_t* POOP16D_Chain::rawFrontBuffer(uint8_t adr)
{
    return (*frontbuf)[adr].data();
}

/******************
 * POOP16D_Canvas *
 ******************/

void POOP16D_Canvas::computeSize()
{
    int w = 0;
    int h = 0;
    for (POOP_PanelConfig &panel : layout_)
    {
        if ((panel.x+16) > w)
            w = panel.x+16;
        if ((panel.y+16) > h)
            h = panel.y+16;
    }
    width_ = w;
    height_ = h;
}

POOP16D_Canvas::POOP16D_Canvas(const std::vector<POOP_PanelConfig> &layout, const std::vector<POOP16D_Chain*> &chains)
: layout_(layout), chains_(chains)
{
    computeSize();
}

POOP16D_Canvas::POOP16D_Canvas(const std::vector<POOP_PanelConfig> &&layout, const std::vector<POOP16D_Chain*> &&chains)
: layout_(layout), chains_(chains)
{
    computeSize();
}

void POOP16D_Canvas::setLayout(const std::vector<POOP_PanelConfig> &layout)
{
    layout_ = layout;
    computeSize();
}

void POOP16D_Canvas::setLayout(const std::vector<POOP_PanelConfig> &&layout)
{
    layout_ = layout;
    computeSize();
}

void POOP16D_Canvas::setChains(const std::vector<POOP16D_Chain*> &chains)
{
    chains_ = chains;
}

void POOP16D_Canvas::setChains(const std::vector<POOP16D_Chain*> &&chains)
{
    chains_ = chains;
}

uint16_t POOP16D_Canvas::width()
{
    return width_;
}

uint16_t POOP16D_Canvas::height()
{
    return height_;
}

void POOP16D_Canvas::swapBuffers()
{
    for (POOP16D_Chain *chain : chains_) {
        chain->swapBuffers();
    }
}

void POOP16D_Canvas::set(uint16_t x, uint16_t y, uint16_t color)
{
    for (POOP_PanelConfig &panel : layout_)
    {
        if (x >= panel.x && x < panel.x+16 && y >= panel.y && y < panel.y+16 && chains_[panel.chain] != nullptr)
        {
            x -= panel.x;
            y -= panel.y;
            int16_t t;
            switch (panel.rotation) {
              case 1:
                t = x;
                x = 16 - 1 - y;
                y = t;
                break;
              case 2:
                x = 16 - 1 - x;
                y = 16 - 1 - y;
                break;
              case 3:
                t = x;
                x = y;
                y = 16 - 1 - t;
                break;
            }
            chains_[panel.chain]->set(panel.index, x, y, color);
            break;
        }
    }
}

void POOP16D_Canvas::set(uint16_t x, uint16_t y, uint8_t r, uint8_t g, uint8_t b){
    uint16_t color = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
    set(x, y, color);
}
