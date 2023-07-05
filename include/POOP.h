#pragma once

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
    POOP16D_Chain(uint8_t l);
    void resize(uint8_t l);
    void swapBuffers();
    void set(uint8_t panel, uint8_t x, uint8_t y, uint16_t color);
    void set(uint8_t panel, uint8_t x, uint8_t y, uint8_t r, uint8_t g, uint8_t b);
    uint8_t length();
    uint16_t* rawFrontBuffer(uint8_t adr);
};

struct POOP_PanelConfig
{
    uint8_t chain;
    uint8_t index;
    uint16_t x;
    uint16_t y;
    uint8_t rotation;
};

// 16bit Color Dual-Buffer Canvas
class POOP16D_Canvas
{
private:
    std::vector<POOP_PanelConfig> layout_;
    std::vector<POOP16D_Chain*> chains_;
    uint16_t width_;
    uint16_t height_;
    void computeSize();
public:
    POOP16D_Canvas(const std::vector<POOP_PanelConfig> &layout, const std::vector<POOP16D_Chain*> &chains);
    POOP16D_Canvas(const std::vector<POOP_PanelConfig> &&layout, const std::vector<POOP16D_Chain*> &&chains);
    void setLayout(const std::vector<POOP_PanelConfig> &layout);
    void setLayout(const std::vector<POOP_PanelConfig> &&layout);
    void setChains(const std::vector<POOP16D_Chain*> &chains);
    void setChains(const std::vector<POOP16D_Chain*> &&chains);
    uint16_t width();
    uint16_t height();
    void swapBuffers();
    void set(uint16_t x, uint16_t y, uint16_t color);
    void set(uint16_t x, uint16_t y, uint8_t r, uint8_t g, uint8_t b);
};
