#include <Arduino.h>
#include <Wire.h>

namespace {
constexpr int I2C_SDA = 8;
constexpr int I2C_SCL = 9;

void scanAtClock(uint32_t clockHz) {
    Wire.setClock(clockHz);
    delay(20);

    Serial.printf("\nI2C scan at %lu Hz (SDA=%d, SCL=%d)\n",
                  static_cast<unsigned long>(clockHz), I2C_SDA, I2C_SCL);
    uint8_t found = 0;
    for (uint8_t address = 0x08; address <= 0x77; ++address) {
        Wire.beginTransmission(address);
        const uint8_t result = Wire.endTransmission();
        if (result == 0) {
            Serial.printf("  found 0x%02X\n", address);
            ++found;
        }
    }
    if (found == 0) {
        Serial.println("  no devices found");
    }
}
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\nI2C address scanner starting");
    if (!Wire.begin(I2C_SDA, I2C_SCL)) {
        Serial.println("Wire.begin failed");
        return;
    }
    Wire.setTimeOut(50);
    scanAtClock(100000);
    scanAtClock(400000);
    Serial.println("\nScan complete; reset the board to scan again.");
}

void loop() {
    delay(1000);
}
