/*
 * core POOP library
 * 
 * this header should be completely platform-independent, using only C++ std library without IO
 */

#include <cstdint>
#include <array>
#include <memory>
#include <vector>

// 16bit Color Dual-Buffer Chain
class POOP16D_Chain
{
private:
    uint8_t length_;
    std::unique_ptr<std::array<std::vector<uint16_t>,4>> frontbuf, backbuf;
public:

    POOP16D_Chain(uint8_t l)
    {
        frontbuf = std::make_unique<std::array<std::vector<uint16_t>,4>>();
        backbuf = std::make_unique<std::array<std::vector<uint16_t>,4>>();
        resize(l);
    }
    
    void resize(uint8_t l)
    {
        length_ = l;
        for (uint8_t adr = 0; adr < 4; adr++)
        {
            (*frontbuf)[adr].resize(64*l,0);
            (*backbuf)[adr].resize(64*l,0);
        }
    }

    void swapBuffers()
    {
        frontbuf.swap(backbuf);
    }
    
    void set(uint8_t panel, uint8_t x, uint8_t y, uint16_t color)
    {
        if (!(panel < length_ && x < 16 && y < 16))
            return;
        uint8_t adr = x % 4;
        uint16_t pos = (length_-1-panel)*64 + (x/4)*16 + y;
        (*backbuf)[adr][pos] = color;
    }

    void set(uint8_t panel, uint8_t x, uint8_t y, uint8_t r, uint8_t g, uint8_t b)
    {
        uint16_t color = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
        set(panel, x, y, color);
    }

    uint8_t length()
    {
        return length_;
    }

    uint16_t* rawFrontBuffer(uint8_t adr)
    {
        return (*frontbuf)[adr].data();
    }
};
