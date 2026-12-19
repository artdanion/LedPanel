#include <Arduino.h>

#include <string>
#include <cstdio>

#include <WiFi.h>
#include <WiFiClient.h>
#include <PubSubClient.h>

#include <gfx-arrays.h>
#include <secrets.h> // WiFi and MQTT credentials, not in git: copy include/secrets.example.h
#include <POOP_Arduino.h>

#include <Fonts/FreeMonoBoldOblique12pt7b.h>
#include <Fonts/FreeSansOblique9pt7b.h>
#include <Fonts/FreeMono9pt7b.h>
#include <Fonts/FreeSansOblique12pt7b.h>

// common control pins
const uint8_t GDX = 21; // GDR, GDG and GDB combined
const uint8_t BLANK = 20;
const uint8_t HP = 19;
const uint8_t ADR0 = 18;
const uint8_t ADR1 = 17;
const uint8_t SCK_PANEL = 16;

const uint8_t CENA = 26;
const uint8_t REGSEL = 22;

const uint8_t DAT_BASE = 0;

float brightness = 0.75;
uint8_t red, green, blue;
uint16_t color;

int16_t displayWidth = 0;
int16_t displayHeight = 0;

int16_t directionX = 1;
int16_t directionY = 1;

int16_t textX, textY;
uint16_t textWidth, textHeight;

int16_t cursorX, cursorY, cursorBPM;
int16_t nyanX, nyanY;

int16_t frameIndex = 0;

int speed = 10;     // 1 - 100
int textSpeed = 50; // 1 - 100
int textMove = 1;
int16_t cycleCounter = 0;
int16_t mode = 0;

const int minInterval = 1;   // Minimum interval (for speed 100)
const int maxInterval = 400; // Maximum interval (for speed 1)

unsigned long previousMillis = 0;
unsigned long previousMillis2 = 0;
long unsigned int last = 0;
uint16_t interval;
// Set by the MQTT callback on core 0, read by the display loop on core 1.
volatile bool msg_arrived = false;
volatile int16_t mode_request = -1; // LOGO or NYANCAT from SGT/mode, -1 = none

String title("SiSi Grant Ticker");
String name("SiSi Grant Ticker");
String shortname("SGT");
String maker("artdanion");
String version("1.0");

const std::string mqtt_topic = "SGT/msg";
const std::string mqtt_topic_font = "SGT/font";
const std::string mqtt_topic_speed = "SGT/speed";
const std::string mqtt_topic_brightness = "SGT/brightness";
const std::string mqtt_topic_mode = "SGT/mode"; // "nyan" = one Nyan Cat run, "sisi" = the logo

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

POOP16D_Chain chain(20);

POOP16D_Canvas canvas({{
                          {0, 0, 144, 0, 0},
                          {0, 1, 128, 0, 0},
                          {0, 2, 112, 0, 0},
                          {0, 3, 96, 0, 0},
                          {0, 4, 80, 0, 0},
                          {0, 5, 64, 0, 0},
                          {0, 6, 48, 0, 0},
                          {0, 7, 32, 0, 0},
                          {0, 8, 16, 0, 0},
                          {0, 9, 0, 0, 0},
                          {0, 10, 0, 16, 2},
                          {0, 11, 16, 16, 2},
                          {0, 12, 32, 16, 2},
                          {0, 13, 48, 16, 2},
                          {0, 14, 64, 16, 2},
                          {0, 15, 80, 16, 2},
                          {0, 16, 96, 16, 2},
                          {0, 17, 112, 16, 2},
                          {0, 18, 128, 16, 2},
                          {0, 19, 144, 16, 2},
                      }},
                      {chain});

POOP16D_GFX gfx(canvas);

POOP16D_RP2040DriverNG driver(
    chain,
    GDX,
    BLANK,
    HP,
    ADR0,
    ADR1,
    SCK_PANEL,
    DAT_BASE,
    pio0);

enum Mode
{
    TEXT,
    LOGO,
    NYANCAT
};

String msg_default = "SiSi Grant Ticker";
String msg = "SiSi Grant Ticker";
String msg_que;

void colorCycle();
void scrollTextX();
void scrollBMPY();
void scrollRGBY();
void nyanCat();
void bounceBMP();

void mqttCallback(char *topic_cstr, byte *payload_buf, unsigned int payload_len)
{
    if (topic_cstr == mqtt_topic)
    {
        Serial.print("Message: ");
        std::string data(reinterpret_cast<char *>(payload_buf), payload_len);
        msg_que = data.c_str();
        msg_arrived = true;
        Serial.println(data.c_str());
    }

    // #include <Fonts/FreeMonoBoldOblique12pt7b.h>
    // #include <Fonts/FreeSansOblique9pt7b.h>
    // #include <Fonts/FreeMono9pt7b.h>
    // #include <Fonts/FreeSansOblique12pt7b.h>

    if (topic_cstr == mqtt_topic_font)
    {
        Serial.print("Font: ");
        std::string data(reinterpret_cast<char *>(payload_buf), payload_len);
        if (strcmp(data.c_str(), "1") == 0)
        {
            gfx.setFont(&FreeMonoBoldOblique12pt7b);
            gfx.getTextBounds(msg.c_str(), 0, 0, &textX, &textY, &textWidth, &textHeight);
            Serial.println(data.c_str());
        }
        if (strcmp(data.c_str(), "2") == 0)
        {
            gfx.setFont(&FreeSansOblique9pt7b);
            gfx.getTextBounds(msg.c_str(), 0, 0, &textX, &textY, &textWidth, &textHeight);
            Serial.println(data.c_str());
        }
        if (strcmp(data.c_str(), "3") == 0)
        {
            gfx.setFont(&FreeMono9pt7b);
            gfx.getTextBounds(msg.c_str(), 0, 0, &textX, &textY, &textWidth, &textHeight);
            Serial.println(data.c_str());
        }
        if (strcmp(data.c_str(), "4") == 0)
        {
            gfx.setFont(&FreeSansOblique12pt7b);
            gfx.getTextBounds(msg.c_str(), 0, 0, &textX, &textY, &textWidth, &textHeight);
            Serial.println(data.c_str());
        }
    }
    if (topic_cstr == mqtt_topic_speed)
    {
        Serial.print("Speed: ");
        std::string data(reinterpret_cast<char *>(payload_buf), payload_len);
        textSpeed = atoi(data.c_str());
        Serial.println(data.c_str());

        double y_unscaled;   // Nonlinear scaled value
        double y_normalized; // Normalized value (0-3)
        y_unscaled = pow(textSpeed, 2);

        // Scale to 0-3 range
        y_normalized = (y_unscaled / pow(100, 2)) * 3;

        // Round and map to textMove range (1-4)
        textMove = 1 + (int)round(y_normalized);
        textMove = (textMove < 1) ? 1 : (textMove > 4) ? 4
                                                       : textMove;
    }
    if (topic_cstr == mqtt_topic_mode)
    {
        Serial.print("Mode: ");
        std::string data(reinterpret_cast<char *>(payload_buf), payload_len);
        Serial.println(data.c_str());
        if (data == "nyan")
        {
            mode_request = NYANCAT;
        }
        else if (data == "sisi")
        {
            mode_request = LOGO;
        }
    }
    if (topic_cstr == mqtt_topic_brightness)
    {
        Serial.print("Brightness: ");
        std::string data(reinterpret_cast<char *>(payload_buf), payload_len);

        // Check if data is a valid float representation
        if (std::all_of(data.begin(), data.end(), [](char c)
                        { return std::isdigit(c) || c == '.'; }))
        {
            // Convert the string to a float
            brightness = std::stof(data);

            // Check if brightness is between 0 and 1
            if (brightness >= 0.0f && brightness <= 1.0f)
            {
                Serial.println(data.c_str());
                driver.setBrightness(brightness); // 0.25
            }
            else
            {
                Serial.println("Invalid brightness value");
            }
        }
        else
        {
            Serial.println("Invalid float representation in payload");
        }
    }
}

void setup()
{
    Serial.begin(115200);
    delay(1000);

    pinMode(CENA, OUTPUT);
    pinMode(REGSEL, OUTPUT);

    delay(100);

    digitalWrite(CENA, LOW);
    digitalWrite(REGSEL, LOW);

    delay(100);

    Serial.print("Connecting to WiFi");
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        // Serial.print(".");
    }

    Serial.println("\nWiFi connected");
    Serial.print("IP Adress: ");
    Serial.println(WiFi.localIP());

    mqtt.setServer(MQTT_SERVER, MQTT_PORT);
    mqtt.setCallback(mqttCallback);
}

void setup1()
{
    delay(500);
    driver.start();
    delay(500);

    driver.setBrightness(brightness); // 0.25
    gfx.setRotation(2);
    gfx.setTextSize(0);
    gfx.setTextWrap(0);
    gfx.setFont(&FreeMonoBoldOblique12pt7b);

    displayWidth = gfx.width();
    displayHeight = gfx.height();

    cursorX = displayWidth;
    cursorY = -SISIGRANT_HEIGHT + 1;
    cursorBPM = (displayWidth - SISIGRANT_WIDTH) / 2;
    mode = LOGO;

    nyanX = -NYAN_WIDTH;
    nyanY = 2;

    red = 128;
    green = 128;
    blue = 0;
    color = color16::rgb(red, green, blue);
}

void loop()
{
    if (!mqtt.connected())
    {
        Serial.println("Connecting to MQTT");
        while (!mqtt.connected())
        {
            String clientId = "SiSiGrant-";
            clientId += String(random(0xffff), HEX);
            // An empty user means an anonymous connection (PubSubClient skips the login for NULL).
            const char *user = MQTT_USER[0] ? MQTT_USER : nullptr;
            const char *pass = MQTT_PASSWORD[0] ? MQTT_PASSWORD : nullptr;
            if (mqtt.connect(clientId.c_str(), user, pass))
            {
                Serial.println();
                mqtt.subscribe(mqtt_topic.c_str());
                mqtt.subscribe(mqtt_topic_font.c_str());
                mqtt.subscribe(mqtt_topic_speed.c_str());
                mqtt.subscribe(mqtt_topic_brightness.c_str());
                mqtt.subscribe(mqtt_topic_mode.c_str());
            }
            else
            {
                Serial.print(".");
                delay(1000);
            }
        }
    }
    mqtt.loop();
}

void loop1()
{
    // Nyan Cat runs once across the panel: after every fifth text pass, or right away on SGT/mode "nyan".
    // nyanCat() switches back to the logo at the end of the run.
    int16_t request = mode_request;
    if (request != -1)
        mode_request = -1;
    if (cycleCounter >= 5 || request == NYANCAT)
    {
        mode = NYANCAT;
        nyanX = -NYAN_WIDTH;
        frameIndex = 0;
        cycleCounter = 0;
    }
    // SGT/mode "sisi": back to the bouncing logo right away; it stays until the next message.
    else if (request == LOGO)
    {
        mode = LOGO;
        cycleCounter = 0;
    }

    // A new message waits until a Nyan Cat run has finished, so the run is always complete.
    if (msg_arrived && cycleCounter == 0 && mode != NYANCAT)
    {
        msg = msg_que;
        // Serial.println("Msg to go: " + msg);
        gfx.getTextBounds(msg.c_str(), 0, 0, &textX, &textY, &textWidth, &textHeight);
        cursorX = displayWidth;
        mode = TEXT;
        msg_arrived = false;
    }

    interval = map(speed, 0, 100, maxInterval, minInterval);
    unsigned long currentMillis = millis();

    if (currentMillis - previousMillis >= interval)
    {
        if (mode == LOGO)
        {
            speed = 30;
            bounceBMP();
        }
        if (mode == TEXT)
        {
            speed = textSpeed;
            colorCycle();
            // red = ((uint16_t)(red * brightness)) / 255;
            // green = ((uint16_t)(green * brightness)) / 255;
            // blue = ((uint16_t)(blue * brightness)) / 255;
            color = color16::rgb(red, green, blue);
            gfx.setTextColor(color);
            scrollTextX();
        }
        if (mode == NYANCAT)
        {
            speed = 60;
            nyanCat();
        }
        previousMillis = currentMillis;
        gfx.swapBuffers();
    }
}

void scrollTextX()
{
    gfx.fillRect(0, 0, gfx.width(), gfx.height(), 0);
    gfx.setCursor(cursorX, 20);
    gfx.print(msg);
    cursorX = cursorX - textMove;

    if (cursorX <= -textWidth)
    {
        cursorX = displayWidth;
        cycleCounter++;
    }
}

void scrollBMPY()
{
    cursorX = (displayWidth - SISIGRANT_WIDTH) / 2;

    gfx.fillRect(0, 0, gfx.width(), gfx.height(), 0);
    // gfx.drawRGBBitmap(cursorX, cursorY, sisigrant, SISIGRANT_WIDTH, SISIGRANT_HEIGHT); //, 0xFFE0);
    gfx.drawBitmap(cursorX, cursorY, sisigrant, SISIGRANT_WIDTH, SISIGRANT_HEIGHT, 0xFFE0);
    cursorY++;

    if (cursorY == displayHeight + 1)
    {
        cursorY = -SISIGRANT_HEIGHT + 1;
    }
}

void scrollRGBY()
{
    cursorX = (displayWidth - NYAN_WIDTH) / 2;

    gfx.fillRect(0, 0, gfx.width(), gfx.height(), 0);
    gfx.drawRGBBitmap(cursorX, cursorY, nyan, NYAN_WIDTH, NYAN_HEIGHT);
    cursorY++;

    if (cursorY == displayHeight + 1)
    {
        cursorY = -NYAN_HEIGHT + 1;
    }
}

void nyanCat()
{
    gfx.fillRect(0, 0, gfx.width(), gfx.height(), 0);
    gfx.drawRGBBitmap(nyanX, nyanY, nyan_frames[frameIndex], NYAN_WIDTH, NYAN_HEIGHT);

    nyanX = nyanX + 1;
    frameIndex++;

    if (nyanX >= displayWidth)
    {
        mode = LOGO;
    }

    if (frameIndex >= NYAN_FRAMES)
    {
        frameIndex = 0;
    }
}

void colorCycle()
{
    uint16_t angle = millis() / 100 % 360;

    if (angle < 60)
    {
        red = 255;
        green = round(angle * 4.25 - 0.01);
        blue = 0;
    }
    else if (angle < 120)
    {
        red = round((120 - angle) * 4.25 - 0.01);
        green = 255;
        blue = 0;
    }
    else if (angle < 180)
    {
        red = 0, green = 255;
        blue = round((angle - 120) * 4.25 - 0.01);
    }
    else if (angle < 240)
    {
        red = 0, green = round((240 - angle) * 4.25 - 0.01);
        blue = 255;
    }
    else if (angle < 300)
    {
        red = round((angle - 240) * 4.25 - 0.01), green = 0;
        blue = 255;
    }
    else
    {
        red = 255, green = 0;
        blue = round((360 - angle) * 4.25 - 0.01);
    }
}

void bounceBMP()
{
    cursorBPM += directionX;
    cursorY += directionY;

    if (cursorBPM <= -(SISIGRANT_WIDTH - 40) || cursorBPM >= displayWidth - (SISIGRANT_WIDTH - 40))
    {
        directionX = -directionX; // Reverse the direction when reaching the left or right boundaries
    }

    if (cursorY <= -(SISIGRANT_HEIGHT + 1) || cursorY >= displayHeight + 1)
    {
        directionY = -directionY; // Reverse the direction when reaching the top or bottom boundaries
    }

    gfx.fillRect(0, 0, gfx.width(), gfx.height(), 0);
    gfx.drawBitmap(cursorBPM, cursorY, sisigrant, SISIGRANT_WIDTH, SISIGRANT_HEIGHT, 0xFFE0);
}
