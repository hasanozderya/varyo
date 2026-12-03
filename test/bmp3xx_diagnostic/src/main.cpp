#include <Adafruit_BMP3XX.h>
#include <Arduino.h>
#include <SPI.h>
#include <U8g2lib.h>
#include <Wire.h>

namespace {
constexpr uint8_t BMP_ADDRESS = 0x76;
constexpr int I2C_SDA = 8;
constexpr int I2C_SCL = 9;
constexpr uint32_t I2C_CLOCK_HZ = 400000;
constexpr int SPI_SCK = 1;
constexpr int SPI_MOSI = 2;
constexpr int SPI_MISO = 3;
constexpr int DISPLAY_CS = 10;
constexpr int DISPLAY_DC = 11;
constexpr int DISPLAY_RST = 12;

U8G2_ST7565_ERC12864_ALT_F_4W_HW_SPI display(
    U8G2_R3, DISPLAY_CS, DISPLAY_DC, DISPLAY_RST);
Adafruit_BMP3XX bmp;

bool wireStarted = false;
bool addressAcknowledged = false;
bool chipIdRead = false;
uint8_t chipId = 0;
bool bmpStarted = false;
bool readingSucceeded = false;

void probeChip() {
    Wire.beginTransmission(BMP_ADDRESS);
    addressAcknowledged = Wire.endTransmission() == 0;
    if (!addressAcknowledged) return;

    Wire.beginTransmission(BMP_ADDRESS);
    Wire.write(0x00);
    if (Wire.endTransmission(true) != 0 ||
        Wire.requestFrom(BMP_ADDRESS, static_cast<uint8_t>(1)) != 1) {
        return;
    }

    chipId = static_cast<uint8_t>(Wire.read());
    chipIdRead = true;
}

void drawStatus() {
    char line[20];
    display.clearBuffer();
    display.setFont(u8g2_font_5x8_tf);
    display.drawStr(0, 8, "BMP3 TEST");
    display.drawStr(0, 20, wireStarted ? "I2C:READY" : "I2C:FAIL");
    display.drawStr(0, 32, addressAcknowledged ? "ADDR:ACK" : "ADDR:NACK");

    if (chipIdRead) {
        snprintf(line, sizeof(line), "ID:0x%02X", chipId);
        display.drawStr(0, 44, line);
    } else {
        display.drawStr(0, 44, "ID:READ FAIL");
    }

    display.drawStr(0, 56, bmpStarted ? "INIT:OK" : "INIT:FAIL");
    display.drawStr(0, 68, readingSucceeded ? "READ:OK" : "READ:FAIL");

    if (readingSucceeded) {
        snprintf(line, sizeof(line), "P:%.1fhPa", bmp.pressure / 100.0);
        display.drawStr(0, 80, line);
        snprintf(line, sizeof(line), "T:%.1fC", bmp.temperature);
        display.drawStr(0, 92, line);
    }

    display.sendBuffer();
}
} // namespace

void setup() {
    Serial.begin(115200);
    SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI, DISPLAY_CS);
    display.begin();
    display.setContrast(64);

    wireStarted = Wire.begin(I2C_SDA, I2C_SCL);
    if (wireStarted) {
        Wire.setClock(I2C_CLOCK_HZ);
        probeChip();
        bmpStarted = bmp.begin_I2C(BMP_ADDRESS, &Wire);
    }

    if (bmpStarted) {
        // Adafruit BMP3XX wrappers do not expose BMP388 temperature OSR 1x.
        // Program the BMP388 registers directly so the diagnostic matches production.
        Wire.beginTransmission(BMP_ADDRESS);
        Wire.write(0x1C);
        Wire.write(0x04); // pressure 16x, temperature 1x
        Wire.endTransmission();
        Wire.beginTransmission(BMP_ADDRESS);
        Wire.write(0x1D);
        Wire.write(0x03); // 25 Hz
        Wire.endTransmission();
        Wire.beginTransmission(BMP_ADDRESS);
        Wire.write(0x1F);
        Wire.write(0x06); // IIR coefficient 7
        Wire.endTransmission();
    }

    Serial.printf("Wire=%u addrAck=%u chipIdRead=%u chipId=0x%02X begin=%u\n",
                  wireStarted, addressAcknowledged, chipIdRead, chipId, bmpStarted);
}

void loop() {
    readingSucceeded = bmpStarted && bmp.performReading();
    drawStatus();

    if (readingSucceeded) {
        Serial.printf("BMP pressure=%.2f Pa temperature=%.2f C\n",
                      bmp.pressure, bmp.temperature);
    } else {
        Serial.println("BMP reading failed");
    }
    delay(1000);
}
