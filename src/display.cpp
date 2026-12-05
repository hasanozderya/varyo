#include "display.h"

#include "config.h"
#include "remote_id_store.h"
#include "shared_state.h"

#include <SPI.h>
#if VARIO_DISPLAY_TYPE == DISPLAY_ST7565R_SPI
    #include <U8g2lib.h>
#else
    #include <Adafruit_GFX.h>
    #include <Adafruit_ILI9341.h>
#endif
#include <math.h>
#include <string.h>

namespace {
#if VARIO_DISPLAY_TYPE == DISPLAY_ST7565R_SPI
U8G2_ST7565_ERC12864_ALT_F_4W_HW_SPI st7565(U8G2_R1, Pins::DISPLAY_CS, Pins::DISPLAY_DC,
                                            Pins::DISPLAY_RST);

const uint8_t GPS_ICON_8X8[] PROGMEM = {
    0b00000011, 0b00000100, 0b00101000, 0b00111000, 0b00110000, 0b00010000, 0b01000000, 0b10000000,
};
const uint8_t BLUETOOTH_ICON_8X8[] PROGMEM = {
    0b00010000, 0b00011000, 0b01010100, 0b00110010, 0b00110010, 0b01010100, 0b00011000, 0b00010000,
};
#else
Adafruit_ILI9341 tft(Pins::DISPLAY_CS, Pins::DISPLAY_DC, Pins::DISPLAY_RST);

void drawGpsIcon(int color) {
    tft.drawLine(280, 20, 286, 14, color);
    tft.drawLine(286, 14, 286, 9, color);
    tft.drawLine(286, 9, 281, 9, color);
    tft.drawLine(274, 14, 280, 20, color);
    tft.drawLine(276, 10, 282, 16, color);
    tft.drawLine(278, 8, 284, 14, color);
}

void drawBluetoothIcon(int color) {
    tft.drawLine(300, 8, 300, 22, color);
    tft.drawLine(300, 8, 306, 12, color);
    tft.drawLine(306, 12, 300, 15, color);
    tft.drawLine(300, 15, 306, 18, color);
    tft.drawLine(306, 18, 300, 22, color);
    tft.drawLine(300, 8, 294, 12, color);
    tft.drawLine(294, 12, 300, 15, color);
    tft.drawLine(300, 15, 294, 18, color);
    tft.drawLine(294, 18, 300, 22, color);
}
#endif

bool statusIconVisible(bool active) {
    return active || (millis() % 1000UL) < 500UL;
}
} // namespace

bool Display::begin() {
#if VARIO_DISPLAY_TYPE == DISPLAY_ST7565R_SPI
    SPI.begin(Pins::SPI_SCK, Pins::SPI_MISO, Pins::SPI_MOSI, Pins::DISPLAY_CS);
    st7565.begin();
    st7565.setContrast(64);
    st7565.clearBuffer();
    st7565.sendBuffer();
    lastTransferMs_ = millis();
    available_ = true;
    firstFrame_ = true;
    return true;
#else
    pinMode(Pins::DISPLAY_BL, OUTPUT);
    digitalWrite(Pins::DISPLAY_BL, HIGH);
    SPI.begin(Pins::SPI_SCK, Pins::SPI_MISO, Pins::SPI_MOSI, Pins::DISPLAY_CS);
    tft.begin(40000000);
    tft.setRotation(1);
    tft.fillScreen(ILI9341_BLACK);
    tft.setTextColor(ILI9341_WHITE);
    available_ = true;
    firstFrame_ = true;
    memset(lastHeader_, 0, sizeof(lastHeader_));
    memset(lastClimb_, 0, sizeof(lastClimb_));
    memset(lastAlt_, 0, sizeof(lastAlt_));
    memset(lastGps_, 0, sizeof(lastGps_));
    memset(lastSpeed_, 0, sizeof(lastSpeed_));
    memset(lastCourse_, 0, sizeof(lastCourse_));
    memset(lastBt_, 0, sizeof(lastBt_));
    memset(lastStatus_, 0, sizeof(lastStatus_));
    lastVarioValue_ = 0;
    lastGaugeUpdate_ = 0;
    return true;
#endif
}

#if VARIO_DISPLAY_TYPE == DISPLAY_ST7565R_SPI
void Display::setSleep(bool sleeping) {
    if (available_)
        st7565.setPowerSave(sleeping ? 1 : 0);
}
#endif

void Display::render(const VarioState& s, const GpsState& gps) {
    if (!available_)
        return;

#if VARIO_DISPLAY_TYPE == DISPLAY_ST7565R_SPI
    if (millis() - lastTransferMs_ < 100UL)
        return;

    char buf[32];
    const BleLinkState link = SharedState::readLink();

    st7565.clearBuffer();
    st7565.setFont(u8g2_font_6x10_tf);

    const char* status = !s.baroOk           ? "ERR"
                         : !s.outputReady    ? "WAIT"
                         : s.imuFusionActive ? "FUSION"
                                             : "BARO";
    snprintf(buf, sizeof(buf), "%s", status);
    st7565.drawStr(0, 9, buf);
    st7565.drawHLine(0, 12, 64);
    if (statusIconVisible(gps.fix))
        st7565.drawXBM(44, 1, 8, 8, GPS_ICON_8X8);
    if (statusIconVisible(link.connected))
        st7565.drawXBM(55, 1, 8, 8, BLUETOOTH_ICON_8X8);

    st7565.setFont(u8g2_font_10x20_tf);
    snprintf(buf, sizeof(buf), "%+.1f", s.outputReady ? s.climbRateMps : 0.0f);
    st7565.drawStr(0, 34, s.outputReady ? buf : "--");
    st7565.setFont(u8g2_font_6x10_tf);
    st7565.drawStr(46, 34, "m/s");

    st7565.setFont(u8g2_font_10x20_tf);
    snprintf(buf, sizeof(buf), "%.0f", s.baroOk ? s.altitudeM : 0.0f);
    st7565.drawStr(0, 56, s.baroOk ? buf : "--");
    st7565.setFont(u8g2_font_6x10_tf);
    st7565.drawStr(46, 56, "m");

    snprintf(buf, sizeof(buf), "GPS:%.0fm", gps.altitudeValid ? gps.altitudeM : 0.0f);
    st7565.drawStr(0, 71, gps.altitudeValid ? buf : "GPS:--");
    snprintf(buf, sizeof(buf), "SPD:%.1f", gps.motionValid ? gps.speedMps : 0.0f);
    st7565.drawStr(0, 83, gps.motionValid ? buf : "SPD:--");
    snprintf(buf, sizeof(buf), "HDG:%.0f", gps.motionValid ? gps.courseDeg : 0.0f);
    st7565.drawStr(0, 95, gps.motionValid ? buf : "HDG:--");

    const char* mode = s.flightMode == 1   ? "GND"
                       : s.flightMode == 2 ? "FLY"
                       : s.flightMode == 3 ? "LND"
                                           : "UNK";
    const char* bt = !link.connected      ? "OFF"
                     : link.pairing       ? "PAIR"
                     : link.authenticated ? "LOCK"
                                          : "OPEN";
    snprintf(buf, sizeof(buf), "P%.0f/R%.0f", isfinite(s.pitchDeg) ? s.pitchDeg : 0.0f,
             isfinite(s.rollDeg) ? s.rollDeg : 0.0f);
    st7565.drawStr(0, 109, buf);
    snprintf(buf, sizeof(buf), "%s %s", mode, bt);
    st7565.drawStr(0, 122, buf);
    const uint8_t* buffer = st7565.getBufferPtr();
    if (firstFrame_ || memcmp(buffer, lastBuffer_, sizeof(lastBuffer_)) != 0) {
        st7565.sendBuffer();
        lastTransferMs_ = millis();
        memcpy(lastBuffer_, buffer, sizeof(lastBuffer_));
        firstFrame_ = false;
    }
    nextChunk_ = 0;
#else
    char buf[96];
    const BleLinkState link = SharedState::readLink();

    // Modern color scheme
    const uint16_t bgDark = 0x0000;
    const uint16_t bgPanel = 0x0841;      // Dark blue-grey
    const uint16_t bgPanel2 = 0x1082;     // Lighter blue-grey
    const uint16_t colorPrimary = 0x07FF; // Cyan
    const uint16_t colorSuccess = 0x07E0; // Green
    const uint16_t colorInfo = 0x001F;    // Blue
    const uint16_t colorText = 0xFFFF;    // White
    const uint16_t colorTextDim = 0x7BEF; // Light grey

    if (firstFrame_) {
        tft.fillScreen(bgDark);

        // Header bar
        tft.fillRoundRect(4, 4, 312, 36, 6, bgPanel);
        tft.drawRoundRect(4, 4, 312, 36, 6, bgPanel2);

        // Main vario display area
        tft.fillRoundRect(4, 44, 312, 120, 8, bgPanel);
        tft.drawRoundRect(4, 44, 312, 120, 8, bgPanel2);

        // Altitude bar area
        tft.fillRoundRect(4, 168, 150, 44, 6, bgPanel);
        tft.drawRoundRect(4, 168, 150, 44, 6, bgPanel2);

        // GPS info area
        tft.fillRoundRect(166, 168, 150, 44, 6, bgPanel);
        tft.drawRoundRect(166, 168, 150, 44, 6, bgPanel2);

        // Bottom status bar
        tft.fillRoundRect(4, 216, 200, 20, 6, bgPanel);
        tft.drawRoundRect(4, 216, 200, 20, 6, bgPanel2);

        // BT indicator
        tft.fillRoundRect(216, 216, 100, 20, 6, bgPanel);
        tft.drawRoundRect(216, 216, 100, 20, 6, bgPanel2);

        firstFrame_ = false;
    }

    // Header - Status and satellites
    tft.setTextColor(colorPrimary, bgPanel);
    tft.setTextSize(2);
    const char* status = !s.baroOk           ? "SENSOR ERR"
                         : !s.outputReady    ? "CALIBRATING"
                         : s.imuFusionActive ? "FUSION ACTIVE"
                                             : "BARO ONLY";
    if (link.connected && link.pairing) {
        snprintf(buf, sizeof(buf), "PAIR PIN %06lu", (unsigned long)link.passkey);
    } else {
    #if VARIO_ENABLE_GPS != 0
        snprintf(buf, sizeof(buf), "%s SAT:%u", status, gps.satellites);
    #else
        snprintf(buf, sizeof(buf), "%s", status);
    #endif
    }
    if (strcmp(buf, lastHeader_) != 0) {
        tft.fillRect(12, 12, 296, 20, bgPanel);
        tft.setCursor(12, 12);
        tft.print(buf);
        strncpy(lastHeader_, buf, sizeof(lastHeader_) - 1);
        lastHeader_[sizeof(lastHeader_) - 1] = '\0';
    }
    tft.fillRect(272, 8, 36, 18, bgPanel);
    if (statusIconVisible(gps.fix))
        drawGpsIcon(colorPrimary);
    if (statusIconVisible(link.connected))
        drawBluetoothIcon(colorPrimary);

    // Main vario display with gauge
    if (s.outputReady && isfinite(s.climbRateMps)) {
        lastVarioValue_ = s.climbRateMps;
        const uint32_t now = millis();
        if (now - lastGaugeUpdate_ > 100) { // Update gauge every 100ms
            drawVarioGauge(s.climbRateMps);
            lastGaugeUpdate_ = now;
        }

        // Digital vario value
        tft.setTextColor(colorText, bgPanel);
        tft.setTextSize(5);
        snprintf(buf, sizeof(buf), "%+.1f", s.climbRateMps);
        if (strcmp(buf, lastClimb_) != 0) {
            tft.fillRect(150, 65, 160, 40, bgPanel);
            tft.setCursor(150, 65);
            tft.print(buf);
            strncpy(lastClimb_, buf, sizeof(lastClimb_) - 1);
            lastClimb_[sizeof(lastClimb_) - 1] = '\0';
        }

        // Unit label
        tft.setTextColor(colorTextDim, bgPanel);
        tft.setTextSize(2);
        tft.fillRect(150, 105, 80, 20, bgPanel);
        tft.setCursor(150, 105);
        tft.print("m/s");
    } else {
        tft.setTextColor(colorTextDim, bgPanel);
        tft.setTextSize(5);
        tft.fillRect(150, 65, 160, 40, bgPanel);
        tft.setCursor(150, 65);
        tft.print("--");
        tft.fillRect(8, 46, 124, 117, bgPanel);
        lastClimb_[0] = '\0'; // Restore the value even if recovery returns the same number.
    }

    // Altitude with bar indicator
    if (s.baroOk && s.outputReady && isfinite(s.altitudeM)) {
        tft.setTextColor(colorSuccess, bgPanel);
        tft.setTextSize(2);
        snprintf(buf, sizeof(buf), "%.0fm", s.altitudeM);
        if (strcmp(buf, lastAlt_) != 0) {
            tft.fillRect(12, 176, 136, 16, bgPanel);
            tft.setCursor(12, 176);
            tft.print(buf);
            strncpy(lastAlt_, buf, sizeof(lastAlt_) - 1);
            lastAlt_[sizeof(lastAlt_) - 1] = '\0';
        }
        drawAltitudeBar(s.altitudeM);
    } else {
        tft.setTextColor(colorTextDim, bgPanel);
        tft.setTextSize(2);
        tft.fillRect(12, 176, 136, 16, bgPanel);
        tft.setCursor(12, 176);
        tft.print("--");
        tft.fillRect(12, 198, 136, 8, bgPanel);
        lastAlt_[0] = '\0';
    }

    // GPS info
    tft.setTextColor(colorInfo, bgPanel);
    tft.setTextSize(1);
    if (gps.fix && gps.altitudeValid && isfinite(gps.altitudeM)) {
        snprintf(buf, sizeof(buf), "GPS: %.0fm", gps.altitudeM);
    } else {
        snprintf(buf, sizeof(buf), "GPS: --");
    }
    if (strcmp(buf, lastGps_) != 0) {
        tft.fillRect(174, 172, 134, 12, bgPanel);
        tft.setCursor(174, 174);
        tft.print(buf);
        strncpy(lastGps_, buf, sizeof(lastGps_) - 1);
        lastGps_[sizeof(lastGps_) - 1] = '\0';
    }

    if (gps.fix && gps.motionValid && isfinite(gps.speedMps)) {
        snprintf(buf, sizeof(buf), "SPD: %.1fkm/h", gps.speedMps * 3.6);
    } else {
        snprintf(buf, sizeof(buf), "SPD: --");
    }
    if (strcmp(buf, lastSpeed_) != 0) {
        tft.fillRect(174, 184, 134, 12, bgPanel);
        tft.setCursor(174, 186);
        tft.print(buf);
        strncpy(lastSpeed_, buf, sizeof(lastSpeed_) - 1);
        lastSpeed_[sizeof(lastSpeed_) - 1] = '\0';
    }

    if (gps.fix && gps.motionValid && isfinite(gps.courseDeg)) {
        snprintf(buf, sizeof(buf), "HDG: %.0f deg", gps.courseDeg);
    } else {
        snprintf(buf, sizeof(buf), "HDG: --");
    }
    if (strcmp(buf, lastCourse_) != 0) {
        tft.fillRect(174, 196, 134, 12, bgPanel);
        tft.setCursor(174, 198);
        tft.print(buf);
        strncpy(lastCourse_, buf, sizeof(lastCourse_) - 1);
        lastCourse_[sizeof(lastCourse_) - 1] = '\0';
    }

    // Compact footer stays inside the 320x240 panel.
    tft.setTextColor(colorTextDim, bgPanel);
    tft.setTextSize(2);
    const char* modeStr = s.flightMode == 1   ? "GROUND"
                          : s.flightMode == 2 ? "FLYING"
                          : s.flightMode == 3 ? "LANDED"
                                              : "UNKNOWN";
    if (s.imuOk && isfinite(s.pitchDeg) && isfinite(s.rollDeg)) {
        snprintf(buf, sizeof(buf), "%s P:%+.0f R:%+.0f", modeStr, s.pitchDeg, s.rollDeg);
    } else {
        snprintf(buf, sizeof(buf), "%s P:-- R:--", modeStr);
    }
    tft.setTextSize(1);
    if (strcmp(buf, lastStatus_) != 0) {
        tft.fillRect(12, 222, 184, 10, bgPanel);
        tft.setCursor(12, 222);
        tft.print(buf);
        strncpy(lastStatus_, buf, sizeof(lastStatus_) - 1);
        lastStatus_[sizeof(lastStatus_) - 1] = '\0';
    }
    const char* bt = !link.connected      ? "BT OFF"
                     : link.pairing       ? "BT PAIR"
                     : link.authenticated ? "BT LOCK"
                                          : "BT OPEN";
    if (strcmp(bt, lastBt_) != 0) {
        tft.setTextColor(link.connected ? colorSuccess : colorTextDim, bgPanel);
        tft.fillRect(224, 222, 84, 10, bgPanel);
        tft.setCursor(224, 222);
        tft.print(bt);
        strncpy(lastBt_, bt, sizeof(lastBt_) - 1);
        lastBt_[sizeof(lastBt_) - 1] = '\0';
    }

    const auto rid = RemoteIdStore::status();
    const auto ridSettings = RemoteIdStore::settings();
    tft.setTextSize(1);
    tft.setTextColor(rid.nearby ? 0xF800 : colorTextDim, bgPanel);
    tft.fillRect(150, 132, 158, 18, bgPanel);
    tft.setCursor(150, 132);
    if (ridSettings.receive || ridSettings.transmit) {
        if (rid.nearestM >= 0 && rid.nearestM < 1000)
            snprintf(buf, sizeof(buf), "RID:%u %.0fm%s%s", rid.targets, rid.nearestM,
                     rid.nearby ? " !" : "", rid.broadcasting ? " TX" : "");
        else
            snprintf(buf, sizeof(buf), "RID:%u%s%s", rid.targets, rid.nearby ? " !" : "",
                     rid.broadcasting ? " TX" : "");
    } else
        snprintf(buf, sizeof(buf), "RID OFF");
    tft.print(buf);
    nextChunk_ = 0;
#endif
}

#if VARIO_DISPLAY_TYPE == DISPLAY_ILI9341
void Display::drawVarioGauge(float varioMps) {
    const int centerX = 68;
    const int centerY = 104;
    const int radius = 50;

    // Clear gauge area
    tft.fillCircle(centerX, centerY, radius + 5, 0x0841);

    // Determine color based on vario value
    uint16_t color;
    if (varioMps > 2.0)
        color = 0x07E0; // Green (strong lift)
    else if (varioMps > 0.5)
        color = 0x07FF; // Cyan (weak lift)
    else if (varioMps > -0.5)
        color = 0xFFFF; // White (neutral)
    else if (varioMps > -2.0)
        color = 0xFFE0; // Yellow (weak sink)
    else
        color = 0xF800; // Red (strong sink)

    // Draw gauge arc
    const int startAngle = 135;
    const int endAngle = 405;
    const int range = endAngle - startAngle;

    // Normalize vario to range (-5 to +5 m/s)
    float normalized = (varioMps + 5.0f) / 10.0f;
    normalized = normalized < 0 ? 0 : normalized > 1 ? 1 : normalized;

    const int angle = startAngle + (int)(normalized * range);

    // Draw background arc
    for (int i = startAngle; i < endAngle; i += 10) {
        const float rad = i * 0.01745329252f;
        int x1 = centerX + (int)lroundf((radius - 5) * cosf(rad));
        int y1 = centerY + (int)lroundf((radius - 5) * sinf(rad));
        int x2 = centerX + (int)lroundf((radius + 5) * cosf(rad));
        int y2 = centerY + (int)lroundf((radius + 5) * sinf(rad));
        tft.drawLine(x1, y1, x2, y2, 0x7BEF);
    }

    // Draw value arc
    for (int i = startAngle; i < angle; i += 10) {
        const float rad = i * 0.01745329252f;
        int x1 = centerX + (int)lroundf((radius - 8) * cosf(rad));
        int y1 = centerY + (int)lroundf((radius - 8) * sinf(rad));
        int x2 = centerX + (int)lroundf((radius + 8) * cosf(rad));
        int y2 = centerY + (int)lroundf((radius + 8) * sinf(rad));
        tft.drawLine(x1, y1, x2, y2, color);
    }

    // Draw center circle
    tft.fillCircle(centerX, centerY, 10, color);

    // Draw needle
    const float needleRad = angle * 0.01745329252f;
    int needleX = centerX + (int)lroundf((radius - 15) * cosf(needleRad));
    int needleY = centerY + (int)lroundf((radius - 15) * sinf(needleRad));
    tft.drawLine(centerX, centerY, needleX, needleY, 0xFFFF);
}

void Display::drawAltitudeBar(float altitudeM) {
    const int x = 12;
    const int y = 198;
    const int width = 136;
    const int height = 8;

    // Background
    tft.fillRect(x, y, width, height, 0x0000);

    // Calculate fill (0-3000m range)
    float normalized = altitudeM / 3000.0f;
    normalized = normalized < 0 ? 0 : normalized > 1 ? 1 : normalized;
    int fillWidth = (int)(normalized * width);

    // Absolute MSL altitude conveys no terrain clearance or landing safety.
    tft.fillRect(x, y, fillWidth, height, 0x07FF);
}
#endif

void Display::service() {
    if (!available_)
        return;
    nextChunk_ = 0;
}
