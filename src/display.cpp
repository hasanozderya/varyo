#include "display.h"
#include "config.h"
#include "shared_state.h"
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <string.h>
#include <math.h>

namespace {
    Adafruit_ILI9341 tft(Pins::DISPLAY_CS, Pins::DISPLAY_DC, Pins::DISPLAY_RST);
}

void Display::setLandingMode(bool enabled) {
    if (landingMode_ != enabled) {
        landingMode_ = enabled;
        firstFrame_ = true;
    }
}

bool Display::begin() {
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
}

void Display::render(const VarioState& s, double /*gpsLat*/, double /*gpsLng*/,
                    double gpsAltM, uint8_t satellites, bool gpsFix) {
    if (!available_) return;

    char buf[96];
    const BleLinkState link = SharedState::readLink();
    const GpsState gps = SharedState::readGps(millis());

    // Modern color scheme
    const uint16_t bgDark = 0x0000;
    const uint16_t bgPanel = 0x0841;  // Dark blue-grey
    const uint16_t bgPanel2 = 0x1082; // Lighter blue-grey
    const uint16_t colorPrimary = 0x07FF;    // Cyan
    const uint16_t colorSuccess = 0x07E0;    // Green
    const uint16_t colorWarning = 0xFFE0;    // Yellow
    const uint16_t colorDanger = 0xF800;      // Red
    const uint16_t colorInfo = 0x001F;        // Blue
    const uint16_t colorText = 0xFFFF;        // White
    const uint16_t colorTextDim = 0x7BEF;     // Light grey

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
        tft.fillRoundRect(4, 216, 200, 28, 6, bgPanel);
        tft.drawRoundRect(4, 216, 200, 28, 6, bgPanel2);

        // BT indicator
        tft.fillRoundRect(216, 216, 100, 28, 6, bgPanel);
        tft.drawRoundRect(216, 216, 100, 28, 6, bgPanel2);

        firstFrame_ = false;
    }

    // Header - Status and satellites
    tft.setTextColor(colorPrimary, bgPanel);
    tft.setTextSize(2);
    const char* status = !s.baroOk ? "SENSOR ERR" : !s.outputReady ? "CALIBRATING" :
                         s.imuFusionActive ? "FUSION ACTIVE" : "BARO ONLY";
    snprintf(buf, sizeof(buf), "%s  SAT:%u", status, satellites);
    if (strcmp(buf, lastHeader_) != 0) {
        tft.fillRect(12, 12, 296, 20, bgPanel);
        tft.setCursor(12, 12);
        tft.print(buf);
        strncpy(lastHeader_, buf, sizeof(lastHeader_) - 1);
        lastHeader_[sizeof(lastHeader_) - 1] = '\0';
    }

    // Main vario display with gauge
    if (s.outputReady) {
        lastVarioValue_ = s.climbRateMps;
        const uint32_t now = millis();
        if (now - lastGaugeUpdate_ > 100) {  // Update gauge every 100ms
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
        tft.fillRect(12, 65, 120, 60, bgPanel);  // Clear gauge area
    }

    // Altitude with bar indicator
    if (s.baroOk) {
        tft.setTextColor(colorSuccess, bgPanel);
        tft.setTextSize(2);
        snprintf(buf, sizeof(buf), "ALT %.0fm", s.altitudeM);
        if (strcmp(buf, lastAlt_) != 0) {
            tft.fillRect(12, 176, 136, 16, bgPanel);
            tft.setCursor(12, 176);
            tft.print(buf);
            strncpy(lastAlt_, buf, sizeof(lastAlt_) - 1);
            lastAlt_[sizeof(lastAlt_) - 1] = '\0';
        }
        drawAltitudeBar(s.altitudeM, s.altitudeM);
    } else {
        tft.setTextColor(colorTextDim, bgPanel);
        tft.setTextSize(2);
        tft.fillRect(12, 176, 136, 16, bgPanel);
        tft.setCursor(12, 176);
        tft.print("ALT --");
    }

    // GPS info
    tft.setTextColor(colorInfo, bgPanel);
    tft.setTextSize(2);
    if (gpsFix && isfinite(gps.speedMps)) {
        snprintf(buf, sizeof(buf), "SPD %.1fkm/h", gps.speedMps * 3.6);
    } else {
        snprintf(buf, sizeof(buf), "SPD --");
    }
    if (strcmp(buf, lastSpeed_) != 0) {
        tft.fillRect(174, 176, 134, 16, bgPanel);
        tft.setCursor(174, 176);
        tft.print(buf);
        strncpy(lastSpeed_, buf, sizeof(lastSpeed_) - 1);
        lastSpeed_[sizeof(lastSpeed_) - 1] = '\0';
    }

    if (gpsFix && isfinite(gps.courseDeg)) {
        snprintf(buf, sizeof(buf), "HDG %.0f°", gps.courseDeg);
    } else {
        snprintf(buf, sizeof(buf), "HDG --");
    }
    if (strcmp(buf, lastCourse_) != 0) {
        tft.fillRect(174, 194, 134, 16, bgPanel);
        tft.setCursor(174, 194);
        tft.print(buf);
        strncpy(lastCourse_, buf, sizeof(lastCourse_) - 1);
        lastCourse_[sizeof(lastCourse_) - 1] = '\0';
    }

    // Bottom status - Flight mode and battery
    tft.setTextColor(colorTextDim, bgPanel);
    tft.setTextSize(2);
    const char* modeStr = s.flightMode == 1 ? "GROUND" :
                          s.flightMode == 2 ? "FLYING" :
                          s.flightMode == 3 ? "LANDED" : "UNKNOWN";
    snprintf(buf, sizeof(buf), "%s  P:%.0f° R:%.0f°", modeStr,
             isfinite(s.pitchDeg) ? s.pitchDeg : 0.0f,
             isfinite(s.rollDeg) ? s.rollDeg : 0.0f);
    if (strcmp(buf, lastStatus_) != 0) {
        tft.fillRect(12, 224, 184, 20, bgPanel);
        tft.setCursor(12, 224);
        tft.print(buf);
        strncpy(lastStatus_, buf, sizeof(lastStatus_) - 1);
        lastStatus_[sizeof(lastStatus_) - 1] = '\0';
    }

    // BT indicator with signal strength
    if (link.connected) {
        tft.setTextColor(colorSuccess, bgPanel);
        tft.fillRect(224, 224, 84, 20, bgPanel);
        tft.setCursor(224, 224);
        tft.print("BT ON");
        drawSignalIndicator(4);  // Full signal
    } else {
        tft.setTextColor(colorTextDim, bgPanel);
        tft.fillRect(224, 224, 84, 20, bgPanel);
        tft.setCursor(224, 224);
        tft.print("BT OFF");
        drawSignalIndicator(0);
    }

    nextChunk_ = 0;
}

void Display::drawVarioGauge(float varioMps) {
    const int centerX = 68;
    const int centerY = 104;
    const int radius = 50;

    // Clear gauge area
    tft.fillCircle(centerX, centerY, radius + 5, 0x0841);

    // Determine color based on vario value
    uint16_t color;
    if (varioMps > 2.0) color = 0x07E0;      // Green (strong lift)
    else if (varioMps > 0.5) color = 0x07FF;  // Cyan (weak lift)
    else if (varioMps > -0.5) color = 0xFFFF; // White (neutral)
    else if (varioMps > -2.0) color = 0xFFE0; // Yellow (weak sink)
    else color = 0xF800;                       // Red (strong sink)

    // Draw gauge arc
    const int startAngle = 135;
    const int endAngle = 405;
    const int range = endAngle - startAngle;

    // Normalize vario to range (-5 to +5 m/s)
    float normalized = (varioMps + 5.0) / 10.0;
    normalized = normalized < 0 ? 0 : normalized > 1 ? 1 : normalized;

    const int angle = startAngle + (int)(normalized * range);

    // Draw background arc
    for (int i = startAngle; i < endAngle; i += 10) {
        float rad = i * 3.14159 / 180;
        int x1 = centerX + (radius - 5) * cos(rad);
        int y1 = centerY + (radius - 5) * sin(rad);
        int x2 = centerX + (radius + 5) * cos(rad);
        int y2 = centerY + (radius + 5) * sin(rad);
        tft.drawLine(x1, y1, x2, y2, 0x7BEF);
    }

    // Draw value arc
    for (int i = startAngle; i < angle; i += 10) {
        float rad = i * 3.14159 / 180;
        int x1 = centerX + (radius - 8) * cos(rad);
        int y1 = centerY + (radius - 8) * sin(rad);
        int x2 = centerX + (radius + 8) * cos(rad);
        int y2 = centerY + (radius + 8) * sin(rad);
        tft.drawLine(x1, y1, x2, y2, color);
    }

    // Draw center circle
    tft.fillCircle(centerX, centerY, 10, color);

    // Draw needle
    float needleRad = angle * 3.14159 / 180;
    int needleX = centerX + (radius - 15) * cos(needleRad);
    int needleY = centerY + (radius - 15) * sin(needleRad);
    tft.drawLine(centerX, centerY, needleX, needleY, 0xFFFF);
}

void Display::drawAltitudeBar(float altitudeM, float targetAltitudeM) {
    const int x = 12;
    const int y = 198;
    const int width = 136;
    const int height = 8;

    // Background
    tft.fillRect(x, y, width, height, 0x0000);

    // Calculate fill (0-3000m range)
    float normalized = altitudeM / 3000.0;
    normalized = normalized < 0 ? 0 : normalized > 1 ? 1 : normalized;
    int fillWidth = (int)(normalized * width);

    // Color based on altitude
    uint16_t color;
    if (altitudeM < 500) color = 0xF800;      // Red (low)
    else if (altitudeM < 1500) color = 0xFFE0; // Yellow (medium)
    else color = 0x07E0;                       // Green (high)

    tft.fillRect(x, y, fillWidth, height, color);
}

void Display::drawBatteryIndicator(int batteryPercent) {
    // Placeholder for future battery indicator
    // ESP32 doesn't have built-in battery sensing
}

void Display::drawLandingGuidance(float distanceM, float bearingDeg, float altitudeMarginM) {
    // Landing mode specific display
    // Shows simplified landing guidance on the small screen
    const int x = 160;
    const int y = 104;
    const int radius = 60;

    // Draw landing approach indicator
    tft.drawCircle(x, y, radius, 0x07FF);
    tft.fillCircle(x, y, 5, 0x07FF);

    // Draw target direction
    float angleRad = bearingDeg * 3.14159 / 180;
    int targetX = x + (radius - 10) * cos(angleRad);
    int targetY = y + (radius - 10) * sin(angleRad);
    tft.drawLine(x, y, targetX, targetY, 0x07E0);
    tft.fillCircle(targetX, targetY, 8, 0x07E0);

    // Draw distance
    tft.setTextColor(0xFFFF, 0x0000);
    tft.setTextSize(2);
    char buf[32];
    snprintf(buf, sizeof(buf), "%.0fm", distanceM);
    tft.setCursor(x - 40, y + 40);
    tft.print(buf);

    // Draw altitude margin
    uint16_t marginColor = altitudeMarginM > 100 ? 0x07E0 :
                          altitudeMarginM > 50 ? 0xFFE0 : 0xF800;
    tft.setTextColor(marginColor, 0x0000);
    snprintf(buf, sizeof(buf), "M:+%.0fm", altitudeMarginM);
    tft.setCursor(x - 40, y + 60);
    tft.print(buf);
}

void Display::drawSignalIndicator(int strength) {
    const int x = 290;
    const int y = 228;
    const int barWidth = 6;
    const int barHeight = 8;
    const int gap = 2;

    for (int i = 0; i < 4; i++) {
        uint16_t color = (i < strength) ? 0x07E0 : 0x7BEF;
        int barH = barHeight + i * 2;
        tft.fillRect(x + i * (barWidth + gap), y + (12 - barH), barWidth, barH, color);
    }
}

void Display::service() {
    if (!available_) return;
    nextChunk_ = 0;
}
