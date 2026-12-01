#include "gps_ui_task.h"

#include "config.h"
#include "display.h"
#include "power_control.h"
#include "power_sequence.h"
#include "shared_state.h"
#if VARIO_ENABLE_GPS != 0
    #include "xctrack_protocol.h"

    #include <HardwareSerial.h>
    #include <TinyGPSPlus.h>
#endif
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

void uiTaskFunc(void* /*pvParameters*/) {
#if VARIO_ENABLE_GPS != 0
    static HardwareSerial gpsSerial(0); // UART0 routed to Pins::GPS_RX/TX
    gpsSerial.setRxBufferSize(1024);    // Retain NMEA while the TFT is redrawn.
    gpsSerial.begin(Timing::GPS_BAUD, SERIAL_8N1, Pins::GPS_RX, Pins::GPS_TX);
    static TinyGPSPlus gps;
    static TinyGPSCustom gpGeoid(gps, "GPGGA", 11), gnGeoid(gps, "GNGGA", 11);
#endif

    static Display display;
    display.begin();

    const TickType_t period = pdMS_TO_TICKS(1000 / Timing::UI_TASK_HZ);
    TickType_t lastWake = xTaskGetTickCount();
    const uint32_t redrawEveryNTicks = Timing::UI_TASK_HZ / Timing::DISPLAY_REFRESH_HZ;
    uint32_t tickCount = 0;
    GpsState state{};

    for (;;) {
#if VARIO_POWER_BUTTON_SUPPORTED
        if (PowerControl::requested()) {
            display.setSleep(true);
            PowerControl::acknowledge(PowerSequence::UiReady);
            PowerControl::waitForCancellation();
            display.setSleep(false);
            lastWake = xTaskGetTickCount();
        }
#endif
#if VARIO_ENABLE_GPS != 0
        // Drain everything currently buffered — at 9600 baud a byte
        // arrives roughly every ~1ms, so this must not wait for a full
        // NMEA sentence before yielding back to vTaskDelayUntil.
        while (gpsSerial.available()) {
            const uint8_t byte = (uint8_t)gpsSerial.read();
            gps.encode(byte);
            XcTrackProtocol::GpsStore::feed(byte, millis());
        }

        const uint32_t nowMs = millis();
        if (gpGeoid.isUpdated() || gnGeoid.isUpdated()) {
            const char* text = gnGeoid.isUpdated() ? gnGeoid.value() : gpGeoid.value();
            char* end = nullptr;
            const double value = strtod(text, &end);
            state.geoidValid = *text && end && !*end && isfinite(value) && fabs(value) <= 200;
            if (state.geoidValid) {
                state.geoidSeparationM = (float)value;
                state.geoidMs = nowMs;
            }
        }
        if (gps.location.isUpdated()) {
            state.latitude = gps.location.lat();
            state.longitude = gps.location.lng();
            state.fixMs = nowMs - gps.location.age();
        }
        state.hdop = gps.hdop.isValid() ? gps.hdop.hdop() : 99;
        state.satellites = gps.satellites.isValid() ? min((uint32_t)99, gps.satellites.value()) : 0;
        state.fix = gps.location.isValid() && gps.location.age() < 3000 && gps.hdop.age() < 3000 &&
                    gps.satellites.age() < 3000 && state.hdop > 0 && state.hdop <= 5.0f &&
                    state.satellites >= 4;
        if (gps.speed.isUpdated()) {
            state.speedMps = gps.speed.mps();
            state.courseDeg = gps.course.isValid() ? gps.course.deg() : 0;
            state.motionMs = nowMs - gps.speed.age();
        }
        state.motionValid = state.fix && gps.speed.isValid() && gps.speed.age() < 3000 &&
                            gps.course.isValid() && gps.course.age() < 3000;
        if (gps.altitude.isUpdated()) {
            state.altitudeM = gps.altitude.meters();
            state.altitudeMs = nowMs - gps.altitude.age();
        }
        state.altitudeValid = state.fix && gps.altitude.isValid() && gps.altitude.age() < 3000;
        if (gps.time.isUpdated() && gps.time.isValid() && gps.date.isValid() &&
            gps.date.age() < 3000) {
            tm utc{};
            utc.tm_year = gps.date.year() - 1900;
            utc.tm_mon = gps.date.month() - 1;
            utc.tm_mday = gps.date.day();
            utc.tm_hour = gps.time.hour();
            utc.tm_min = gps.time.minute();
            utc.tm_sec = gps.time.second();
            // ESP32's default timezone is UTC; set explicitly once in setup.
            const time_t epoch = mktime(&utc);
            if (epoch >= 1704067200LL && epoch <= 4102444799LL) {
                state.utcSeconds = (uint32_t)epoch;
                state.utcSampleMs = nowMs - gps.time.age();
                state.utcValid = true;
            }
        }
#else
        const uint32_t nowMs = millis();
#endif
        SharedState::writeGps(state);
        display.service();
        if (++tickCount >= redrawEveryNTicks) {
            tickCount = 0;
            const VarioState s = SharedState::readFresh(nowMs);
            const GpsState fresh = SharedState::readGps(nowMs);

            display.render(s, fresh);
        }

        vTaskDelayUntil(&lastWake, period);
    }
}
