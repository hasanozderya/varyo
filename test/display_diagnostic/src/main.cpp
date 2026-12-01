#include <Arduino.h>
#include <U8g2lib.h>

namespace {
constexpr int SPI_SCK = 1;
constexpr int SPI_MOSI = 2;

U8G2_ST7565_ERC12864_ALT_F_4W_SW_SPI display(
    U8G2_R0, SPI_SCK, SPI_MOSI, 10, 11, 12);
}

void setup() {
    Serial.begin(115200);
    display.begin();
    display.setContrast(75);
    Serial.println("U8G2 ALT software-SPI diagnostic active");
}

void loop() {
    display.clearBuffer();
    display.setFont(u8g2_font_ncenB08_tr);
    display.drawStr(0, 10, "Hello World!");
    display.sendBuffer();
    Serial.printf("alive ms=%lu\n", static_cast<unsigned long>(millis()));
    delay(1000);
}
