#include <Arduino.h>

#include <POOP_Arduino.h>

#include <pio16bit.pio.h>

#include <hardware/dma.h>
#include <hardware/irq.h>
#include <hardware/gpio.h>
#include <hardware/timer.h>
#include <pico/multicore.h>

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

// green pins
const uint8_t GDAT2 =  5;
const uint8_t GDAT3 =  6;
const uint8_t GDAT4 =  7;
const uint8_t GDAT5 =  8;
const uint8_t GDAT6 =  9;
const uint8_t GDAT7 = 10;

// blue pins
const uint8_t BDAT3 =  0;
const uint8_t BDAT4 =  1;
const uint8_t BDAT5 =  2;
const uint8_t BDAT6 =  3;
const uint8_t BDAT7 =  4;

POOP16D_Chain chain(16);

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

PIO pio;
uint sm;
uint dma_chan;
dma_channel_config dmac;

uint slice_num;

uint8_t adr = 0;

void irqhandler()
{
    busy_wait_us(2);
    // set address
    gpio_put(ADR0, adr & (1<<0));
    gpio_put(ADR1, adr & (1<<1));
    
    // latch in pixel data
    busy_wait_us(6);
    gpio_put(HP, HIGH);
    busy_wait_us(1);
    gpio_put(HP, LOW);

    busy_wait_us(1);
    gpio_put(BLANK, LOW);
    for (uint16_t value = 0; value < 256; value++) {
        busy_wait_us(1);
        gpio_put(GDX, HIGH);
        busy_wait_us(1);
        gpio_put(GDX, LOW);
    }
    gpio_put(BLANK, HIGH);

    adr = (adr+1)%4;
    uint16_t *buf = chain.rawFrontBuffer(adr);
    uint16_t len = chain.length() * 64;
    
    // send pixel data
    dma_channel_abort(dma_chan);
    pio_sm_clear_fifos(pio, sm);
    pio_sm_put_blocking(pio, sm, len-1);;
    dma_channel_transfer_from_buffer_now(dma_chan, buf, len);
            
    pio_interrupt_clear(pio,0);
}

void setup1()
{
    pinMode(GDX, OUTPUT);
    pinMode(BLANK, OUTPUT);
    pinMode(HP   , OUTPUT);
    pinMode(ADR0 , OUTPUT);
    pinMode(ADR1 , OUTPUT);

    digitalWrite(BLANK, HIGH);
    digitalWrite(HP, LOW);

    //gpio_set_slew_rate(HP, GPIO_SLEW_RATE_FAST);
    //gpio_set_drive_strength(HP, GPIO_DRIVE_STRENGTH_12MA);

    pio = pio0;
    uint offset = pio_add_program(pio, &pio16bit_program);
    sm = pio_claim_unused_sm(pio, true);
    pio_sm_config c = pio16bit_program_get_default_config(offset);
    sm_config_set_clkdiv(&c, 3);
    sm_config_set_sideset_pins(&c, SCK_PANEL);
    sm_config_set_out_shift(&c, true, false, 0);
    sm_config_set_out_pins(&c, 0, 16);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
    for (uint8_t pin = 0; pin < 16; pin++)
    {
        pio_gpio_init(pio, pin);
        //gpio_set_slew_rate(pin, GPIO_SLEW_RATE_FAST);
        //gpio_set_drive_strength(pin, GPIO_DRIVE_STRENGTH_12MA);
    }
    //gpio_set_slew_rate(SCK_PANEL, GPIO_SLEW_RATE_FAST);
    //gpio_set_drive_strength(SCK_PANEL, GPIO_DRIVE_STRENGTH_12MA);
    pio_sm_set_consecutive_pindirs(pio, sm, 0, 16, true);
    pio_sm_set_consecutive_pindirs(pio, sm, SCK_PANEL, 1, true);
    pio_gpio_init(pio, SCK_PANEL);
    pio_sm_init(pio, sm, offset, &c);

    dma_chan = dma_claim_unused_channel(true);
    dmac = dma_channel_get_default_config(dma_chan);
    channel_config_set_read_increment(&dmac, true);
    channel_config_set_write_increment(&dmac, false);
    channel_config_set_transfer_data_size(&dmac, DMA_SIZE_16);
    channel_config_set_dreq(&dmac, pio_get_dreq(pio, sm, true));
    
    //gpio_set_slew_rate(GDX, GPIO_SLEW_RATE_FAST);
    //gpio_set_drive_strength(GDX, GPIO_DRIVE_STRENGTH_12MA);
    
    irq_set_exclusive_handler(PIO0_IRQ_0, irqhandler);

    pio_set_irq0_source_enabled(pio, pis_interrupt0, true);
    irq_set_enabled(PIO0_IRQ_0, true);

    // send pixel data
    dma_channel_configure(dma_chan, &dmac,
        &pio->txf[sm],      // Destination pointer
        NULL,                // Source pointer
        0,                // Number of transfers
        false                // Start immediately
    );

    pio_sm_set_enabled(pio, sm, true);
}

void setup()
{
    SerialUSB.begin(115200);
    delay(1000);
    SerialUSB.println("setup");
    pinMode(LED_BUILTIN, OUTPUT);

    multicore_launch_core1(setup1);
}

long unsigned int last = 0;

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
    uint16_t color = color16::rgb(red, green, blue);
    gfx.fillRect(0, 0, 16, 16, color16::black);
    gfx.drawRect(0, 0, 16, 16, color);
    gfx.setTextColor(color);
    gfx.setCursor(2, 4);
    gfx.print("42");
    gfx.fillRect(0, 0, 4, 16, color16::black);
    
    SerialUSB.print(".");
    
    gfx.swapBuffers();
}
