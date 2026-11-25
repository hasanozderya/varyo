#pragma once

// Core 1: lower-priority task. When GPS is enabled, drains the GPS UART into
// TinyGPS++ on every tick (fast enough at UI_TASK_HZ to never lose NMEA bytes).
// The display service and render loop remain active when GPS parsing is off.
void uiTaskFunc(void* pvParameters);
